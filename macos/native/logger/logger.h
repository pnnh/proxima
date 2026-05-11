#pragma once

#include <string>
#include "common/export.h"

namespace kepler {
    class MTAPI KPLogger {
    public:
        static void LogInfo(const std::string &message);
    };
}
