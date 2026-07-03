#include "ReportGenerator.h"
#include "Logger.h"

#include <fstream>
#include <iomanip>
#include <sstream>

// Converts Order::Action enum to a display string.
static std::string actionStr(Order::Action action) {
    return (action == Order::Action::BUY) ? "BUY" : "SELL";
}

// Builds a full file path: folder + filename.
// Ensures there is exactly one '/' between them.
static std::string filePath(const std::string& folder,
                              const std::string& filename) {
    if (!folder.empty() && folder.back() == '/') {
        return folder + filename;
    }
    return folder + "/" + filename;
}

void ReportGenerator::generate(const Portfolio&   portfolio,
                                const Metrics&     metrics,
                                const Config&      config,
                                const std::string& symbol) {
    std::string folder = config.getString("output_folder", "output/");

    writeTrades(portfolio, folder);
    writeEquityCurve(portfolio, folder);
    writePortfolioSummary(portfolio, config, symbol, folder);
    writePerformanceMetrics(metrics, folder);
    writeSummaryReport(portfolio, metrics, config, symbol, folder);
}

void ReportGenerator::writeTrades(const Portfolio&   portfolio,
                                   const std::string& folder) {
    std::string path = filePath(folder, "trades.csv");
    std::ofstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot write trades file: " + path);
        return;
    }

    file << "Date,Action,Shares,Price,Fee,Total,RealizedPnL\n";
    for (const auto& trade : portfolio.getTrades()) {
        file << trade.date                             << ","
             << actionStr(trade.action)                << ","
             << trade.shares                           << ","
             << std::fixed << std::setprecision(2)
             << trade.price                            << ","
             << trade.fee                              << ","
             << trade.total                            << ","
             << trade.realized_pnl                     << "\n";
    }
}

void ReportGenerator::writeEquityCurve(const Portfolio&   portfolio,
                                        const std::string& folder) {
    std::string path = filePath(folder, "equity_curve.csv");
    std::ofstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot write equity curve file: " + path);
        return;
    }

    file << "Date,Equity\n";
    for (const auto& entry : portfolio.getEquityCurve()) {
        file << entry.first << ","
             << std::fixed << std::setprecision(2)
             << entry.second << "\n";
    }
}

void ReportGenerator::writePortfolioSummary(const Portfolio&   portfolio,
                                             const Config&      config,
                                             const std::string& symbol,
                                             const std::string& folder) {
    std::string path = filePath(folder, "portfolio_summary.txt");
    std::ofstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot write portfolio summary: " + path);
        return;
    }

    double initial_cash = config.getDouble("initial_cash");

    // Use the last equity curve entry as the current price reference.
    const auto& curve = portfolio.getEquityCurve();
    double last_price  = 0.0;
    std::string last_date;
    if (!curve.empty()) {
        last_date = curve.back().first;
        // Back-calculate price from total equity and cash if there is a position.
        int shares = portfolio.getShares(symbol);
        if (shares > 0) {
            last_price = (curve.back().second - portfolio.getCash()) / shares;
        }
    }

    file << std::fixed << std::setprecision(2);
    file << "=== Portfolio Summary ===\n\n";
    file << "Symbol          : " << symbol                              << "\n";
    file << "Last Date       : " << last_date                          << "\n";
    file << "Initial Cash    : $" << initial_cash                      << "\n";
    file << "Final Cash      : $" << portfolio.getCash()               << "\n";
    file << "Shares Held     : " << portfolio.getShares(symbol)        << "\n";

    auto pos = portfolio.getPosition(symbol);
    file << "Avg Cost Basis  : $"
         << (pos ? pos->avg_price : 0.0)                               << "\n";
    file << "Unrealized P&L  : $"
         << portfolio.getUnrealizedPnL(symbol, last_price)             << "\n";
    file << "Realized P&L    : $" << portfolio.getRealizedPnL()        << "\n";
    file << "Total Equity    : $"
         << portfolio.getTotalEquity(symbol, last_price)               << "\n";
    file << "Total Trades    : " << portfolio.getTrades().size()       << "\n";
}

