#pragma once

#include "Strategy.h"

// Simple Moving Average crossover strategy.
// Generates a BUY when the short SMA crosses above the long SMA (golden cross).
// Generates a SELL when the short SMA crosses below the long SMA (death cross).
class SMAStrategy : public Strategy {
public:
    SMAStrategy(const std::string& symbol, int short_window, int long_window);

    std::optional<Order> generate(const MarketData& data,
                                  std::size_t       index,
                                  const Portfolio&  portfolio) override;

    std::string name() const override;

private:
    // Returns the arithmetic mean of the window closes ending at end_index (inclusive).
    double calcSMA(const MarketData& data, std::size_t end_index, int window) const;

    int m_short_window;
    int m_long_window;
};
