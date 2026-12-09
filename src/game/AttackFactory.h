#pragma once
#include "game/AttackInstance.h"

namespace demo {
// Shared construction helpers. Encounter order belongs to each boss's namespace.
class AttackFactory {
public:
    explicit AttackFactory(Rect arena, AttackTiming timing = {});
    static WarningMotion defaultMotion(Vec2 displacement = {});
    HalfPlaneAttack halfPlane(LineEquation line, HalfPlaneSide side = HalfPlaneSide::Positive,
                              WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    OutsideCircleAttack outsideCircle(Vec2 center, float radius,
                                      WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    LineAttack line(LineEquation centerLine, float width,
                    WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    RotatingLineAttack rotatingLine(Vec2 center, LineEquation initialLine, float width,
                                    double degreesPerSecond, RotatingLineTiming timing = {}, int delayTicks = 0) const;
private:
    Rect arena_;
    AttackTiming timing_;
};
}
