#pragma once
#include "game/Attack.h"
#include <cstdint>
#include <unordered_map>

namespace demo {
struct RotatingLineTiming {
    int telegraphTicks = 300;
    int pauseTicks = 120;
    int rotationTicks = 480;
    int recoveryTicks = 90;
    int hitIntervalTicks = 60;
    static RotatingLineTiming seconds(double warning, double pause, double rotation,
                                      double hitInterval = 0.5, double recovery = 0.75);
};

// Infinite strip rotating around a fixed point. Positive degrees/second is clockwise (screen y down).
class RotatingLineAttack {
public:
    explicit RotatingLineAttack(Rect arena, RotatingLineTiming timing = {});
    // The supplied line must pass through center (within 1e-4 logical units).
    void start(Vec2 center, LineEquation initialLine, float width,
               double angularVelocityDegreesPerSecond, int delayTicks = 0);
    // True on EVERY active rotation tick, including the start and end instants.
    bool step();
    // Pure collision query, gated to rotation; includes the region swept since the previous tick.
    bool hitsCircle(Vec2 center, float radius) const;
    // Collision plus per-target repeat-hit interval. Does not modify HP. Distinct targets need IDs.
    bool tryHitCircle(Vec2 center, float radius, std::uint64_t targetId = 0);
    bool hasHitTarget(std::uint64_t targetId = 0) const;
    bool justStartedRotating() const { return justStarted_; }
    bool justStoppedRotating() const { return justStopped_; }
    bool finished() const { return phase_ == AttackPhase::Finished; }
    AttackSnapshot snapshot() const;
private:
    void updateGeometry();
    float phaseProgress() const;
    std::int64_t rotationStartTick() const;
    std::int64_t rotationEndTick() const;
    Rect arena_;
    RotatingLineTiming timing_;
    AttackPhase phase_ = AttackPhase::Finished;
    Vec2 center_{};
    LineEquation initialLine_;
    LineEquation line_;
    LineEquation previousLine_;
    Polygon area_;
    float width_ = 0;
    double speed_ = 0;
    double angle_ = 0;
    double previousAngle_ = 0;
    std::int64_t elapsed_ = 0;
    int delayTicks_ = 0;
    bool justStarted_ = false;
    bool justStopped_ = false;
    std::unordered_map<std::uint64_t, std::int64_t> lastHits_;
};
} // namespace demo
