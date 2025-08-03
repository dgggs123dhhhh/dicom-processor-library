#include "dicom_loader.h"
#include "dicom_types.h"
#include <fstream>
#include <cstring>
#include <iostream>
#include <iomanip>

namespace dicom
{

    std::string tag_to_string(const Tag &tag)
    {
        std::ostringstream oss;
        oss << "(" << std::hex << std::setw(4) << std::setfill('0') << tag.group
            << "," << std::setw(4) << tag.element << ")";
        return oss.str();
    }

    namespace
    {
        bool has_dicom_prefix(const uint8_t *buffer)
        {
            if (buffer[128] == 'D' && buffer[129] == 'I' &&
                buffer[130] == 'C' && buffer[131] == 'M')
            {
                return true;
            }
            return false;
        }
    }

    ErrorCode DicomLoader::load_from_file(const std::string &file_path, DataSet &dataset)
    {
        LOG_INFO("Loading DICOM file: " << file_path);

        std::ifstream file(file_path, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            LOG_ERROR("Cannot open file: " << file_path);
            return ErrorCode::FILE_NOT_FOUND;
        }

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        if (size < 132)
        {
            LOG_ERROR("File too small (" << size << " bytes)");
            return ErrorCode::INVALID_DICOM_FILE;
        }

        std::vector<uint8_t> buffer(size);
        if (!file.read(reinterpret_cast<char *>(buffer.data()), size))
        {
            LOG_ERROR("Failed to read file content");
            return ErrorCode::INVALID_DICOM_FILE;
        }

        return load_from_memory(buffer.data(), buffer.size(), dataset);
    }

    ErrorCode DicomLoader::parse_meta_header(const uint8_t *&data, size_t &remaining, DataSet &dataset)
    {
        while (remaining >= 8)
        {
            uint16_t group = data[0] | (data[1] << 8);
            uint16_t element = data[2] | (data[3] << 8);
            Tag tag(group, element);

            // 检查是否离开元信息头(组0002)
            if (group != 0x0002)
                break;

            char vr[3] = {0};
            std::memcpy(vr, data + 4, 2);
            uint32_t length;
            size_t headerSize;

            if (strcmp(vr, "OB") == 0 || strcmp(vr, "OW") == 0 || strcmp(vr, "SQ") == 0)
            {
                headerSize = 12;
                if (remaining < 12)
                {
                    LOG_ERROR("Incomplete header for VR " << vr);
                    return ErrorCode::PARSE_ERROR;
                }
                length = data[8] | (data[9] << 8) | (data[10] << 16) | (data[11] << 24);
            }
            else
            {
                headerSize = 8;
                length = data[6] | (data[7] << 8);
            }

            if (length > remaining - headerSize)
            {
                LOG_ERROR(tag_to_string(tag) << " length " << length << " exceeds remaining "
                                             << (remaining - headerSize));
                return ErrorCode::PARSE_ERROR;
            }

            data += headerSize;
            dataset.elements[tag] = std::vector<uint8_t>(data, data + length);
            data += length;
            remaining -= (headerSize + length);
        }

        return ErrorCode::SUCCESS;
    }

