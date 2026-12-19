#pragma once

#include "mew/core/Types.h"

#include <string_view>

class Logger {
public:
    static void info(std::string_view message);
    static void warn(std::string_view message);
    static void error(std::string_view message);
};
