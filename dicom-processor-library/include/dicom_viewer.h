#ifndef DICOM_VIEWER_H
#define DICOM_VIEWER_H

#include "dicom_types.h"
#include <vector>
#include <string>

namespace dicom
{

    class DicomViewer
    {
    public:
        /**
         * 初始化图像查看器
         * @param width 窗口宽度
         * @param height 窗口高度
         * @param title 窗口标题
         * @return 错误代码
         */
        static ErrorCode initialize(uint32_t width, uint32_t height, const std::string &title);

        /**
         * 显示8位灰度图像
         * @param pixels 图像像素数据
         * @param width 图像宽度
         * @param height 图像高度
         * @param window_title 窗口标题
         * @return 错误代码
         */
        static ErrorCode display_image(const std::vector<uint8_t> &pixels, uint32_t width, uint32_t height,
                                       const std::string &window_title = "DICOM Viewer");

        /**
         * 等待用户交互（关闭窗口或按键）
         * @return 错误代码
         */
        static ErrorCode wait_for_user_input();

        /**
         * 清理查看器资源
         */
        static void cleanup();

        /**
         * 将图像保存为BMP文件
         * @param pixels 图像像素数据
         * @param width 图像宽度
         * @param height 图像高度
         * @param file_path 输出文件路径
         * @return 错误代码
         */
        static ErrorCode save_as_bmp(const std::vector<uint8_t> &pixels, uint32_t width, uint32_t height,
                                     const std::string &file_path);
    };

} // namespace dicom

#endif // DICOM_VIEWER_H