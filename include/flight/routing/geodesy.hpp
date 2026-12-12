#pragma once

#include <string>
#include <vector>

namespace flight::geo {
struct Point {
    double lat{}, lon{};
};
struct Vector {
    double x{}, y{}, z{};
};
struct Candidate {
    std::string code;
    Vector position;
};
struct Coverage {
    double km{}, peak_minutes{}, upper_minutes{};
    Point critical{};
    std::string nearest;
};
constexpr double radius_km = 6371.0;
constexpr double diversion_kmh = 720.0; // Classroom assumption only.
Vector unit(Point point);
double distance(Point from, Point to);
Point interpolate(Point from, Point to, double fraction);
// Endpoints are always included. Candidates are geographic proxies, not vetted alternates.
Coverage evaluate(Point from, Point to, const std::string& origin, const std::string& destination,
                  const std::vector<Candidate>& candidates);
} // namespace flight::geo
