// TradeSim Test Suite
// Hand-rolled assertions — no test framework dependency.
// Build: make tests
// Run:   ./run_tests

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "compat.h"
#include "CSVReader.h"
#include "EMAStrategy.h"
#include "MarketData.h"
#include "PerformanceAnalyzer.h"
#include "Portfolio.h"
#include "SMAStrategy.h"
#include "BuyHoldStrategy.h"

// ─── Test Helpers ─────────────────────────────────────────────────────────────

static int  s_passed = 0;
static int  s_failed = 0;

static void pass(const std::string& name) {
    std::cout << "  [PASS] " << name << "\n";
    ++s_passed;
}

static void fail(const std::string& name, const std::string& reason) {
    std::cerr << "  [FAIL] " << name << " — " << reason << "\n";
    ++s_failed;
}

// Checks that |a - b| < epsilon (floating-point equality with tolerance).
static bool approxEq(double a, double b, double eps = 1e-4) {
    return std::fabs(a - b) < eps;
}

#define CHECK(name, cond) \
    do { if (cond) pass(name); else fail(name, #cond); } while(0)

#define CHECK_APPROX(name, a, b) \
    do { if (approxEq((a),(b))) pass(name); \
         else fail(name, std::to_string(a) + " != " + std::to_string(b)); } while(0)

#define CHECK_APPROX_EPS(name, a, b, eps) \
    do { if (approxEq((a),(b),(eps))) pass(name); \
         else fail(name, std::to_string(a) + " != " + std::to_string(b)); } while(0)

// ─── Builds a simple MarketData from a vector of close prices ─────────────────
static MarketData makeData(const std::vector<double>& closes) {
    std::vector<PriceBar> bars;
    int day = 1;
    for (double c : closes) {
        PriceBar b;
        std::string pad = (day < 10) ? "0" : "";
        b.date   = std::string("2020-01-") + pad + std::to_string(day++);
        b.open   = c;
        b.high   = c;
        b.low    = c;
        b.close  = c;
        b.volume = 1000000;
        bars.push_back(b);
    }
    return MarketData(std::move(bars));
}

// ─── CSV Parsing Tests ─────────────────────────────────────────────────────────
static void testCSVParsing() {
    std::cout << "\n[CSV Parsing]\n";

    // Write a temporary valid CSV file and parse it.
    {
        std::ofstream f("test_valid.csv");
        f << "Date,Open,High,Low,Close,Volume\n";
        f << "2020-01-02,100.0,105.0,99.0,102.0,1000000\n";
        f << "2020-01-03,102.5,107.0,101.0,106.0,1200000\n";
    }
    auto bars = CSVReader::read("test_valid.csv");
    CHECK("Valid CSV: row count",        bars.size() == 2);
    CHECK("Valid CSV: first date",       bars[0].date == "2020-01-02");
    CHECK_APPROX("Valid CSV: close[0]",  bars[0].close, 102.0);
    CHECK_APPROX("Valid CSV: close[1]",  bars[1].close, 106.0);
    CHECK("Valid CSV: volume",           bars[0].volume == 1000000);

    // Missing file.
    auto missing = CSVReader::read("no_such_file.csv");
    CHECK("Missing file: empty result", missing.empty());

    // Empty file (just a header).
    {
        std::ofstream f("test_empty.csv");
        f << "Date,Open,High,Low,Close,Volume\n";
    }
    auto empty = CSVReader::read("test_empty.csv");
    CHECK("Empty data: empty result", empty.empty());

    // Malformed row (too few fields).
    {
        std::ofstream f("test_malformed.csv");
        f << "Date,Open,High,Low,Close,Volume\n";
        f << "2020-01-02,100.0,105.0\n";              // only 3 fields — skipped
        f << "2020-01-03,102.5,107.0,101.0,106.0,1200000\n"; // valid
    }
    auto malformed = CSVReader::read("test_malformed.csv");
    CHECK("Malformed row: skipped, valid row kept", malformed.size() == 1);
    CHECK_APPROX("Malformed row: valid close", malformed[0].close, 106.0);

    // Non-numeric close field.
    {
        std::ofstream f("test_badnum.csv");
        f << "Date,Open,High,Low,Close,Volume\n";
        f << "2020-01-02,100.0,105.0,99.0,abc,1000000\n"; // bad close — skipped
        f << "2020-01-03,102.5,107.0,101.0,106.0,1200000\n";
    }
    auto badnum = CSVReader::read("test_badnum.csv");
    CHECK("Non-numeric field: skipped", badnum.size() == 1);

    // Windows-style \r\n line endings.
    {
        std::ofstream f("test_crlf.csv", std::ios::binary);
        f << "Date,Open,High,Low,Close,Volume\r\n";
        f << "2020-01-02,100.0,105.0,99.0,102.0,1000000\r\n";
    }
    auto crlf = CSVReader::read("test_crlf.csv");
    CHECK("CRLF endings: parsed ok", crlf.size() == 1);
    CHECK_APPROX("CRLF close",        crlf[0].close, 102.0);

    // Clean up temp files.
    std::remove("test_valid.csv");
    std::remove("test_empty.csv");
    std::remove("test_malformed.csv");
    std::remove("test_badnum.csv");
    std::remove("test_crlf.csv");
}

// ─── Portfolio Tests ───────────────────────────────────────────────────────────
static void testPortfolio() {
    std::cout << "\n[Portfolio]\n";

    // Buy reduces cash.
    {
        Portfolio p(10000.0);
        bool ok = p.buy("AAPL", 10, 100.0, 1.0, "2020-01-02");
        CHECK("Buy: returns true",          ok);
        CHECK_APPROX("Buy: cash reduced",   p.getCash(), 10000.0 - 10*100.0 - 1.0);
        CHECK("Buy: shares held",           p.getShares("AAPL") == 10);
    }

    // Sell increases cash.
    {
        Portfolio p(10000.0);
        p.buy ("AAPL", 10, 100.0, 1.0, "2020-01-02");
        bool ok = p.sell("AAPL", 10, 120.0, 1.0, "2020-01-10");
        CHECK("Sell: returns true",            ok);
        CHECK("Sell: shares zero",             p.getShares("AAPL") == 0);
        // proceeds = 10*120 - 1 = 1199; cash was 10000 - 1001 = 8999; final = 8999 + 1199
        CHECK_APPROX("Sell: cash after",       p.getCash(), 8999.0 + 1199.0);
    }

    // Weighted average purchase price.
    {
        Portfolio p(50000.0);
        p.buy("AAPL", 10, 100.0, 0.0, "2020-01-02"); // avg = 100
        p.buy("AAPL", 10, 120.0, 0.0, "2020-01-03"); // avg = (100*10 + 120*10)/20 = 110
        auto pos = p.getPosition("AAPL");
        CHECK("Avg price: position exists",     (bool)pos);
        CHECK_APPROX("Avg price: correct",      pos->avg_price, 110.0);
        CHECK("Avg price: total shares",        pos->shares == 20);
    }

    // Reject buy with insufficient cash.
    {
        Portfolio p(500.0);
        bool ok = p.buy("AAPL", 100, 100.0, 1.0, "2020-01-02"); // costs 10001
        CHECK("Reject buy: insufficient cash",  !ok);
        CHECK_APPROX("Reject buy: cash unchanged", p.getCash(), 500.0);
    }

    // Reject sell with no holdings.
    {
        Portfolio p(10000.0);
        bool ok = p.sell("AAPL", 10, 100.0, 1.0, "2020-01-02");
        CHECK("Reject sell: no holdings", !ok);
    }

    // Equity calculation.
    {
        Portfolio p(10000.0);
        p.buy("AAPL", 10, 100.0, 0.0, "2020-01-02");
        // cash = 10000 - 1000 = 9000; equity at 120 = 9000 + 10*120 = 10200
        double equity = p.getTotalEquity("AAPL", 120.0);
        CHECK_APPROX("Equity calculation", equity, 10200.0);
    }

    // Realized P&L on sell.
    {
        Portfolio p(10000.0);
        p.buy ("AAPL", 10, 100.0, 0.0, "2020-01-02");
        p.sell("AAPL", 10, 120.0, 0.0, "2020-01-10");
        // pnl = (120 - 100) * 10 - 0 = 200
        CHECK_APPROX("Realized P&L", p.getRealizedPnL(), 200.0);
    }

    // Unrealized P&L.
    {
        Portfolio p(10000.0);
        p.buy("AAPL", 10, 100.0, 0.0, "2020-01-02");
        double upnl = p.getUnrealizedPnL("AAPL", 115.0);
        CHECK_APPROX("Unrealized P&L", upnl, 150.0); // (115 - 100) * 10
    }

    // Position erased after full sell.
    {
        Portfolio p(10000.0);
        p.buy ("AAPL", 5, 100.0, 0.0, "2020-01-02");
        p.sell("AAPL", 5, 110.0, 0.0, "2020-01-05");
        CHECK("Position erased after full sell", !p.getPosition("AAPL"));
        CHECK("Shares zero after sell",          p.getShares("AAPL") == 0);
    }
}

// ─── Trade Execution Tests ─────────────────────────────────────────────────────
static void testExecution() {
    std::cout << "\n[Trade Execution]\n";

    {
        Portfolio p(10000.0);
        p.buy("AAPL", 10, 100.0, 1.0, "2020-01-02");
        const auto& trades = p.getTrades();
        CHECK("Trade recorded after buy",   trades.size() == 1);
        CHECK("Trade action is BUY",        trades[0].action == Order::Action::BUY);
        CHECK("Trade shares correct",       trades[0].shares == 10);
        CHECK_APPROX("Trade price correct", trades[0].price, 100.0);
        CHECK_APPROX("Trade fee correct",   trades[0].fee, 1.0);
        CHECK_APPROX("Trade total correct", trades[0].total, 1001.0);
        CHECK_APPROX("Trade pnl is zero",   trades[0].realized_pnl, 0.0);
    }

    {
        Portfolio p(10000.0);
        p.buy ("AAPL", 10, 100.0, 1.0, "2020-01-02");
        p.sell("AAPL", 10, 130.0, 1.0, "2020-01-10");
        const auto& trades = p.getTrades();
        CHECK("Two trades recorded",          trades.size() == 2);
        CHECK("Second trade is SELL",         trades[1].action == Order::Action::SELL);
        // pnl = (130 - 100) * 10 - 1 = 299
        CHECK_APPROX("Sell realized P&L",     trades[1].realized_pnl, 299.0);
        // proceeds = 10*130 - 1 = 1299
        CHECK_APPROX("Sell total (proceeds)", trades[1].total, 1299.0);
    }
}

// ─── Moving Average Tests ──────────────────────────────────────────────────────
static void testMovingAverages() {
    std::cout << "\n[Moving Averages]\n";

    // SMA over known sequence: closes = [1,2,3,4,5,6,7,8,9,10]
    // SMA(3) at index 2 = (1+2+3)/3 = 2.0
    // SMA(3) at index 9 = (8+9+10)/3 = 9.0
    {
        auto data = makeData({1,2,3,4,5,6,7,8,9,10});
        Portfolio p(100000.0);
        SMAStrategy sma("TEST", 3, 5);

        // Before long window: no signal.
        auto o = sma.generate(data, 4, p); // index=4 < long_window=5 → no signal
        CHECK("SMA: no signal before long window", !o);

        // At index=5, short SMA(3) = (4+5+6)/3=5, long SMA(5)=(2+3+4+5+6)/5=4
        // prev: short=(3+4+5)/3=4, long=(1+2+3+4+5)/5=3
        // short crosses above long → BUY
        // (actually short > long on both days here since series is always rising)
        // Let's check a cross scenario explicitly by checking no signal on flat data.
        auto data2 = makeData({10,10,10,10,10,10,10,10,10,10});
        SMAStrategy sma2("TEST", 3, 5);
        for (std::size_t i = 0; i < 10; ++i) {
            auto sig = sma2.generate(data2, i, p);
            // Flat data: SMAs are equal, no crossover.
            CHECK("SMA: no signal on flat data day " + std::to_string(i), !sig);
        }
    }

    // EMA update formula: k = 2/(N+1)
    // Seed at long_window, then verify update is applied.
    {
        // Use 3 known values: seed EMA at [10,10,10,10,10] (all 10s).
        // short=2, long=5. After seed, both EMAs = 10.
        // Next close = 20: short EMA = 20*(2/3) + 10*(1/3) = 16.67
        //                  long  EMA = 20*(2/6) + 10*(4/6) = 13.33
        // short > long → golden cross → BUY
        auto data = makeData({10,10,10,10,10,20});
        Portfolio p(100000.0);
        EMAStrategy ema("TEST", 2, 5);

        std::vector<std::optional<Order>> signals;
        for (std::size_t i = 0; i < data.size(); ++i) {
            signals.push_back(ema.generate(data, i, p));
        }
        // Days 0-3: not enough data (bars_seen < long_window=5).
        CHECK("EMA: no signal day 0", !signals[0]);
        CHECK("EMA: no signal day 1", !signals[1]);
        CHECK("EMA: no signal day 2", !signals[2]);
        CHECK("EMA: no signal day 3", !signals[3]);
        // Day 4: seed day — no signal.
        CHECK("EMA: no signal on seed day", !signals[4]);
        // Day 5 (close=20): golden cross → BUY.
        CHECK("EMA: BUY signal after golden cross", (bool)signals[5]);
        if (signals[5]) {
            CHECK("EMA: signal is BUY", signals[5]->action == Order::Action::BUY);
        }
    }

    // SMA crossover detected: rising short, flat long.
    {
        // long=3 bars, short=2 bars.
        // Prices: 10,10,10,10,10,30,30
        // At index=5: short SMA(2) = (10+30)/2=20, long SMA(3) = (10+10+30)/3=16.67
        // At index=4: short SMA(2) = (10+10)/2=10, long SMA(3) = (10+10+10)/3=10
        // prev: short == long (10==10), today: short > long → golden cross → BUY
        auto data = makeData({10,10,10,10,10,30,30});
        Portfolio p(100000.0);
        SMAStrategy sma("TEST", 2, 3);
        std::vector<std::optional<Order>> signals;
        for (std::size_t i = 0; i < data.size(); ++i) {
            signals.push_back(sma.generate(data, i, p));
        }
        CHECK("SMA crossover: BUY at golden cross", (bool)signals[5]);
        if (signals[5]) {
            CHECK("SMA crossover: action is BUY", signals[5]->action == Order::Action::BUY);
        }
    }
}

// ─── Performance Metrics Tests ─────────────────────────────────────────────────
static void testPerformanceMetrics() {
    std::cout << "\n[Performance Metrics]\n";

    // Total Return: invest 1000, end at 1100 → 10% return.
    {
        Portfolio p(1000.0);
        p.recordDailyEquity("2020-01-02", 0.0, "TEST"); // equity = 1000 cash
        p.buy("TEST", 10, 100.0, 0.0, "2020-01-02");   // cash = 0
        p.recordDailyEquity("2020-01-03", 110.0, "TEST"); // equity = 10*110 = 1100
        Metrics m = PerformanceAnalyzer::analyze(p, 1000.0);
        CHECK_APPROX("Total Return: 10%", m.total_return, 10.0);
    }

    // Maximum Drawdown: equity goes 100 → 120 → 90 → 110
    // Peak at 120, trough at 90: drawdown = (90-120)/120 = -25%
    {
        Portfolio p(100.0);
        p.recordDailyEquity("2020-01-01", 100.0, "X"); // we'll cheat by recording manually
        // We can't directly push non-cash equity without a position,
        // so we build a portfolio that produces the right equity curve.
        // Use cash-only portfolio (no holdings) and manually adjust via buys/sells.
        // Simpler: test directly via a portfolio with known equity curve.
        // Use a helper that records known equities:
        Portfolio p2(120.0);
        p2.recordDailyEquity("D1", 120.0, "X"); // cash=120, no holdings
        // Now drop cash to simulate drawdown:
        // We can't drop cash artificially. Instead test drawdown logic
        // with known buy/sell sequence.

        // Build equity curve manually via a buy + price change:
        Portfolio p3(12000.0);
        p3.buy("X", 100, 100.0, 0.0, "D1"); // cash=2000, 100 shares
        p3.recordDailyEquity("D1", 100.0, "X"); // equity = 2000 + 10000 = 12000
        p3.recordDailyEquity("D2", 120.0, "X"); // equity = 2000 + 12000 = 14000 ← peak
        p3.recordDailyEquity("D3",  90.0, "X"); // equity = 2000 + 9000  = 11000
        p3.recordDailyEquity("D4", 110.0, "X"); // equity = 2000 + 11000 = 13000

        Metrics m = PerformanceAnalyzer::analyze(p3, 12000.0);
        // Drawdown from peak 14000 to trough 11000: (11000-14000)/14000 = -21.43%
        CHECK("Max Drawdown: negative",    m.max_drawdown < 0.0);
        CHECK_APPROX_EPS("Max Drawdown value", m.max_drawdown,
                     (11000.0 - 14000.0) / 14000.0 * 100.0, 0.01);
    }

    // Win rate: 2 winning sells, 1 losing sell → win rate = 66.67%
    {
        Portfolio p(50000.0);
        p.buy ("X", 10, 100.0, 0.0, "D1");
        p.sell("X", 10, 120.0, 0.0, "D2"); // profit: (120-100)*10 = 200
        p.buy ("X", 10, 100.0, 0.0, "D3");
        p.sell("X", 10, 130.0, 0.0, "D4"); // profit: (130-100)*10 = 300
        p.buy ("X", 10, 100.0, 0.0, "D5");
        p.sell("X", 10,  80.0, 0.0, "D6"); // loss:   (80-100)*10  = -200
        for (int i = 0; i < 6; ++i) {
            p.recordDailyEquity("D" + std::to_string(i+1), 100.0, "X");
        }
        Metrics m = PerformanceAnalyzer::analyze(p, 50000.0);
        CHECK("Num trades: 6",         m.num_trades == 6);
        CHECK("Winning trades: 2",     m.winning_trades == 2);
        CHECK("Losing trades: 1",      m.losing_trades == 1);
        CHECK_APPROX_EPS("Win rate",    m.win_rate, 66.6667, 0.001);
        CHECK_APPROX("Largest gain",   m.largest_gain, 300.0);
        CHECK_APPROX("Largest loss",   m.largest_loss, -200.0);
        CHECK_APPROX("Average gain",   m.avg_gain, 250.0);
        CHECK_APPROX("Average loss",   m.avg_loss, -200.0);
    }
}

// ─── Edge Case Tests ───────────────────────────────────────────────────────────
static void testEdgeCases() {
    std::cout << "\n[Edge Cases]\n";

    // Buy and Hold with only one data row.
    {
        auto data = makeData({300.0});
        Portfolio p(10000.0);
        BuyHoldStrategy bh("X", 1.0);
        auto order = bh.generate(data, 0, p);
        CHECK("BuyHold: generates order on single row", (bool)order);
        // shares = floor((10000 - 1) / 300) = floor(9999/300) = 33
        if (order) {
            CHECK("BuyHold: correct shares", order->shares == 33);
        }
        // Second call — already bought.
        auto order2 = bh.generate(data, 0, p);
        CHECK("BuyHold: no second order", !order2);
    }

    // SMA with data shorter than the long window — no signals ever.
    {
        auto data = makeData({10,20,30}); // only 3 bars; long_window=5
        Portfolio p(10000.0);
        SMAStrategy sma("X", 2, 5);
        bool any_signal = false;
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (sma.generate(data, i, p)) any_signal = true;
        }
        CHECK("SMA: no signal when data < long window", !any_signal);
    }

    // EMA with data shorter than long window — no signals ever.
    {
        auto data = makeData({10,20}); // only 2 bars; long_window=5
        Portfolio p(10000.0);
        EMAStrategy ema("X", 2, 5);
        bool any_signal = false;
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (ema.generate(data, i, p)) any_signal = true;
        }
        CHECK("EMA: no signal when data < long window", !any_signal);
    }

    // Transaction fee larger than trade proceeds — sell should still succeed
    // but realized P&L is negative even if price rose.
    {
        Portfolio p(100000.0);
        p.buy ("X", 1, 100.0, 0.0, "D1"); // buy 1 share at 100, no fee
        p.sell("X", 1, 101.0, 500.0, "D2"); // sell 1 share at 101, fee=500
        // pnl = (101 - 100)*1 - 500 = -499
        CHECK_APPROX("Fee > proceeds: P&L is negative", p.getRealizedPnL(), -499.0);
    }

    // Reject buy when cash is exactly zero.
    {
        Portfolio p(0.0);
        bool ok = p.buy("X", 1, 100.0, 0.0, "D1");
        CHECK("Buy with zero cash: rejected", !ok);
    }

    // Empty equity curve — analyzer returns zero metrics gracefully.
    {
        Portfolio p(10000.0);
        // No recordDailyEquity calls.
        Metrics m = PerformanceAnalyzer::analyze(p, 10000.0);
        CHECK("Empty curve: total return is zero", approxEq(m.total_return, 0.0));
        CHECK("Empty curve: num_trades is zero",   m.num_trades == 0);
    }
}

// ─── Main ──────────────────────────────────────────────────────────────────────
int main() {
    std::cout << "TradeSim Test Suite\n";
    std::cout << "===================\n";

    testCSVParsing();
    testPortfolio();
    testExecution();
    testMovingAverages();
    testPerformanceMetrics();
    testEdgeCases();

    std::cout << "\n===================\n";
    std::cout << "Results: "
              << s_passed << " passed, "
              << s_failed << " failed.\n";

    return s_failed > 0 ? 1 : 0;
}
