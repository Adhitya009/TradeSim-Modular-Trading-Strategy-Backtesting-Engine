#include "Config.h"
#include "Logger.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

// Removes leading and trailing whitespace from s.
// Needed because config lines like "key  =  value  " are valid.
static std::string trim(const std::string& s) {
    const std::string whitespace = " \t\r\n";
    std::size_t start = s.find_first_not_of(whitespace);
    if (start == std::string::npos) return "";
    std::size_t end = s.find_last_not_of(whitespace);
    return s.substr(start, end - start + 1);
}

bool Config::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot open config file: " + path);
        return false;
    }

    std::string line;
    int line_num = 0;

    while (std::getline(file, line)) {
        ++line_num;
        line = trim(line);

        // Skip blank lines and comments.
        if (line.empty() || line[0] == '#') continue;

        std::size_t eq = line.find('=');
        if (eq == std::string::npos) {
            Logger::warning("Config line " + std::to_string(line_num) +
                            " has no '=' — skipped: " + line);
            continue;
        }

        std::string key   = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));

        if (key.empty()) {
            Logger::warning("Config line " + std::to_string(line_num) +
                            " has empty key — skipped.");
            continue;
        }

        m_values[key] = value;
    }

    return true;
}

bool Config::has(const std::string& key) const {
    return m_values.count(key) > 0;
}

std::string Config::getString(const std::string& key,
                               const std::string& default_val) const {
    auto it = m_values.find(key);
    if (it == m_values.end()) return default_val;
    return it->second;
}

double Config::getDouble(const std::string& key, double default_val) const {
    auto it = m_values.find(key);
    if (it == m_values.end()) return default_val;
    try {
        return std::stod(it->second);
    } catch (const std::exception&) {
        Logger::warning("Config: cannot parse '" + it->second +
                        "' as double for key '" + key + "'. Using default.");
        return default_val;
    }
}

int Config::getInt(const std::string& key, int default_val) const {
    auto it = m_values.find(key);
    if (it == m_values.end()) return default_val;
    try {
        return std::stoi(it->second);
    } catch (const std::exception&) {
        Logger::warning("Config: cannot parse '" + it->second +
                        "' as int for key '" + key + "'. Using default.");
        return default_val;
    }
}
