#include "flight/routing/geodesy.hpp"
#include "check.hpp"
#include "flight/routing/planner.hpp"
#include "flight/routing/reachability.hpp"
#include <cmath>

int main() {
    using namespace flight::geo;
    using namespace flight::routing;
    check(std::abs(distance({0, 179}, {0, -179}) - 222.39) < 0.1);
    check(std::abs(interpolate({0, 179}, {0, -179}, 0.5).lon) > 179.9);
    check(std::isfinite(interpolate({0, 0}, {0, 180}, 0.5).lat));
    check(distance({10, 10}, {10, 10}) < 0.001);
    const auto ocean = evaluate({0, 0}, {0, 20}, "AAA", "BBB", {});
    const auto island = evaluate({0, 0}, {0, 20}, "AAA", "BBB", {{"CCC", unit({0, 10})}});
    check(ocean.upper_minutes > 90 && ocean.upper_minutes < 95);
    check(island.peak_minutes < 50 && island.upper_minutes < 55);
    Network g;
    for (auto s : {"AAA", "BBB", "CCC"})
        check(g.add_airport(s));
    check(g.add_flight({"1", "AAA", "BBB", 2200, 180}));
    check(g.add_flight({"2", "AAA", "CCC", 1200, 100}));
    check(g.add_flight({"3", "CCC", "BBB", 1300, 110}));
    EdgeFilter allow = [](const Flight& f) { return f.km < 2000; };
    check(reachable(g, "AAA", "BBB", {}, allow));
    check(std::get<Itinerary>(plan(g, {"AAA", "BBB", 1}, {}, allow)).minutes() == 210);
    check(std::get<RouteError>(plan(g, {"AAA", "BBB", 0}, {}, allow)) == RouteError::no_route);
    check(g.remove_airport("CCC") && !reachable(g, "AAA", "BBB", {}, allow));
}
