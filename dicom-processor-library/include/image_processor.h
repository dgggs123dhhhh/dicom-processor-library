#ifndef IMAGE_PROCESSOR_H
#define IMAGE_PROCESSOR_H

#include "dicom_types.h"
#include <vector>
#include <cstdint>

namespace dicom
{

    class ImageProcessor
    {
    public:
        /**
         * 应用窗口水平调整
         * @param input 输入图像
         * @param window 窗口设置
         * @param output 输出图像（8位灰度）
         * @return 错误代码
         */
        static ErrorCode apply_window_level(const ImageData &input, const WindowLevel &window,
                                            std::vector<uint8_t> &output);

        /**
         * 应用重缩放变换
         * @param input 输入图像
         * @param output 输出图像（经过重缩放处理）
         * @return 错误代码
         */
        static ErrorCode apply_rescale(const ImageData &input, std::vector<int16_t> &output);

        /**
         * 图像翻转
         * @param input 输入图像（8位灰度）
         * @param width 图像宽度
         * @param height 图像高度
         * @param horizontal 水平翻转
         * @param vertical 垂直翻转
         * @param output 输出图像
         * @return 错误代码
         */
        static ErrorCode flip_image(const std::vector<uint8_t> &input, uint32_t width, uint32_t height,
                                    bool horizontal, bool vertical, std::vector<uint8_t> &output);

        /**
         * 图像旋转
         * @param input 输入图像（8位灰度）
         * @param width 图像宽度
         * @param height 图像高度
         * @param degrees 旋转角度（90的倍数）
         * @param output 输出图像
         * @param new_width 输出图像宽度
         * @param new_height 输出图像高度
         * @return 错误代码
         */
        static ErrorCode rotate_image(const std::vector<uint8_t> &input, uint32_t width, uint32_t height,
                                      int degrees, std::vector<uint8_t> &output,
                                      uint32_t &new_width, uint32_t &new_height);
    };

} // namespace dicom

#endif // IMAGE_PROCESSOR_H
