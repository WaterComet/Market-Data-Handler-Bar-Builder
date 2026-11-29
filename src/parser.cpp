#include "mdb/parser.hpp"

#include <charconv>
#include <string_view>

namespace mdb {

namespace {

// Zero-allocation numeric parsing (fast path; no exceptions, no locale).
bool parseUint64(std::string_view sv, std::uint64_t& out) {
    auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
    return ec == std::errc{} && ptr == sv.data() + sv.size();
}

bool parseDouble(std::string_view sv, double& out) {
    auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
    return ec == std::errc{} && ptr == sv.data() + sv.size();
}

} // namespace

std::optional<Trade> CsvTradeParser::parseLine(const std::string& line) {
    std::string_view sv = line;
    if (!sv.empty() && sv.back() == '\r') sv.remove_suffix(1);  // CRLF safety
    if (sv.empty()) return std::nullopt;

    std::string_view fields[4];
    std::size_t n = 0;
    std::size_t start = 0;

    for (std::size_t i = 0; i <= sv.size(); ++i) {
        if (i == sv.size() || sv[i] == ',') {
            if (n >= 4) return std::nullopt;          // more than 4 columns
            fields[n++] = sv.substr(start, i - start);
            start = i + 1;
        }
    }

    if (n != 4) return std::nullopt;                  // fewer than 4 columns

    Trade t;
    if (!parseUint64(fields[0], t.timestamp_ns)) return std::nullopt;
    if (!parseDouble(fields[1], t.price))        return std::nullopt;
    if (!parseDouble(fields[2], t.quantity))     return std::nullopt;

    if      (fields[3] == "B") t.side = Side::Buy;
    else if (fields[3] == "S") t.side = Side::Sell;
    else return std::nullopt;

    return t;
}

} // namespace mdb