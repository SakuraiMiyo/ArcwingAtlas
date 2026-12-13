#include "catalog.hpp"
#include "flight/routing/reachability.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace flight {
namespace {
class Rows {
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt{nullptr, sqlite3_finalize};

  public:
    Rows(sqlite3* db, const char* sql) {
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db));
        stmt.reset(raw);
    }
    void bind(const std::string& s) {
        if (sqlite3_bind_text(stmt.get(), 1, s.data(), static_cast<int>(s.size()),
                              SQLITE_TRANSIENT) != SQLITE_OK)
            throw std::runtime_error("bind failed");
    }
    bool next() {
        int result = sqlite3_step(stmt.get());
        if (result != SQLITE_ROW && result != SQLITE_DONE)
            throw std::runtime_error("read failed");
        return result == SQLITE_ROW;
    }
    std::string text(int i) const {
        auto p = sqlite3_column_text(stmt.get(), i);
        return p ? reinterpret_cast<const char*>(p) : "";
    }
    double real(int i) const { return sqlite3_column_double(stmt.get(), i); }
    int number(int i) const { return sqlite3_column_int(stmt.get(), i); }
};
} // namespace

Routes& Catalog::choose(const std::string& key) {
    if (key == "hefei")
        return hefei;
    if (key == "world")
        return world;
    throw std::invalid_argument("未知航线网络");
}

