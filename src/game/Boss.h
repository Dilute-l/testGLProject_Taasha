#pragma once
#include "game/HalfPlaneAttack.h"
#include "game/OutsideCircleAttack.h"
#include "game/LineAttack.h"
#include "game/RotatingLineAttack.h"
#include <variant>

namespace demo {
using BossAttack = std::variant<HalfPlaneAttack, OutsideCircleAttack, LineAttack, RotatingLineAttack>;

// Creates initialized attacks and owns encounter sequencing. BattleWorld owns released instances.
class Boss {
public:
    explicit Boss(Rect arena, AttackTiming timing = {});
    static WarningMotion defaultMotion(Vec2 displacement = {});

    // These methods RETURN started instances; pass them to BattleWorld::addAttack() to release them.
    HalfPlaneAttack halfPlane(LineEquation line, HalfPlaneSide side = HalfPlaneSide::Positive,
                              WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    OutsideCircleAttack outsideCircle(Vec2 center, float radius,
                                      WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    LineAttack line(LineEquation centerLine, float width,
                    WarningMotion motion = defaultMotion(), int delayTicks = 0) const;
    RotatingLineAttack rotatingLine(Vec2 center, LineEquation initialLine, float width,
                                    double degreesPerSecond, RotatingLineTiming timing = {}, int delayTicks = 0) const;

    void reset();
    std::vector<BossAttack> nextWave(int delayTicks = 0);
private:
    Rect arena_;
    AttackTiming timing_;
    int nextWave_ = 0;
};
} // namespace demo
