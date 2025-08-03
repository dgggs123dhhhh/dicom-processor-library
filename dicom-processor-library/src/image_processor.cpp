#include "image_processor.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace dicom
{

    ErrorCode ImageProcessor::apply_window_level(const ImageData &input, const WindowLevel &window,
                                                 std::vector<uint8_t> &output)
    {
        size_t pixel_count = input.width * input.height;
        output.resize(pixel_count);

        std::vector<int16_t> rescaled;
        ErrorCode result = apply_rescale(input, rescaled);
        if (result != ErrorCode::SUCCESS)
        {
            LOG_ERROR("Failed to apply rescale parameters");
            return result;
        }

        // 计算窗口范围（使用浮点计算）
        double window_min = window.window_center - window.window_width / 2.0;
        double window_max = window.window_center + window.window_width / 2.0;
        double window_range = window_max - window_min;

        if (window_range <= 0)
        {
            LOG_ERROR("Invalid window range: min=" << window_min << ", max=" << window_max);
            return ErrorCode::INVALID_WINDOW_LEVEL;
        }

        // 统计像素分布（辅助调试）
        int16_t global_min = rescaled[0], global_max = rescaled[0];
        for (int16_t val : rescaled)
        {
            global_min = std::min(global_min, val);
            global_max = std::max(global_max, val);
        }

        // 映射像素值到0-255
        for (size_t i = 0; i < pixel_count; ++i)
        {
            double val = static_cast<double>(rescaled[i]);
            if (val <= window_min)
            {
                output[i] = 0;
            }
            else if (val >= window_max)
            {
                output[i] = 255;
            }
            else
            {
                // 使用浮点计算确保精度
                double normalized = (val - window_min) / window_range;
                output[i] = static_cast<uint8_t>(std::round(normalized * 255.0));
            }
        }

        // 输出调试信息（确认映射范围）
        LOG_DEBUG("Window Level Debug:");
        LOG_DEBUG("Window Range: [" << window_min << ", " << window_max << "]");
        LOG_DEBUG("Rescaled Pixel Range: [" << global_min << ", " << global_max << "]");

        return ErrorCode::SUCCESS;
    }

    ErrorCode ImageProcessor::apply_rescale(const ImageData &input, std::vector<int16_t> &output)
    {
        size_t pixel_count = input.width * input.height;
        output.resize(pixel_count);

        // 应用重缩放公式: 输出 = 输入 * 斜率 + 截距
        for (size_t i = 0; i < pixel_count; ++i)
        {
            double value = static_cast<double>(input.pixels[i]) * input.rescale_slope + input.rescale_intercept;
            output[i] = static_cast<int16_t>(std::round(value));
        }

        return ErrorCode::SUCCESS;
    }

    ErrorCode ImageProcessor::flip_image(const std::vector<uint8_t> &input, uint32_t width, uint32_t height,
                                         bool horizontal, bool vertical, std::vector<uint8_t> &output)
    {
        if (input.size() != width * height)
        {
            LOG_ERROR("Input image size mismatch: expected " << width * height << ", got " << input.size());
            return ErrorCode::PARSE_ERROR;
        }

        output.resize(width * height);

        for (uint32_t y = 0; y < height; ++y)
        {
            for (uint32_t x = 0; x < width; ++x)
            {
                uint32_t src_x = x;
                uint32_t src_y = y;

                // 计算源坐标
                if (horizontal)
                {
                    src_x = width - 1 - x;
                }
                if (vertical)
                {
                    src_y = height - 1 - y;
                }

                // 复制像素
                output[y * width + x] = input[src_y * width + src_x];
            }
        }

        return ErrorCode::SUCCESS;
    }

    ErrorCode ImageProcessor::rotate_image(const std::vector<uint8_t> &input, uint32_t width, uint32_t height,
                                           int degrees, std::vector<uint8_t> &output,
                                           uint32_t &new_width, uint32_t &new_height)
    {
        if (input.size() != width * height)
        {
            LOG_ERROR("Input image size mismatch: expected " << width * height << ", got " << input.size());
            return ErrorCode::PARSE_ERROR;
        }

        // 标准化角度（只支持90的倍数）
        degrees = ((degrees % 360) + 360) % 360;
        if (degrees % 90 != 0)
        {
            LOG_ERROR("Unsupported rotation angle: " << degrees);
            return ErrorCode::UNSUPPORTED_OPERATION;
        }

        // 确定旋转后的尺寸
        if (degrees == 90 || degrees == 270)
        {
            new_width = height;
            new_height = width;
        }
        else
        {
            new_width = width;
            new_height = height;
        }

        output.resize(new_width * new_height);

        // 执行旋转
        for (uint32_t y = 0; y < new_height; ++y)
        {
            for (uint32_t x = 0; x < new_width; ++x)
            {
                uint32_t src_x, src_y;

                switch (degrees)
                {
                case 0:
                    src_x = x;
                    src_y = y;
                    break;
                case 90:
                    src_x = y;
                    src_y = width - 1 - x;
                    break;
                case 180:
                    src_x = width - 1 - x;
                    src_y = height - 1 - y;
                    break;
                case 270:
                    src_x = height - 1 - y;
                    src_y = x;
                    break;
                default:
                    LOG_ERROR("Invalid rotation angle: " << degrees);
                    return ErrorCode::PARSE_ERROR;
                }

                output[y * new_width + x] = input[src_y * width + src_x];
            }
        }

        return ErrorCode::SUCCESS;
    }

} // namespace dicom