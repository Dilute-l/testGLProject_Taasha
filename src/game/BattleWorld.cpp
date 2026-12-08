#include "game/BattleWorld.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace demo {
BattleWorld::BattleWorld(BattleConfig config) : config_(config) {
    validateArena(config.arena);
    AttackClock validateTiming(config.timing);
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

void BattleWorld::spawnWave(int delay) {
    const auto r = config_.arena;
    const float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f;
    if (wave_ % 3 == 0) {
        HalfPlaneAttack half(r, config_.timing);
        half.start({1, 0, -(cx + 110)}, HalfPlaneSide::Positive, delay, {{-170, 0}});
        addAttack(std::move(half));
        LineAttack beam(r, config_.timing);
        beam.start({1, 0, -(cx - 230)}, 100, delay, {{220, 0}});
        addAttack(std::move(beam));
    } else if (wave_ % 3 == 1) {
        OutsideCircleAttack circle(r, config_.timing);
        circle.start({cx - 150, cy}, 155, delay, {{240, -20}});
        addAttack(std::move(circle));
        LineAttack beam(r, config_.timing);
        beam.start({1, -1, -(cx - cy + 170)}, 75, delay, {{-140, 0}});
        addAttack(std::move(beam));
        LineAttack crossing(r, config_.timing);
        crossing.start({0, 1, -(cy + 100)}, 65, delay, {{0, -130}});
        addAttack(std::move(crossing));
    } else {
        OutsideCircleAttack circle(r, config_.timing);
        circle.start({cx + 140, cy - 20}, 165, delay, {{-190, 35}});
        addAttack(std::move(circle));
        HalfPlaneAttack half(r, config_.timing);
        half.start({1, 1, -(cx + cy + 50)}, HalfPlaneSide::Positive, delay, {{110, 70}});
        addAttack(std::move(half));
    }
}
void BattleWorld::reset() {
    player_ = {config_.arena.x + config_.arena.width * 0.25f, config_.arena.y + config_.arena.height * 0.65f};
    hp_ = config_.maxHp;
    damageFlashTicks_ = resolvedAttacks_ = dodgedAttacks_ = wave_ = 0;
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
            if (!instance.step()) return;
            ++resolvedAttacks_;
            if (instance.hitsCircle(player_, config_.playerRadius)) {
                hp_ = std::max(0, hp_ - 1);
                damageFlashTicks_ = 36;
            } else ++dodgedAttacks_;
        }, attack);
    }
    attacks_.erase(std::remove_if(attacks_.begin(), attacks_.end(), [](const auto& attack) {
        return std::visit([](const auto& instance) { return instance.finished(); }, attack);
    }), attacks_.end());
    if (attacks_.empty() && config_.autoDemo && hp_ > 0) { ++wave_; spawnWave(0); }
}
BattleSnapshot BattleWorld::snapshot() const {
    BattleSnapshot result{config_.arena, {}, player_, config_.playerRadius, hp_, config_.maxHp,
                          resolvedAttacks_, dodgedAttacks_, damageFlashTicks_ > 0, hp_ > 0};
    for (const auto& attack : attacks_)
        result.attacks.push_back(std::visit([](const auto& instance) { return instance.snapshot(); }, attack));
    return result;
}
} // namespace demo
