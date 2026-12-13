#pragma once

#include "adsb.hpp"
#include "flight/routing/geodesy.hpp"
#include "flight/routing/planner.hpp"
#include <memory>
#include <sqlite3.h>
#include <unordered_map>

namespace flight {
struct Airport {
    std::string code, label;
    geo::Point point;
};
struct Routes {
    routing::Network graph;
    std::unordered_map<std::string, geo::Coverage> limits;
};

class Catalog {
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db{nullptr, sqlite3_close};
    std::unordered_map<std::string, Airport> airports;
    std::vector<geo::Candidate> sites;
    Routes hefei, world;
    Routes& choose(const std::string& network);
    Json station(const std::string& code) const;

  public:
    explicit Catalog(const std::string& file);
    Json health() const;
    Json simulation(const std::string& id, int elapsed) const;
    Json search(const std::string& query) const;
    Json route(const std::string& network, const routing::Query& query, int minutes) const;
    std::string area(const std::string& code) const;
};
} // namespace flight
