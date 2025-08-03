// dicom_types.h
#ifndef DICOM_TYPES_H
#define DICOM_TYPES_H

#include <map>
#include <vector>
#include <cstdint>
#include <string>
#include <iostream>

namespace dicom
{

    // 标签结构定义
    struct Tag
    {
        uint16_t group;
        uint16_t element;

        Tag(uint16_t g = 0, uint16_t e = 0) : group(g), element(e) {}

        bool operator<(const Tag &other) const
        {
            return (group << 16 | element) < (other.group << 16 | other.element);
        }
    };

    // 增强的数据集结构
    struct DataSet
    {
        std::map<Tag, std::vector<uint8_t>> elements;
        std::vector<uint8_t> pixelData;
        size_t pixelDataLength = 0;

        bool contains(Tag tag) const { return elements.count(tag) > 0; }

        std::vector<uint8_t> get(Tag tag) const
        {
            auto it = elements.find(tag);
            return it != elements.end() ? it->second : std::vector<uint8_t>();
        }
    };

    // 图像数据结构
    struct ImageData
    {
        uint32_t width = 0;
        uint32_t height = 0;
        uint16_t bits_per_pixel = 0;
        std::string photometric_interpretation;
        std::vector<int16_t> pixels; // 改为int16_t以支持有符号CT值
        double rescale_slope = 1.0;
        double rescale_intercept = 0.0;
    };

    // 窗口水平结构
    struct WindowLevel
    {
        double window_center;
        double window_width;
    };

    // 错误代码枚举 - 添加更多错误类型
    enum class ErrorCode
    {
        SUCCESS,
        FILE_NOT_FOUND,
        INVALID_DICOM_FILE,
        PARSE_ERROR,
        UNSUPPORTED_TRANSFER_SYNTAX,
        NO_IMAGE_DATA,
        RENDER_ERROR,
        UNSUPPORTED_PIXEL_FORMAT,
        INVALID_PARAMETER,
        MEMORY_ERROR,
        INVALID_WINDOW_LEVEL,
        UNSUPPORTED_OPERATION,
        IO_ERROR
    };

// 日志宏定义
#define DICOM_LOG(level, message) \
    std::cerr << "[" #level "] " << __FILE__ << ":" << __LINE__ << " - " << message << std::endl

#define LOG_ERROR(message) DICOM_LOG(ERROR, message)
#define LOG_WARN(message) DICOM_LOG(WARN, message)
#define LOG_INFO(message) DICOM_LOG(INFO, message)
#define LOG_DEBUG(message) DICOM_LOG(DEBUG, message)

} // namespace dicom

#endif // DICOM_TYPES_H