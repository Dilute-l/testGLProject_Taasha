#pragma once
#include "game/AttackFactory.h"
#include "game/bosses/IBoss.h"
#include <cstdint>
#include <random>

namespace demo::bosses::cross_spin {
// Center safe disk plus two lasers, each pivoting at a distinct randomly chosen diagonal candidate.
class Boss final : public IBoss {
public:
    explicit Boss(Rect arena, std::uint32_t seed);
    void reset() override;
    std::vector<AttackInstance> nextWave(int delayTicks = 0) override;
private:
    Rect arena_;
    AttackFactory attacks_;
    std::uint32_t seed_;
    std::mt19937 random_;
};
}
