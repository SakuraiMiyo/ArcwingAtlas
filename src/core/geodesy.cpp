#include "flight/routing/geodesy.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace flight::geo {
namespace {
constexpr double rad = std::numbers::pi / 180;
double dot(Vector a, Vector b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vector cross(Vector a, Vector b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double length(Vector a) { return std::sqrt(dot(a, a)); }
Vector normalized(Vector v) {
    double d = length(v);
    return {v.x / d, v.y / d, v.z / d};
}
Point degrees(Vector p) {
    return {std::atan2(p.z, std::hypot(p.x, p.y)) / rad, std::atan2(p.y, p.x) / rad};
}

// Great-circle basis avoids interpolation across the wrong side of the date line.
struct Arc {
    Vector a, b, tangent;
    double angle;
    Arc(Point from, Point to) : a(unit(from)), b(unit(to)) {
        const Vector normal = cross(a, b);
        angle = std::atan2(length(normal), dot(a, b));
        auto t = cross(normal, a);
        if (length(t) < 1e-12) {
            // Coincident or antipodal: choose a deterministic perpendicular.
            t = cross(std::abs(a.z) < 0.9 ? Vector{0, 0, 1} : Vector{1, 0, 0}, a);
        }
        tangent = normalized(t);
    }
    Vector at(double fraction) const {
        if (fraction <= 0)
            return a;
        if (fraction >= 1)
            return b;
        double c = std::cos(angle * fraction), s = std::sin(angle * fraction);
        return {a.x * c + tangent.x * s, a.y * c + tangent.y * s, a.z * c + tangent.z * s};
    }
};
} // namespace

Vector unit(Point p) {
    const double c = std::cos(p.lat * rad);
    return {c * std::cos(p.lon * rad), c * std::sin(p.lon * rad), std::sin(p.lat * rad)};
}
double distance(Point a, Point b) { return Arc(a, b).angle * radius_km; }
Point interpolate(Point a, Point b, double t) { return degrees(Arc(a, b).at(t)); }

Coverage evaluate(Point from, Point to, const std::string& origin, const std::string& destination,
                  const std::vector<Candidate>& candidates) {
    const Arc arc(from, to);
    Coverage result;
    result.km = arc.angle * radius_km;
    const int intervals = std::max(2, 2 * static_cast<int>(std::ceil(result.km / 160.0)));
    double peak = -1;
    for (int i = 0; i <= intervals; ++i) {
        const auto p = arc.at(static_cast<double>(i) / intervals);
        double best = dot(p, arc.a);
        const std::string* name = &origin;
        if (double score = dot(p, arc.b); score > best) {
            best = score;
            name = &destination;
        }
        for (const auto& site : candidates) {
            if (double score = dot(p, site.position); score > best) {
                best = score;
                name = &site.code;
            }
        }
        double km = std::acos(std::clamp(best, -1.0, 1.0)) * radius_km;
        if (km > peak) {
            peak = km;
            result.critical = degrees(p);
            result.nearest = *name;
        }
    }
    // The nearest-site distance changes by at most the distance travelled.
    // Half a sample interval bounds the unobserved peak; endpoints give a second bound.
    result.peak_minutes = peak * 60 / diversion_kmh;
    result.upper_minutes =
        std::min(result.km / 2, peak + result.km / (2 * intervals)) * 60 / diversion_kmh;
    return result;
}
} // namespace flight::geo
