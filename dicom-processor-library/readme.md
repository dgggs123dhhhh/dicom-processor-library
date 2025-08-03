# dicom-processor-library

A C++ library for processing DICOM files, including loading, parsing, image processing, and visualization capabilities.


## 项目简介

`dicom-processor-library` 是一个轻量级的 DICOM 文件处理库，提供 DICOM 数据加载、解析、图像处理图像处理处理及预览功能。该库基于基于 C++11 开发，使用 CMake 构建系统，支持跨平台编译，适用于医疗影像相关应用开发或 DICOM 格式处理场景。


## 技术栈

- 语言：C++11
- 构建工具：CMake 3.10+
- 依赖：无额外第三方核心依赖（通过 CMake 配置链接必要系统库）


## 环境要求

- 编译器：支持 C++11 标准的编译器（如 GCC 4.8+、Clang 3.3+、MSVC 2015+ 等）
- 构建工具：CMake 3.10 或更高版本
- 操作系统：Linux、macOS、Windows（兼容主流系统）


## 安装与构建


```bash
cd dicom-processor-library

# Create build directory
mkdir build && cd build

# Generate build files
cmake ..

# Build the library and demo
make clean & make
```

## 运行程序
```bash
# Run dicom_demo
./dicom_demo 000060.dcm
```

## 功能说明
#### 该库包含含以下核心功能模块：

1. DICOM 加载（dicom_loader）
- 支持读取 DICOM 格式文件
- 解析文件元数据和像素数据
2. DICOM 解析（dicom_parser）
- 提取 DICOM 标签信息（如患者信息、检查信息等）
- 解析图像维度、像素格式等关键参数
- 获取窗口水平（Window Level）配置
3. 图像处理（image_processor）
- 窗宽窗位调整
- 像素数据格式转换
4. DICOM 预览（dicom_viewer）
- 图像为 BMP 图像保存
- 基础图像渲染与显示（需 GUI 支持）


## 目录说明

- **include/**: 包含所有公共头文件，定义库的接口和数据结构
  - `dicom_types.h`: 定义核心数据结构（DataSet、ImageData等）
  - 其他头文件对应各个功能模块的接口声明

- **src/**: 包含库的实现源代码，与include目录下的头文件一一对应

- **examples/**: 包含示例程序，展示库的完整使用流程

- **CMakeLists.txt**: 项目构建配置文件，用于生成编译脚本

- **README.md**: 项目说明文档，包含安装指南、使用说明等