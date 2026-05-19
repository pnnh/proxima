#pragma once

#include <string>
#include "gravity/export.h"

namespace kepler {
    class MTAPI KPFileMagic {
    public:
        /// Detect the MIME type of a file using libmagic.
        /// @param filePath  Absolute path to the file.
        /// @return MIME type string (e.g., "text/plain"), or empty string on error.
        static std::string DetectMimeType(const std::string& filePath);
    };
}
