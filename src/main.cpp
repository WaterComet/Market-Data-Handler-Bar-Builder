#include "mdb/parser.hpp"
#include "mdb/bar_builder.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

void writeBarsCsv(const std::vector<mdb::Bar>& bars, std::ostream& out) {
    out << "open_time_ns,close_time_ns,open,high,low,close,volume,vwap,trade_count\n";
    out << std::fixed << std::setprecision(6);
    for (const auto& b : bars) {
        out << b.open_time_ns << ','
            << b.close_time_ns << ','
            << b.open << ',' << b.high << ',' << b.low << ',' << b.close << ','
            << b.volume << ',' << b.vwap << ',' << b.trade_count << '\n';
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0]
                  << " <trades.csv> [bar_interval_ms] [out_bars.csv]\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "Failed to open " << argv[1] << "\n";
        return 1;
    }

    std::uint64_t interval_ms = 1000;                 // default: 1s bars
    if (argc >= 3) interval_ms = std::stoull(argv[2]);
    const std::uint64_t interval_ns = interval_ms * 1'000'000ULL;

    mdb::BarBuilder builder(interval_ns);
    std::vector<mdb::Bar> bars;

    std::size_t parsed = mdb::CsvTradeParser::parseStream(in, [&](const mdb::Trade& t) {
        if (auto b = builder.onTrade(t)) bars.push_back(*b);
    });
    if (auto b = builder.flush()) bars.push_back(*b);

    std::cout << "Parsed " << parsed << " trades -> " << bars.size()
              << " bars (" << interval_ms << " ms interval)\n";
    if (builder.dropped_out_of_order() > 0) {
        std::cout << "Dropped " << builder.dropped_out_of_order()
                  << " out-of-order trades\n";
    }

    if (argc >= 4) {
        std::ofstream out(argv[3]);
        if (!out) {
            std::cerr << "Failed to open output " << argv[3] << "\n";
            return 1;
        }
        writeBarsCsv(bars, out);
        std::cout << "Wrote bars to " << argv[3] << "\n";
    } else {
        writeBarsCsv(bars, std::cout);
    }
    return 0;
}