#pragma once

#include <string>

namespace proxima::common {
    /// Detect the MIME type of a file using libmagic.
    /// @param filePath  Absolute path to the file.
    /// @return MIME type string (e.g., "text/plain"), or empty string on error.
    std::string MTDetectMimeType(const std::string& filePath);
}
