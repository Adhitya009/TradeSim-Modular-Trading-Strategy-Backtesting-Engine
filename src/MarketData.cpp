#include "MarketData.h"
#include "Logger.h"

#include <stdexcept>

MarketData::MarketData(std::vector<PriceBar> bars)
    : m_bars(std::move(bars)) {}

std::size_t MarketData::size() const {
    return m_bars.size();
}

const PriceBar& MarketData::operator[](std::size_t i) const {
    return m_bars[i];
}

// at() is bounds-checked for use in tests — throws std::out_of_range on bad index.
const PriceBar& MarketData::at(std::size_t i) const {
    return m_bars.at(i);
}
