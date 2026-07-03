# TradeSim

A modular financial trading and portfolio backtesting engine written in C++17.

TradeSim reads historical stock price data from a CSV file, runs a configurable
trading strategy over the data, and produces a set of performance reports.

---

## Features

- Three trading strategies: Buy and Hold, SMA Crossover, EMA Crossover
- Full portfolio simulation: cash, holdings, average cost basis, trade history
- 12 performance metrics: total return, CAGR, Sharpe ratio, max drawdown, win rate, and more
- Five output reports: trade history, equity curve, portfolio summary, metrics, summary report
- Configurable transaction fees, initial capital, strategy parameters
- Handles malformed CSV data gracefully with per-row error reporting

---

## Prerequisites

- g++ with C++17 support (GCC 6.3+ on Linux/Mac, MinGW GCC 6.3+ on Windows)
- `make`

No third-party libraries. Standard library only.

---

## Build

```bash
# Build the main binary
make

# Build the test binary
make tests

# Remove built binaries
make clean
```

---

## Usage

```bash
./tradesim config/tradesim.cfg
```

Output is written to the folder specified by `output_folder` in the config file.

---

## Configuration

Edit `config/tradesim.cfg`. All settings are in `key = value` format.
Lines beginning with `#` are comments.

| Key | Type | Required | Default | Description |
|---|---|---|---|---|
| `initial_cash` | double | Yes | — | Starting capital in dollars |
| `input_file` | string | Yes | — | Path to OHLCV CSV file |
| `strategy` | string | Yes | — | `buyhold`, `sma`, or `ema` |
| `symbol` | string | No | `STOCK` | Ticker label used in reports |
| `transaction_fee` | double | No | `1.00` | Fee per executed trade (dollars) |
| `output_folder` | string | No | `output/` | Directory for output files |
| `sma_short_window` | int | No | `20` | Short SMA period (bars) |
| `sma_long_window` | int | No | `50` | Long SMA period (bars) |
| `ema_short_window` | int | No | `12` | Short EMA period (bars) |
| `ema_long_window` | int | No | `26` | Long EMA period (bars) |

### Example

```
initial_cash     = 100000.00
transaction_fee  = 1.00
input_file       = data/AAPL.csv
output_folder    = output/
symbol           = AAPL
strategy         = sma
sma_short_window = 20
sma_long_window  = 50
```

---

## Input CSV Format

```
Date,Open,High,Low,Close,Volume
2020-01-02,296.24,300.60,295.19,300.35,33870100
2020-01-03,297.15,300.58,296.50,297.43,36580700
```

- Header row is required but column names are not validated.
- Rows are expected in chronological order.
- Malformed rows (wrong field count or non-numeric values) are skipped with a warning.

---

## Output Files

All files are written to `output_folder`.

| File | Description |
|---|---|
| `trades.csv` | Every executed trade: date, action, shares, price, fee, total, realized P&L |
| `equity_curve.csv` | Daily portfolio equity: date and total value |
| `portfolio_summary.txt` | Final cash, holdings, cost basis, realized and unrealized P&L |
| `performance_metrics.txt` | All 12 performance metrics |
| `summary_report.txt` | Human-readable narrative combining all of the above |

---

## Strategies

### Buy and Hold (`buyhold`)
Buys the maximum number of whole shares affordable on the first trading day.
No further trades are made. Useful as a benchmark.

### SMA Crossover (`sma`)
Computes a short-window and long-window Simple Moving Average each day.
- **BUY** when the short SMA crosses above the long SMA (golden cross).
- **SELL** when the short SMA crosses below the long SMA (death cross).

Requires at least `sma_long_window` rows of data before the first signal is possible.

### EMA Crossover (`ema`)
Same crossover logic as SMA but using Exponential Moving Averages.
The EMA is seeded with the SMA of the first `ema_long_window` closing prices,
then updated daily: `EMA = close × k + EMA_prev × (1 − k)` where `k = 2 / (N + 1)`.

---

## Running the Tests

```bash
make tests
./run_tests
```

The test suite covers: CSV parsing, portfolio operations, trade execution,
moving average calculation, performance metrics, and edge cases.
No test framework is required — the test binary is self-contained.

---

## Project Structure

```
TradeSim/
├── Makefile
├── README.md
├── config/
│   └── tradesim.cfg        ← configuration file
├── data/
│   └── AAPL.csv            ← sample historical data
├── docs/
│   └── architecture.md     ← class diagram, sequence diagram, design notes
├── include/                ← all header files (.h)
├── src/                    ← all implementation files (.cpp)
│   └── main.cpp
├── tests/
│   └── run_tests.cpp       ← hand-rolled test suite
└── output/                 ← generated at runtime (gitignored)
```

---

## Known Limitations

- **Single symbol per run.** One CSV file, one symbol, one strategy per invocation.
- **No intraday data.** Daily OHLCV only. Close price is used for all trade execution.
- **Sharpe ratio uses risk-free rate of zero.** In high-rate environments this overstates the ratio.
- **CAGR assumes 252 trading days per year.** Actual trading days vary by market and year.
- **No slippage modelling.** Trades fill at exact close price with no market impact.
- **No dividend handling.** Total return does not include dividends.
- **No partial fills.** Orders are all-or-nothing at the computed share count.
- **No quoted CSV fields.** Commas inside quoted fields will be misparsed.
- **GCC 6 / MinGW compatibility.** Uses `std::experimental::optional` and `_mkdir` instead of
  C++17 `std::optional` and `std::filesystem` due to incomplete stdlib on GCC 6.

---

## Future Improvements

- Multiple symbols in one run (requires per-symbol holdings tracking)
- Position sizing (e.g., fixed dollar amount, Kelly criterion)
- Stop-loss and take-profit order types
- Configurable risk-free rate for Sharpe calculation
- CSV export of monthly/yearly return summaries
- Dividend-adjusted returns
- Walk-forward / out-of-sample validation
- Support for multiple simultaneous strategies (comparison mode)

---

## Architecture

See [docs/architecture.md](docs/architecture.md) for the class diagram,
sequence diagram, and component descriptions.