Catalog::Catalog(const std::string& file) {
    sqlite3* raw = nullptr;
    const int code =
        sqlite3_open_v2(file.c_str(), &raw, SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
    db.reset(raw);
    if (code != SQLITE_OK)
        throw std::runtime_error("Cannot open flight.sqlite");
    Rows a(raw, "SELECT iata,label,lat,lon,category,scheduled FROM airport ORDER BY iata");
    while (a.next()) {
        Airport s{a.text(0), a.text(1), {a.real(2), a.real(3)}};
        airports.emplace(s.code, s);
        if (a.text(4) == "large_airport" && a.number(5))
            sites.push_back({s.code, geo::unit(s.point)});
    }
    Rows r(raw, "SELECT network,id,origin,destination,km,minutes FROM leg ORDER BY network,id");
    while (r.next()) {
        auto& routes = choose(r.text(0));
        auto& g = routes.graph;
        routing::Flight f{r.text(1), r.text(2), r.text(3), r.number(4), r.number(5)};
        for (const auto& c : {f.from, f.to})
            if (!g.contains(c) && !g.add_airport(c))
                throw std::runtime_error("invalid airport");
        if (!g.add_flight(f))
            throw std::runtime_error("invalid flight");
        // Short legs are covered by their endpoints even at the lowest selectable threshold.
        if (f.km >= 1400)
            routes.limits.emplace(f.id,
                                  geo::evaluate(airports.at(f.from).point, airports.at(f.to).point,
                                                f.from, f.to, sites));
    }
    if (world.graph.flight_count() == 0 || hefei.graph.flight_count() == 0 || sites.empty())
        throw std::runtime_error("empty catalog");
}

Json Catalog::station(const std::string& code) const {
    const auto& a = airports.at(code);
    return {{"code", code}, {"name", a.label}, {"lat", a.point.lat}, {"lon", a.point.lon}};
}

Json Catalog::simulation(const std::string& id, int elapsed) const {
    if (id.empty() || id.size() > 32 || elapsed < 0 || elapsed > 100000)
        throw std::invalid_argument("请输入有效航段编号和模拟分钟数");
    Rows data(db.get(), "SELECT origin,destination,minutes,network FROM leg WHERE id=?1 LIMIT 1");
    data.bind(id);
    if (!data.next())
        throw std::invalid_argument("未找到模拟航段");
    auto a = data.text(0), b = data.text(1);
    int duration = data.number(2);
    auto p =
        geo::interpolate(airports.at(a).point, airports.at(b).point, double(elapsed) / duration);
    return {{"source", "simulation"},
            {"network", data.text(3)},
            {"id", id},
            {"elapsed", elapsed},
            {"minutes", duration},
            {"from", station(a)},
            {"to", station(b)},
            {"lat", p.lat},
            {"lon", p.lon},
            {"state", elapsed >= duration ? "arrived"
                      : elapsed == 0      ? "departing"
                                          : "airborne"}};
}

Json Catalog::health() const {
    return {{"status", "ok"},
            {"version", "1.1.0"},
            {"airports", airports.size()},
            {"world", world.graph.flight_count()},
            {"served", world.graph.airports().size()},
            {"hefei", hefei.graph.flight_count()},
            {"candidates", sites.size()}};
}

Json Catalog::search(const std::string& q) const {
    if (q.empty() || q.size() > 100)
        throw std::invalid_argument("请输入机场名、城市或代码");
    Rows rows(db.get(), R"SQL(
        SELECT iata,icao,name,city,country,
               (SELECT count(*) FROM leg WHERE network='world' AND origin=airport.iata)
        FROM airport
        WHERE instr(iata,upper(?1)) OR instr(icao,upper(?1)) OR instr(label,?1)
           OR instr(lower(city),lower(?1)) OR instr(lower(name),lower(?1))
        ORDER BY (iata=upper(?1)) DESC, (icao=upper(?1)) DESC, scheduled DESC, iata
        LIMIT 24)SQL");
    rows.bind(q);
    Json items = Json::array();
    while (rows.next()) {
        auto item = station(rows.text(0));
        item.update({{"icao", rows.text(1)},
                     {"english", rows.text(2)},
                     {"city", rows.text(3)},
                     {"country", rows.text(4)},
                     {"outbound", rows.number(5)}});
        items.push_back(item);
    }
    return {{"items", items}};
}

std::string Catalog::area(const std::string& code) const {
    auto it = airports.find(code);
    if (it == airports.end())
        throw std::invalid_argument("机场代码不存在");
    return "/point/" + std::to_string(it->second.point.lat) + "/" +
           std::to_string(it->second.point.lon) + "/60";
}

Json Catalog::route(const std::string& key, const routing::Query& q, int minutes) const {
    using namespace routing;
    if (key != "world" && key != "hefei")
        throw std::invalid_argument("未知航线网络");
    if (minutes != 0 && minutes != 60 && minutes != 120 && minutes != 180 && minutes != 240)
        throw std::invalid_argument("备降时间选项无效");
    const auto& routes = key == "world" ? world : hefei;
    const auto& g = routes.graph;
    for (const auto& c : {q.from, q.to, q.via}) {
        if (c.empty())
            continue;
        if (!airports.contains(c))
            throw std::invalid_argument("查无机场 " + c);
        if (!g.contains(c))
            throw std::invalid_argument(c + " 在目录中，但当前网络没有该站航线");
    }
    if (q.from.empty() || q.to.empty() || q.from == q.to)
        throw std::invalid_argument("请选择两个不同的机场");
    EdgeFilter allowed;
    if (minutes)
        allowed = [&](const Flight& f) {
            auto i = routes.limits.find(f.id);
            return i == routes.limits.end() || i->second.upper_minutes <= minutes;
        };
    auto result = plan(g, q, {}, allowed);
    if (auto* e = std::get_if<RouteError>(&result); e && *e == RouteError::invalid_query)
        throw std::invalid_argument("请检查中转次数和途经机场");
    Json body = {{"network", key},
                 {"reachable", reachable(g, q.from, q.to, {}, allowed)},
                 {"etops", minutes},
                 {"found", false},
                 {"speed", geo::diversion_kmh},
                 {"directKm",
                  std::round(geo::distance(airports.at(q.from).point, airports.at(q.to).point))}};
    if (minutes)
        body["excludedByCoverage"] = std::holds_alternative<RouteError>(result) &&
                                     std::holds_alternative<Itinerary>(plan(g, q));
    if (!std::holds_alternative<Itinerary>(result))
        return body;
    const auto& trip = std::get<Itinerary>(result);
    body.update({{"found", true},
                 {"minutes", trip.minutes()},
                 {"km", trip.km()},
                 {"stops", trip.transfers()}});
    body["legs"] = Json::array();
    for (const auto& f : trip.legs) {
        const auto a = airports.at(f.from).point, b = airports.at(f.to).point;
        auto i = routes.limits.find(f.id);
        auto study =
            i == routes.limits.end() ? geo::evaluate(a, b, f.from, f.to, sites) : i->second;
        Json track = Json::array();
        for (int j = 0; j <= 100; ++j) {
            auto p = geo::interpolate(a, b, j / 100.);
            track.push_back({p.lon, p.lat});
        }
        body["legs"].push_back({{"id", f.id},
                                {"from", station(f.from)},
                                {"to", station(f.to)},
                                {"km", f.km},
                                {"minutes", f.minutes},
                                {"track", std::move(track)},
                                {"peak", std::round(study.peak_minutes * 10) / 10},
                                {"bound", std::ceil(study.upper_minutes)},
                                {"nearest", station(study.nearest)},
                                {"critical", {study.critical.lon, study.critical.lat}}});
    }
    return body;
}
} // namespace flight
