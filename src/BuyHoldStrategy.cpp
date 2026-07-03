#include "BuyHoldStrategy.h"

BuyHoldStrategy::BuyHoldStrategy(const std::string& symbol, double fee)
    : Strategy(symbol)
    , m_fee(fee)
    , m_bought(false) {}

std::optional<Order> BuyHoldStrategy::generate(const MarketData&  data,
                                                std::size_t        index,
                                                const Portfolio&   portfolio) {
    // Only act on the very first day and only once.
    if (m_bought || index != 0) return std::nullopt;

    double price = data[index].close;

    // Approximate how many shares we can afford after the fee.
    // Floor division ensures whole shares only.
    int shares = static_cast<int>((portfolio.getCash() - m_fee) / price);
    if (shares <= 0) return std::nullopt;

    m_bought = true;
    return Order{ Order::Action::BUY, m_symbol, shares };
}

std::string BuyHoldStrategy::name() const {
    return "Buy and Hold";
}
