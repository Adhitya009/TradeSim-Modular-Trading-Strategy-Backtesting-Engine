#pragma once

#include <map>
#include <string>

// Loads and exposes key=value configuration from a plain text file.
// All values are stored as strings and converted to the requested type on access.
// Config does not know which keys are required — that validation lives in Application.
class Config {
public:
    // Parses the config file at path. Returns false on failure.
    bool load(const std::string& path);

    // Returns the value for key, or default_val if the key is absent.
    std::string getString(const std::string& key,
                          const std::string& default_val = "") const;

    // Returns the value converted to double, or default_val on missing/parse error.
    double getDouble(const std::string& key, double default_val = 0.0) const;

    // Returns the value converted to int, or default_val on missing/parse error.
    int getInt(const std::string& key, int default_val = 0) const;

    // Returns true if key exists in the loaded config.
    bool has(const std::string& key) const;

private:
    std::map<std::string, std::string> m_values;
};
