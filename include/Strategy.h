#pragma once

#include <string>
#include "compat.h"
#include "MarketData.h"
#include "Order.h"
#include "Portfolio.h"

// Abstract base for all trading strategies.
// Subclasses implement generate() to produce buy/sell signals.
// Strategies read market data and portfolio state but never mutate them.
class Strategy {
public:
    explicit Strategy(std::string symbol) : m_symbol(std::move(symbol)) {}

    // Returns an Order if a signal is generated for day index, or nullopt if not.
    // index is the current position in data; strategies may look back to earlier bars.
    // portfolio is const — strategies observe holdings but do not modify them.
    virtual std::optional<Order> generate(const MarketData&  data,
                                          std::size_t        index,
                                          const Portfolio&   portfolio) = 0;

    // Human-readable strategy name, used in log output.
    virtual std::string name() const = 0;

    // Virtual destructor required because Application deletes through Strategy*.
    virtual ~Strategy() = default;

protected:
    std::string m_symbol;
};
