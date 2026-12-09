#include "game/Attack.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace demo {
namespace {
bool nonzero(Vec2 v) { return v.x != 0.0f || v.y != 0.0f; }
void validateDisplacement(Vec2 v) {
    if (!std::isfinite(v.x) || !std::isfinite(v.y))
        throw std::invalid_argument("Warning displacement must be finite");
}
int secondsToTicks(double seconds) {
    const double ticks = std::round(seconds * attackTickRate);
    if (!std::isfinite(seconds) || seconds <= 0 || !std::isfinite(ticks) ||
        ticks < 1 || ticks > std::numeric_limits<int>::max())
        throw std::invalid_argument("Warning segment duration must round to at least one valid tick");
    return static_cast<int>(ticks);
}
}
WarningSegment WarningSegment::holdTicks(int ticks) { return {ticks, {}}; }
WarningSegment WarningSegment::moveTicks(int ticks, Vec2 displacement) { return {ticks, displacement}; }
WarningSegment WarningSegment::holdSeconds(double seconds) { return holdTicks(secondsToTicks(seconds)); }
WarningSegment WarningSegment::moveSeconds(double seconds, Vec2 displacement) {
    return moveTicks(secondsToTicks(seconds), displacement);
}
WarningMotion WarningMotion::sequence(std::vector<WarningSegment> segments) {
    if (segments.empty()) throw std::invalid_argument("Warning sequence cannot be empty");
    int total = 0;
    Vec2 endpoint{};
    for (const auto& segment : segments) {
        if (segment.durationTicks <= 0 || segment.durationTicks > std::numeric_limits<int>::max() - total)
            throw std::invalid_argument("Warning segment durations must be positive and total must fit in an int");
        validateDisplacement(segment.displacement);
        endpoint.x += segment.displacement.x;
        endpoint.y += segment.displacement.y;
        validateDisplacement(endpoint);
        total += segment.durationTicks;
    }
    WarningMotion result;
    result.segments_ = std::move(segments);
    result.totalTicks_ = total;
    return result;
}
void validateMotion(const WarningMotion& motion) { validateDisplacement(motion.displacement_); }

WarningMotionSample WarningMotion::sample(int elapsedTicks, int fallbackDuration, Vec2 arrowNormal) const {
    WarningMotionSample result;
    const auto visibleMotion = [arrowNormal](Vec2 displacement) {
        if (!nonzero(arrowNormal)) return nonzero(displacement);
        const double projected = static_cast<double>(arrowNormal.x) * displacement.x +
                                 static_cast<double>(arrowNormal.y) * displacement.y;
        return std::abs(projected) >= 0.001; // Matches the renderer's minimum visible arrow displacement.
    };
    if (segments_.empty()) {
        if (fallbackDuration <= 0) throw std::invalid_argument("Fallback warning duration must be positive");
        const float progress = std::clamp(static_cast<float>(elapsedTicks) / static_cast<float>(fallbackDuration), 0.0f, 1.0f);
        result.offset = {displacement_.x * progress, displacement_.y * progress};
        if (elapsedTicks < fallbackDuration && visibleMotion(displacement_)) {
            result.movement = displacement_;
            result.moving = true;
        }
        return result;
    }
    int remaining = std::max(0, elapsedTicks);
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        const auto& segment = segments_[i];
        if (remaining < segment.durationTicks) {
            const float progress = static_cast<float>(remaining) / static_cast<float>(segment.durationTicks);
            result.offset.x += segment.displacement.x * progress;
            result.offset.y += segment.displacement.y * progress;
            result.moving = visibleMotion(segment.displacement);
            for (std::size_t next = i; next < segments_.size(); ++next) {
                if (visibleMotion(segments_[next].displacement)) {
                    result.movement = segments_[next].displacement;
                    break;
                }
            }
            return result;
        }
        result.offset.x += segment.displacement.x;
        result.offset.y += segment.displacement.y;
        remaining -= segment.durationTicks;
    }
    return result;
}
AttackClock::AttackClock(AttackTiming timing) : timing_(timing), warningTicks_(timing.telegraphTicks) {
    if (timing.telegraphTicks <= 0 || timing.impactTicks <= 0 || timing.recoveryTicks <= 0)
        throw std::invalid_argument("Attack durations must be positive");
}
void AttackClock::start(int delayTicks, int warningTicks) {
    if (delayTicks < 0) throw std::invalid_argument("Attack delay cannot be negative");
    if (warningTicks < 0) throw std::invalid_argument("Warning duration cannot be negative");
    warningTicks_ = warningTicks > 0 ? warningTicks : timing_.telegraphTicks;
    delayTicks_ = delayTicks;
    phaseTick_ = 0;
    phase_ = delayTicks > 0 ? AttackPhase::Waiting : AttackPhase::Telegraph;
    started_ = true;
}
int AttackClock::duration() const {
    switch (phase_) {
    case AttackPhase::Waiting: return delayTicks_;
    case AttackPhase::Telegraph: return warningTicks_;
    case AttackPhase::Impact: return timing_.impactTicks;
    case AttackPhase::Recovery: return timing_.recoveryTicks;
    case AttackPhase::Finished: return 1;
    case AttackPhase::Pause: return 1; // Used only by RotatingLineAttack's separate clock.
    }
    return 1;
}
bool AttackClock::step() {
    if (finished() || ++phaseTick_ < duration()) return false;
    phaseTick_ = 0;
    switch (phase_) {
    case AttackPhase::Waiting: phase_ = AttackPhase::Telegraph; break;
    case AttackPhase::Telegraph: phase_ = AttackPhase::Impact; return true;
    case AttackPhase::Impact: phase_ = AttackPhase::Recovery; break;
    case AttackPhase::Recovery: phase_ = AttackPhase::Finished; break;
    case AttackPhase::Finished: break;
    case AttackPhase::Pause: break;
    }
    return false;
}
float AttackClock::progress() const {
    return finished() ? 1.0f : static_cast<float>(phaseTick_) / static_cast<float>(duration());
}
int AttackClock::warningElapsedTicks() const {
    if (!started_ || phase_ == AttackPhase::Waiting) return 0;
    return phase_ == AttackPhase::Telegraph ? phaseTick_ : warningTicks_;
}
} // namespace demo
