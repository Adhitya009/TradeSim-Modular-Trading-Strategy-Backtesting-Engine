#include "EMAStrategy.h"

EMAStrategy::EMAStrategy(const std::string& symbol, int short_window, int long_window)
    : Strategy(symbol)
    , m_short_window(short_window)
    , m_long_window(long_window)
    , m_ema_short(0.0)
    , m_ema_long(0.0)
    , m_prev_ema_short(0.0)
    , m_prev_ema_long(0.0)
    , m_seeded(false)
    , m_bars_seen(0) {}

// Returns the arithmetic mean of window closes ending at end_index (inclusive).
// Used once to seed each EMA with a sensible starting value.
double EMAStrategy::calcSeedSMA(const MarketData& data,
                                 std::size_t end_index, int window) const {
    double sum = 0.0;
    for (int i = 0; i < window; ++i) {
        sum += data[end_index - i].close;
    }
    return sum / window;
}

std::optional<Order> EMAStrategy::generate(const MarketData&  data,
                                            std::size_t        index,
                                            const Portfolio&   portfolio) {
    ++m_bars_seen;

    // Wait until we have at least long_window bars to seed the long EMA.
    if (m_bars_seen < m_long_window) return std::nullopt;

    // On the first day we have enough data, seed both EMAs with their SMA value.
    // No crossover is possible on the seed day since prev == current.
    if (!m_seeded) {
        m_ema_short      = calcSeedSMA(data, index, m_short_window);
        m_ema_long       = calcSeedSMA(data, index, m_long_window);
        m_prev_ema_short = m_ema_short;
        m_prev_ema_long  = m_ema_long;
        m_seeded         = true;
        return std::nullopt;
    }

    // Save previous EMAs before updating — needed for crossover detection.
    m_prev_ema_short = m_ema_short;
    m_prev_ema_long  = m_ema_long;

    // Standard EMA update: EMA = close * k + EMA_prev * (1 - k), k = 2 / (N + 1)
    double k_short   = 2.0 / (m_short_window + 1);
    double k_long    = 2.0 / (m_long_window  + 1);
    double close     = data[index].close;

    m_ema_short = close * k_short + m_ema_short * (1.0 - k_short);
    m_ema_long  = close * k_long  + m_ema_long  * (1.0 - k_long);

    // Golden cross: short EMA crosses above long EMA — buy signal.
    if (m_prev_ema_short <= m_prev_ema_long && m_ema_short > m_ema_long) {
        int shares = static_cast<int>(portfolio.getCash() / close);
        if (shares > 0) {
            return Order{ Order::Action::BUY, m_symbol, shares };
        }
    }

    // Death cross: short EMA crosses below long EMA — sell signal.
    if (m_prev_ema_short >= m_prev_ema_long && m_ema_short < m_ema_long) {
        int shares = portfolio.getShares(m_symbol);
        if (shares > 0) {
            return Order{ Order::Action::SELL, m_symbol, shares };
        }
    }

    return std::nullopt;
}

std::string EMAStrategy::name() const {
    return "EMA Crossover (short=" + std::to_string(m_short_window) +
           ", long="  + std::to_string(m_long_window) + ")";
}
