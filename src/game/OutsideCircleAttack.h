#pragma once
#include "game/Attack.h"

namespace demo {
// The safe disk is excluded. Contact with its boundary counts as a hit.
class OutsideCircleAttack {
public:
    explicit OutsideCircleAttack(Rect arena, AttackTiming timing = {});
    // Segment durations sum to the warning duration; settlement happens after the final hold.
    void start(Vec2 safeCenter, float safeRadius, int delayTicks = 0, WarningMotion motion = {});
    bool step();
    bool hitsCircle(Vec2 center, float radius) const;
    bool finished() const { return clock_.finished(); }
    AttackSnapshot snapshot() const;
private:
    void updateGeometry();
    Rect arena_;
    AttackClock clock_;
    Vec2 initialCenter_{};
    Vec2 center_{};
    float radius_ = 0.0f;
    WarningMotion motion_;
    bool started_ = false;
};
} // namespace demo
