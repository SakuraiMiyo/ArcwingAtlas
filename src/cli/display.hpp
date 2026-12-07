#pragma once

#include "flight/routing/planner.hpp"

#include <iosfwd>

namespace flight::cli {
void help(std::ostream& out);
void show_matrix(std::ostream& out, const routing::Network& graph, routing::Metric metric);
void show_network(std::ostream& out, const routing::Network& graph, bool adjacency);
void show_route(std::ostream& out, const routing::Result& result, bool batch);
} // namespace flight::cli
