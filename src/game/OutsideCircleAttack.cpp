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
    clock_.start(delayTicks);
    initialCenter_ = center;
    radius_ = radius;
    motion_ = motion;
    started_ = true;
    updateGeometry();
}
void OutsideCircleAttack::updateGeometry() {
    const float progress = clock_.motionProgress();
    center_ = {initialCenter_.x + motion_.displacement.x * progress,
               initialCenter_.y + motion_.displacement.y * progress};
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
    result.movement = motion_.displacement;
    result.arrowOrigin = center_;
    return result;
}
} // namespace demo
