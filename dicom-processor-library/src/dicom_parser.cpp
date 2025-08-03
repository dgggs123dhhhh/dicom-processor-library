#include "dicom_parser.h"
#include "dicom_types.h"
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace dicom
{

    ErrorCode DicomParser::parse_image(const DataSet &dataset, ImageData &image_data)
    {
        LOG_DEBUG("=== Start parsing image ===");

        // 调试输出关键标签是否存在
        LOG_DEBUG("Checking required tags...");
        LOG_DEBUG("(0028,0010) Rows exists: " << dataset.contains(Tag(0x0028, 0x0010)));
        LOG_DEBUG("(0028,0011) Columns exists: " << dataset.contains(Tag(0x0028, 0x0011)));
        LOG_DEBUG("(0028,0100) BitsAllocated exists: " << dataset.contains(Tag(0x0028, 0x0100)));
        LOG_DEBUG("(7FE0,0010) PixelData exists: " << !dataset.pixelData.empty() << " (size: "
                                                   << dataset.pixelData.size() << " bytes)");

        // 1. 解析基本图像参数
        // 获取图像高度 (0028,0010)
        if (!dataset.contains(Tag(0x0028, 0x0010)))
        {
            LOG_ERROR("Missing Rows tag (0028,0010)");
            return ErrorCode::NO_IMAGE_DATA;
        }
        const auto &rows_data = dataset.get(Tag(0x0028, 0x0010));
        if (rows_data.size() < 2)
        {
            LOG_ERROR("Invalid Rows data size: " << rows_data.size());
            return ErrorCode::NO_IMAGE_DATA;
        }
        image_data.height = *reinterpret_cast<const uint16_t *>(rows_data.data());

        // 获取图像宽度 (0028,0011)
        if (!dataset.contains(Tag(0x0028, 0x0011)))
        {
            LOG_ERROR("Missing Columns tag (0028,0011)");
            return ErrorCode::NO_IMAGE_DATA;
        }
        const auto &cols_data = dataset.get(Tag(0x0028, 0x0011));
        if (cols_data.size() < 2)
        {
            LOG_ERROR("Invalid Columns data size: " << cols_data.size());
            return ErrorCode::NO_IMAGE_DATA;
        }
        image_data.width = *reinterpret_cast<const uint16_t *>(cols_data.data());

        // 获取每像素位数 (0028,0100)
        if (!dataset.contains(Tag(0x0028, 0x0100)))
        {
            LOG_ERROR("Missing BitsAllocated tag (0028,0100)");
            return ErrorCode::NO_IMAGE_DATA;
        }
        const auto &bits_data = dataset.get(Tag(0x0028, 0x0100));
        if (bits_data.size() < 2)
        {
            LOG_ERROR("Invalid BitsAllocated data size: " << bits_data.size());
            return ErrorCode::NO_IMAGE_DATA;
        }
        image_data.bits_per_pixel = *reinterpret_cast<const uint16_t *>(bits_data.data());

        // 检查像素表示 (0028,0103) - 1表示有符号
        bool is_signed = false;
        if (dataset.contains(Tag(0x0028, 0x0103)))
        {
            const auto &rep_data = dataset.get(Tag(0x0028, 0x0103));
            if (rep_data.size() >= 2)
            {
                is_signed = (*reinterpret_cast<const uint16_t *>(rep_data.data())) != 0;
            }
        }

        // 获取光度解释 (0028,0004)
        if (get_string_value(dataset, Tag(0x0028, 0x0004), image_data.photometric_interpretation) != ErrorCode::SUCCESS)
        {
            image_data.photometric_interpretation = "MONOCHROME2"; // 默认值
        }

        // 2. 获取像素数据转换参数
        image_data.rescale_slope = 1.0;
        get_numeric_value(dataset, Tag(0x0028, 0x1053), image_data.rescale_slope);

        image_data.rescale_intercept = 0.0;
        get_numeric_value(dataset, Tag(0x0028, 0x1052), image_data.rescale_intercept);

        // 3. 检查并解析像素数据
        if (dataset.pixelData.empty())
        {
            // 备用方案：尝试从elements中获取像素数据
            auto it = dataset.elements.find(Tag(0x7fe0, 0x0010));
            if (it != dataset.elements.end())
            {
                LOG_DEBUG("Fallback: Loading PixelData from elements map");
                const_cast<DataSet &>(dataset).pixelData = it->second;
                const_cast<DataSet &>(dataset).pixelDataLength = it->second.size();
            }
            else
            {
                LOG_ERROR("No PixelData found");
                return ErrorCode::NO_IMAGE_DATA;
            }
        }

        // 计算预期像素数据大小
        size_t expected_size = image_data.width * image_data.height * (image_data.bits_per_pixel / 8);
        if (dataset.pixelData.size() < expected_size)
        {
            LOG_ERROR("PixelData size mismatch. Expected: " << expected_size
                                                            << ", Actual: " << dataset.pixelData.size());
            return ErrorCode::NO_IMAGE_DATA;
        }

        // 4. 根据位深度处理像素数据
        try
        {
            size_t pixel_count = image_data.width * image_data.height;
            image_data.pixels.resize(pixel_count);

            if (image_data.bits_per_pixel == 16)
            {
                const uint16_t *pixels = reinterpret_cast<const uint16_t *>(dataset.pixelData.data());
                for (size_t i = 0; i < pixel_count; ++i)
                {
                    // 正确处理有符号和无符号16位像素
                    if (is_signed)
                    {
                        // 直接转换为有符号整数
                        image_data.pixels[i] = static_cast<int16_t>(pixels[i]);
                    }
                    else
                    {
                        // 无符号像素保持原值
                        image_data.pixels[i] = static_cast<int16_t>(pixels[i]);
                    }
                }
            }
            else if (image_data.bits_per_pixel == 8)
            {
                const uint8_t *pixels = dataset.pixelData.data();
                for (size_t i = 0; i < pixel_count; ++i)
                {
                    image_data.pixels[i] = static_cast<int16_t>(pixels[i]);
                }
            }
            else
            {
                LOG_ERROR("Unsupported pixel format - bits per pixel: " << image_data.bits_per_pixel);
                return ErrorCode::UNSUPPORTED_PIXEL_FORMAT;
            }

            LOG_INFO("Image parsed successfully. Dimensions: " << image_data.width
                                                               << "x" << image_data.height << ", Pixel count: " << pixel_count);
        }
        catch (const std::exception &e)
        {
            LOG_ERROR("Error parsing pixel data: " << e.what());
            return ErrorCode::PARSE_ERROR;
        }

        return ErrorCode::SUCCESS;
    }

    ErrorCode DicomParser::get_patient_info(const DataSet &dataset,
                                            std::string &patient_name,
                                            std::string &patient_id)
    {
        // 获取患者姓名 (0010,0010)
        ErrorCode name_result = get_string_value(dataset, Tag(0x0010, 0x0010), patient_name);

        // 获取患者ID (0010,0020)
        ErrorCode id_result = get_string_value(dataset, Tag(0x0010, 0x0020), patient_id);

        if (name_result != ErrorCode::SUCCESS && id_result != ErrorCode::SUCCESS)
        {
            LOG_WARN("Failed to retrieve patient information");
            return ErrorCode::PARSE_ERROR;
        }
        return ErrorCode::SUCCESS;
    }

    ErrorCode DicomParser::get_window_levels(const DataSet &dataset,
                                             std::vector<WindowLevel> &window_levels)
    {
        std::string center_str, width_str;

        // 获取窗口中心 (0028,1050)
        if (get_string_value(dataset, Tag(0x0028, 0x1050), center_str) != ErrorCode::SUCCESS)
        {
            LOG_WARN("Failed to get window center tag (0028,1050)");
            return ErrorCode::PARSE_ERROR;
        }

        // 获取窗口宽度 (0028,1051)
        if (get_string_value(dataset, Tag(0x0028, 0x1051), width_str) != ErrorCode::SUCCESS)
        {
            LOG_WARN("Failed to get window width tag (0028,1051)");
            return ErrorCode::PARSE_ERROR;
        }

        // 解析多值窗口设置
        std::vector<double> centers = parse_multi_values(center_str);
        std::vector<double> widths = parse_multi_values(width_str);

        // 创建窗口水平设置对
        size_t count = std::min(centers.size(), widths.size());
        for (size_t i = 0; i < count; ++i)
        {
            window_levels.push_back({centers[i], widths[i]});
        }

        return count > 0 ? ErrorCode::SUCCESS : ErrorCode::PARSE_ERROR;
    }

    ErrorCode DicomParser::get_string_value(const DataSet &dataset, const Tag &tag, std::string &value)
    {
        if (!dataset.contains(tag))
        {
            LOG_DEBUG("Tag not found: (" << std::hex << tag.group << "," << tag.element << ")");
            return ErrorCode::PARSE_ERROR;
        }
        const auto &data = dataset.get(tag);

        // 移除字符串末尾的空字符
        const char *str_start = reinterpret_cast<const char *>(data.data());
        size_t str_len = data.size();
        while (str_len > 0 && str_start[str_len - 1] == '\0')
        {
            str_len--;
        }

        value.assign(str_start, str_len);
        return ErrorCode::SUCCESS;
    }

    ErrorCode DicomParser::get_numeric_value(const DataSet &dataset,
                                             const Tag &tag,
                                             double &value)
    {
        std::string str_value;
        if (get_string_value(dataset, tag, str_value) != ErrorCode::SUCCESS)
        {
            LOG_DEBUG("Failed to get numeric value for tag: (" << std::hex << tag.group << "," << tag.element << ")");
            return ErrorCode::PARSE_ERROR;
        }

        try
        {
            value = std::stod(str_value);
        }
        catch (...)
        {
            LOG_ERROR("Failed to convert to double: " << str_value);
            return ErrorCode::PARSE_ERROR;
        }

        return ErrorCode::SUCCESS;
    }

    std::vector<double> DicomParser::parse_multi_values(const std::string &input)
    {
        std::vector<double> values;
        std::stringstream ss(input);
        std::string token;

        while (std::getline(ss, token, '\\'))
        {
            try
            {
                if (!token.empty())
                {
                    values.push_back(std::stod(token));
                }
            }
            catch (...)
            {
                // 忽略解析错误的值
                LOG_WARN("Failed to parse multi-value token: " << token);
            }
        }

        return values;
    }

} // namespace dicom