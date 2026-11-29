#pragma once
#include "types.hpp"
#include <cstdint>
#include <optional>

namespace mdb {

// Aggregates a stream of Trades into time-bucketed OHLCV bars with VWAP.
//
// Bucketing: a trade with timestamp t belongs to the bar whose open time is
//   (t / interval) * interval   (floor to the bucket boundary).
//
// Emission: a bar is emitted when a trade arrives in a *later* bucket, or when
// flush() is called at end of feed. Only buckets containing >= 1 trade produce
// a bar (gaps do not create empty bars).
//
// Ordering: assumes non-decreasing timestamps (true for a single-instrument
// feed). Out-of-order trades are dropped and counted, since an emitted bar
// cannot be retroactively updated.
class BarBuilder {
public:
    explicit BarBuilder(std::uint64_t interval_ns);

    // Feed one trade. Returns the just-completed bar if this trade started a
    // new bucket, otherwise nullopt.
    std::optional<Bar> onTrade(const Trade& t);

    // Emit the final in-progress bar (call once at end of feed).
    std::optional<Bar> flush();

    std::uint64_t interval_ns() const { return interval_ns_; }

    // Number of trades dropped because they arrived out of order.
    std::uint64_t dropped_out_of_order() const { return dropped_out_of_order_; }

private:
    void startBar(const Trade& t);
    void updateBar(const Trade& t);
    Bar  finalizeBar();

    std::uint64_t interval_ns_;
    Bar  current_;
    bool active_ = false;
    double pv_sum_ = 0.0;              // sum(price*qty) for VWAP in current bar
    std::uint64_t dropped_out_of_order_ = 0;
};

} // namespace mdb