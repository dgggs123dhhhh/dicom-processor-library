// dicom_loader.h
#ifndef DICOM_LOADER_H
#define DICOM_LOADER_H

#include "dicom_types.h"
#include <string>
#include <iomanip>
#include <sstream>

namespace dicom
{

    std::string tag_to_string(const Tag &tag);

    class DicomLoader
    {
    public:
        static ErrorCode load_from_file(const std::string &file_path, DataSet &dataset);
        static ErrorCode load_from_memory(const uint8_t *buffer, size_t size, DataSet &dataset);
        static ErrorCode save_to_file(const std::string &file_path, const DataSet &dataset);

    private:
        static ErrorCode parse_meta_header(const uint8_t *&data, size_t &remaining, DataSet &dataset);
        static ErrorCode parse_dataset(const uint8_t *&data, size_t &remaining, DataSet &dataset,
                                       bool explicitVR, bool littleEndian);
    };

} // namespace dicom

#endif // DICOM_LOADER_H