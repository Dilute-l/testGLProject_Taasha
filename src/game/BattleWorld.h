#pragma once
#include "game/HalfPlaneAttack.h"
#include "game/LineAttack.h"
#include "game/OutsideCircleAttack.h"
#include <variant>

namespace demo {
struct InputFrame { float moveX = 0; float moveY = 0; bool slow = false; };
struct BattleConfig {
    static constexpr int tickRate = 120;
    static constexpr float fixedDt = 1.0f / tickRate;
    static constexpr std::size_t maxAttacks = 32;
    Rect arena{64, 144, 1152, 448};
    float playerRadius = 12;
    float moveSpeed = 320;
    float slowSpeed = 140;
    int maxHp = 5;
    bool autoDemo = true;
    AttackTiming timing{};
};
struct BattleSnapshot {
    Rect arena;
    std::vector<AttackSnapshot> attacks;
    Vec2 player;
    float playerRadius;
    int hp;
    int maxHp;
    int resolvedAttacks;
    int dodgedAttacks;
    bool damageFlash;
    bool alive;
};
class BattleWorld {
public:
    explicit BattleWorld(BattleConfig config = {});
    void reset();
    void step(const InputFrame& input);
    BattleSnapshot snapshot() const;
    // Disable autoDemo for custom encounters. Each instance owns its own clock and movement.
    void addAttack(HalfPlaneAttack attack);
    void addAttack(OutsideCircleAttack attack);
    void addAttack(LineAttack attack);
private:
    using Attack = std::variant<HalfPlaneAttack, OutsideCircleAttack, LineAttack>;
    void add(Attack attack);
    void spawnWave(int delayTicks);
    BattleConfig config_;
    std::vector<Attack> attacks_;
    Vec2 player_;
    int hp_ = 0;
    int damageFlashTicks_ = 0;
    int resolvedAttacks_ = 0;
    int dodgedAttacks_ = 0;
    int wave_ = 0;
};
} // namespace demo
