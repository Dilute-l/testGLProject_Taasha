#include "game/Attack.h"
#include <cmath>
#include <stdexcept>

namespace demo {
void validateMotion(WarningMotion motion) {
    if (!std::isfinite(motion.displacement.x) || !std::isfinite(motion.displacement.y))
        throw std::invalid_argument("Warning displacement must be finite");
}
AttackClock::AttackClock(AttackTiming timing) : timing_(timing) {
    if (timing.telegraphTicks <= 0 || timing.impactTicks <= 0 || timing.recoveryTicks <= 0)
        throw std::invalid_argument("Attack durations must be positive");
}
void AttackClock::start(int delayTicks) {
    if (delayTicks < 0) throw std::invalid_argument("Attack delay cannot be negative");
    delayTicks_ = delayTicks;
    phaseTick_ = 0;
    phase_ = delayTicks > 0 ? AttackPhase::Waiting : AttackPhase::Telegraph;
    started_ = true;
}
int AttackClock::duration() const {
    switch (phase_) {
    case AttackPhase::Waiting: return delayTicks_;
    case AttackPhase::Telegraph: return timing_.telegraphTicks;
    case AttackPhase::Impact: return timing_.impactTicks;
    case AttackPhase::Recovery: return timing_.recoveryTicks;
    case AttackPhase::Finished: return 1;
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
    }
    return false;
}
float AttackClock::progress() const {
    return finished() ? 1.0f : static_cast<float>(phaseTick_) / static_cast<float>(duration());
}
float AttackClock::motionProgress() const {
    if (!started_ || phase_ == AttackPhase::Waiting) return 0.0f;
    return phase_ == AttackPhase::Telegraph ? progress() : 1.0f;
}
} // namespace demo
