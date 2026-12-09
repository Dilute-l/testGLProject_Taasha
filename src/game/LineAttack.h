#pragma once
#include "game/Attack.h"

namespace demo {
// An infinite straight laser strip, clipped to the arena. Width is the FULL width.
class LineAttack {
public:
    explicit LineAttack(Rect arena, AttackTiming timing = {});
    // Supports the same hold/move WarningMotion sequence as the other attack types.
    void start(LineEquation centerLine, float width, int delayTicks = 0, WarningMotion motion = {});
    bool step();
    bool hitsCircle(Vec2 center, float radius) const;
    bool finished() const { return clock_.finished(); }
    AttackSnapshot snapshot() const;
private:
    void updateGeometry();
    Rect arena_;
    AttackClock clock_;
    LineEquation initialLine_;
    LineEquation line_;
    float width_ = 0.0f;
    WarningMotion motion_;
    Polygon area_;
};
} // namespace demo
