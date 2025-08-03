// dicom_parser.h
#ifndef DICOM_PARSER_H
#define DICOM_PARSER_H

#include "dicom_types.h"
#include <string>
#include <vector>

namespace dicom
{

    class DicomParser
    {
    public:
        static ErrorCode parse_image(const DataSet &dataset, ImageData &image);
        static ErrorCode get_patient_info(const DataSet &dataset, std::string &patient_name, std::string &patient_id);
        static ErrorCode get_window_levels(const DataSet &dataset, std::vector<WindowLevel> &window_levels);
        static ErrorCode get_string_value(const DataSet &dataset, const Tag &tag, std::string &value);
        static ErrorCode get_numeric_value(const DataSet &dataset, const Tag &tag, double &value);

    private:
        static std::vector<double> parse_multi_values(const std::string &input);
    };

} // namespace dicom

#endif // DICOM_PARSER_H