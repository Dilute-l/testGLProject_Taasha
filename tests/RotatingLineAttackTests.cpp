#include "game/RotatingLineAttack.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool condition,const char* message) {
    if(!condition) throw std::runtime_error(message);
}
template<typename Action> void rejects(Action action) {
    try { action(); }
    catch(const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid rotating-line input accepted");
}
void ticks(demo::RotatingLineAttack& attack,int count) { for(int i=0;i<count;++i) attack.step(); }
}

int main() {
    try {
        const demo::Rect arena{0,0,100,100};
        demo::RotatingLineAttack attack(arena,{2,3,120,2,4});
        require(attack.finished() && !attack.step() && !attack.hitsCircle({50,50},1),"Unstarted rotation must be harmless");
        attack.start({50,50},{0,1,-50},4,90);
        require(!attack.tryHitCircle({50,50},1),"Warning must not hit");
        require(!attack.step() && !attack.step() && attack.snapshot().phase==demo::AttackPhase::Pause,
                "Warning must transition into a separate post-warning pause");
        require(attack.snapshot().rotationDegrees==0 && !attack.tryHitCircle({50,50},1),"Pause must stay fixed and harmless");
        require(!attack.step() && !attack.step() && attack.step() && attack.justStartedRotating(),
                "Rotation must begin only after the full pause");
        require(attack.snapshot().rotationDegrees==0 && attack.tryHitCircle({50,50},1,7),"Starting angle must be collidable");
        require(!attack.tryHitCircle({50,50},1,7) && attack.tryHitCircle({50,50},1,8),
                "Repeat interval must deduplicate each target independently");
        ticks(attack,3);
        require(!attack.tryHitCircle({50,50},1,7),"Repeat hit must wait for its full interval");
        attack.step();
        require(attack.tryHitCircle({50,50},1,7) && attack.tryHitCircle({50,50},1,99),
                "Persistent damage and targets entering after activation must both work");
        ticks(attack,56); // elapsed 65, rotation age 60 ticks = .5 s = 45 degrees.
        auto state=attack.snapshot();
        require(std::abs(state.rotationDegrees-45)<1e-9 && std::abs(demo::evaluateLine(state.line,{50,50}))<1e-9,
                "Angular velocity must use degrees per second and keep the pivot on the line");
        require(attack.hitsCircle({75,75},1) && !attack.hitsCircle({75,25},1),"Positive angular velocity must rotate clockwise in screen coordinates");
        ticks(attack,60);
        require(attack.snapshot().rotationDegrees==90 && attack.hitsCircle({50,85},1),"Final rotation instant must still collide");
        require(!attack.step() && attack.justStoppedRotating() && !attack.hitsCircle({50,50},1),"Recovery must immediately disable collision");
        require(attack.snapshot().rotationDegrees==90 && !attack.step() && attack.finished(),"Recovery must freeze the endpoint and finish");

        attack.start({50,50},{0,1e6,-50e6},4,-90);
        ticks(attack,65);
        state=attack.snapshot();
        require(std::abs(state.rotationDegrees+45)<1e-9 && attack.hitsCircle({75,25},1) && !attack.hitsCircle({75,75},1),
                "Negative speed and scaled line coefficients must be supported");
        require(!attack.hasHitTarget(7),"Restart must clear previous target-hit history");
        require(!attack.hitsCircle({-50,-50},1),"All collision must remain clipped to the arena");

        // One logic tick rotates by 90 degrees. The diagonal is not in either endpoint strip.
        demo::RotatingLineAttack fast(arena,{1,0,2,1,1});
        fast.start({50,50},{0,1,-50},1,10800);
        require(fast.step() && !fast.hitsCircle({75,75},0),"Initial horizontal strip should not reach the diagonal");
        require(fast.step() && fast.hitsCircle({75,75},0) && !fast.hitsCircle({75,25},0),
                "Swept collision must cover the correct intermediate quadrant without false opposite hits");
        require(fast.hitsCircle({25,25},0) && !fast.hitsCircle({25,75},0),"Both halves of the infinite strip must sweep correctly");
        require(!fast.hitsCircle({150,150},1),"Swept wedges must also be clipped to the arena");
        fast.start({50,50},{0,1,-50},1,-10800);
        fast.step(); fast.step();
        require(fast.hitsCircle({75,25},0) && !fast.hitsCircle({75,75},0),"Fast counterclockwise sweep must use the opposite quadrant");
        fast.start({50,50},{0,1,-50},1,21600);
        fast.step(); fast.step();
        require(fast.hitsCircle({80,80},0) && fast.hitsCircle({80,20},0),"A half-turn within one tick must cover every line orientation");

        demo::RotatingLineAttack delayed(arena,{1,1,2,1,1});
        delayed.start({50,50},{1,0,-50},10,0,2);
        require(!delayed.step() && delayed.snapshot().phase==demo::AttackPhase::Waiting,"Initial delay must remain invisible");
        require(!delayed.step() && delayed.snapshot().phase==demo::AttackPhase::Telegraph,"Delay must end before warning starts");
        require(!delayed.step() && delayed.step() && delayed.hitsCircle({50,80},1),"Zero angular velocity must work as a persistent fixed laser");

        const auto timing=demo::RotatingLineTiming::seconds(2.5,1,4,.5,.75);
        require(timing.telegraphTicks==300 && timing.pauseTicks==120 && timing.rotationTicks==480 &&
                timing.hitIntervalTicks==60 && timing.recoveryTicks==90,"Seconds interface must use the shared 120 Hz clock");
        rejects([&]{attack.start({50,50},{1,0,0},5,90);});
        rejects([&]{attack.start({50,50},{0,0,0},5,90);});
        rejects([&]{attack.start({50,50},{1,0,-50},0,90);});
        rejects([&]{attack.start({50,50},{1,0,-50},5,std::numeric_limits<double>::infinity());});
        rejects([&]{attack.start({std::numeric_limits<float>::quiet_NaN(),50},{1,0,-50},5,90);});
        rejects([&]{attack.start({50,50},{1,0,-50},5,90,-1);});
        rejects([&]{demo::RotatingLineAttack invalid(arena,{1,-1,1,1,1});});
        rejects([&]{demo::RotatingLineAttack invalid(arena,{1,0,0,1,1});});
        rejects([&]{demo::RotatingLineTiming::seconds(1,-1,1);});
        std::cout<<"PASS: warning/pause, clockwise/counterclockwise, pivot, persistent hits, per-target intervals, swept collision, duration, reset, validation\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<"FAIL: "<<error.what()<<'\n';return 1; }
}
