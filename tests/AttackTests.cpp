#include "game/HalfPlaneAttack.h"
#include "game/LineAttack.h"
#include "game/OutsideCircleAttack.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool c,const char* message) { if(!c) throw std::runtime_error(message); }
template<typename F> void rejects(F f) {
    try { f(); } catch(const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid input was accepted");
}
template<typename T> void frozen(T& attack) {
    const auto impact=attack.snapshot();
    for(int i=0;i<20;++i) require(!attack.step(),"Damage must not repeat after impact");
    const auto after=attack.snapshot();
    require(after.line.c==impact.line.c && after.center.x==impact.center.x && after.center.y==impact.center.y,
            "Geometry must freeze at impact through recovery and completion");
}
}
int main() {
    try {
        const demo::Rect arena{0,0,100,100};
        const demo::AttackTiming timing{4,3,2};
        demo::OutsideCircleAttack circle(arena,timing);
        require(!circle.step() && !circle.hitsCircle({0,0},1),"Unstarted circle attack must be inactive");
        circle.start({50,50},25);
        require(!circle.hitsCircle({50,50},10),"Entire target inside safe circle must be safe");
        require(circle.hitsCircle({70,50},5),"Safe circle boundary contact must hit");
        require(circle.hitsCircle({80,50},1),"Circle exterior must hit");
        require(!circle.hitsCircle({-50,50},10),"Outside-arena target must not hit");
        circle.start({50,50},60);
        require(!circle.hitsCircle({110,50},20),"Clipped circle-target intersection can remain entirely safe");
        circle.start({50,50},49);
        require(circle.hitsCircle({110,50},10),"Arena-edge contact outside safe disk must hit");
        circle.start({50,50},1000);
        require(!circle.hitsCircle({50,50},100),"A safe disk covering the arena must clear the entire arena");

        circle.start({20,50},10,2,{{60,0}});
        require(!circle.step() && !circle.step() && circle.snapshot().center.x==20,"Waiting must not move circle");
        require(!circle.step() && !circle.step() && circle.snapshot().center.x==50,"Circle must move linearly during warning");
        require(!circle.step() && circle.step() && circle.snapshot().center.x==80,"Circle must reach endpoint on exact impact tick");
        require(circle.hitsCircle({20,50},1) && !circle.hitsCircle({80,50},1),"Circle hit test must use final center");
        frozen(circle);

        demo::LineAttack beam(arena,timing);
        require(!beam.step() && !beam.hitsCircle({50,50},1),"Unstarted beam must be inactive");
        beam.start({1,0,-50},20);
        require(beam.hitsCircle({50,50},0) && beam.hitsCircle({35,50},5) && !beam.hitsCircle({34,50},5),
                "Full laser width and target-radius tangency must be respected");
        require(!beam.hitsCircle({50,150},10),"Beam must be clipped to arena");
        beam.start({1,1,-100},20);
        require(beam.hitsCircle({35,35},12) && !beam.hitsCircle({35,35},10),"Diagonal beam width must use normalized distance");
        beam.start({1e12,0,-50e12},20);
        require(beam.hitsCircle({35,50},5),"Scaling equation must preserve laser width");
        beam.start({1,0,-20},10,0,{{60,0}});
        require(!beam.step() && !beam.step() && beam.snapshot().line.c==-50,"Beam must move during warning");
        require(!beam.step() && beam.step() && beam.hitsCircle({80,50},1) && !beam.hitsCircle({20,50},1),
                "Beam must resolve at final line position");
        frozen(beam);

        demo::HalfPlaneAttack half(arena,timing);
        half.start({1,0,-20},demo::HalfPlaneSide::Positive,0,{{60,0}});
        require(!half.step() && !half.step() && half.snapshot().line.c==-50,"Half-plane must move during warning");
        require(!half.step() && half.step() && !half.hitsCircle({50,50},1),"Half-plane must hit at final position only");
        frozen(half);
        half.start({1,0,-20},demo::HalfPlaneSide::Positive,0,{{0,60}});
        require(half.snapshot().movement.x==0 && half.snapshot().movement.y==0,"Tangential translation must not advertise nonexistent line motion");
        circle.start({20,50},10);
        require(circle.snapshot().center.x==20 && circle.snapshot().movement.x==0,"Restart must reset movement");
        rejects([&]{circle.start({0,0},0);});
        rejects([&]{beam.start({1,0,0},0);});
        rejects([&]{half.start({1,0,0},demo::HalfPlaneSide::Positive,0,{{std::numeric_limits<float>::infinity(),0}});});
        std::cout<<"PASS: circle inversion/clipping, strip width, moving warnings, final-position hits, freeze, reuse, validation\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n';return 1; }
}
