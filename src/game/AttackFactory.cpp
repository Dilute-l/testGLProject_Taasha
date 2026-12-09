#include "game/AttackFactory.h"
#include <utility>

namespace demo {
AttackFactory::AttackFactory(Rect arena, AttackTiming timing) : arena_(arena), timing_(timing) {
    validateArena(arena);
    AttackClock validateTiming(timing);
}
WarningMotion AttackFactory::defaultMotion(Vec2 displacement) {
    return WarningMotion::sequence({WarningSegment::holdSeconds(2.5),
        WarningSegment::moveSeconds(0.5, displacement), WarningSegment::holdSeconds(0.5)});
}
HalfPlaneAttack AttackFactory::halfPlane(LineEquation line, HalfPlaneSide side, WarningMotion motion, int delay) const {
    HalfPlaneAttack attack(arena_, timing_);
    attack.start(line, side, delay, std::move(motion));
    return attack;
}
OutsideCircleAttack AttackFactory::outsideCircle(Vec2 center, float radius, WarningMotion motion, int delay) const {
    OutsideCircleAttack attack(arena_, timing_);
    attack.start(center, radius, delay, std::move(motion));
    return attack;
}
LineAttack AttackFactory::line(LineEquation line, float width, WarningMotion motion, int delay) const {
    LineAttack attack(arena_, timing_);
    attack.start(line, width, delay, std::move(motion));
    return attack;
}
RotatingLineAttack AttackFactory::rotatingLine(Vec2 center, LineEquation line, float width, double speed,
                                              RotatingLineTiming timing, int delay) const {
    RotatingLineAttack attack(arena_, timing);
    attack.start(center, line, width, speed, delay);
    return attack;
}
}
