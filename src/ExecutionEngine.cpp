#include "ExecutionEngine.h"
#include "Logger.h"

ExecutionEngine::ExecutionEngine(Portfolio& portfolio, double transaction_fee)
    : m_portfolio(portfolio)
    , m_transaction_fee(transaction_fee) {}

bool ExecutionEngine::fill(const Order& order, double price,
                            const std::string& date) {
    if (order.action == Order::Action::BUY) {
        return m_portfolio.buy(order.symbol, order.shares,
                               price, m_transaction_fee, date);
    }
    // SELL
    return m_portfolio.sell(order.symbol, order.shares,
                             price, m_transaction_fee, date);
}
