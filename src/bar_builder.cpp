#include "mdb/bar_builder.hpp"

#include <algorithm>

namespace mdb {

BarBuilder::BarBuilder(std::uint64_t interval_ns)
    : interval_ns_(interval_ns) {}

std::optional<Bar> BarBuilder::onTrade(const Trade& t) {
    const std::uint64_t bucket = (t.timestamp_ns / interval_ns_) * interval_ns_;

    if (!active_) {
        startBar(t);
        return std::nullopt;
    }

    const std::uint64_t current_bucket = current_.open_time_ns;

    if (bucket == current_bucket) {
        updateBar(t);
        return std::nullopt;
    }

    if (bucket < current_bucket) {
        // Out-of-order: cannot retroactively update a bar. Count and drop.
        ++dropped_out_of_order_;
        return std::nullopt;
    }

    // New bucket: emit the completed bar, then start a fresh one.
    Bar completed = finalizeBar();
    startBar(t);
    return completed;
}

std::optional<Bar> BarBuilder::flush() {
    if (!active_) return std::nullopt;
    return finalizeBar();
}

void BarBuilder::startBar(const Trade& t) {
    const std::uint64_t bucket = (t.timestamp_ns / interval_ns_) * interval_ns_;
    current_ = Bar{};
    current_.open_time_ns  = bucket;
    current_.close_time_ns = t.timestamp_ns;
    current_.open  = t.price;
    current_.high  = t.price;
    current_.low   = t.price;
    current_.close = t.price;
    current_.volume = t.quantity;
    current_.trade_count = 1;
    pv_sum_ = t.price * t.quantity;
    active_ = true;
}

void BarBuilder::updateBar(const Trade& t) {
    current_.close_time_ns = t.timestamp_ns;
    current_.high  = std::max(current_.high, t.price);
    current_.low   = std::min(current_.low, t.price);
    current_.close = t.price;
    current_.volume += t.quantity;
    current_.trade_count += 1;
    pv_sum_ += t.price * t.quantity;
}

Bar BarBuilder::finalizeBar() {
    Bar b = current_;
    b.vwap = (b.volume > 0.0) ? (pv_sum_ / b.volume) : b.close;
    active_ = false;
    pv_sum_ = 0.0;
    current_ = Bar{};
    return b;
}

} // namespace mdb