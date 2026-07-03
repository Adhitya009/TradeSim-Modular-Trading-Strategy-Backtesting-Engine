#include "Portfolio.h"
#include "Logger.h"

#include <cmath>
#include <sstream>
#include <iomanip>

Portfolio::Portfolio(double initial_cash)
    : m_cash(initial_cash)
    , m_realized_pnl(0.0) {}

bool Portfolio::buy(const std::string& symbol, int shares, double price,
                    double fee, const std::string& date) {
    double cost = shares * price + fee;
    if (cost > m_cash) {
        Logger::warning("Insufficient cash to buy " + std::to_string(shares) +
                        " shares of " + symbol + " on " + date +
                        " (need $" + std::to_string(cost) +
                        ", have $" + std::to_string(m_cash) + ")");
        return false;
    }

    // Update weighted average purchase price if we already hold this symbol.
    auto it = m_holdings.find(symbol);
    if (it != m_holdings.end()) {
        int    old_shares = it->second.shares;
        double old_avg    = it->second.avg_price;
        int    new_total  = old_shares + shares;
        it->second.avg_price = (old_avg * old_shares + price * shares) / new_total;
        it->second.shares    = new_total;
    } else {
        m_holdings[symbol] = { shares, price };
    }

    m_cash -= cost;

    Trade trade;
    trade.date         = date;
    trade.action       = Order::Action::BUY;
    trade.symbol       = symbol;
    trade.shares       = shares;
    trade.price        = price;
    trade.fee          = fee;
    trade.total        = cost;
    trade.realized_pnl = 0.0; // P&L only realised on sell
    m_trades.push_back(trade);

    return true;
}

bool Portfolio::sell(const std::string& symbol, int shares, double price,
                     double fee, const std::string& date) {
    auto it = m_holdings.find(symbol);
    if (it == m_holdings.end() || it->second.shares == 0) {
        Logger::warning("No holdings to sell for " + symbol + " on " + date);
        return false;
    }

    double avg_cost  = it->second.avg_price;
    double pnl       = (price - avg_cost) * shares - fee;
    double proceeds  = shares * price - fee;

    m_cash          += proceeds;
    m_realized_pnl  += pnl;

    it->second.shares -= shares;
    if (it->second.shares == 0) {
        // Remove the position entirely so getShares() returns 0 cleanly.
        m_holdings.erase(it);
    }

    Trade trade;
    trade.date         = date;
    trade.action       = Order::Action::SELL;
    trade.symbol       = symbol;
    trade.shares       = shares;
    trade.price        = price;
    trade.fee          = fee;
    trade.total        = proceeds;
    trade.realized_pnl = pnl;
    m_trades.push_back(trade);

    return true;
}

void Portfolio::recordDailyEquity(const std::string& date,
                                   double current_price,
                                   const std::string& symbol) {
    double equity = getTotalEquity(symbol, current_price);
    m_equity_curve.push_back({ date, equity });
}

double Portfolio::getCash() const {
    return m_cash;
}

int Portfolio::getShares(const std::string& symbol) const {
    auto it = m_holdings.find(symbol);
    if (it == m_holdings.end()) return 0;
    return it->second.shares;
}

std::optional<Position> Portfolio::getPosition(const std::string& symbol) const {
    auto it = m_holdings.find(symbol);
    if (it == m_holdings.end()) return std::nullopt;
    return it->second;
}

double Portfolio::getRealizedPnL() const {
    return m_realized_pnl;
}

double Portfolio::getUnrealizedPnL(const std::string& symbol,
                                    double current_price) const {
    auto it = m_holdings.find(symbol);
    if (it == m_holdings.end()) return 0.0;
    return (current_price - it->second.avg_price) * it->second.shares;
}

double Portfolio::getTotalEquity(const std::string& symbol,
                                  double current_price) const {
    return m_cash + getShares(symbol) * current_price;
}

const std::vector<Trade>& Portfolio::getTrades() const {
    return m_trades;
}

const std::vector<std::pair<std::string, double>>&
Portfolio::getEquityCurve() const {
    return m_equity_curve;
}
