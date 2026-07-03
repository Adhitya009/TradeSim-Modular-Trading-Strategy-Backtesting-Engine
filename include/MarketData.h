#pragma once

#include <vector>
#include "PriceBar.h"

// Owns the full price history for one symbol.
// Provides indexed, read-only access to PriceBars.
// Wrapping the vector gives the data a meaningful name and a stable interface.
class MarketData {
public:
    // Takes ownership of the bars vector (moved in).
    explicit MarketData(std::vector<PriceBar> bars);

    // Number of trading days loaded.
    std::size_t size() const;

    // Unchecked access — fast path for the simulation loop.
    const PriceBar& operator[](std::size_t i) const;

    // Bounds-checked access — used in tests.
    const PriceBar& at(std::size_t i) const;

private:
    std::vector<PriceBar> m_bars;
};
