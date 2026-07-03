#pragma once

#include <string>

// A request to buy or sell shares of a symbol.
// Produced by a Strategy; consumed by ExecutionEngine.
// Price is intentionally absent — orders are always filled at close price,
// which ExecutionEngine supplies at fill time.
struct Order {
    enum class Action { BUY, SELL };

    Action      action;
    std::string symbol;
    int         shares; // always > 0; strategies floor-divide to ensure whole shares
};
