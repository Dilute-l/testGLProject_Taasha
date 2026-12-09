#pragma once
#include "game/HalfPlaneAttack.h"
#include "game/OutsideCircleAttack.h"
#include "game/LineAttack.h"
#include "game/RotatingLineAttack.h"
#include <variant>

namespace demo {
using AttackInstance = std::variant<HalfPlaneAttack, OutsideCircleAttack, LineAttack, RotatingLineAttack>;
}
