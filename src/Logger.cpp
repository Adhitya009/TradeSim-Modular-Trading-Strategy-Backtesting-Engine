#include "Logger.h"

#include <iostream>

// Each message is prefixed with a fixed-width level tag so output is easy to scan.
// INFO and WARNING go to stdout; ERROR goes to stderr so they can be redirected
// independently in shell pipelines.

void Logger::info(const std::string& msg) {
    std::cout << "[INFO]    " << msg << "\n";
}

void Logger::warning(const std::string& msg) {
    std::cout << "[WARNING] " << msg << "\n";
}

void Logger::error(const std::string& msg) {
    std::cerr << "[ERROR]   " << msg << "\n";
}
