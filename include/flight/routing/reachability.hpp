#pragma once

#include "flight/routing/network.hpp"

#include <functional>

namespace flight::routing {

enum class Visit { pop, push, seen };
using VisitObserver =
    std::function<void(Visit, const std::string& airport, const std::string& edge)>;

[[nodiscard]] bool reachable(const Network& graph, const std::string& from, const std::string& to,
                             const VisitObserver& observe = {}, const EdgeFilter& allow = {});

} // namespace flight::routing
