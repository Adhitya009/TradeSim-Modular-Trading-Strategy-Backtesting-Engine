#pragma once

#include <string>

// Writes timestamped, levelled messages to stdout (INFO/WARNING) and stderr (ERROR).
// All methods are static — Logger has no state and needs no instance.
class Logger {
public:
    static void info(const std::string& msg);
    static void warning(const std::string& msg);
    static void error(const std::string& msg);
};
