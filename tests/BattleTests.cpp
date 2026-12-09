#include "game/BattleWorld.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool c,const char* message) { if(!c) throw std::runtime_error(message); }
void ticks(demo::BattleWorld& w,int n,demo::InputFrame input={}) { for(int i=0;i<n;++i) w.step(input); }
demo::WarningMotion shortMotion(demo::Vec2 displacement) {
    return demo::WarningMotion::sequence({demo::WarningSegment::holdTicks(1),
        demo::WarningSegment::moveTicks(2,displacement),demo::WarningSegment::holdTicks(1)});
}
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
        demo::Boss caster(config.arena,timing);
        const auto spawn=world.snapshot().player;
        auto half=caster.halfPlane({1,0,-500},demo::HalfPlaneSide::Positive,shortMotion({-200,0}),1);
        auto circle=caster.outsideCircle(spawn,100,shortMotion({300,0}),1);
        auto beam=caster.line({1,0,-550},50,shortMotion({-200,0}),1);
        world.addAttack(half); world.addAttack(circle); world.addAttack(beam);
        ticks(world,4);
        require(world.snapshot().hp==5 && world.snapshot().resolvedAttacks==0,"Moving warnings must never deal early damage");
        for (const auto& attack : world.snapshot().attacks)
            require(!attack.moving && attack.movement.x==0 && attack.movement.y==0 &&
                    attack.phase==demo::AttackPhase::Telegraph,"Final hold must keep warnings visible without movement or damage");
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
        bool kinds[4]{};
        for(int i=0;i<3000;++i) {
            for(const auto& attack:showcase.snapshot().attacks) kinds[static_cast<int>(attack.kind)]=true;
            showcase.step({});
        }
        require(kinds[0] && kinds[1] && kinds[2] && kinds[3],"Default encounter must showcase all four attack types");
        showcase.reset();
        require(showcase.snapshot().attacks.size()==1 &&
                showcase.snapshot().attacks.front().kind==demo::AttackKind::RotatingLine,
                "Reset must restart the Boss encounter at its first move");

        demo::BattleWorld rotatingWorld(config);
        const auto pivot=rotatingWorld.snapshot().player;
        auto persistent=caster.rotatingLine(pivot,{0,1,-pivot.y},20,90,{2,2,8,2,3});
        rotatingWorld.addAttack(persistent);
        ticks(rotatingWorld,3);
        require(rotatingWorld.snapshot().hp==5,"Rotation warning and post-warning pause must remain harmless");
        ticks(rotatingWorld,1);
        require(rotatingWorld.snapshot().hp==4 && rotatingWorld.snapshot().resolvedAttacks==1,
                "Starting rotation must enable damage and count one attack");
        ticks(rotatingWorld,2);
        require(rotatingWorld.snapshot().hp==4,"Repeat-hit interval must prevent per-tick HP loss");
        ticks(rotatingWorld,1);
        require(rotatingWorld.snapshot().hp==3 && rotatingWorld.snapshot().resolvedAttacks==1,
                "Continuous rotation must repeat damage without counting another attack");
        ticks(rotatingWorld,6);
        require(rotatingWorld.snapshot().hp==2,"Damage must stop immediately when rotation ends");
        ticks(rotatingWorld,1);
        require(rotatingWorld.snapshot().attacks.empty(),"Rotation must finish and clean up");
        std::cout<<"PASS: movement, bounds, simultaneous attacks, final-position single hits, removal, death, reset, demo waves\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n';return 1; }
}
