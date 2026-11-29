#include <gtest/gtest.h>
#include "mdb/parser.hpp"

using mdb::CsvTradeParser;
using mdb::Side;

TEST(ParserTest, ParsesValidBuyTrade) {
    auto t = CsvTradeParser::parseLine("1700000000000000000,45000.5,0.10,B");
    ASSERT_TRUE(t.has_value());
    EXPECT_EQ(t->timestamp_ns, 1700000000000000000ULL);
    EXPECT_DOUBLE_EQ(t->price, 45000.5);
    EXPECT_DOUBLE_EQ(t->quantity, 0.10);
    EXPECT_EQ(t->side, Side::Buy);
}

TEST(ParserTest, ParsesValidSellTrade) {
    auto t = CsvTradeParser::parseLine("1700000000000000001,45001.0,2.5,S");
    ASSERT_TRUE(t.has_value());
    EXPECT_EQ(t->side, Side::Sell);
}

TEST(ParserTest, RejectsMalformedPrice) {
    EXPECT_FALSE(CsvTradeParser::parseLine("1700000000000000000,abc,0.10,B").has_value());
}

TEST(ParserTest, RejectsUnknownSide) {
    EXPECT_FALSE(CsvTradeParser::parseLine("1700000000000000000,45000.5,0.10,X").has_value());
}

TEST(ParserTest, RejectsTooFewFields) {
    EXPECT_FALSE(CsvTradeParser::parseLine("1700000000000000000,45000.5").has_value());
}

TEST(ParserTest, RejectsTooManyFields) {
    EXPECT_FALSE(CsvTradeParser::parseLine("1700000000000000000,45000.5,0.10,B,extra").has_value());
}

TEST(ParserTest, RejectsEmptyLine) {
    EXPECT_FALSE(CsvTradeParser::parseLine("").has_value());
}