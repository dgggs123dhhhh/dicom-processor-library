cmake_minimum_required(VERSION 3.10)
project(dicom_processor)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -g")

# 定义源文件
set(SOURCES
    src/dicom_loader.cpp
    src/dicom_parser.cpp
    src/image_processor.cpp
    src/dicom_viewer.cpp
)

# 添加库
add_library(dicom_processor STATIC ${SOURCES})

# 包含头文件目录
target_include_directories(dicom_processor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 定义可执行文件
add_executable(dicom_demo examples/dicom_demo.cpp)
target_link_libraries(dicom_demo dicom_processor)

# 安装配置
install(TARGETS dicom_processor ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(TARGETS dicom_demo RUNTIME DESTINATION bin)