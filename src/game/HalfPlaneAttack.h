#pragma once
#include "game/Attack.h"

namespace demo {
using HalfPlaneAttackSnapshot = AttackSnapshot;
class HalfPlaneAttack {
public:
    explicit HalfPlaneAttack(Rect arena, AttackTiming timing = {});
    // Positive: ax+by+c >= 0. Negative: <= 0. Tangential translation has no effect.
    // A segmented WarningMotion supplies its own warning duration, including visible holds.
    void start(LineEquation line, HalfPlaneSide side = HalfPlaneSide::Positive,
               int delayTicks = 0, WarningMotion motion = {});
    bool step();
    bool hitsCircle(Vec2 center, float radius) const;
    bool finished() const { return clock_.finished(); }
    HalfPlaneSide side() const { return side_; }
    AttackSnapshot snapshot() const;
private:
    void updateGeometry();
    Rect arena_;
    AttackClock clock_;
    LineEquation initialLine_;
    LineEquation line_;
    HalfPlaneSide side_ = HalfPlaneSide::Positive;
    WarningMotion motion_;
    Polygon area_;
};
} // namespace demo
