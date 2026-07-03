#pragma once

#include <string>

// One row of OHLCV data from the CSV file.
// date is stored as a string — no date arithmetic is needed anywhere in the system.
// volume uses long because daily share counts can exceed INT_MAX for large-cap stocks.
struct PriceBar {
    std::string date;
    double      open;
    double      high;
    double      low;
    double      close;
    long        volume;
};
