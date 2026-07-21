#pragma once
#include <string>

namespace vulcan {

bool ConvertWebPToPng(const std::string& source_path,
                      const std::string& dest_path,
                      std::string&       out_error);

} // namespace vulcan
