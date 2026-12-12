#pragma once

#include "flight/routing/network.hpp"

#include <cstdint>
#include <functional>
#include <variant>

namespace flight::routing {

inline constexpr int max_transfers = 8;
enum class Metric { time, distance };
enum class Mode { best, via, recommend };
enum class RouteError { invalid_query, unknown_airport, no_route };

struct Query {
    std::string from;
    std::string to;
    int transfers{};
    Metric metric{Metric::time};
    Mode mode{Mode::best};
    std::string via{};
};

// Results own their legs so later edits do not invalidate an itinerary already returned.
struct Itinerary {
    std::vector<Flight> legs;
    [[nodiscard]] std::int64_t km() const noexcept;
    [[nodiscard]] std::int64_t minutes() const noexcept;
    [[nodiscard]] std::size_t transfers() const noexcept;
};
using Result = std::variant<Itinerary, RouteError>;

// Optional, synchronous observers keep teaching output out of the algorithm.
using RelaxObserver = std::function<void(int layer, const Flight&, std::int64_t cost, bool met)>;

[[nodiscard]] Result plan(const Network& graph, const Query& query,
                          const RelaxObserver& observe = {}, const EdgeFilter& allow = {});

} // namespace flight::routing