    ErrorCode DicomLoader::parse_dataset(const uint8_t *&data, size_t &remaining, DataSet &dataset,
                                         bool explicitVR, bool littleEndian)
    {
        while (remaining >= 8)
        {
            uint16_t group, element;
            if (littleEndian)
            {
                group = data[0] | (data[1] << 8);
                element = data[2] | (data[3] << 8);
            }
            else
            {
                group = (data[0] << 8) | data[1];
                element = (data[2] << 8) | data[3];
            }
            Tag tag(group, element);

            char vr[3] = {0};
            uint32_t length;
            size_t headerSize;

            if (explicitVR)
            {
                std::memcpy(vr, data + 4, 2);
                if (strcmp(vr, "OB") == 0 || strcmp(vr, "OW") == 0 || strcmp(vr, "SQ") == 0)
                {
                    headerSize = 12;
                    if (remaining < 12)
                    {
                        LOG_ERROR("Incomplete header for VR " << vr);
                        return ErrorCode::PARSE_ERROR;
                    }
                    length = littleEndian ? data[8] | (data[9] << 8) | (data[10] << 16) | (data[11] << 24) : (data[8] << 24) | (data[9] << 16) | (data[10] << 8) | data[11];
                }
                else
                {
                    headerSize = 8;
                    length = data[6] | (data[7] << 8);
                }
            }
            else
            {
                headerSize = 8;
                length = littleEndian ? data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24) : (data[4] << 24) | (data[5] << 16) | (data[6] << 8) | data[7];
            }

            if (remaining < headerSize + length)
            {
                LOG_ERROR(tag_to_string(tag) << " length " << length << " exceeds remaining "
                                             << (remaining - headerSize));
                return ErrorCode::PARSE_ERROR;
            }

            data += headerSize;

            // 特殊处理像素数据
            if (group == 0x7fe0 && element == 0x0010)
            {
                if (length == 0xFFFFFFFF)
                {
                    // 处理未定义长度的像素数据
                    length = remaining - headerSize;
                }

                if (length > remaining - headerSize)
                {
                    LOG_ERROR("PixelData length exceeds remaining data: "
                              << length << " > " << (remaining - headerSize));
                    return ErrorCode::PARSE_ERROR;
                }

                LOG_DEBUG("Loading PixelData: " << length << " bytes");
                dataset.pixelData.assign(data, data + length);
                dataset.pixelDataLength = length;
                data += length;
                remaining -= (headerSize + length);
                continue; // 跳过后续处理
            }

            // 普通元素处理
            dataset.elements[tag] = std::vector<uint8_t>(data, data + length);
            data += length;
            remaining -= (headerSize + length);
        }
        return ErrorCode::SUCCESS;
    }

    ErrorCode DicomLoader::load_from_memory(const uint8_t *buffer, size_t size, DataSet &dataset)
    {
        if (size < 132 || !has_dicom_prefix(buffer))
        {
            LOG_ERROR("Invalid DICOM file prefix");
            return ErrorCode::INVALID_DICOM_FILE;
        }

        const uint8_t *data = buffer + 132;
        size_t remaining = size - 132;

        // 1. 解析元信息头(强制使用显式VR小端)
        ErrorCode result = parse_meta_header(data, remaining, dataset);
        if (result != ErrorCode::SUCCESS)
            return result;

        // 2. 获取传输语法决定后续解析方式
        bool explicitVR = false;
        bool littleEndian = true;

        auto tsyntax = dataset.elements.find(Tag(0x0002, 0x0010));
        if (tsyntax != dataset.elements.end())
        {
            std::string syntax(tsyntax->second.begin(), tsyntax->second.end());
            if (syntax.find("1.2.840.10008.1.2.2") != std::string::npos)
            {
                explicitVR = true;
                littleEndian = false; // Big Endian Explicit
                LOG_DEBUG("Transfer Syntax: Explicit VR Big Endian");
            }
            else if (syntax.find("1.2.840.10008.1.2.1") != std::string::npos)
            {
                explicitVR = true; // Little Endian Explicit
                LOG_DEBUG("Transfer Syntax: Explicit VR Little Endian");
            }
            else if (syntax.find("1.2.840.10008.1.2") != std::string::npos)
            {
                explicitVR = false; // Little Endian Implicit
                LOG_DEBUG("Transfer Syntax: Implicit VR Little Endian");
            }
            else
            {
                LOG_WARN("Unsupported transfer syntax: " << syntax);
                return ErrorCode::UNSUPPORTED_TRANSFER_SYNTAX;
            }
        }
        else
        {
            LOG_WARN("Transfer Syntax not found, using default");
        }

        // 3. 解析数据集主体
        return parse_dataset(data, remaining, dataset, explicitVR, littleEndian);
    }

    ErrorCode DicomLoader::save_to_file(const std::string &file_path, const DataSet &dataset)
    {
        try
        {
            std::ofstream file(file_path, std::ios::binary);
            if (!file.is_open())
            {
                LOG_ERROR("Failed to open file: " << file_path);
                return ErrorCode::FILE_NOT_FOUND;
            }

            std::vector<uint8_t> preamble(128, 0);
            file.write(reinterpret_cast<const char *>(preamble.data()), preamble.size());

            const char *dicm = "DICM";
            file.write(dicm, 4);

            for (const auto &entry : dataset.elements)
            {
                const Tag &tag = entry.first;
                const std::vector<uint8_t> &value = entry.second;

                uint8_t tag_bytes[4] = {
                    static_cast<uint8_t>(tag.group >> 8),
                    static_cast<uint8_t>(tag.group & 0xFF),
                    static_cast<uint8_t>(tag.element >> 8),
                    static_cast<uint8_t>(tag.element & 0xFF)};
                file.write(reinterpret_cast<const char *>(tag_bytes), 4);

                const char *default_vr = "OB";
                file.write(default_vr, 2);

                uint32_t length = static_cast<uint32_t>(value.size());
                uint8_t length_bytes[4] = {
                    static_cast<uint8_t>(length >> 24),
                    static_cast<uint8_t>(length >> 16),
                    static_cast<uint8_t>(length >> 8),
                    static_cast<uint8_t>(length)};
                file.write(reinterpret_cast<const char *>(length_bytes), 4);

                if (length > 0)
                {
                    file.write(reinterpret_cast<const char *>(value.data()), length);
                }
            }

            // 保存像素数据
            if (!dataset.pixelData.empty())
            {
                Tag pixelTag(0x7FE0, 0x0010);
                uint8_t tag_bytes[4] = {
                    static_cast<uint8_t>(pixelTag.group >> 8),
                    static_cast<uint8_t>(pixelTag.group & 0xFF),
                    static_cast<uint8_t>(pixelTag.element >> 8),
                    static_cast<uint8_t>(pixelTag.element & 0xFF)};
                file.write(reinterpret_cast<const char *>(tag_bytes), 4);

                const char *vr = "OB";
                file.write(vr, 2);

                uint32_t length = static_cast<uint32_t>(dataset.pixelData.size());
                uint8_t length_bytes[4] = {
                    static_cast<uint8_t>(length >> 24),
                    static_cast<uint8_t>(length >> 16),
                    static_cast<uint8_t>(length >> 8),
                    static_cast<uint8_t>(length)};
                file.write(reinterpret_cast<const char *>(length_bytes), 4);

                file.write(reinterpret_cast<const char *>(dataset.pixelData.data()), length);
            }

            LOG_INFO("DICOM saved successfully: " << file_path);
            return ErrorCode::SUCCESS;
        }
        catch (const std::exception &e)
        {
            LOG_ERROR("Failed to save DICOM: " << e.what());
            return ErrorCode::IO_ERROR;
        }
    }

} // namespace dicom