
## Prerequisites

- C++11 compatible compiler
- CMake 3.10 or higher

## Building

```bash
# Create build directory
mkdir build && cd build

# Generate build files
cmake ..

# Build the library and demo
make clean & make

# Run dicom_demo
./dicom_demo 000060.dcm