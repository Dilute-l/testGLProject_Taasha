#pragma once
#include "game/AttackInstance.h"
#include <vector>

namespace demo::bosses {
class IBoss {
public:
    virtual ~IBoss() = default;
    virtual void reset() = 0;
    virtual std::vector<AttackInstance> nextWave(int delayTicks = 0) = 0;
};
}
