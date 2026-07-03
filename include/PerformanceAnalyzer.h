#pragma once

#include "Portfolio.h"

// All 12 performance metrics computed from a completed simulation.
// Defined here because it is produced by PerformanceAnalyzer and consumed by
// ReportGenerator — both need the type, neither should own its definition.
struct Metrics {
    double total_return;    // % return on initial cash
    double cagr;            // compound annual growth rate, %
    double max_drawdown;    // largest peak-to-trough decline, % (negative value)
    double sharpe_ratio;    // annualised Sharpe ratio, risk-free rate = 0

    int    num_trades;      // total executed trades (buys + sells)
    int    winning_trades;  // sell trades with realized_pnl > 0
    int    losing_trades;   // sell trades with realized_pnl <= 0
    double win_rate;        // winning_trades / total_sells * 100

    double largest_gain;    // highest realized_pnl among winning sells
    double largest_loss;    // lowest  realized_pnl among losing sells
    double avg_gain;        // mean realized_pnl of winning sells
    double avg_loss;        // mean realized_pnl of losing sells
};

// Computes all metrics from the final portfolio state and equity curve.
// Stateless — all methods are static.
class PerformanceAnalyzer {
public:
    // initial_cash is needed for total_return and CAGR baseline.
    static Metrics analyze(const Portfolio& portfolio, double initial_cash);
};
