#pragma once

#include <string>
#include "Order.h"

// A completed, recorded transaction.
// Immutable after construction — Portfolio builds it and appends it to history.
// realized_pnl is 0.0 for BUY trades; meaningful only for SELL trades.
struct Trade {
    std::string   date;
    Order::Action action;
    std::string   symbol;
    int           shares;
    double        price;        // close price at execution
    double        fee;          // transaction fee charged
    double        total;        // cash impact: cost for BUY, proceeds for SELL
    double        realized_pnl; // profit/loss realised on this trade (SELL only)
};
