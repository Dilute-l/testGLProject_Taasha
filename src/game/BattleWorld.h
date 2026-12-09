#pragma once
#include "game/bosses/IBoss.h"
#include <cstdint>
#include <memory>
#include <optional>

namespace demo {
struct InputFrame { float moveX = 0; float moveY = 0; bool slow = false; };
struct BattleConfig {
    static constexpr int tickRate = attackTickRate;
    static constexpr float fixedDt = 1.0f / tickRate;
    static constexpr std::size_t maxAttacks = 32;
    Rect arena{64, 144, 1152, 448};
    float playerRadius = 12;
    float moveSpeed = 320;
    float slowSpeed = 140;
    int maxHp = 5;
    bool autoDemo = true;
    std::optional<std::uint32_t> bossSeed; // Random at startup when omitted; fixed for repeatable experiments.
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
    void addAttack(RotatingLineAttack attack);
private:
    using Attack = AttackInstance;
    void add(Attack attack);
    void spawnWave(int delayTicks);
    BattleConfig config_;
    std::unique_ptr<bosses::IBoss> boss_;
    std::vector<Attack> attacks_;
    Vec2 player_;
    int hp_ = 0;
    int damageFlashTicks_ = 0;
    int resolvedAttacks_ = 0;
    int dodgedAttacks_ = 0;
};
} // namespace demo
