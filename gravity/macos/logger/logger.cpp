#include "logger.h"

#include <iostream>

void kepler::KPLogger::LogInfo(const std::string &message) {
    std::cout << "[INFO] " << message << std::endl;
}
