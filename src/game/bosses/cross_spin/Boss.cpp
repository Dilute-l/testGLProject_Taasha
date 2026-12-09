#include "game/bosses/cross_spin/Boss.h"
#include <algorithm>
#include <array>

namespace demo::bosses::cross_spin {
namespace {
constexpr int warningTicks = 2 * attackTickRate;
constexpr int rotationTicks = attackTickRate / 2; // .5 seconds = 60 ticks.
constexpr int recoveryTicks = 90;
constexpr double angularSpeed = 90.0 * attackTickRate / rotationTicks;
constexpr float pivotOffsetRatio = .25f; // Offset on EACH axis from the arena center.
}
Boss::Boss(Rect arena, std::uint32_t seed)
    : arena_(arena), attacks_(arena,{warningTicks,rotationTicks,recoveryTicks}), seed_(seed), random_(seed) {}
void Boss::reset() { random_.seed(seed_); }
std::vector<AttackInstance> Boss::nextWave(int delay) {
    const Vec2 center{arena_.x+arena_.width*.5f, arena_.y+arena_.height*.5f};
    const float safeRadius = std::min(arena_.width,arena_.height) * .34f;
    const float offset = std::min(arena_.width,arena_.height) * pivotOffsetRatio;
    const std::array<Vec2,4> pivots{{
        {center.x-offset,center.y-offset}, {center.x+offset,center.y-offset},
        {center.x-offset,center.y+offset}, {center.x+offset,center.y+offset}
    }};
    // Uniformly draw two DIFFERENT candidate points without replacement.
    const int first = std::uniform_int_distribution<int>(0,3)(random_);
    int second = std::uniform_int_distribution<int>(0,2)(random_);
    if (second >= first) ++second;
    const RotatingLineTiming timing{warningTicks,0,rotationTicks,recoveryTicks,60};
    std::vector<AttackInstance> attacks;
    // Empty motion uses the 2-second constructor timing, rather than the generic 3.5-second sequence.
    attacks.emplace_back(attacks_.outsideCircle(center,safeRadius,{},delay));
    // One independent fair bit is drawn for EACH line, on EVERY release.
    const auto speed = [&] { return (random_() & 1u) ? angularSpeed : -angularSpeed; };
    for (const int index : {first,second}) {
        const Vec2 pivot = pivots[index];
        // The initial line connects this pivot and the arena midpoint; rotation then keeps the pivot fixed.
        const double a = center.y-pivot.y;
        const double b = pivot.x-center.x;
        const LineEquation line{a,b,-a*center.x-b*center.y};
        attacks.emplace_back(attacks_.rotatingLine(pivot,line,32,speed(),timing,delay));
    }
    return attacks;
}
}
