#pragma once

#include "Strategy.h"

// Exponential Moving Average crossover strategy.
// Same crossover logic as SMAStrategy but uses EMA instead of SMA.
// EMA state is maintained across calls — it cannot be recomputed from scratch each day.
class EMAStrategy : public Strategy {
public:
    EMAStrategy(const std::string& symbol, int short_window, int long_window);

    std::optional<Order> generate(const MarketData& data,
                                  std::size_t       index,
                                  const Portfolio&  portfolio) override;

    std::string name() const override;

private:
    // Returns the arithmetic mean of the last window closes ending at end_index.
    // Used once to seed each EMA on the first day we have enough data.
    double calcSeedSMA(const MarketData& data, std::size_t end_index, int window) const;

    int    m_short_window;
    int    m_long_window;

    // Running EMA values — updated incrementally each day.
    double m_ema_short;
    double m_ema_long;

    // Previous day's EMA values — needed for crossover detection.
    double m_prev_ema_short;
    double m_prev_ema_long;

    bool m_seeded;    // true once both EMAs have been initialised
    int  m_bars_seen; // counts calls to generate(); used to detect the seed day
};
