#pragma once

#include <string>
#include "windows/gliese.h"

namespace gliese {
    class GEAPI Logger {
    public:
        static void LogInfo(const std::string &message);
    };
}
