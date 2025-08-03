#include "dicom_loader.h"
#include "dicom_parser.h"
#include "image_processor.h"
#include "dicom_viewer.h"
#include <iostream>
#include <string>

// 错误信息转换函数
std::string error_code_to_string(dicom::ErrorCode code)
{
    using namespace dicom;
    switch (code)
    {
    case ErrorCode::SUCCESS:
        return "Success";
    case ErrorCode::FILE_NOT_FOUND:
        return "File not found";
    case ErrorCode::INVALID_DICOM_FILE:
        return "Invalid DICOM file";
    case ErrorCode::PARSE_ERROR:
        return "Parse error";
    case ErrorCode::UNSUPPORTED_TRANSFER_SYNTAX:
        return "Unsupported transfer syntax";
    case ErrorCode::NO_IMAGE_DATA:
        return "No image data found";
    case ErrorCode::RENDER_ERROR:
        return "Render error";
    case ErrorCode::UNSUPPORTED_PIXEL_FORMAT:
        return "Unsupported pixel format";
    case ErrorCode::INVALID_PARAMETER:
        return "Invalid parameter";
    case ErrorCode::MEMORY_ERROR:
        return "Memory error";
    case ErrorCode::INVALID_WINDOW_LEVEL:
        return "Invalid window level";
    case ErrorCode::UNSUPPORTED_OPERATION:
        return "Unsupported operation";
    case ErrorCode::IO_ERROR:
        return "I/O error";
    default:
        return "Unknown error";
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <dicom_file_path>" << std::endl;
        return 1;
    }

    std::string dicom_path = argv[1];
    std::cout << "Processing DICOM file: " << dicom_path << std::endl;

    // 1. 加载DICOM文件
    dicom::DataSet dataset;
    dicom::ErrorCode result = dicom::DicomLoader::load_from_file(dicom_path, dataset);
    if (result != dicom::ErrorCode::SUCCESS)
    {
        std::cerr << "Failed to load DICOM file: " << error_code_to_string(result) << std::endl;
        return 1;
    }
    std::cout << "DICOM file loaded successfully" << std::endl;

    // 2. 获取患者信息
    std::string patient_name, patient_id;
    result = dicom::DicomParser::get_patient_info(dataset, patient_name, patient_id);
    if (result == dicom::ErrorCode::SUCCESS)
    {
        std::cout << "Patient Information:" << std::endl;
        std::cout << "  Name: " << patient_name << std::endl;
        std::cout << "  ID: " << patient_id << std::endl;
    }
    else
    {
        std::cout << "Could not retrieve patient information" << std::endl;
    }

    // 3. 解析图像数据
    dicom::ImageData image_data;
    result = dicom::DicomParser::parse_image(dataset, image_data);
    if (result != dicom::ErrorCode::SUCCESS)
    {
        std::cerr << "Failed to parse image data: " << error_code_to_string(result) << std::endl;
        return 1;
    }
    std::cout << "Image parsed successfully: " << image_data.width << "x" << image_data.height << std::endl;

    // 4. 获取窗口设置
    std::vector<dicom::WindowLevel> window_levels;
    result = dicom::DicomParser::get_window_levels(dataset, window_levels);
    if (result != dicom::ErrorCode::SUCCESS || window_levels.empty())
    {
        std::cout << "Could not retrieve window levels, using default" << std::endl;
        // 使用默认窗口设置（可根据实际情况调整）
        window_levels.push_back({128.0, 256.0});
    }
    else
    {
        std::cout << "Found " << window_levels.size() << " window level settings" << std::endl;
        // 输出窗口设置信息
        for (size_t i = 0; i < window_levels.size(); ++i)
        {
            std::cout << "  Window " << i << ": Center=" << window_levels[i].window_center
                      << ", Width=" << window_levels[i].window_width << std::endl;
        }
    }

    // 5. 应用窗口水平调整
    std::vector<uint8_t> processed_image;
    result = dicom::ImageProcessor::apply_window_level(image_data, window_levels[0], processed_image);
    if (result != dicom::ErrorCode::SUCCESS)
    {
        std::cerr << "Failed to process image: " << error_code_to_string(result) << std::endl;
        return 1;
    }
    std::cout << "Image processing completed" << std::endl;

    // 6. 保存处理后的图像为BMP
    std::string bmp_path = "output.bmp";
    result = dicom::DicomViewer::save_as_bmp(processed_image, image_data.width, image_data.height, bmp_path);
    if (result != dicom::ErrorCode::SUCCESS)
    {
        std::cerr << "Failed to save BMP image: " << error_code_to_string(result) << std::endl;
        return 1;
    }
    std::cout << "Image saved as BMP: " << bmp_path << std::endl;

    // 7. 显示图像（实际应用中需要GUI支持）
    result = dicom::DicomViewer::initialize(image_data.width, image_data.height, "DICOM Viewer");
    if (result == dicom::ErrorCode::SUCCESS)
    {
        result = dicom::DicomViewer::display_image(processed_image, image_data.width, image_data.height);
        if (result == dicom::ErrorCode::SUCCESS)
        {
            std::cout << "Image display initialized (in a real application, a window would open now)" << std::endl;
            dicom::DicomViewer::wait_for_user_input();
        }
        else
        {
            std::cerr << "Failed to display image: " << error_code_to_string(result) << std::endl;
        }
        dicom::DicomViewer::cleanup();
    }
    else
    {
        std::cerr << "Failed to initialize viewer: " << error_code_to_string(result) << std::endl;
    }

    return 0;
}