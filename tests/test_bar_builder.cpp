#include <gtest/gtest.h>
#include "mdb/bar_builder.hpp"
#include "mdb/types.hpp"

using mdb::BarBuilder;
using mdb::Trade;
using mdb::Side;

namespace {
Trade makeTrade(std::uint64_t ts, double price, double qty) {
    Trade t;
    t.timestamp_ns = ts;
    t.price = price;
    t.quantity = qty;
    t.side = Side::Buy;
    return t;
}
constexpr std::uint64_t ONE_S = 1'000'000'000ULL;
} // namespace

TEST(BarBuilderTest, SingleTradeProducesBarOnFlush) {
    BarBuilder b(ONE_S);
    EXPECT_FALSE(b.onTrade(makeTrade(1 * ONE_S, 100.0, 1.0)).has_value());
    auto bar = b.flush();
    ASSERT_TRUE(bar.has_value());
    EXPECT_DOUBLE_EQ(bar->open, 100.0);
    EXPECT_DOUBLE_EQ(bar->close, 100.0);
    EXPECT_DOUBLE_EQ(bar->volume, 1.0);
    EXPECT_EQ(bar->trade_count, 1ULL);
}

TEST(BarBuilderTest, AggregatesOhlcvWithinOneBar) {
    BarBuilder b(ONE_S);
    b.onTrade(makeTrade(1 * ONE_S, 100.0, 1.0));
    b.onTrade(makeTrade(1 * ONE_S + 200'000'000, 105.0, 2.0));
    b.onTrade(makeTrade(1 * ONE_S + 500'000'000, 95.0, 1.0));
    b.onTrade(makeTrade(1 * ONE_S + 900'000'000, 102.0, 4.0));
    auto bar = b.flush();
    ASSERT_TRUE(bar.has_value());
    EXPECT_DOUBLE_EQ(bar->open, 100.0);
    EXPECT_DOUBLE_EQ(bar->high, 105.0);
    EXPECT_DOUBLE_EQ(bar->low, 95.0);
    EXPECT_DOUBLE_EQ(bar->close, 102.0);
    EXPECT_DOUBLE_EQ(bar->volume, 8.0);
    EXPECT_EQ(bar->trade_count, 4ULL);
}

TEST(BarBuilderTest, EmitsBarWhenBucketChanges) {
    BarBuilder b(ONE_S);
    b.onTrade(makeTrade(1 * ONE_S, 100.0, 1.0));
    b.onTrade(makeTrade(1 * ONE_S + 500'000'000, 101.0, 1.0));
    auto emitted = b.onTrade(makeTrade(2 * ONE_S + 100'000'000, 102.0, 1.0));
    ASSERT_TRUE(emitted.has_value());
    EXPECT_EQ(emitted->open_time_ns, 1 * ONE_S);
    EXPECT_DOUBLE_EQ(emitted->close, 101.0);
    EXPECT_EQ(emitted->trade_count, 2ULL);
}

TEST(BarBuilderTest, ComputesVwap) {
    BarBuilder b(ONE_S);
    // vwap = (100*1 + 110*3)/(1+3) = 430/4 = 107.5
    b.onTrade(makeTrade(1 * ONE_S, 100.0, 1.0));
    b.onTrade(makeTrade(1 * ONE_S + 500'000'000, 110.0, 3.0));
    auto bar = b.flush();
    ASSERT_TRUE(bar.has_value());
    EXPECT_DOUBLE_EQ(bar->vwap, 107.5);
}

TEST(BarBuilderTest, BucketAlignmentFloorsTimestamp) {
    BarBuilder b(ONE_S);
    b.onTrade(makeTrade(1 * ONE_S + 700'000'000, 50.0, 1.0));
    auto bar = b.flush();
    ASSERT_TRUE(bar.has_value());
    EXPECT_EQ(bar->open_time_ns, 1 * ONE_S);
}

TEST(BarBuilderTest, GapDoesNotCreateEmptyBars) {
    BarBuilder b(ONE_S);
    b.onTrade(makeTrade(1 * ONE_S, 100.0, 1.0));
    auto emitted = b.onTrade(makeTrade(9 * ONE_S, 200.0, 1.0));
    ASSERT_TRUE(emitted.has_value());
    EXPECT_EQ(emitted->open_time_ns, 1 * ONE_S);
    auto last = b.flush();
    ASSERT_TRUE(last.has_value());
    EXPECT_EQ(last->open_time_ns, 9 * ONE_S);
}

TEST(BarBuilderTest, OutOfOrderTradeIsDroppedAndCounted) {
    BarBuilder b(ONE_S);
    b.onTrade(makeTrade(2 * ONE_S, 100.0, 1.0));
    auto emitted = b.onTrade(makeTrade(1 * ONE_S, 99.0, 1.0));  // earlier bucket
    EXPECT_FALSE(emitted.has_value());
    EXPECT_EQ(b.dropped_out_of_order(), 1ULL);
    auto bar = b.flush();
    ASSERT_TRUE(bar.has_value());
    EXPECT_EQ(bar->trade_count, 1ULL);
}

TEST(BarBuilderTest, FlushWithNoTradesReturnsNullopt) {
    BarBuilder b(ONE_S);
    EXPECT_FALSE(b.flush().has_value());
}