#include "game/OutsideCircleAttack.h"
#include <cmath>
#include <stdexcept>

namespace demo {
OutsideCircleAttack::OutsideCircleAttack(Rect arena, AttackTiming timing) : arena_(arena), clock_(timing) {
    validateArena(arena);
}
void OutsideCircleAttack::start(Vec2 center, float radius, int delayTicks, WarningMotion motion) {
    if (!std::isfinite(center.x) || !std::isfinite(center.y) || !std::isfinite(radius) || radius <= 0.0f)
        throw std::invalid_argument("Safe circle requires a finite center and positive radius");
    validateMotion(motion);
    clock_.start(delayTicks, motion.durationTicks());
    initialCenter_ = center;
    radius_ = radius;
    motion_ = motion;
    started_ = true;
    updateGeometry();
}
void OutsideCircleAttack::updateGeometry() {
    const auto sample = motion_.sample(clock_.warningElapsedTicks(), clock_.warningDurationTicks());
    center_ = {initialCenter_.x + sample.offset.x, initialCenter_.y + sample.offset.y};
}
bool OutsideCircleAttack::step() {
    if (finished()) return false;
    const bool resolve = clock_.step();
    updateGeometry();
    return resolve;
}
bool OutsideCircleAttack::hitsCircle(Vec2 center, float radius) const {
    return started_ && circleOverlapsOutsideCircle(center, radius, center_, radius_, arena_);
}
AttackSnapshot OutsideCircleAttack::snapshot() const {
    AttackSnapshot result;
    result.kind = AttackKind::OutsideCircle;
    result.phase = clock_.phase();
    result.phaseProgress = clock_.progress();
    result.center = center_;
    result.radius = radius_;
    const auto sample = motion_.sample(clock_.warningElapsedTicks(), clock_.warningDurationTicks());
    result.movement = sample.movement;
    result.moving = sample.moving;
    result.arrowOrigin = center_;
    return result;
}
} // namespace demo
