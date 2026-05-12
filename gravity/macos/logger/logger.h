#pragma once

#include <string>
#include "gravity/export.h"

namespace kepler {
    class MTAPI KPLogger {
    public:
        static void LogInfo(const std::string &message);
    };
}
