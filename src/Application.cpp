#include "Application.h"
#include "BuyHoldStrategy.h"
#include "CSVReader.h"
#include "EMAStrategy.h"
#include "ExecutionEngine.h"
#include "Logger.h"
#include "MarketData.h"
#include "PerformanceAnalyzer.h"
#include "Portfolio.h"
#include "ReportGenerator.h"
#include "SMAStrategy.h"

#include <direct.h>   // _mkdir on Windows/MinGW
#include <sys/stat.h> // _mkdir declaration

Application::Application(const std::string& config_path)
    : m_config_path(config_path) {}

bool Application::validateConfig() const {
    bool ok = true;

    // Check required keys exist.
    for (const auto& key : { "initial_cash", "input_file", "strategy" }) {
        if (!m_config.has(key)) {
            Logger::error("Missing required config key: " + std::string(key));
            ok = false;
        }
    }
    if (!ok) return false;

    if (m_config.getDouble("initial_cash") <= 0.0) {
        Logger::error("initial_cash must be greater than 0.");
        ok = false;
    }

    if (m_config.getDouble("transaction_fee", 1.0) < 0.0) {
        Logger::error("transaction_fee cannot be negative.");
        ok = false;
    }

    std::string strategy = m_config.getString("strategy");
    if (strategy != "buyhold" && strategy != "sma" && strategy != "ema") {
        Logger::error("Unknown strategy '" + strategy +
                      "'. Must be one of: buyhold, sma, ema.");
        ok = false;
    }

    if (strategy == "sma") {
        int sw = m_config.getInt("sma_short_window", 20);
        int lw = m_config.getInt("sma_long_window",  50);
        if (sw <= 1 || lw <= 1) {
            Logger::error("SMA windows must be greater than 1.");
            ok = false;
        }
        if (sw >= lw) {
            Logger::error("sma_short_window must be less than sma_long_window.");
            ok = false;
        }
    }

    if (strategy == "ema") {
        int sw = m_config.getInt("ema_short_window", 12);
        int lw = m_config.getInt("ema_long_window",  26);
        if (sw <= 1 || lw <= 1) {
            Logger::error("EMA windows must be greater than 1.");
            ok = false;
        }
        if (sw >= lw) {
            Logger::error("ema_short_window must be less than ema_long_window.");
            ok = false;
        }
    }

    return ok;
}

std::unique_ptr<Strategy> Application::createStrategy() const {
    std::string s      = m_config.getString("strategy");
    std::string symbol = m_config.getString("symbol", "STOCK");
    double fee         = m_config.getDouble("transaction_fee", 1.0);

    if (s == "buyhold") {
        return std::unique_ptr<Strategy>(new BuyHoldStrategy(symbol, fee));
    }
    if (s == "sma") {
        int sw = m_config.getInt("sma_short_window", 20);
        int lw = m_config.getInt("sma_long_window",  50);
        return std::unique_ptr<Strategy>(new SMAStrategy(symbol, sw, lw));
    }
    if (s == "ema") {
        int sw = m_config.getInt("ema_short_window", 12);
        int lw = m_config.getInt("ema_long_window",  26);
        return std::unique_ptr<Strategy>(new EMAStrategy(symbol, sw, lw));
    }

    Logger::error("Unknown strategy: " + s);
    return nullptr;
}

int Application::run() {
    // 1. Load and validate configuration.
    Logger::info("Loading configuration from " + m_config_path);
    if (!m_config.load(m_config_path)) return 1;
    if (!validateConfig())             return 1;

    std::string symbol     = m_config.getString("symbol", "STOCK");
    double initial_cash    = m_config.getDouble("initial_cash");
    double fee             = m_config.getDouble("transaction_fee", 1.0);
    std::string out_folder = m_config.getString("output_folder", "output/");

    // 2. Load market data.
    Logger::info("Loading market data from " + m_config.getString("input_file"));
    auto bars = CSVReader::read(m_config.getString("input_file"));
    if (bars.empty()) return 1;

    MarketData data(std::move(bars));
    Logger::info("Loaded " + std::to_string(data.size()) +
                 " price bars for " + symbol);

    // 3. Build strategy.
    auto strategy = createStrategy();
    if (!strategy) return 1;
    Logger::info("Running strategy: " + strategy->name());

    // 4. Build portfolio and execution engine.
    // These are constructed here — after config validation — so Portfolio
    // is never in a partially-initialised state.
    Portfolio       portfolio(initial_cash);
    ExecutionEngine engine(portfolio, fee);

    // 5. Simulation loop — one day at a time, in chronological order.
    for (std::size_t i = 0; i < data.size(); ++i) {
        auto order = strategy->generate(data, i, portfolio);
        if (order) {
            engine.fill(*order, data[i].close, data[i].date);
        }
        portfolio.recordDailyEquity(data[i].date, data[i].close, symbol);
    }

    Logger::info("Simulation complete. " +
                 std::to_string(portfolio.getTrades().size()) +
                 " trades executed.");

    // 6. Compute metrics.
    Metrics metrics = PerformanceAnalyzer::analyze(portfolio, initial_cash);

    // 7. Create output folder if it doesn't exist, then write reports.
    // std::filesystem is unavailable on GCC 6/MinGW; use _mkdir (Windows) instead.
    // _mkdir returns -1 if the directory already exists — that's fine, not an error.
    _mkdir(out_folder.c_str());

    ReportGenerator::generate(portfolio, metrics, m_config, symbol);
    Logger::info("Reports written to " + out_folder);

    return 0;
}
