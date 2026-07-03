# TradeSim — Architecture

---

## Overview

TradeSim is a single-process, single-threaded command-line application.
Its architecture follows a straight pipeline: **load → simulate → report**.

There is no event system, no plugin registry, no dependency injection container.
`Application::run()` wires all components and drives the simulation loop directly.

---

## ASCII Class Diagram

```
 ┌──────────┐   ┌──────────┐
 │  Config  │   │  Logger  │  (static methods — no instance)
 └──────────┘   └──────────┘

 ┌───────────┐     produces      ┌────────────┐
 │ CSVReader │ ────────────────► │ MarketData │
 └───────────┘  vector<PriceBar> └─────┬──────┘
                                       │ const ref
                                       ▼
                                 ┌──────────────┐
                                 │  «abstract»  │
                                 │   Strategy   │
                                 └──────┬───────┘
                          ┌────────────┼───────────────┐
                          ▼            ▼               ▼
                   ┌──────────┐ ┌──────────┐ ┌──────────────┐
                   │ BuyHold  │ │   SMA    │ │     EMA      │
                   │ Strategy │ │ Strategy │ │   Strategy   │
                   └──────────┘ └──────────┘ └──────────────┘
                          │            │               │
                          └────────────┴───────────────┘
                                       │ optional<Order>
                                       ▼
                              ┌────────────────┐
                              │ ExecutionEngine │
                              └───────┬─────────┘
                                      │ mutates
                                      ▼
                                ┌───────────┐
                                │ Portfolio │
                                │           │
                                │ cash      │
                                │ holdings  │
                                │ trades    │
                                │ equity[]  │
                                └─────┬─────┘
                                      │
                       ┌──────────────┴──────────────┐
                       ▼                             ▼
            ┌────────────────────┐       ┌─────────────────────┐
            │ PerformanceAnalyzer│       │   ReportGenerator   │
            │ (static, stateless)│       │   (static,stateless)│
            └────────────────────┘       └─────────────────────┘
                       │                             │
                    Metrics               5 output files

 ┌─────────────┐
 │ Application │  ← owns everything; drives the loop
 └─────────────┘
```

---

## Value Types (header-only structs)

```
PriceBar     — one row of OHLCV data
Order        — a buy/sell request (action, symbol, shares)
Trade        — a completed transaction (includes realized P&L)
Position     — shares held + average purchase price  [inside Portfolio.h]
Metrics      — 12 computed performance metrics        [inside PerformanceAnalyzer.h]
```

---

## Simulation Sequence Diagram

```
main          Application    Config    CSVReader   MarketData
 │                │             │           │           │
 │  run()         │             │           │           │
 │───────────────►│             │           │           │
 │                │  load(cfg)  │           │           │
 │                │────────────►│           │           │
 │                │◄────────────│           │           │
 │                │             │  read()   │           │
 │                │─────────────┼──────────►│           │
 │                │             │      bars[]           │
 │                │─────────────┼───────────┼──────────►│
 │                │             │           │           │
 │                │  ┌──────────────── for each day i ─────────────────┐
 │                │  │                                                  │
 │                │  │  strategy.generate(data, i, portfolio)           │
 │                │  │  ◄─────────────────────────────────────         │
 │                │  │  optional<Order>                                 │
 │                │  │                                                  │
 │                │  │         ExecutionEngine    Portfolio             │
 │                │  │              │                 │                 │
 │                │  │  fill(order) │                 │                 │
 │                │  │─────────────►│                 │                 │
 │                │  │              │  buy() / sell() │                 │
 │                │  │              │────────────────►│                 │
 │                │  │              │◄────────────────│                 │
 │                │  │◄─────────────│                 │                 │
 │                │  │                                │                 │
 │                │  │  recordDailyEquity(date,close) │                 │
 │                │  │───────────────────────────────►│                 │
 │                │  └──────────────────────────────────────────────────┘
 │                │
 │                │  PerformanceAnalyzer       ReportGenerator
 │                │         │                        │
 │                │  analyze(portfolio)              │
 │                │─────────►│                        │
 │                │◄─────────│ Metrics                │
 │                │                                   │
 │                │  generate(portfolio,metrics,cfg)  │
 │                │──────────────────────────────────►│
 │                │                             writes 5 files
 │                │◄──────────────────────────────────│
 │◄───────────────│
 │  return 0
```

---

## Dependency Direction

Dependencies flow downward only. No component depends on the one above it.

```
Application
  └── Config, Logger, CSVReader, MarketData, Portfolio,
      ExecutionEngine, Strategy, PerformanceAnalyzer, ReportGenerator

Strategy     ──reads──► MarketData (const)
                         Portfolio  (const)
             ──returns──► Order

ExecutionEngine ──reads──► Order
                ──mutates──► Portfolio

PerformanceAnalyzer ──reads──► Portfolio (const)
                    ──returns──► Metrics

ReportGenerator ──reads──► Portfolio (const), Metrics, Config (const)
                ──writes──► 5 files
```

---

## Component Descriptions

| Component | Type | Description |
|---|---|---|
| `PriceBar` | struct | One day of OHLCV market data |
| `Order` | struct | A buy or sell request from a strategy |
| `Trade` | struct | A completed, recorded transaction |
| `Config` | class | Loads `key = value` config file; typed access |
| `Logger` | class (static) | Writes INFO/WARNING/ERROR to stdout/stderr |
| `CSVReader` | class (static) | Parses CSV → `vector<PriceBar>` |
| `MarketData` | class | Owns and provides indexed access to price history |
| `Portfolio` | class | Owns all mutable simulation state |
| `ExecutionEngine` | class | Fills Orders against Portfolio |
| `Strategy` | abstract class | Interface for all trading strategies |
| `BuyHoldStrategy` | class | Buy max shares on day 0, hold forever |
| `SMAStrategy` | class | Buy/sell on SMA crossover signals |
| `EMAStrategy` | class | Buy/sell on EMA crossover signals |
| `PerformanceAnalyzer` | class (static) | Computes 12 metrics from Portfolio |
| `ReportGenerator` | class (static) | Writes 5 output files |
| `Application` | class | Wires all components, drives simulation |

---

## Design Principles Applied

1. **Single responsibility** — each class has exactly one job.
2. **Dependency direction** — data flows downward; no upward references.
3. **Value semantics** — `PriceBar`, `Order`, `Trade` are plain structs with no methods.
4. **No raw owning pointers** — `unique_ptr<Strategy>` for the one polymorphic type.
5. **Prefer stack allocation** — `Portfolio`, `Config`, `ExecutionEngine` live on the stack in `Application::run()`.
6. **Stateless where possible** — `Logger`, `CSVReader`, `PerformanceAnalyzer`, `ReportGenerator` have no instance state.
7. **One justified use of polymorphism** — `Strategy` is the only abstract class; the three subclasses have genuinely different algorithms behind an identical interface.
