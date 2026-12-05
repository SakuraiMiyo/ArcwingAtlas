#include "check.hpp"
#include "flight/routing/network.hpp"

using namespace flight::routing;

int main() {
    Network g;
    for (const auto* code : {"", "peK", "AB", "ABCD", "A-B"})
        check(!g.add_airport(code));
    for (const auto* code : {"PEK", "SHA", "TNA", "CAN"})
        check(g.add_airport(code));
    check(!g.add_airport("PEK"));
    check(!g.add_flight({"F", "PEK", "XXX", 50, 3}));
    check(!g.add_flight({"F", "PEK", "PEK", 50, 3}));
    check(!g.add_flight({"", "PEK", "TNA", 50, 3}));
    check(!g.add_flight({"bad id", "PEK", "TNA", 50, 3}));
    check(!g.add_flight({"F", "PEK", "TNA", 0, 3}));
    check(!g.add_flight({"F", "PEK", "TNA", 50, -3}));
    check(g.add_flight({"F", "PEK", "TNA", 50, 3}));
    check(!g.add_flight({"F", "TNA", "CAN", 50, 3}));
    check(g.add_flight({"G", "PEK", "TNA", 60, 4}));
    check(g.add_flight({"H", "TNA", "SHA", 80, 6}));
    check(g.add_flight({"I", "TNA", "PEK", 10, 2}));
    check(g.flight_count() == 4 && g.outgoing("PEK").size() == 2);
    check(g.remove_flight("G") && !g.remove_flight("G"));
    check(g.outgoing("PEK").size() == 1);
    check(g.remove_airport("TNA") && !g.remove_airport("TNA"));
    check(g.flight_count() == 0 && g.outgoing("PEK").empty());
}
