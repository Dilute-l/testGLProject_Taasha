#include "game/BattleWorld.h"
#include "game/bosses/cross_spin/Boss.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace demo {
BattleWorld::BattleWorld(BattleConfig config)
    : config_(config), boss_(std::make_unique<bosses::cross_spin::Boss>(
          config.arena,config.bossSeed ? *config.bossSeed : std::random_device{}())) {
    validateArena(config.arena);
    if (config.maxHp <= 0 || !std::isfinite(config.playerRadius) || config.playerRadius <= 0 ||
        config.arena.width <= 2 * config.playerRadius || config.arena.height <= 2 * config.playerRadius ||
        !std::isfinite(config.moveSpeed) || config.moveSpeed <= 0 ||
        !std::isfinite(config.slowSpeed) || config.slowSpeed <= 0)
        throw std::invalid_argument("Invalid battle configuration");
    reset();
}
void BattleWorld::add(Attack attack) {
    if (attacks_.size() >= BattleConfig::maxAttacks) throw std::length_error("At most 32 simultaneous attacks");
    attacks_.push_back(std::move(attack));
}
void BattleWorld::addAttack(HalfPlaneAttack attack) { add(std::move(attack)); }
void BattleWorld::addAttack(OutsideCircleAttack attack) { add(std::move(attack)); }
void BattleWorld::addAttack(LineAttack attack) { add(std::move(attack)); }
void BattleWorld::addAttack(RotatingLineAttack attack) { add(std::move(attack)); }

void BattleWorld::spawnWave(int delay) {
    for (auto& attack : boss_->nextWave(delay)) add(std::move(attack));
}

void BattleWorld::reset() {
    player_ = {config_.arena.x + config_.arena.width * 0.25f, config_.arena.y + config_.arena.height * 0.65f};
    hp_ = config_.maxHp;
    damageFlashTicks_ = resolvedAttacks_ = dodgedAttacks_ = 0;
    boss_->reset();
    attacks_.clear();
    if (config_.autoDemo) spawnWave(90);
}
void BattleWorld::step(const InputFrame& input) {
    if (hp_ <= 0) return;
    if (damageFlashTicks_ > 0) --damageFlashTicks_;
    const float length = std::hypot(input.moveX, input.moveY);
    const float scale = (input.slow ? config_.slowSpeed : config_.moveSpeed) * BattleConfig::fixedDt / std::max(length, 1.0f);
    player_.x = std::clamp(player_.x + input.moveX * scale, config_.arena.x + config_.playerRadius,
                          config_.arena.x + config_.arena.width - config_.playerRadius);
    player_.y = std::clamp(player_.y + input.moveY * scale, config_.arena.y + config_.playerRadius,
                          config_.arena.y + config_.arena.height - config_.playerRadius);
    for (auto& attack : attacks_) {
        std::visit([&](auto& instance) {
            const auto damage = [&] {
                hp_ = std::max(0, hp_ - 1);
                damageFlashTicks_ = 36;
            };
            const bool query = instance.step();
            using Instance = std::decay_t<decltype(instance)>;
            if constexpr (std::is_same_v<Instance, RotatingLineAttack>) {
                if (instance.justStartedRotating()) ++resolvedAttacks_;
                if (query && instance.tryHitCircle(player_, config_.playerRadius)) damage();
                if (instance.justStoppedRotating() && !instance.hasHitTarget()) ++dodgedAttacks_;
            } else {
                if (!query) return;
                ++resolvedAttacks_;
                if (instance.hitsCircle(player_, config_.playerRadius)) damage();
                else ++dodgedAttacks_;
            }
        }, attack);
    }
    attacks_.erase(std::remove_if(attacks_.begin(), attacks_.end(), [](const auto& attack) {
        return std::visit([](const auto& instance) { return instance.finished(); }, attack);
    }), attacks_.end());
    if (attacks_.empty() && config_.autoDemo && hp_ > 0) { spawnWave(0); }
}
BattleSnapshot BattleWorld::snapshot() const {
    BattleSnapshot result{config_.arena, {}, player_, config_.playerRadius, hp_, config_.maxHp,
                          resolvedAttacks_, dodgedAttacks_, damageFlashTicks_ > 0, hp_ > 0};
    for (const auto& attack : attacks_)
        result.attacks.push_back(std::visit([](const auto& instance) { return instance.snapshot(); }, attack));
    return result;
}
} // namespace demo
