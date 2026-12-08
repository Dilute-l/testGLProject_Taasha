#include "game/HalfPlaneAttack.h"

namespace demo {
HalfPlaneAttack::HalfPlaneAttack(Rect arena, AttackTiming timing) : arena_(arena), clock_(timing) {
    validateArena(arena);
}
void HalfPlaneAttack::start(LineEquation line, HalfPlaneSide side, int delayTicks, WarningMotion motion) {
    const auto normalized = normalizeLine(line);
    validateMotion(motion);
    clock_.start(delayTicks);
    initialLine_ = normalized;
    side_ = side;
    motion_ = motion;
    updateGeometry();
}
void HalfPlaneAttack::updateGeometry() {
    line_ = initialLine_;
    line_.c -= (line_.a * motion_.displacement.x + line_.b * motion_.displacement.y) * clock_.motionProgress();
    area_ = clipPolygon(arenaPolygon(arena_), line_, side_);
}
bool HalfPlaneAttack::step() {
    if (finished()) return false;
    const bool resolve = clock_.step();
    updateGeometry();
    return resolve;
}
bool HalfPlaneAttack::hitsCircle(Vec2 center, float radius) const {
    return circleOverlapsPolygon(center, radius, area_);
}
AttackSnapshot HalfPlaneAttack::snapshot() const {
    AttackSnapshot result;
    result.kind = AttackKind::HalfPlane;
    result.phase = clock_.phase();
    result.phaseProgress = clock_.progress();
    result.line = line_;
    result.side = side_;
    result.area = area_;
    const double amount = line_.a * motion_.displacement.x + line_.b * motion_.displacement.y;
    result.movement = {static_cast<float>(line_.a * amount), static_cast<float>(line_.b * amount)};
    result.arrowOrigin = lineAnchor(line_, arena_);
    return result;
}
} // namespace demo
