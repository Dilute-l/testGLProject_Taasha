#pragma once

#include <vector>

namespace demo {

struct Vec2 { float x = 0.0f; float y = 0.0f; };
struct Rect { float x; float y; float width; float height; };
using Polygon = std::vector<Vec2>;
struct LineEquation { double a = 1.0; double b = 0.0; double c = 0.0; };
enum class HalfPlaneSide { Positive, Negative };
void validateArena(Rect arena);
LineEquation normalizeLine(LineEquation line);
double evaluateLine(LineEquation line, Vec2 point);
Polygon arenaPolygon(Rect arena);
Polygon clipPolygon(const Polygon& polygon, LineEquation line, HalfPlaneSide side);
Polygon lineStripPolygon(Rect arena, LineEquation normalizedLine, float width);
Vec2 lineAnchor(LineEquation line, Rect arena);
bool circleOverlapsOutsideCircle(Vec2 center, float radius, Vec2 safeCenter, float safeRadius, Rect arena);

// A convex polygon may also degenerate to a segment or a point. Contact counts as overlap.
bool circleOverlapsPolygon(Vec2 center, float radius, const Polygon& polygon);

} // namespace demo
