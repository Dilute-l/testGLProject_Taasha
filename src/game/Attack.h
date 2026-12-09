#pragma once
#include "game/Geometry.h"

namespace demo {
inline constexpr int attackTickRate = 120;
enum class AttackPhase { Waiting, Telegraph, Impact, Recovery, Finished, Pause };
inline bool isWarningPhase(AttackPhase phase) {
    return phase == AttackPhase::Telegraph || phase == AttackPhase::Pause;
}
enum class AttackKind { HalfPlane, OutsideCircle, Line, RotatingLine };
struct AttackTiming { int telegraphTicks = 240; int impactTicks = 24; int recoveryTicks = 90; };
struct WarningSegment {
    int durationTicks;
    Vec2 displacement{}; // Relative to the previous segment's endpoint; zero means hold.
    static WarningSegment holdTicks(int ticks);
    static WarningSegment moveTicks(int ticks, Vec2 displacement);
    static WarningSegment holdSeconds(double seconds);
    static WarningSegment moveSeconds(double seconds, Vec2 displacement);
};
struct WarningMotionSample {
    Vec2 offset{};
    Vec2 movement{}; // Current or next nonzero segment, for the direction arrow.
    bool moving = false;
};
class WarningMotion {
public:
    WarningMotion() = default;
    // Retains the simple linear-motion interface: {{dx,dy}} spans the base warning duration.
    WarningMotion(Vec2 displacement) : displacement_(displacement) {}
    static WarningMotion sequence(std::vector<WarningSegment> segments);
    // Zero means use AttackTiming::telegraphTicks; a sequence supplies its own total duration.
    int durationTicks() const { return totalTicks_; }
    // An optional line normal skips tangential segments when finding the next visible movement.
    WarningMotionSample sample(int elapsedTicks, int fallbackDuration, Vec2 arrowNormal = {}) const;
private:
    friend void validateMotion(const WarningMotion& motion);
    Vec2 displacement_{};
    std::vector<WarningSegment> segments_;
    int totalTicks_ = 0;
};
void validateMotion(const WarningMotion& motion);

struct AttackSnapshot {
    AttackKind kind = AttackKind::HalfPlane;
    AttackPhase phase = AttackPhase::Finished;
    float phaseProgress = 1.0f;
    LineEquation line{};
    HalfPlaneSide side = HalfPlaneSide::Positive;
    Polygon area;
    Vec2 center{};
    float radius = 0.0f;
    float width = 0.0f;
    Vec2 movement{};
    bool moving = false;
    Vec2 arrowOrigin{};
    double angularVelocityDegreesPerSecond = 0.0;
    double rotationDegrees = 0.0;
};

// One true return value per start(), exactly on entry into Impact.
class AttackClock {
public:
    explicit AttackClock(AttackTiming timing = {});
    void start(int delayTicks = 0, int warningTicks = 0);
    bool step();
    bool finished() const { return phase_ == AttackPhase::Finished; }
    AttackPhase phase() const { return phase_; }
    float progress() const;
    int warningElapsedTicks() const;
    int warningDurationTicks() const { return warningTicks_; }
private:
    int duration() const;
    AttackTiming timing_;
    AttackPhase phase_ = AttackPhase::Finished;
    int phaseTick_ = 0;
    int delayTicks_ = 0;
    int warningTicks_;
    bool started_ = false;
};
} // namespace demo
