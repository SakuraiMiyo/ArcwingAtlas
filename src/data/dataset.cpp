#include "flight/routing/dataset.hpp"

#include "../support/integer.hpp"
#include "demo.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace flight::routing {
Network read_network(std::istream& input) {
    Network result;
    std::size_t number = 0;
    std::string line;
    while (std::getline(input, line)) {
        ++number;
        if (number == 1 && line.starts_with("\xEF\xBB\xBF"))
            line.erase(0, 3);
        std::istringstream row(line);
        Flight f;
        if (!(row >> f.id) || f.id.starts_with('#'))
            continue;
        const auto fail = [number](const char* problem) {
            return std::runtime_error("line " + std::to_string(number) + ": " + problem);
        };
        std::string km, minutes, extra;
        if (f.id == "@airport") {
            std::string code;
            if (!(row >> code) || row >> extra || !result.add_airport(code))
                throw fail("invalid or duplicate airport");
            continue;
        }
        if (!(row >> f.from >> f.to >> km >> minutes) || row >> extra ||
            !detail::parse_int(km, f.km) || !detail::parse_int(minutes, f.minutes))
            throw fail("expected id, from, to, integer km and integer minutes");
        for (const auto& code : {f.from, f.to}) {
            if (!result.contains(code) && !result.add_airport(code))
                throw fail("invalid airport code");
        }
        if (f.from == f.to)
            throw fail("origin and destination must differ");
        if (f.km <= 0 || f.minutes <= 0)
            throw fail("km and minutes must be positive");
        if (!result.add_flight(std::move(f)))
            throw fail("duplicate or invalid flight id");
    }
    if (input.bad() || !input.eof())
        throw std::runtime_error("network read failed");
    if (result.airports().empty())
        throw std::runtime_error("network has no airports");
    return result;
}

Network hefei_network() {
    std::istringstream rows(detail::hefei);
    return read_network(rows);
}

Network sample_network() {
    std::istringstream rows(detail::sample);
    return read_network(rows);
}
} // namespace flight::routing
