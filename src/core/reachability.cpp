#include "flight/routing/reachability.hpp"

#include <queue>
#include <unordered_set>

namespace flight::routing {

bool reachable(const Network& graph, const std::string& from, const std::string& to,
               const VisitObserver& observe, const EdgeFilter& allow) {
    if (!graph.contains(from) || !graph.contains(to))
        return false;

    std::queue<std::string> pending;
    std::unordered_set<std::string> seen{from};
    pending.push(from);
    while (!pending.empty()) {
        const auto here = pending.front();
        pending.pop();
        if (observe)
            observe(Visit::pop, here, {});
        if (here == to)
            return true;
        for (const auto& id : graph.outgoing(here)) {
            const auto& edge = graph.flight(id);
            if (allow && !allow(edge))
                continue;
            const auto& next = edge.to;
            // 在入队时标记，遇到环或平行边也只访问一次。
            const bool first = seen.insert(next).second;
            if (first)
                pending.push(next);
            if (observe)
                observe(first ? Visit::push : Visit::seen, next, id);
        }
    }
    return false;
}
} // namespace flight::routing
