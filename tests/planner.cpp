#include "flight/routing/planner.hpp"
#include "check.hpp"

#include <limits>

using namespace flight::routing;

int main() {
    Network g;
    for (auto code : {"PEK", "TNA", "NKG", "SHA"})
        check(g.add_airport(code));
    check(g.add_flight({"F01", "PEK", "TNA", 400, 40}));
    check(g.add_flight({"F02", "TNA", "NKG", 600, 40}));
    check(g.add_flight({"F03", "PEK", "NKG", 900, 100}));
    check(g.add_flight({"F04", "NKG", "SHA", 300, 50}));
    check(g.add_flight({"F05", "PEK", "SHA", 1100, 180}));

    auto route = [&](const Query& q) {
        auto result = plan(g, q);
        check(std::holds_alternative<Itinerary>(result));
        return std::get<Itinerary>(result);
    };
    auto error = [&](const Query& q) { return std::get<RouteError>(plan(g, q)); };
    check(route({"PEK", "SHA", 0}).minutes() == 180);
    check(route({"PEK", "SHA", 1}).minutes() == 150);
    check(route({"PEK", "SHA", 2}).minutes() == 130);
    check(route({"PEK", "SHA", 8, Metric::distance}).km() == 1100);
    auto recommended = route({"PEK", "SHA", 1, Metric::distance, Mode::recommend});
    check(recommended.km() == 1200 && recommended.legs.front().to == "NKG");
    check(error({"PEK", "SHA", 0, Metric::time, Mode::recommend}) == RouteError::no_route);
    check(error({"PEK", "SHA", 1, Metric::time, Mode::via, "TNA"}) == RouteError::no_route);
    auto via = route({"PEK", "SHA", 2, Metric::time, Mode::via, "TNA"});
    check(via.minutes() == 130 && via.transfers() == 2 && via.legs[1].id == "F02");
    check(error({"PEK", "SHA", 2, Metric::time, Mode::via, "PEK"}) == RouteError::invalid_query);
    check(error({"PEK", "SHA", 2, Metric::time, Mode::via, "XXX"}) == RouteError::unknown_airport);
    check(error({"PEK", "XXX", 2}) == RouteError::unknown_airport);
    check(error({"PEK", "SHA", -1}) == RouteError::invalid_query);
    check(error({"PEK", "SHA", 9}) == RouteError::invalid_query);
    check(route({"PEK", "PEK", 0}).legs.empty());
    check(error({"PEK", "PEK", 1, Metric::time, Mode::recommend}) == RouteError::no_route);
    check(g.add_flight({"ZZ", "PEK", "SHA", 2000, 130}));
    check(g.add_flight({"AA", "PEK", "SHA", 1900, 130}));
    auto tied = route({"PEK", "SHA", 2});
    check(tied.transfers() == 0 && tied.legs.front().id == "AA");
    const auto big = std::numeric_limits<int>::max();
    check(g.add_flight({"X", "SHA", "NKG", big, big}));
    check(g.add_flight({"Y", "NKG", "PEK", big, big}));
    check(route({"SHA", "PEK", 1}).minutes() == 2LL * big);
    // Earlier via result owns its legs even after a later edit removes NKG.
    check(g.remove_airport("NKG"));
    check(via.minutes() == 130 && via.legs.size() == 3);
}
