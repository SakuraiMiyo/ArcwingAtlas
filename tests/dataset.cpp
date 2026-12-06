#include "flight/routing/dataset.hpp"
#include "check.hpp"
#include "flight/routing/reachability.hpp"

#include <sstream>
#include <stdexcept>

using namespace flight::routing;

namespace {
void reject(const std::string& input, const std::string& expected) {
    std::istringstream rows(input);
    try {
        (void)read_network(rows);
        check(false);
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).find(expected) != std::string::npos);
    }
}
} // namespace

int main() {
    auto demo = sample_network();
    check(demo.airports().size() == 4 && demo.flight_count() == 5);
    check(demo.flight("F04").minutes == 50 && reachable(demo, "PEK", "SHA"));

    std::istringstream input(
        "\xEF\xBB\xBF# header\r\n@airport CAN\r\n\nF1\tPEK\tSHA\t1000\t180\r\n");
    auto graph = read_network(input);
    check(graph.contains("CAN") && graph.outgoing("CAN").empty());
    check(graph.airports().size() == 3 && graph.flight_count() == 1);
    check(reachable(graph, "PEK", "SHA") && !reachable(graph, "CAN", "SHA"));
    reject("# nothing\n", "no airports");
    reject("F1 PEK SHA 10 3\nF1 NKG SHA 1000 90", "line 2: duplicate or invalid flight id");
    reject("F2 PEK SHA 10\nF3 SHA PEK 20 30", "line 1:");
    reject("F1 PEK SHA 10+3", "line 1:");
    reject("F1 PEK SHA 1 1 extra", "line 1:");
    reject("F2 PEK PEK 1 1", "line 1: origin and destination must differ");
    reject("F2 PEK SHA 0 1", "line 1: km and minutes must be positive");
    reject("F2 PEK SHA 1 -2", "line 1: km and minutes must be positive");
    reject("F2 PEK SHA 1 2147483648", "line 1:");
    reject("@airport XYZ\n@airport XYZ", "line 2:");
    reject("@airport 000", "line 1:");
}
