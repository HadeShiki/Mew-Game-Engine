#include "mew/core/Logger.h"

#include <iostream>

void Logger::info(std::string_view message) {
    std::cout << "[INFO] " << message << '\n';
}

void Logger::warn(std::string_view message) {
    std::cerr << "[WARN] " << message << '\n';
}

void Logger::error(std::string_view message) {
    std::cerr << "[ERROR] " << message << '\n';
}
