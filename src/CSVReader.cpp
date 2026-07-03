#include "CSVReader.h"
#include "Logger.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

// Splits a single CSV line by comma into a vector of raw field strings.
// Does not handle quoted fields — the data format does not require it.
static std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        // Trim carriage return so Windows-style line endings (\r\n) don't
        // corrupt the last field on each row.
        if (!field.empty() && field.back() == '\r') {
            field.pop_back();
        }
        fields.push_back(field);
    }
    return fields;
}

std::vector<PriceBar> CSVReader::read(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot open data file: " + path);
        return {};
    }

    std::string line;

    // Consume the header row. We don't validate column names — we trust the
    // format documented in the SRS and rely on field count + parse errors to
    // catch malformed files.
    if (!std::getline(file, line) || line.empty()) {
        Logger::error("Data file is empty or missing header: " + path);
        return {};
    }

    std::vector<PriceBar> bars;
    int line_num = 1; // header was line 1

    while (std::getline(file, line)) {
        ++line_num;

        // Skip blank lines silently — common at end of exported CSV files.
        if (line.empty() || line == "\r") continue;

        auto fields = splitCSV(line);
        if (fields.size() < 6) {
            Logger::warning("Line " + std::to_string(line_num) +
                            ": expected 6 fields, got " +
                            std::to_string(fields.size()) + " — skipped.");
            continue;
        }

        try {
            PriceBar bar;
            bar.date   = fields[0];
            bar.open   = std::stod(fields[1]);
            bar.high   = std::stod(fields[2]);
            bar.low    = std::stod(fields[3]);
            bar.close  = std::stod(fields[4]);
            bar.volume = std::stol(fields[5]);
            bars.push_back(bar);
        } catch (const std::exception& e) {
            Logger::warning("Line " + std::to_string(line_num) +
                            ": parse error (" + e.what() + ") — skipped.");
        }
    }

    if (bars.empty()) {
        Logger::error("No valid price bars found in: " + path);
        return {};
    }

    Logger::info("Loaded " + std::to_string(bars.size()) +
                 " price bars from " + path);
    return bars;
}
