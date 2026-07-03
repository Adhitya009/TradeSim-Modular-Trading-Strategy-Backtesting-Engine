#pragma once

#include <map>
#include <string>
#include "compat.h"
#include <utility>
#include <vector>
#include "Trade.h"

// Tracks the open position for one symbol.
// Defined here because it is only ever used by Portfolio.
struct Position {
    int    shares;
    double avg_price; // weighted average purchase price
};

// Owns and mutates all portfolio state during the simulation.
// The single source of truth for cash, holdings, trade history, and equity curve.
class Portfolio {
public:
    explicit Portfolio(double initial_cash);

    // Attempts a buy. Deducts cost + fee from cash, updates holdings, records Trade.
    // Returns false (and logs a warning) if cash is insufficient.
    bool buy(const std::string& symbol, int shares, double price,
             double fee, const std::string& date);

    // Attempts a sell. Adds proceeds - fee to cash, updates holdings, records Trade.
    // Returns false (and logs a warning) if no shares are held.
    bool sell(const std::string& symbol, int shares, double price,
              double fee, const std::string& date);

    // Appends one entry to the equity curve for the given trading day.
    // Called once per day in the simulation loop, after any trade is filled.
    void recordDailyEquity(const std::string& date, double current_price,
                           const std::string& symbol);

    double getCash() const;
    int    getShares(const std::string& symbol) const;

    // Returns nullopt if no position exists for symbol.
    std::optional<Position> getPosition(const std::string& symbol) const;

    double getRealizedPnL() const;
    double getUnrealizedPnL(const std::string& symbol, double current_price) const;
    double getTotalEquity(const std::string& symbol, double current_price) const;

    const std::vector<Trade>&                  getTrades()      const;
    const std::vector<std::pair<std::string, double>>& getEquityCurve() const;

private:
    double                             m_cash;
    std::map<std::string, Position>    m_holdings;
    std::vector<Trade>                 m_trades;
    std::vector<std::pair<std::string, double>> m_equity_curve; // (date, equity)
    double                             m_realized_pnl;
};
