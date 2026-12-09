#include "game/HalfPlaneAttack.h"
#include "game/LineAttack.h"
#include "game/OutsideCircleAttack.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<typename Action> void rejects(Action action) {
    try { action(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid warning sequence was accepted");
}
demo::WarningMotion sequence() {
    using Segment = demo::WarningSegment;
    return demo::WarningMotion::sequence({
        Segment::holdTicks(3),
        Segment::moveTicks(4, {40, 0}),
        Segment::holdTicks(2),
        Segment::moveTicks(2, {-20, 0}),
        Segment::holdTicks(3)
    });
}
float position(const demo::AttackSnapshot& snapshot) {
    return snapshot.kind == demo::AttackKind::OutsideCircle ? snapshot.center.x : static_cast<float>(-snapshot.line.c);
}
template<typename Attack> void verifySequence(Attack& attack) {
    require(position(attack.snapshot()) == 20 && !attack.step() && !attack.step(),
            "Pre-warning delay must not move or resolve the attack");
    require(attack.snapshot().phase == demo::AttackPhase::Telegraph, "Delay must end at warning start");
    const float expected[] = {20,20,20,20,30,40,50,60,60,60,50,40,40,40,40};
    for (int tick = 0; tick <= 14; ++tick) {
        const auto snapshot = attack.snapshot();
        require(std::abs(position(snapshot) - expected[tick]) < 0.001f, "Incorrect position at a segment boundary");
        const bool moving = (tick >= 3 && tick < 7) || (tick >= 9 && tick < 11);
        require(snapshot.moving == moving, "Moving flag must reflect the current segment");
        const float direction = tick < 7 ? 40.0f : tick < 11 ? -20.0f : 0.0f;
        require(snapshot.movement.x == direction, "Arrow must show current/next movement and disappear in final hold");
        if (tick == 14) {
            require(snapshot.phase == demo::AttackPhase::Impact, "Damage must occur after the trailing hold");
            break;
        }
        require(!attack.finished() && attack.step() == (tick == 13), "Attack must resolve once at tick 14, not at its base duration");
    }
    if (attack.snapshot().kind == demo::AttackKind::OutsideCircle) {
        require(attack.hitsCircle({20,50},1) && !attack.hitsCircle({40,50},1), "Circle must hit using final safe center");
    } else {
        require(!attack.hitsCircle({20,50},1) && attack.hitsCircle({40,50},1), "Line-based attack must use final boundary");
    }
    for (int i = 0; i < 20; ++i) {
        require(!attack.step(), "Impact/recovery must not resolve again");
        require(position(attack.snapshot()) == 40 && !attack.snapshot().moving, "Final geometry must remain frozen");
    }
    require(attack.finished(), "Attack must finish normally");
}
}

int main() {
    try {
        const demo::Rect arena{0,0,100,100};
        // A sequence overrides the two-tick fallback; it must last exactly 14 visible warning ticks.
        const demo::AttackTiming timing{2,3,2};
        demo::HalfPlaneAttack half(arena,timing);
        half.start({1,0,-20},demo::HalfPlaneSide::Positive,2,sequence());
        verifySequence(half);
        demo::LineAttack beam(arena,timing);
        beam.start({1,0,-20},10,2,sequence());
        verifySequence(beam);
        demo::OutsideCircleAttack circle(arena,timing);
        circle.start({20,50},8,2,sequence());
        verifySequence(circle);

        using Segment = demo::WarningSegment;
        const auto roundTrip = demo::WarningMotion::sequence({
            Segment::moveTicks(2,{10,20}), Segment::holdTicks(1),
            Segment::moveTicks(2,{-10,-20}), Segment::holdTicks(1)
        });
        circle.start({20,20},8,0,roundTrip);
        require(circle.snapshot().movement.x == 10, "Zero-net paths must still advertise their first movement");
        circle.step(); circle.step();
        require(circle.snapshot().center.x == 30 && circle.snapshot().center.y == 40 &&
                circle.snapshot().movement.x == -10 && !circle.snapshot().moving, "Intermediate hold must preserve endpoint and show reversal");
        for (int i = 0; i < 3; ++i) require(!circle.step(), "Round trip must not hit before final hold");
        require(circle.snapshot().center.x == 20 && circle.snapshot().center.y == 20 &&
                circle.snapshot().movement.x == 0 && circle.step(), "Round trip must settle at its initial position before impact");

        const auto tangentFirst = demo::WarningMotion::sequence({Segment::holdTicks(1),
            Segment::moveTicks(2,{0,30}), Segment::moveTicks(2,{20,0}), Segment::holdTicks(1)});
        half.start({1,0,-20},demo::HalfPlaneSide::Positive,0,tangentFirst);
        require(half.snapshot().movement.x == 20 && !half.snapshot().moving,
                "Line arrows must skip upcoming tangential motion");
        half.step(); half.step();
        require(half.snapshot().line.c == -20 && !half.snapshot().moving, "Tangential segments must hold line geometry");
        half.start({1,3,-20},demo::HalfPlaneSide::Positive,0,
            demo::WarningMotion::sequence({Segment::holdTicks(1),Segment::moveTicks(2,{30,-10}),
                                          Segment::moveTicks(2,{10,30}),Segment::holdTicks(1)}));
        require(half.snapshot().movement.x > 0.9f && half.snapshot().movement.y > 2.9f,
                "Diagonal arrows must skip tangent segments despite normal-vector roundoff");

        // Restarting with no sequence must restore the original clock and discard old segment state.
        circle.start({20,20},8);
        require(circle.snapshot().movement.x == 0 && !circle.step() && circle.step(), "Restart must reset warning duration and motion");
        const auto stationary = demo::WarningMotion::sequence({Segment::holdTicks(2),Segment::holdTicks(3)});
        circle.start({20,20},8,0,stationary);
        for (int i = 0; i < 4; ++i) require(!circle.step(), "Hold-only sequence must respect its total duration");
        require(circle.snapshot().center.x == 20 && circle.snapshot().movement.x == 0 && circle.step(),
                "Hold-only sequence must remain stationary and resolve once");

        require(Segment::holdSeconds(0.5).durationTicks == 60 && Segment::moveSeconds(0.1,{1,0}).durationTicks == 12,
                "Seconds interface must use the same 120 Hz clock as the game");
        rejects([] { demo::WarningMotion::sequence({}); });
        rejects([] { demo::WarningMotion::sequence({Segment::holdTicks(0)}); });
        rejects([] { demo::WarningMotion::sequence({Segment::moveTicks(-1,{1,0})}); });
        rejects([] { demo::WarningMotion::sequence({Segment::holdTicks(std::numeric_limits<int>::max()),Segment::holdTicks(1)}); });
        rejects([] { demo::WarningMotion::sequence({Segment::moveTicks(1,{std::numeric_limits<float>::infinity(),0})}); });
        rejects([] { demo::WarningMotion::sequence({Segment::moveTicks(1,{std::numeric_limits<float>::max(),0}),
                                                  Segment::moveTicks(1,{std::numeric_limits<float>::max(),0})}); });
        rejects([] { Segment::holdSeconds(0); });
        rejects([] { Segment::holdSeconds(1e-9); });
        rejects([] { Segment::holdSeconds(std::numeric_limits<double>::infinity()); });
        rejects([] { Segment::holdSeconds(std::numeric_limits<double>::quiet_NaN()); });
        std::cout << "PASS: three shapes, hold/move/reverse boundaries, trailing settle, single hit, arrows, reuse, validation\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
