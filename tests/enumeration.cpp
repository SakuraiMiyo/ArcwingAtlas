#include "check.hpp"
#include "flight/routing/planner.hpp"

#include <array>
#include <optional>
#include <random>
#include <utility>

using namespace flight::routing;
namespace {
using Score = std::pair<std::int64_t, int>;

// 独立穷举小图。逐条检查完整行程，不合并前缀，也不使用被测邻接索引。
void enumerate(const std::vector<Flight>& edges, const Query& q, const std::string& current,
               Score score, bool visited, std::optional<Score>& best) {
    if (current == q.to) {
        if ((q.mode == Mode::via && !visited) || (q.mode == Mode::recommend && score.second < 2))
            return;
        if (!best || score < *best)
            best = score;
        return;
    }
    if (score.second == q.transfers + 1)
        return;
    for (const auto& f : edges) {
        if (f.from != current || f.to == q.from)
            continue;
        const int weight = q.metric == Metric::time ? f.minutes : f.km;
        enumerate(edges, q, f.to, {score.first + weight, score.second + 1},
                  visited || f.to == q.via, best);
    }
}

void compare(const Network& g, const std::vector<Flight>& edges, const Query& q) {
    std::optional<Score> best;
    enumerate(edges, q, q.from, {0, 0}, false, best);
    auto result = plan(g, q);
    if (!best) {
        check(std::get<RouteError>(result) == RouteError::no_route);
        return;
    }
    const auto& path = std::get<Itinerary>(result);
    check(path.legs.size() == static_cast<std::size_t>(best->second));
    check((q.metric == Metric::time ? path.minutes() : path.km()) == best->first);
    auto at = q.from;
    bool visited = false;
    for (const auto& f : path.legs) {
        check(at == f.from && at != q.to && f.to != q.from);
        const auto& stored = g.flight(f.id);
        check(stored.from == f.from && stored.to == f.to && stored.km == f.km &&
              stored.minutes == f.minutes);
        at = f.to;
        visited |= at == q.via;
    }
    check(at == q.to && (q.mode != Mode::via || visited));
}
} // namespace

int main() {
    std::mt19937 random(20261217);
    constexpr std::array codes{"PEK", "TNA", "NKG", "CAN", "SHA"};
    int count = 0;
    for (int trial = 0; trial < 100; ++trial) {
        Network graph;
        for (auto code : codes)
            check(graph.add_airport(code));
        std::vector<Flight> edges;
        for (int j = 0; j < 16; ++j) {
            Flight f{std::to_string(j), codes[random() % 5], codes[random() % 5],
                     1 + static_cast<int>(random() % 20), 1 + static_cast<int>(random() % 12)};
            if (f.from == f.to)
                continue;
            check(graph.add_flight(f));
            edges.push_back(f);
        }
        for (int k = 0; k <= 3; ++k)
            for (auto metric : {Metric::time, Metric::distance})
                for (auto mode : {Mode::best, Mode::via, Mode::recommend}) {
                    compare(graph, edges,
                            {"PEK", "SHA", k, metric, mode, mode == Mode::via ? "TNA" : ""});
                    ++count;
                }
    }
    std::cout << count << " queries checked against exhaustive search\n";
}
