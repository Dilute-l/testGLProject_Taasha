#include "game/RotatingLineAttack.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace demo {
namespace {
constexpr double degreesToRadians = 3.14159265358979323846 / 180.0;
}
RotatingLineTiming RotatingLineTiming::seconds(double warning, double pause, double rotation,
                                              double hitInterval, double recovery) {
    return {WarningSegment::holdSeconds(warning).durationTicks,
            pause == 0.0 ? 0 : WarningSegment::holdSeconds(pause).durationTicks,
            WarningSegment::holdSeconds(rotation).durationTicks,
            WarningSegment::holdSeconds(recovery).durationTicks,
            WarningSegment::holdSeconds(hitInterval).durationTicks};
}
RotatingLineAttack::RotatingLineAttack(Rect arena, RotatingLineTiming timing) : arena_(arena), timing_(timing) {
    validateArena(arena);
    if (timing.telegraphTicks <= 0 || timing.pauseTicks < 0 || timing.rotationTicks <= 0 ||
        timing.recoveryTicks <= 0 || timing.hitIntervalTicks <= 0)
        throw std::invalid_argument("Invalid rotating-line timing");
}
void RotatingLineAttack::start(Vec2 center, LineEquation initialLine, float width, double speed, int delayTicks) {
    auto normalized = normalizeLine(initialLine);
    if (!std::isfinite(center.x) || !std::isfinite(center.y) || !std::isfinite(width) || width <= 0 ||
        !std::isfinite(speed) || !std::isfinite(speed * (static_cast<double>(timing_.rotationTicks) / attackTickRate)) ||
        delayTicks < 0)
        throw std::invalid_argument("Invalid rotating-line center, width, angular velocity or delay");
    if (std::abs(evaluateLine(normalized, center)) > 1e-4)
        throw std::invalid_argument("The rotating line must pass through its center");
    normalized.c = -normalized.a * center.x - normalized.b * center.y;
    center_ = center;
    initialLine_ = normalized;
    line_ = previousLine_ = normalized;
    width_ = width;
    speed_ = speed;
    angle_ = previousAngle_ = 0;
    delayTicks_ = delayTicks;
    elapsed_ = -static_cast<std::int64_t>(delayTicks);
    phase_ = delayTicks > 0 ? AttackPhase::Waiting : AttackPhase::Telegraph;
    justStarted_ = justStopped_ = false;
    lastHits_.clear();
    updateGeometry();
}
std::int64_t RotatingLineAttack::rotationStartTick() const {
    return static_cast<std::int64_t>(timing_.telegraphTicks) + timing_.pauseTicks;
}
std::int64_t RotatingLineAttack::rotationEndTick() const { return rotationStartTick() + timing_.rotationTicks; }
void RotatingLineAttack::updateGeometry() {
    const auto rotationTicks = std::clamp(elapsed_ - rotationStartTick(), std::int64_t{0},
                                        static_cast<std::int64_t>(timing_.rotationTicks));
    angle_ = speed_ * (static_cast<double>(rotationTicks) / attackTickRate);
    const double radians = std::remainder(angle_, 360.0) * degreesToRadians;
    const double cosine = std::cos(radians), sine = std::sin(radians);
    line_.a = initialLine_.a * cosine - initialLine_.b * sine;
    line_.b = initialLine_.a * sine + initialLine_.b * cosine;
    line_.c = -line_.a * center_.x - line_.b * center_.y;
    area_ = lineStripPolygon(arena_, line_, width_);
}
bool RotatingLineAttack::step() {
    justStarted_ = justStopped_ = false;
    if (finished()) return false;
    const auto previousPhase = phase_;
    previousLine_ = line_;
    previousAngle_ = angle_;
    ++elapsed_;
    if (elapsed_ < 0) phase_ = AttackPhase::Waiting;
    else if (elapsed_ < timing_.telegraphTicks) phase_ = AttackPhase::Telegraph;
    else if (elapsed_ < rotationStartTick()) phase_ = AttackPhase::Pause;
    else if (elapsed_ <= rotationEndTick()) phase_ = AttackPhase::Impact;
    else if (elapsed_ < rotationEndTick() + timing_.recoveryTicks) phase_ = AttackPhase::Recovery;
    else phase_ = AttackPhase::Finished;
    justStarted_ = previousPhase != AttackPhase::Impact && phase_ == AttackPhase::Impact;
    justStopped_ = previousPhase == AttackPhase::Impact && phase_ != AttackPhase::Impact;
    updateGeometry();
    return phase_ == AttackPhase::Impact;
}
bool RotatingLineAttack::hitsCircle(Vec2 center, float radius) const {
    if (phase_ != AttackPhase::Impact) return false;
    if (circleOverlapsPolygon(center, radius, area_)) return true;
    const double sweptDegrees = std::abs(angle_ - previousAngle_);
    if (sweptDegrees == 0) return false;
    const auto arena = arenaPolygon(arena_);
    if (sweptDegrees >= 180.0) return circleOverlapsPolygon(center, radius, arena);
    if (circleOverlapsPolygon(center, radius, lineStripPolygon(arena_, previousLine_, width_))) return true;
    // Over an arc shorter than 180 degrees, a rotating infinite strip's swept union is
    // its endpoint strips plus the two opposite wedges where the endpoint line signs differ.
    // Clipping these convex regions also handles target circles partly outside the arena.
    const auto firstWedge = clipPolygon(clipPolygon(arena, previousLine_, HalfPlaneSide::Positive),
                                        line_, HalfPlaneSide::Negative);
    const auto secondWedge = clipPolygon(clipPolygon(arena, previousLine_, HalfPlaneSide::Negative),
                                         line_, HalfPlaneSide::Positive);
    return circleOverlapsPolygon(center, radius, firstWedge) || circleOverlapsPolygon(center, radius, secondWedge);
}
bool RotatingLineAttack::tryHitCircle(Vec2 center, float radius, std::uint64_t targetId) {
    if (!hitsCircle(center, radius)) return false;
    const auto last = lastHits_.find(targetId);
    if (last != lastHits_.end() && elapsed_ - last->second < timing_.hitIntervalTicks) return false;
    lastHits_[targetId] = elapsed_;
    return true;
}
bool RotatingLineAttack::hasHitTarget(std::uint64_t targetId) const { return lastHits_.find(targetId) != lastHits_.end(); }
float RotatingLineAttack::phaseProgress() const {
    switch (phase_) {
    case AttackPhase::Waiting: return static_cast<float>(elapsed_ + delayTicks_) / delayTicks_;
    case AttackPhase::Telegraph: return static_cast<float>(elapsed_) / timing_.telegraphTicks;
    case AttackPhase::Pause: return static_cast<float>(elapsed_ - timing_.telegraphTicks) / timing_.pauseTicks;
    case AttackPhase::Impact: return static_cast<float>(elapsed_ - rotationStartTick()) / timing_.rotationTicks;
    case AttackPhase::Recovery: return static_cast<float>(elapsed_ - rotationEndTick()) / timing_.recoveryTicks;
    case AttackPhase::Finished: return 1;
    }
    return 1;
}
AttackSnapshot RotatingLineAttack::snapshot() const {
    AttackSnapshot result;
    result.kind = AttackKind::RotatingLine;
    result.phase = phase_;
    result.phaseProgress = phaseProgress();
    result.line = line_;
    result.width = width_;
    result.area = area_;
    result.center = center_;
    result.angularVelocityDegreesPerSecond = speed_;
    result.rotationDegrees = angle_;
    result.moving = phase_ == AttackPhase::Impact && speed_ != 0;
    return result;
}
} // namespace demo
