## Design notes (bar aggregation)
- **Streaming emission:** bars are emitted "one behind" — a bar is finalized only
  when the *next* trade proves its bucket is complete. The final bar requires an
  explicit `flush()`. This mirrors how live trading systems avoid lookahead bias.
- **Floor bucketing:** `bucket = (ts / interval) * interval` assigns each trade to
  its time bucket in O(1) with no floating-point drift.
- **No empty bars:** gaps in the feed don't fabricate bars; consumers can detect
  missing intervals from the `open_time_ns` sequence.
- **Out-of-order handling:** late trades are dropped and counted rather than
  silently corrupting an emitted bar — surfaced via `dropped_out_of_order()` as a
  data-quality metric.
- **VWAP** is accumulated as `Σ(price·qty)` per bucket and divided at finalization,
  avoiding a second pass over the data.