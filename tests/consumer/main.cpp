#include <flight/routing/dataset.hpp>
#include <flight/routing/planner.hpp>
#include <flight/routing/reachability.hpp>

int main() {
    using namespace flight::routing;
    const auto network = sample_network();
    if (!reachable(network, "PEK", "SHA"))
        return 1;
    const auto result = plan(network, {"PEK", "SHA", 1});
    const auto* trip = std::get_if<Itinerary>(&result);
    return trip && trip->minutes() == 150 ? 0 : 1;
}
