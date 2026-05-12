#pragma once

#include <string>
#include "gravity/export.h"

namespace proxima::common {
    const int SEResultOk = 0;
    const int SEResultError = 1;

    MTAPI int MTSvgToPng(const std::string &srcFilePath, const std::string &destFilePath);
}