void ReportGenerator::writePerformanceMetrics(const Metrics&     metrics,
                                               const std::string& folder) {
    std::string path = filePath(folder, "performance_metrics.txt");
    std::ofstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot write performance metrics: " + path);
        return;
    }

    file << "=== Performance Metrics ===\n\n";

    // Percentages: 4 decimal places. Monetary values: 2 decimal places.
    file << std::left;
    file << std::setw(22) << "Total Return"
         << ": " << std::fixed << std::setprecision(4) << metrics.total_return << "%\n";
    file << std::setw(22) << "CAGR"
         << ": " << metrics.cagr << "%\n";
    file << std::setw(22) << "Maximum Drawdown"
         << ": " << metrics.max_drawdown << "%\n";
    file << std::setw(22) << "Sharpe Ratio"
         << ": " << std::setprecision(4) << metrics.sharpe_ratio << "\n";
    file << std::setw(22) << "Number of Trades"
         << ": " << metrics.num_trades << "\n";
    file << std::setw(22) << "Winning Trades"
         << ": " << metrics.winning_trades << "\n";
    file << std::setw(22) << "Losing Trades"
         << ": " << metrics.losing_trades << "\n";
    file << std::setw(22) << "Win Rate"
         << ": " << std::setprecision(4) << metrics.win_rate << "%\n";
    file << std::setw(22) << "Largest Gain"
         << ": $" << std::setprecision(2) << metrics.largest_gain << "\n";
    file << std::setw(22) << "Largest Loss"
         << ": $" << metrics.largest_loss << "\n";
    file << std::setw(22) << "Average Gain"
         << ": $" << metrics.avg_gain << "\n";
    file << std::setw(22) << "Average Loss"
         << ": $" << metrics.avg_loss << "\n";
}

void ReportGenerator::writeSummaryReport(const Portfolio&   portfolio,
                                          const Metrics&     metrics,
                                          const Config&      config,
                                          const std::string& symbol,
                                          const std::string& folder) {
    std::string path = filePath(folder, "summary_report.txt");
    std::ofstream file(path);
    if (!file.is_open()) {
        Logger::error("Cannot write summary report: " + path);
        return;
    }

    std::string strategy_name = config.getString("strategy");
    double      initial_cash  = config.getDouble("initial_cash");

    const auto& curve = portfolio.getEquityCurve();
    std::string start_date = curve.empty() ? "N/A" : curve.front().first;
    std::string end_date   = curve.empty() ? "N/A" : curve.back().first;
    double      final_eq   = curve.empty() ? 0.0   : curve.back().second;

    file << std::fixed;
    file << "========================================\n";
    file << "  TradeSim — Backtest Summary Report\n";
    file << "========================================\n\n";

    file << "Symbol   : " << symbol                           << "\n";
    file << "Strategy : " << strategy_name                    << "\n";
    file << "Period   : " << start_date << " to " << end_date << "\n";
    file << "Days     : " << curve.size()                     << "\n\n";

    file << "--- Capital ---\n";
    file << std::setprecision(2);
    file << "  Starting Capital : $" << initial_cash << "\n";
    file << "  Ending Equity    : $" << final_eq     << "\n";
    file << "  Net P&L          : $"
         << (final_eq - initial_cash)                << "\n\n";

    file << "--- Returns ---\n";
    file << std::setprecision(4);
    file << "  Total Return     : " << metrics.total_return  << "%\n";
    file << "  CAGR             : " << metrics.cagr          << "%\n";
    file << "  Max Drawdown     : " << metrics.max_drawdown  << "%\n";
    file << "  Sharpe Ratio     : " << metrics.sharpe_ratio  << "\n\n";

    file << "--- Trades ---\n";
    file << "  Total Trades     : " << metrics.num_trades     << "\n";
    file << "  Winning Trades   : " << metrics.winning_trades << "\n";
    file << "  Losing Trades    : " << metrics.losing_trades  << "\n";
    file << std::setprecision(4);
    file << "  Win Rate         : " << metrics.win_rate      << "%\n";
    file << std::setprecision(2);
    file << "  Largest Gain     : $" << metrics.largest_gain << "\n";
    file << "  Largest Loss     : $" << metrics.largest_loss << "\n";
    file << "  Average Gain     : $" << metrics.avg_gain     << "\n";
    file << "  Average Loss     : $" << metrics.avg_loss     << "\n\n";

    file << "========================================\n";
    file << "  Generated by TradeSim\n";
    file << "========================================\n";
}
