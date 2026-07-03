#include "PerformanceAnalyzer.h"
#include "Logger.h"

#include <algorithm>
#include <cmath>
#include <numeric>

// Returns the population standard deviation of values.
// Using population (not sample) std dev because we have the full return history,
// not a sample drawn from a larger universe.
static double stddev(const std::vector<double>& values, double mean) {
    if (values.empty()) return 0.0;
    double sum_sq = 0.0;
    for (double v : values) {
        double diff = v - mean;
        sum_sq += diff * diff;
    }
    return std::sqrt(sum_sq / values.size());
}

Metrics PerformanceAnalyzer::analyze(const Portfolio& portfolio,
                                      double initial_cash) {
    Metrics m{};

    const auto& curve  = portfolio.getEquityCurve();
    const auto& trades = portfolio.getTrades();

    if (curve.empty()) {
        Logger::warning("Equity curve is empty — metrics will be zero.");
        return m;
    }

    double final_equity = curve.back().second;
    int    trading_days = static_cast<int>(curve.size());

    // --- Total Return ---
    m.total_return = (final_equity - initial_cash) / initial_cash * 100.0;

    // --- CAGR ---
    // Assumes 252 trading days per year (standard convention).
    double years = static_cast<double>(trading_days) / 252.0;
    if (years > 0.0 && initial_cash > 0.0 && final_equity > 0.0) {
        m.cagr = (std::pow(final_equity / initial_cash, 1.0 / years) - 1.0) * 100.0;
    }

    // --- Maximum Drawdown ---
    // Tracks the largest percentage decline from any peak in the equity curve.
    double peak       = curve[0].second;
    m.max_drawdown    = 0.0;
    for (const auto& entry : curve) {
        double equity = entry.second;
        if (equity > peak) peak = equity;
        double drawdown = (equity - peak) / peak * 100.0;
        if (drawdown < m.max_drawdown) m.max_drawdown = drawdown;
    }

    // --- Sharpe Ratio ---
    // Annualised, risk-free rate = 0. Uses population std dev of daily returns.
    if (curve.size() > 1) {
        std::vector<double> daily_returns;
        daily_returns.reserve(curve.size() - 1);
        for (std::size_t i = 1; i < curve.size(); ++i) {
            double prev   = curve[i - 1].second;
            double curr   = curve[i].second;
            if (prev > 0.0) {
                daily_returns.push_back((curr - prev) / prev);
            }
        }

        if (!daily_returns.empty()) {
            double mean = std::accumulate(daily_returns.begin(),
                                          daily_returns.end(), 0.0)
                          / daily_returns.size();
            double sd   = stddev(daily_returns, mean);
            m.sharpe_ratio = (sd > 0.0) ? (mean / sd) * std::sqrt(252.0) : 0.0;
        }
    }

    // --- Trade Statistics ---
    // All metrics below are based only on SELL trades, since realised P&L
    // is meaningful only when a position is closed.
    m.num_trades = static_cast<int>(trades.size());

    std::vector<double> gains, losses;
    for (const auto& trade : trades) {
        if (trade.action != Order::Action::SELL) continue;
        if (trade.realized_pnl > 0.0) {
            gains.push_back(trade.realized_pnl);
        } else {
            losses.push_back(trade.realized_pnl);
        }
    }

    int total_sells = static_cast<int>(gains.size() + losses.size());

    m.winning_trades = static_cast<int>(gains.size());
    m.losing_trades  = static_cast<int>(losses.size());
    m.win_rate       = (total_sells > 0)
                       ? static_cast<double>(m.winning_trades) / total_sells * 100.0
                       : 0.0;

    m.largest_gain = gains.empty()  ? 0.0 : *std::max_element(gains.begin(),  gains.end());
    m.largest_loss = losses.empty() ? 0.0 : *std::min_element(losses.begin(), losses.end());

    m.avg_gain = gains.empty()  ? 0.0
               : std::accumulate(gains.begin(),  gains.end(),  0.0) / gains.size();
    m.avg_loss = losses.empty() ? 0.0
               : std::accumulate(losses.begin(), losses.end(), 0.0) / losses.size();

    return m;
}
