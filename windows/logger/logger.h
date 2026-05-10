#pragma once

#include <string>
#include "common/export.h"

namespace gliese {
    class MTAPI Logger {
    public:
        static void LogInfo(const std::string &message);
    };
}
