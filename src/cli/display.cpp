#include "display.hpp"

#include <ostream>
#include <unordered_map>
#include <vector>

namespace flight::cli {
namespace {
void show_leg(std::ostream& out, const routing::Flight& f) {
    out << f.id << ' ' << f.from << " -> " << f.to << "  " << f.km << " km  " << f.minutes
        << " min\n";
}
} // namespace

void help(std::ostream& out) {
    out << R"(guide                         step-by-step query (interactive)
list | adj | reset | help | quit
matrix time | matrix km       minimum direct weights, '-' means no edge
reach PEK SHA                 check directed reachability
plan PEK SHA 1 time           maximum transfers 0..8, metric time or km
via PEK SHA 2 time TNA        require this intermediate airport
recommend PEK SHA 1 km        best journey with at least one transfer
airport+ CAN | airport- CAN
flight+ F06 PEK CAN 1900 180 | flight- F06
bfs PEK SHA | trace PEK SHA 2 time
)";
}

void show_network(std::ostream& out, const routing::Network& graph, bool adjacency) {
    const auto codes = graph.airports();
    if (!adjacency) {
        for (const auto& code : codes)
            out << code << ' ';
        out << '\n';
    }
    for (const auto& code : codes) {
        if (adjacency)
            out << code << " :";
        for (const auto& id : graph.outgoing(code)) {
            const auto& f = graph.flight(id);
            if (adjacency)
                out << ' ' << id << "->" << f.to;
            else
                show_leg(out, f);
        }
        if (adjacency)
            out << '\n';
    }
}

void show_matrix(std::ostream& out, const routing::Network& graph, routing::Metric metric) {
    const auto codes = graph.airports();
    if (codes.size() > 24) {
        out << "Matrix display limited to 24 airports. Use adj.\n";
        return;
    }
    // 按需投影为矩阵。正权图可用 0 表示尚无边，平行边保留当前指标的最小值。
    std::unordered_map<std::string, std::size_t> index;
    std::vector weights(codes.size(), std::vector<int>(codes.size()));
    out << "FROM";
    for (std::size_t j = 0; j < codes.size(); ++j) {
        index.emplace(codes[j], j);
        out << '\t' << codes[j];
    }
    out << '\n';
    for (std::size_t i = 0; i < codes.size(); ++i) {
        for (const auto& id : graph.outgoing(codes[i])) {
            const auto& f = graph.flight(id);
            const int value = metric == routing::Metric::time ? f.minutes : f.km;
            int& cell = weights[i][index.at(f.to)];
            if (cell == 0 || value < cell)
                cell = value;
        }
        out << codes[i];
        for (std::size_t j = 0; j < codes.size(); ++j) {
            const int value = weights[i][j];
            out << '\t' << (i == j || value ? std::to_string(value) : "-");
        }
        out << '\n';
    }
}

void show_route(std::ostream& out, const routing::Result& result, bool batch) {
    if (auto error = std::get_if<routing::RouteError>(&result)) {
        out << "NO ROUTE\n";
        if (!batch && *error == routing::RouteError::unknown_airport)
            out << "Unknown airport. Check list.\n";
        if (!batch && *error == routing::RouteError::invalid_query)
            out << "Check the required stop and transfer limit.\n";
        return;
    }
    const auto& trip = std::get<routing::Itinerary>(result);
    for (const auto& f : trip.legs)
        show_leg(out, f);
    if (!batch && trip.transfers()) {
        out << "Transfer at:";
        for (std::size_t i = 0; i < trip.transfers(); ++i)
            out << ' ' << trip.legs[i].to;
        out << '\n';
    }
    out << "Total " << trip.km() << " km, " << trip.minutes() << " min, " << trip.transfers()
        << (!batch && trip.transfers() == 1 ? " stop\n" : " stops\n");
}
} // namespace flight::cli
