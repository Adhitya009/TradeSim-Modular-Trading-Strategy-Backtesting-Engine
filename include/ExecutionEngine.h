#pragma once

#include <string>
#include "Order.h"
#include "Portfolio.h"

// The single point where an Order becomes a mutation on Portfolio.
// Keeps Strategy clean (no portfolio access) and Portfolio clean (no Order knowledge).
class ExecutionEngine {
public:
    // portfolio is held by reference — it is the shared mutable state of the simulation.
    ExecutionEngine(Portfolio& portfolio, double transaction_fee);

    // Attempts to fill order at price on date.
    // Delegates to portfolio.buy() or portfolio.sell() and returns their result.
    bool fill(const Order& order, double price, const std::string& date);

private:
    Portfolio& m_portfolio;
    double     m_transaction_fee;
};
