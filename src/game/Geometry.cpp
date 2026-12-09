#include "game/Geometry.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace demo {
void validateArena(Rect arena) {
    if (!std::isfinite(arena.x) || !std::isfinite(arena.y) ||
        !std::isfinite(arena.width) || !std::isfinite(arena.height) ||
        !std::isfinite(arena.x + arena.width) || !std::isfinite(arena.y + arena.height) ||
        arena.width <= 0 || arena.height <= 0)
        throw std::invalid_argument("Arena must have finite coordinates and positive dimensions");
}
LineEquation normalizeLine(LineEquation line) {
    if (!std::isfinite(line.a) || !std::isfinite(line.b) || !std::isfinite(line.c))
        throw std::invalid_argument("Line coefficients must be finite");
    const double length = std::hypot(line.a, line.b);
    if (length == 0 || !std::isfinite(length))
        throw std::invalid_argument("A line requires a nonzero finite normal");
    line = {line.a / length, line.b / length, line.c / length};
    if (!std::isfinite(line.c)) throw std::invalid_argument("Normalized line offset is out of range");
    return line;
}
double evaluateLine(LineEquation line, Vec2 p) { return line.a * p.x + line.b * p.y + line.c; }
Polygon arenaPolygon(Rect r) {
    return {{r.x, r.y}, {r.x + r.width, r.y}, {r.x + r.width, r.y + r.height}, {r.x, r.y + r.height}};
}
Polygon clipPolygon(const Polygon& polygon, LineEquation line, HalfPlaneSide side) {
    if (polygon.empty()) return {};
    const auto distance = [line, side](Vec2 p) {
        const double value = evaluateLine(line, p);
        return side == HalfPlaneSide::Positive ? value : -value;
    };
    const auto same = [](Vec2 a, Vec2 b) { return a.x == b.x && a.y == b.y; };
    Polygon result;
    const auto append = [&result, &same](Vec2 p) {
        if (result.empty() || !same(result.back(), p)) result.push_back(p);
    };
    Vec2 previous = polygon.back();
    double previousDistance = distance(previous);
    for (const auto current : polygon) {
        const double currentDistance = distance(current);
        if ((previousDistance >= 0) != (currentDistance >= 0)) {
            const double t = previousDistance / (previousDistance - currentDistance);
            append({static_cast<float>(previous.x + t * (current.x - previous.x)),
                    static_cast<float>(previous.y + t * (current.y - previous.y))});
        }
        if (currentDistance >= 0) append(current);
        previous = current;
        previousDistance = currentDistance;
    }
    if (result.size() > 1 && same(result.front(), result.back())) result.pop_back();
    return result;
}
Vec2 lineAnchor(LineEquation line, Rect arena) {
    const Vec2 center{arena.x + arena.width * 0.5f, arena.y + arena.height * 0.5f};
    const double distance = evaluateLine(line, center);
    return {static_cast<float>(center.x - distance * line.a),
            static_cast<float>(center.y - distance * line.b)};
}

Polygon lineStripPolygon(Rect arena, LineEquation line, float width) {
    auto lower = line;
    auto upper = line;
    lower.c += width * 0.5;
    upper.c -= width * 0.5;
    return clipPolygon(clipPolygon(arenaPolygon(arena), lower, HalfPlaneSide::Positive),
                       upper, HalfPlaneSide::Negative);
}

namespace {
double distanceSquaredToSegment(Vec2 p, Vec2 a, Vec2 b) {
    const double dx = static_cast<double>(b.x) - a.x;
    const double dy = static_cast<double>(b.y) - a.y;
    const double lengthSquared = dx * dx + dy * dy;
    const double t = lengthSquared > 0.0
        ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / lengthSquared, 0.0, 1.0)
        : 0.0;
    const double x = p.x - (a.x + t * dx);
    const double y = p.y - (a.y + t * dy);
    return x * x + y * y;
}
}

bool circleOverlapsPolygon(Vec2 center, float radius, const Polygon& polygon) {
    if (polygon.empty() || !std::isfinite(center.x) || !std::isfinite(center.y) ||
        !std::isfinite(radius) || radius < 0.0f) return false;
    const double radiusSquared = static_cast<double>(radius) * radius;
    bool positive = false;
    bool negative = false;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2 a = polygon[i];
        const Vec2 b = polygon[(i + 1) % polygon.size()];
        if (distanceSquaredToSegment(center, a, b) <= radiusSquared) return true;
        const double cross = (static_cast<double>(b.x) - a.x) * (center.y - a.y) -
                             (static_cast<double>(b.y) - a.y) * (center.x - a.x);
        positive = positive || cross > 0.0;
        negative = negative || cross < 0.0;
    }
    return polygon.size() >= 3 && (positive || negative) && !(positive && negative);
}

bool circleOverlapsOutsideCircle(Vec2 p, float r, Vec2 safe, float safeRadius, Rect arena) {
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(r) || r < 0) return false;
    const double left = arena.x, right = arena.x + arena.width;
    const double top = arena.y, bottom = arena.y + arena.height;
    if (p.x - r >= left && p.x + r <= right && p.y - r >= top && p.y + r <= bottom)
        return std::hypot(static_cast<double>(p.x) - safe.x, static_cast<double>(p.y) - safe.y) + r >= safeRadius;

    // Find the maximum distance to the safe center over (target disk intersect arena).
    // Maxima occur at a rectangle corner, a circle/edge intersection, or the disk's farthest point.
    const double rr = static_cast<double>(r) * r;
    const double safeRR = static_cast<double>(safeRadius) * safeRadius;
    const auto candidate = [&](double x, double y) {
        if (x < left || x > right || y < top || y > bottom) return false;
        const double dx = x - p.x, dy = y - p.y;
        if (dx * dx + dy * dy > rr + 1e-7) return false;
        return (x - safe.x) * (x - safe.x) + (y - safe.y) * (y - safe.y) >= safeRR;
    };
    if (candidate(p.x, p.y)) return true;
    for (double x : {left, right}) for (double y : {top, bottom}) if (candidate(x, y)) return true;
    const double dx = static_cast<double>(p.x) - safe.x, dy = static_cast<double>(p.y) - safe.y;
    const double length = std::hypot(dx, dy);
    if (length > 0 && candidate(p.x + dx / length * r, p.y + dy / length * r)) return true;
    if (length == 0) {
        if (candidate(p.x + r, p.y) || candidate(p.x - r, p.y) ||
            candidate(p.x, p.y + r) || candidate(p.x, p.y - r)) return true;
    }
    for (double x : {left, right}) {
        const double remaining = rr - (x - p.x) * (x - p.x);
        if (remaining >= 0) {
            const double offset = std::sqrt(remaining);
            if (candidate(x, p.y + offset) || candidate(x, p.y - offset)) return true;
        }
    }
    for (double y : {top, bottom}) {
        const double remaining = rr - (y - p.y) * (y - p.y);
        if (remaining >= 0) {
            const double offset = std::sqrt(remaining);
            if (candidate(p.x + offset, y) || candidate(p.x - offset, y)) return true;
        }
    }
    return false;
}

} // namespace demo
