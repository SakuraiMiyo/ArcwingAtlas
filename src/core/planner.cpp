#include "flight/routing/planner.hpp"

#include <algorithm>
#include <array>
#include <unordered_map>

namespace flight::routing {
namespace {
// 上一站由 last->from 确定。查询期间图只读，指针不离开本次调用。
struct Record {
    std::int64_t cost{};
    const Flight* last{};
    bool previous_met{};
};
using Layer = std::array<std::unordered_map<std::string, Record>, 2>;

bool valid(const Query& q) {
    if (q.transfers < 0 || q.transfers > max_transfers ||
        (q.metric != Metric::time && q.metric != Metric::distance))
        return false;
    switch (q.mode) {
    case Mode::via:
        return !q.via.empty() && q.via != q.from && q.via != q.to;
    case Mode::best:
    case Mode::recommend:
        return q.via.empty();
    }
    return false;
}

Itinerary reconstruct(const std::vector<Layer>& layers, int depth, std::string at) {
    Itinerary answer;
    answer.legs.reserve(depth);
    bool met = true;
    for (int k = depth; k > 0; --k) {
        const auto& record = layers[k][met].at(at);
        answer.legs.push_back(*record.last);
        at = record.last->from;
        met = record.previous_met;
    }
    std::ranges::reverse(answer.legs);
    return answer;
}
} // namespace

Result plan(const Network& graph, const Query& q, const RelaxObserver& observe,
            const EdgeFilter& allow) {
    if (!valid(q))
        return RouteError::invalid_query;
    if (!graph.contains(q.from) || !graph.contains(q.to) ||
        (q.mode == Mode::via && !graph.contains(q.via)))
        return RouteError::unknown_airport;
    if (q.from == q.to) {
        if (q.mode == Mode::best)
            return Itinerary{};
        return RouteError::no_route;
    }

    const int limit = q.transfers + 1;
    const int minimum = q.mode == Mode::recommend ? 2 : 1;
    std::vector<Layer> layers(limit + 1);
    layers[0][q.mode != Mode::via].emplace(q.from, Record{});
    int best = 0;

    // D[k][met][airport] 表示恰好飞 k 段。只读上一层，防止一轮内多飞。
    for (int k = 1; k <= limit; ++k) {
        for (bool met : {false, true}) {
            for (const auto& [at, prefix] : layers[k - 1][met]) {
                if (at == q.to)
                    continue;
                for (const auto& id : graph.outgoing(at)) {
                    const auto& f = graph.flight(id);
                    if (f.to == q.from || (allow && !allow(f)))
                        continue;
                    const auto cost = prefix.cost + (q.metric == Metric::time ? f.minutes : f.km);
                    const bool next_met = met || f.to == q.via;
                    auto& dest = layers[k][next_met];
                    auto prior = dest.find(f.to);
                    // 同层同价按末段编号决胜，结果不依赖哈希遍历顺序。
                    if (prior != dest.end() &&
                        (prior->second.cost < cost ||
                         (prior->second.cost == cost && prior->second.last->id <= id)))
                        continue;
                    dest.insert_or_assign(f.to, Record{cost, &f, met});
                    if (observe)
                        observe(k, f, cost, next_met);
                }
            }
        }
        if (layers[k][0].empty() && layers[k][1].empty())
            break;
        if (k < minimum || !layers[k][true].contains(q.to))
            continue;
        // 跨层严格更优才替换，所以同价优先少中转。
        if (!best || layers[k][true].at(q.to).cost < layers[best][true].at(q.to).cost)
            best = k;
    }
    if (!best)
        return RouteError::no_route;
    return reconstruct(layers, best, q.to);
}

std::int64_t Itinerary::km() const noexcept {
    std::int64_t sum = 0;
    for (const auto& leg : legs)
        sum += leg.km;
    return sum;
}
std::int64_t Itinerary::minutes() const noexcept {
    std::int64_t sum = 0;
    for (const auto& leg : legs)
        sum += leg.minutes;
    return sum;
}
std::size_t Itinerary::transfers() const noexcept { return legs.empty() ? 0 : legs.size() - 1; }

} // namespace flight::routing
