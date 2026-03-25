#pragma once

#include <string>
#include "macos/kepler.h"

namespace kepler {
    class KPAPI KPLogger {
    public:
        static void LogInfo(const std::string &message);
    };
}
