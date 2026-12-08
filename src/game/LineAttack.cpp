#include "game/LineAttack.h"
#include <cmath>
#include <stdexcept>

namespace demo {
LineAttack::LineAttack(Rect arena, AttackTiming timing) : arena_(arena), clock_(timing) {
    validateArena(arena);
}
void LineAttack::start(LineEquation line, float width, int delayTicks, WarningMotion motion) {
    const auto normalized = normalizeLine(line);
    if (!std::isfinite(width) || width <= 0.0f)
        throw std::invalid_argument("Laser width must be finite and positive");
    validateMotion(motion);
    clock_.start(delayTicks);
    initialLine_ = normalized;
    width_ = width;
    motion_ = motion;
    updateGeometry();
}
void LineAttack::updateGeometry() {
    line_ = initialLine_;
    line_.c -= (line_.a * motion_.displacement.x + line_.b * motion_.displacement.y) * clock_.motionProgress();
    auto lower = line_;
    auto upper = line_;
    lower.c += width_ * 0.5;
    upper.c -= width_ * 0.5;
    area_ = clipPolygon(clipPolygon(arenaPolygon(arena_), lower, HalfPlaneSide::Positive),
                        upper, HalfPlaneSide::Negative);
}
bool LineAttack::step() {
    if (finished()) return false;
    const bool resolve = clock_.step();
    updateGeometry();
    return resolve;
}
bool LineAttack::hitsCircle(Vec2 center, float radius) const {
    return circleOverlapsPolygon(center, radius, area_);
}
AttackSnapshot LineAttack::snapshot() const {
    AttackSnapshot result;
    result.kind = AttackKind::Line;
    result.phase = clock_.phase();
    result.phaseProgress = clock_.progress();
    result.line = line_;
    result.width = width_;
    result.area = area_;
    const double amount = line_.a * motion_.displacement.x + line_.b * motion_.displacement.y;
    result.movement = {static_cast<float>(line_.a * amount), static_cast<float>(line_.b * amount)};
    result.arrowOrigin = lineAnchor(line_, arena_);
    return result;
}
} // namespace demo
