#pragma once

#include <string>

namespace proxima::common {
    const int SEResultOk = 0;
    const int SEResultError = 1;

    int MTSvgToPng(const std::string &srcFilePath, const std::string &destFilePath);
}

