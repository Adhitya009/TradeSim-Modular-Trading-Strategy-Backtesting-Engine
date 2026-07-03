#pragma once

#include <string>
#include "Config.h"
#include "PerformanceAnalyzer.h"
#include "Portfolio.h"

// Writes the five output files to the configured output folder.
// Stateless — all methods are static.
class ReportGenerator {
public:
    // Writes trades.csv, equity_curve.csv, portfolio_summary.txt,
    // performance_metrics.txt, and summary_report.txt to the output folder.
    static void generate(const Portfolio&   portfolio,
                         const Metrics&     metrics,
                         const Config&      config,
                         const std::string& symbol);

private:
    static void writeTrades(const Portfolio&   portfolio,
                            const std::string& folder);

    static void writeEquityCurve(const Portfolio&   portfolio,
                                 const std::string& folder);

    static void writePortfolioSummary(const Portfolio&   portfolio,
                                      const Config&      config,
                                      const std::string& symbol,
                                      const std::string& folder);

    static void writePerformanceMetrics(const Metrics&     metrics,
                                        const std::string& folder);

    static void writeSummaryReport(const Portfolio&   portfolio,
                                   const Metrics&     metrics,
                                   const Config&      config,
                                   const std::string& symbol,
                                   const std::string& folder);
};
