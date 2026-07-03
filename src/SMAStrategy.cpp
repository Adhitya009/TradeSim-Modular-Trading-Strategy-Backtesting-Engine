#include "SMAStrategy.h"

SMAStrategy::SMAStrategy(const std::string& symbol, int short_window, int long_window)
    : Strategy(symbol)
    , m_short_window(short_window)
    , m_long_window(long_window) {}

// Returns the arithmetic mean of window closing prices ending at end_index (inclusive).
double SMAStrategy::calcSMA(const MarketData& data,
                              std::size_t end_index, int window) const {
    double sum = 0.0;
    // end_index is the last bar to include; go back window bars.
    for (int i = 0; i < window; ++i) {
        sum += data[end_index - i].close;
    }
    return sum / window;
}

std::optional<Order> SMAStrategy::generate(const MarketData&  data,
                                            std::size_t        index,
                                            const Portfolio&   portfolio) {
    // Need at least long_window bars of history before today plus one bar before that
    // to compute yesterday's SMAs for crossover detection.
    if (index < static_cast<std::size_t>(m_long_window)) return std::nullopt;

    double sma_short_today = calcSMA(data, index,     m_short_window);
    double sma_long_today  = calcSMA(data, index,     m_long_window);
    double sma_short_prev  = calcSMA(data, index - 1, m_short_window);
    double sma_long_prev   = calcSMA(data, index - 1, m_long_window);

    // Golden cross: short SMA crosses above long SMA — buy signal.
    if (sma_short_prev <= sma_long_prev && sma_short_today > sma_long_today) {
        int shares = static_cast<int>(portfolio.getCash() / data[index].close);
        if (shares > 0) {
            return Order{ Order::Action::BUY, m_symbol, shares };
        }
    }

    // Death cross: short SMA crosses below long SMA — sell signal.
    if (sma_short_prev >= sma_long_prev && sma_short_today < sma_long_today) {
        int shares = portfolio.getShares(m_symbol);
        if (shares > 0) {
            return Order{ Order::Action::SELL, m_symbol, shares };
        }
    }

    return std::nullopt;
}

std::string SMAStrategy::name() const {
    return "SMA Crossover (short=" + std::to_string(m_short_window) +
           ", long="  + std::to_string(m_long_window) + ")";
}
