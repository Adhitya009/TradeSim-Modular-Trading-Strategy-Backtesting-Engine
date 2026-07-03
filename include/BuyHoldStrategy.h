#pragma once

#include "Strategy.h"

// On the first trading day, buy as many whole shares as cash allows.
// No further trades are ever made.
class BuyHoldStrategy : public Strategy {
public:
    // fee is needed to approximate affordability at buy time.
    BuyHoldStrategy(const std::string& symbol, double fee);

    std::optional<Order> generate(const MarketData& data,
                                  std::size_t       index,
                                  const Portfolio&  portfolio) override;

    std::string name() const override;

private:
    double m_fee;
    bool   m_bought; // prevents repeated buy attempts after day 0
};
