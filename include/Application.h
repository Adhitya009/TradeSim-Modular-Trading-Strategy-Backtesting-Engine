#pragma once

#include <memory>
#include <string>
#include "Config.h"
#include "Strategy.h"

// Owns the configuration and wires all components together.
// run() is the entire application — load, simulate, report.
class Application {
public:
    explicit Application(const std::string& config_path);

    // Runs the full pipeline. Returns 0 on success, 1 on any fatal error.
    int run();

private:
    // Checks all required config keys and validates their values.
    // Logs specific errors for each violation found.
    bool validateConfig() const;

    // Constructs the correct Strategy subclass based on the "strategy" config key.
    // Returns nullptr if the strategy name is unknown.
    std::unique_ptr<Strategy> createStrategy() const;

    Config      m_config;
    std::string m_config_path;
};
