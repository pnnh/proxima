#pragma once

#include <string>
#include "gravity/export.h"

namespace gliese {
    class MTAPI Logger {
    public:
        static void LogInfo(const std::string &message);
    };
}
