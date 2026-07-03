#pragma once

#include <string>
#include <vector>
#include "PriceBar.h"

// Reads a CSV file of OHLCV data and returns a vector of PriceBars.
// Stateless — one static method is all that is needed.
class CSVReader {
public:
    // Parses path into a vector of PriceBar in file order (chronological).
    // Returns an empty vector on any fatal error (missing file, empty file).
    // Malformed individual rows are skipped with a warning.
    static std::vector<PriceBar> read(const std::string& path);
};
