#include "session.hpp"

#include "../support/integer.hpp"
#include "display.hpp"
#include "flight/routing/reachability.hpp"

#include <sstream>
#include <utility>

namespace flight::cli {
namespace {
using Words = std::vector<std::string>;

Words split(const std::string& line) {
    Words tokens;
    std::istringstream stream(line);
    for (std::string word; stream >> word;)
        tokens.push_back(word);
    return tokens;
}

Words guided_query(std::istream& in, std::ostream& out) {
    Words args{"plan"};
    for (const auto* prompt : {"From: ", "To: ", "Maximum transfers (0..8): ", "Metric (time/km): ",
                               "Mode (plan/via/recommend): "}) {
        out << prompt << std::flush;
        std::string line;
        if (!std::getline(in, line))
            return {};
        const auto words = split(line);
        if (words.size() != 1)
            return {"invalid"};
        args.push_back(words.front());
    }
    args.front() = args.back();
    args.pop_back();
    if (args.front() == "via") {
        out << "Required stop: " << std::flush;
        std::string line;
        if (!std::getline(in, line))
            return {};
        const auto words = split(line);
        if (words.size() != 1)
            return {"invalid"};
        args.push_back(words.front());
    } else if (args.front() != "plan" && args.front() != "recommend") {
        return {"invalid"};
    }
    return args;
}

bool query(const routing::Network& graph, const Words& w, bool batch, std::ostream& out) {
    using namespace routing;
    const auto& verb = w.front();
    if (w.size() == 3 && (verb == "reach" || verb == "bfs")) {
        if (!batch && (!graph.contains(w[1]) || !graph.contains(w[2]))) {
            out << "Unknown airport. Check list.\n";
            return true;
        }
        VisitObserver visit;
        if (verb == "bfs") {
            visit = [&](Visit event, const std::string& code, const std::string& id) {
                if (event == Visit::pop)
                    out << "POP " << code << '\n';
                else
                    out << (event == Visit::push ? "PUSH " : "SEEN ") << id << ' ' << code << '\n';
            };
        }
        const bool ok = reachable(graph, w[1], w[2], visit);
        out << (ok ? "YES\n" : "NO\n");
        return true;
    }

    if (verb != "plan" && verb != "via" && verb != "recommend" && verb != "trace")
        return false;
    if (w.size() != (verb == "via" ? 6U : 5U))
        return false;
    Query q{w[1], w[2]};
    if (!detail::parse_int(w[3], q.transfers) || q.transfers < 0 || q.transfers > max_transfers ||
        (w[4] != "time" && w[4] != "km"))
        return false;
    q.metric = w[4] == "time" ? Metric::time : Metric::distance;
    if (verb == "via") {
        q.mode = Mode::via;
        q.via = w[5];
    } else if (verb == "recommend") {
        q.mode = Mode::recommend;
    }
    RelaxObserver trace;
    if (verb == "trace") {
        trace = [&](int k, const Flight& f, std::int64_t cost, bool met) {
            out << "RELAX " << k << ' ' << f.id << ' ' << f.to << ' ' << cost << ' ' << met << '\n';
        };
    }
    show_route(out, plan(graph, q, trace), batch);
    return true;
}

bool execute(routing::Network& graph, const routing::Network& initial, const Words& w, bool batch,
             std::ostream& out) {
    const auto& verb = w.front();
    const auto report = [&](bool ok) { out << (ok ? "OK\n" : "REJECTED\n"); };
    if (w.size() == 1 && verb == "help")
        help(out);
    else if (w.size() == 1 && verb == "reset") {
        graph = initial;
        report(true);
    } else if (w.size() == 1 && (verb == "list" || verb == "adj"))
        show_network(out, graph, verb == "adj");
    else if (verb == "matrix" && w.size() == 2 && (w[1] == "time" || w[1] == "km"))
        show_matrix(out, graph, w[1] == "time" ? routing::Metric::time : routing::Metric::distance);
    else if (w.size() == 2 && verb == "airport+")
        report(graph.add_airport(w[1]));
    else if (w.size() == 2 && verb == "airport-")
        report(graph.remove_airport(w[1]));
    else if (w.size() == 2 && verb == "flight-")
        report(graph.remove_flight(w[1]));
    else if (w.size() == 6 && verb == "flight+") {
        routing::Flight f{w[1], w[2], w[3]};
        if (!routing::detail::parse_int(w[4], f.km) || !routing::detail::parse_int(w[5], f.minutes))
            return false;
        report(graph.add_flight(std::move(f)));
    } else
        return query(graph, w, batch, out);
    return true;
}
} // namespace

void run(const routing::Network& initial, const Options& options, std::istream& in,
         std::ostream& out) {
    auto graph = initial;
    if (!options.batch)
        help(out);
    for (std::string line;;) {
        if (!options.batch)
            out << "> " << std::flush;
        if (!std::getline(in, line))
            break;
        if (options.echo)
            out << line << '\n';
        auto words = split(line);
        if (words.size() == 1 && words[0] == "quit")
            break;
        if (!options.batch && words.size() == 1 && words[0] == "guide")
            words = guided_query(in, out);
        if (!words.empty() && !execute(graph, initial, words, options.batch, out))
            out << "INVALID INPUT. Type help.\n";
        if (options.batch)
            out << "END\n" << std::flush;
    }
}
} // namespace flight::cli
