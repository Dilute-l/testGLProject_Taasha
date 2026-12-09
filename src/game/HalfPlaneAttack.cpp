#include "game/HalfPlaneAttack.h"

namespace demo {
HalfPlaneAttack::HalfPlaneAttack(Rect arena, AttackTiming timing) : arena_(arena), clock_(timing) {
    validateArena(arena);
}
void HalfPlaneAttack::start(LineEquation line, HalfPlaneSide side, int delayTicks, WarningMotion motion) {
    const auto normalized = normalizeLine(line);
    validateMotion(motion);
    clock_.start(delayTicks, motion.durationTicks());
    initialLine_ = normalized;
    side_ = side;
    motion_ = motion;
    updateGeometry();
}
void HalfPlaneAttack::updateGeometry() {
    line_ = initialLine_;
    const auto sample = motion_.sample(clock_.warningElapsedTicks(), clock_.warningDurationTicks());
    line_.c -= line_.a * sample.offset.x + line_.b * sample.offset.y;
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
    const auto sample = motion_.sample(clock_.warningElapsedTicks(), clock_.warningDurationTicks(),
                                      {static_cast<float>(line_.a), static_cast<float>(line_.b)});
    const double amount = line_.a * sample.movement.x + line_.b * sample.movement.y;
    result.movement = {static_cast<float>(line_.a * amount), static_cast<float>(line_.b * amount)};
    result.moving = sample.moving && amount != 0.0;
    result.arrowOrigin = lineAnchor(line_, arena_);
    return result;
}
} // namespace demo
