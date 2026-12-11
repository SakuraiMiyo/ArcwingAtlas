#include "session.hpp"

#include "flight/routing/dataset.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
constexpr auto usage = "Usage: flight [--data FILE | --empty | --hefei] [--batch] [--echo]\n";
}

int main(int argc, char** argv) try {
    flight::cli::Options options;
    bool empty = false, hefei = false;
    std::string path;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--batch")
            options.batch = true;
        else if (arg == "--echo")
            options.echo = true;
        else if (arg == "--empty" && path.empty() && !hefei)
            empty = true;
        else if (arg == "--hefei" && path.empty() && !empty)
            hefei = true;
        else if (arg == "--data" && i + 1 < argc && path.empty() && !empty && !hefei && *argv[i + 1])
            path = argv[++i];
        else if (arg == "--help") {
            std::cout << usage;
            return 0;
        } else {
            std::cerr << usage;
            return 2;
        }
    }

    flight::routing::Network graph;
    if (!path.empty()) {
        std::ifstream input(path);
        if (!input)
            throw std::runtime_error("cannot open " + path);
        graph = flight::routing::read_network(input);
    } else if (hefei) {
        graph = flight::routing::hefei_network();
    } else if (!empty) {
        graph = flight::routing::sample_network();
    }
    if (!options.batch) {
        std::cout << "FlightRouting | "
                  << (hefei ? "Hefei demo (simulated)" : empty ? "empty graph"
                      : path.empty() ? "fictional sample"
                                     : "file: " + path)
                  << " | " << graph.airports().size() << " airports | " << graph.flight_count()
                  << " flights | time = minutes in air\n";
    }
    if (hefei && !options.batch)
        std::cout << "HFE Hefei Xinqiao -> SYX Sanya Phoenix | CAN Guangzhou, SZX Shenzhen, "
                     "XMN Xiamen, PEK Beijing\nTry: plan HFE SYX 1 time\n";
    flight::cli::run(graph, options, std::cin, std::cout);
    return 0;
} catch (const std::exception& ex) {
    std::cerr << "flight: " << ex.what() << '\n';
    return 1;
}
