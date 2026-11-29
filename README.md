# Market Data Bar Builder

A high-performance C++ engine that ingests raw market data (time & sales) and
computes the derived analytics — OHLCV bars and VWAP — that trading and research
systems consume.

Built to mirror the real-world problem of turning raw, streaming market data
into the normalized, validated derived datasets quant researchers rely on.

## Why

Quant research is only as good as the data underneath it. This project tackles
the core of that pipeline: taking a raw trade feed, validating it, and
aggregating it into the time-bucketed bars that strategies are built on.

## Architecture

```
Raw Trade Feed (CSV)
        │
        ▼
┌────────────────┐
│ CsvTradeParser │   allocation-free parsing (std::from_chars)
└────────────────┘
        │  stream of Trade
        ▼
┌────────────────┐
│   BarBuilder   │   time-bucketed OHLCV + VWAP  (Phase 2)
└────────────────┘
        │  stream of Bar
        ▼
┌────────────────┐
│   Analysis     │   Python / plotting bridge    (Phase 4)
└────────────────┘
```

## Status
✅ Phase 1 — Project scaffold, trade data model, CSV feed parser, unit tests
✅ Phase 2 — Time-based OHLCV bar aggregation + VWAP
🚧 Phase 3 — Limit Order Book (add/cancel/modify), best bid/ask, mid-price
⬜ Phase 4 — Real exchange data, benchmarking, Python analysis bridge

## Run

## Data format

CSV with header `timestamp_ns,price,quantity,side`:

```
timestamp_ns,price,quantity,side
1700000000000000000,45000.5,0.10,B
1700000000050000000,45001.0,0.25,S
```

Malformed rows (and the header) are skipped rather than throwing — a real feed
handler must stay up through dirty data and surface the skip count as a metric.

## Build

Requires C++20, CMake 3.16+, and GCC 11+ / Clang 14+.

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
```

## Run

```bash
./mdb_ingest ../data/sample_trades.csv
```

## Test

Uses GoogleTest (fetched automatically via CMake).

```bash
cd build
ctest --output-on-failure
```

## Design notes

- **`std::from_chars`** for numeric parsing: zero allocation, no exceptions,
  locale-independent — the fast path matters in feed handlers.
- **Nanosecond timestamps as `uint64_t`**: avoids `chrono` overhead in the hot
  path while keeping epoch-ns precision.
- **`std::optional<Trade>`** for malformed-row handling: parse failures are a
  normal, expected part of ingesting real data, not an exceptional condition.
- **Tests for the failure paths**, not just the happy path — in a data pipeline,
  correctly *rejecting* bad data is as important as accepting good data.

## License

MIT