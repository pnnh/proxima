#pragma once
#include <string>

namespace vulcan {

bool ConvertSvgToPng(const std::string& source_path,
                     const std::string& dest_path,
                     int                width,
                     int                height,
                     std::string&       out_error);

} // namespace vulcan
