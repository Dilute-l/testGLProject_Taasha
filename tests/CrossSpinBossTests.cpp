#include "game/bosses/cross_spin/Boss.h"
#include "game/BattleWorld.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace {
void require(bool condition,const char* message) { if(!condition) throw std::runtime_error(message); }
demo::AttackSnapshot snapshot(const demo::AttackInstance& attack) {
    return std::visit([](const auto& instance){return instance.snapshot();},attack);
}
int pivotIndex(demo::Vec2 pivot) {
    const std::array<demo::Vec2,4> candidates{{{528,256},{752,256},{528,480},{752,480}}};
    for(int i=0;i<4;++i)
        if(std::abs(pivot.x-candidates[i].x)<1e-5 && std::abs(pivot.y-candidates[i].y)<1e-5) return i;
    return -1;
}
std::array<int,4> signature(const std::vector<demo::AttackInstance>& wave) {
    return {pivotIndex(snapshot(wave[1]).center),pivotIndex(snapshot(wave[2]).center),
            snapshot(wave[1]).angularVelocityDegreesPerSecond>0?1:-1,
            snapshot(wave[2]).angularVelocityDegreesPerSecond>0?1:-1};
}
}
int main() {
    try {
        const demo::Rect arena{64,144,1152,448};
        const demo::Vec2 center{640,368};
        demo::bosses::cross_spin::Boss boss(arena,42);
        auto wave=boss.nextWave();
        require(wave.size()==3,"New boss must release exactly one three-part combination");
        const auto circle=snapshot(wave[0]),first=snapshot(wave[1]),second=snapshot(wave[2]);
        require(circle.kind==demo::AttackKind::OutsideCircle && first.kind==demo::AttackKind::RotatingLine &&
                second.kind==demo::AttackKind::RotatingLine,"Combination must contain one inverted circle and two rotating lines");
        require(circle.center.x==center.x && circle.center.y==center.y && circle.radius>0 && circle.radius<224,
                "Safe circle must be fixed at the playable screen center and fit inside the arena");
        require(pivotIndex(first.center)>=0 && pivotIndex(second.center)>=0 &&
                pivotIndex(first.center)!=pivotIndex(second.center),
                "Each line must use a different one of the four diagonal pivots");
        require(first.center.x==second.center.x || first.center.y==second.center.y,
                "Selected pivots must share a row or column, never a diagonal");
        require(std::abs(demo::evaluateLine(first.line,center))<1e-6 &&
                std::abs(demo::evaluateLine(second.line,center))<1e-6 &&
                std::abs(demo::evaluateLine(first.line,first.center))<1e-6 &&
                std::abs(demo::evaluateLine(second.line,second.center))<1e-6,
                "Each initial line must pass through its own pivot AND the screen midpoint");
        require(std::abs(first.angularVelocityDegreesPerSecond)==180 && std::abs(second.angularVelocityDegreesPerSecond)==180,
                "90 degrees in .5 seconds requires exactly 180 degrees per second");

        for(int tick=1;tick<=239;++tick) for(auto& attack:wave)
            std::visit([&](auto& instance){require(!instance.step(),"All three attacks must remain harmless for the full two-second warning");},attack);
        for(auto& attack:wave) std::visit([&](auto& instance){
            require(instance.step() && instance.snapshot().phase==demo::AttackPhase::Impact,
                    "Circle and both rotations must activate together at tick 240 without a pause");
        },attack);
        int circleEvents=1;
        for(int tick=1;tick<=60;++tick) {
            for(auto& attack:wave) std::visit([&](auto& instance){
                const bool query=instance.step();
                using Instance=std::decay_t<decltype(instance)>;
                if constexpr(std::is_same_v<Instance,demo::RotatingLineAttack>) {
                    require(query,"Lasers must remain collidable through the entire .5-second sweep");
                    require(std::abs(instance.snapshot().rotationDegrees-instance.snapshot().angularVelocityDegreesPerSecond*tick/120.0)<1e-6,
                            "Rotation must progress at the requested signed angular velocity");
                    require(std::abs(demo::evaluateLine(instance.snapshot().line,instance.snapshot().center))<1e-6 &&
                            pivotIndex(instance.snapshot().center)>=0,
                            "Rotation must keep the chosen off-center pivot fixed on the line");
                } else circleEvents+=query?1:0;
            },attack);
        }
        require(circleEvents==1 && std::abs(snapshot(wave[1]).rotationDegrees)==90 &&
                std::abs(snapshot(wave[2]).rotationDegrees)==90,"Both lines must finish exactly a quarter-turn while circle resolves only once");
        for(auto& attack:wave) std::visit([&](auto& instance){require(!instance.step(),"Rotation must stop on the next tick");},attack);
        for(int tick=0;tick<89;++tick) for(auto& attack:wave) std::visit([](auto& instance){instance.step();},attack);
        for(const auto& attack:wave) std::visit([&](const auto& instance){require(instance.finished(),"The combination must finish together");},attack);

        boss.reset();
        std::array<std::array<int,4>,128> samples{};
        bool combinations[4]{};
        bool pairs[16]{};
        for(auto& sample:samples) {
            const auto next=boss.nextWave();
            sample=signature(next);
            require(sample[0]>=0 && sample[1]>=0 && sample[0]!=sample[1],
                    "Every release must select two valid distinct pivots");
            const auto a=snapshot(next[1]).center,b=snapshot(next[2]).center;
            require(a.x==b.x || a.y==b.y,"Every random release must exclude diagonal pivot pairs");
            require(std::abs(demo::evaluateLine(snapshot(next[1]).line,center))<1e-6 &&
                    std::abs(demo::evaluateLine(snapshot(next[2]).line,center))<1e-6,
                    "Every random pair must preserve initial passage through midpoint");
            combinations[(sample[2]>0?2:0)+(sample[3]>0?1:0)]=true;
            pairs[std::min(sample[0],sample[1])*4+std::max(sample[0],sample[1])]=true;
        }
        require(pairs[1] && pairs[2] && pairs[7] && pairs[11] && !pairs[3] && !pairs[6],
                "All four adjacent pairs must appear, and both diagonal pairs must never appear");
        require(combinations[0] && combinations[1] && combinations[2] && combinations[3],
                "Both directions must vary independently, including equal and opposite direction pairs");
        boss.reset();
        for(const auto& sample:samples) require(signature(boss.nextWave())==sample,
                "Resetting a seeded boss must reproduce both pivots and rotation directions");

        demo::BattleConfig config;
        config.bossSeed=42;
        config.maxHp=100;
        demo::BattleWorld world(config);
        require(world.snapshot().attacks.size()==3,
                "New boss must be the default battle encounter");
        for(int i=0;i<90+239;++i) world.step({});
        require(world.snapshot().resolvedAttacks==0 && world.snapshot().hp==100,"Default battle must honor invisible delay and two-second warning");
        world.step({});
        require(world.snapshot().resolvedAttacks==3,"All parts of the new default move must resolve/start together");
        for(int i=0;i<150;++i) world.step({});
        require(world.snapshot().attacks.size()==3 && world.snapshot().attacks.front().phase==demo::AttackPhase::Telegraph,
                "A boss with one move must repeat only that combination");
        world.reset();
        require(world.snapshot().attacks[1].angularVelocityDegreesPerSecond==samples[0][2]*180.0 &&
                pivotIndex(world.snapshot().attacks[1].center)==samples[0][0] &&
                pivotIndex(world.snapshot().attacks[2].center)==samples[0][1],
                "Battle restart must reset the selected boss's seeded state");

        std::cout<<"PASS: four adjacent random pairs, no diagonals, initial midpoint constraint, 2s warning, 90deg/.5s, random directions, repeat/reset\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<"FAIL: "<<error.what()<<'\n';return 1; }
}
