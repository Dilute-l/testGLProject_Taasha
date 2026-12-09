#include "game/Boss.h"
#include <utility>

namespace demo {
Boss::Boss(Rect arena, AttackTiming timing) : arena_(arena), timing_(timing) {
    validateArena(arena);
    AttackClock validateTiming(timing);
}
WarningMotion Boss::defaultMotion(Vec2 displacement) {
    return WarningMotion::sequence({
        WarningSegment::holdSeconds(2.5),
        WarningSegment::moveSeconds(0.5, displacement),
        WarningSegment::holdSeconds(0.5)
    });
}
HalfPlaneAttack Boss::halfPlane(LineEquation equation, HalfPlaneSide side, WarningMotion motion, int delay) const {
    HalfPlaneAttack attack(arena_, timing_);
    attack.start(equation, side, delay, std::move(motion));
    return attack;
}
OutsideCircleAttack Boss::outsideCircle(Vec2 center, float radius, WarningMotion motion, int delay) const {
    OutsideCircleAttack attack(arena_, timing_);
    attack.start(center, radius, delay, std::move(motion));
    return attack;
}
LineAttack Boss::line(LineEquation equation, float width, WarningMotion motion, int delay) const {
    LineAttack attack(arena_, timing_);
    attack.start(equation, width, delay, std::move(motion));
    return attack;
}
RotatingLineAttack Boss::rotatingLine(Vec2 center, LineEquation equation, float width, double speed,
                                      RotatingLineTiming timing, int delay) const {
    RotatingLineAttack attack(arena_, timing);
    attack.start(center, equation, width, speed, delay);
    return attack;
}
void Boss::reset() { nextWave_ = 0; }
std::vector<BossAttack> Boss::nextWave(int delay) {
    const float cx = arena_.x + arena_.width * 0.5f;
    const float cy = arena_.y + arena_.height * 0.5f;
    std::vector<BossAttack> attacks;
    switch (nextWave_) {
    case 0:
        attacks.emplace_back(rotatingLine({cx,cy},{0,1,-cy},52,45.0,{},delay));
        break;
    case 1:
        attacks.emplace_back(halfPlane({1,0,-(cx+110)},HalfPlaneSide::Positive,defaultMotion({-170,0}),delay));
        attacks.emplace_back(line({1,0,-(cx-230)},100,defaultMotion({220,0}),delay));
        break;
    case 2:
        attacks.emplace_back(outsideCircle({cx-150,cy},155,defaultMotion({240,-20}),delay));
        attacks.emplace_back(line({1,-1,-(cx-cy+170)},75,defaultMotion({-140,0}),delay));
        attacks.emplace_back(line({0,1,-(cy+100)},65,defaultMotion({0,-130}),delay));
        break;
    case 3:
        attacks.emplace_back(outsideCircle({cx+140,cy-20},165,defaultMotion({-190,35}),delay));
        attacks.emplace_back(halfPlane({1,1,-(cx+cy+50)},HalfPlaneSide::Positive,defaultMotion({110,70}),delay));
        break;
    }
    nextWave_ = (nextWave_ + 1) % 1;
    return attacks;
}
} // namespace demo
