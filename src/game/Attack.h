#pragma once
#include "game/Geometry.h"

namespace demo {
enum class AttackPhase { Waiting, Telegraph, Impact, Recovery, Finished };
enum class AttackKind { HalfPlane, OutsideCircle, Line };
struct AttackTiming { int telegraphTicks = 240; int impactTicks = 24; int recoveryTicks = 90; };
// Total translation during the warning, in logical screen units. Frozen at impact.
struct WarningMotion { Vec2 displacement{}; };
void validateMotion(WarningMotion motion);

struct AttackSnapshot {
    AttackKind kind = AttackKind::HalfPlane;
    AttackPhase phase = AttackPhase::Finished;
    float phaseProgress = 1.0f;
    LineEquation line{};
    HalfPlaneSide side = HalfPlaneSide::Positive;
    Polygon area;
    Vec2 center{};
    float radius = 0.0f;
    float width = 0.0f;
    Vec2 movement{};
    Vec2 arrowOrigin{};
};

// One true return value per start(), exactly on entry into Impact.
class AttackClock {
public:
    explicit AttackClock(AttackTiming timing = {});
    void start(int delayTicks = 0);
    bool step();
    bool finished() const { return phase_ == AttackPhase::Finished; }
    AttackPhase phase() const { return phase_; }
    float progress() const;
    float motionProgress() const;
private:
    int duration() const;
    AttackTiming timing_;
    AttackPhase phase_ = AttackPhase::Finished;
    int phaseTick_ = 0;
    int delayTicks_ = 0;
    bool started_ = false;
};
} // namespace demo
