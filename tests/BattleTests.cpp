#include "game/BattleWorld.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool c,const char* message) { if(!c) throw std::runtime_error(message); }
void ticks(demo::BattleWorld& w,int n,demo::InputFrame input={}) { for(int i=0;i<n;++i) w.step(input); }
}
int main() {
    try {
        demo::BattleConfig config;
        config.autoDemo=false;
        demo::BattleWorld straight(config),diagonal(config),slow(config);
        const auto start=straight.snapshot().player;
        ticks(straight,20,{1,0,false}); ticks(diagonal,20,{1,1,false}); ticks(slow,20,{1,0,true});
        const auto p=straight.snapshot().player,q=diagonal.snapshot().player;
        require(std::abs(std::hypot(q.x-start.x,q.y-start.y)-(p.x-start.x))<.01f,"Diagonal speed must be normalized");
        require(slow.snapshot().player.x<p.x,"Slow movement must reduce speed");
        ticks(straight,2000,{-1,-1,false});
        const auto clamped=straight.snapshot();
        require(clamped.player.x==clamped.arena.x+clamped.playerRadius &&
                clamped.player.y==clamped.arena.y+clamped.playerRadius,"Player must stay in arena");

        demo::BattleWorld world(config);
        const demo::AttackTiming timing{4,8,2};
        const auto spawn=world.snapshot().player;
        demo::HalfPlaneAttack half(config.arena,timing);
        half.start({1,0,-500},demo::HalfPlaneSide::Positive,1,{{-200,0}});
        demo::OutsideCircleAttack circle(config.arena,timing);
        circle.start(spawn,100,1,{{300,0}});
        demo::LineAttack beam(config.arena,timing);
        beam.start({1,0,-550},50,1,{{-200,0}});
        world.addAttack(half); world.addAttack(circle); world.addAttack(beam);
        ticks(world,4);
        require(world.snapshot().hp==5 && world.snapshot().resolvedAttacks==0,"Moving warnings must never deal early damage");
        ticks(world,1);
        require(world.snapshot().hp==2 && world.snapshot().resolvedAttacks==3,"Each overlapping attack must resolve independently at its final position");
        ticks(world,9);
        require(world.snapshot().hp==2 && world.snapshot().resolvedAttacks==3,"Impact must not repeat damage");
        ticks(world,1);
        require(world.snapshot().attacks.empty(),"Finished attacks must be removed");
        demo::OutsideCircleAttack lethal(config.arena,{1,5,1});
        lethal.start({-1000,-1000},1);
        world.addAttack(lethal); world.addAttack(lethal);
        ticks(world,1);
        require(world.snapshot().hp==0 && !world.snapshot().alive,"HP must clamp at zero");
        const auto dead=world.snapshot();
        ticks(world,100,{1,1,false});
        require(world.snapshot().player.x==dead.player.x && world.snapshot().resolvedAttacks==dead.resolvedAttacks,"Death must freeze simulation");
        world.reset();
        require(world.snapshot().hp==5 && world.snapshot().attacks.empty(),"Reset must restore player and clear custom attacks");

        demo::BattleConfig looping;
        looping.maxHp=100;
        looping.timing={2,1,1};
        demo::BattleWorld showcase(looping);
        bool kinds[3]{};
        for(int i=0;i<120;++i) {
            for(const auto& attack:showcase.snapshot().attacks) kinds[static_cast<int>(attack.kind)]=true;
            showcase.step({});
        }
        require(kinds[0] && kinds[1] && kinds[2],"Default encounter must showcase all three attack types");
        std::cout<<"PASS: movement, bounds, simultaneous attacks, final-position single hits, removal, death, reset, demo waves\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n';return 1; }
}
