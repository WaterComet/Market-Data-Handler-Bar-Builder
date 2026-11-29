#pragma once
#include <cstdint>

namespace mdb {

enum class Side { Buy, Sell };

struct Trade {
    std::uint64_t timestamp_ns = 0;
    double price    = 0.0;
    double quantity = 0.0;
    Side   side     = Side::Buy;
};

struct Bar {
    std::uint64_t open_time_ns  = 0;
    std::uint64_t close_time_ns = 0;
    double open   = 0.0;
    double high   = 0.0;
    double low    = 0.0;
    double close  = 0.0;
    double volume = 0.0;
    double vwap   = 0.0;       // volume-weighted average price
    std::uint64_t trade_count = 0;
};

} // namespace mdb