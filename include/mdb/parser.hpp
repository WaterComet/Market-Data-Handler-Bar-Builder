#pragma once
#include "types.hpp"
#include <cstddef>
#include <istream>
#include <optional>
#include <string>

namespace mdb {

// Parses a CSV trade feed with header: timestamp_ns,price,quantity,side
class CsvTradeParser {
public:
    // Parse one CSV line into a Trade. Returns nullopt on malformed input.
    static std::optional<Trade> parseLine(const std::string& line);

    // Parse a full CSV stream, invoking onTrade for each valid row.
    // Malformed lines (including the header) are skipped.
    // Returns the number of trades successfully parsed.
    template <typename Fn>
    static std::size_t parseStream(std::istream& in, Fn&& onTrade) {
        std::string line;
        std::size_t parsed = 0;
        while (std::getline(in, line)) {
            if (auto t = parseLine(line)) {
                onTrade(*t);
                ++parsed;
            }
            // Skipped lines: a production feed handler would count
            // these and surface them as a data-quality metric.
        }
        return parsed;
    }
};

} // namespace mdb