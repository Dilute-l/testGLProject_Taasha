#include "SmokeTest.h"
#include "game/BattleWorld.h"
#include "platform/Window.h"
#include "render/Renderer2D.h"
#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace demo {
namespace {
void require(bool condition,const char* message) { if(!condition) throw std::runtime_error(message); }
void ticks(BattleWorld& world,int count) { for(int i=0;i<count;++i) world.step({}); }
Color expected(WarningStyle style,int count) {
    const float scale=std::pow(style.overlapDarkening,static_cast<float>(count-1));
    return {.12f*(1-style.opacity)+style.color.r*scale*style.opacity,
            .15f*(1-style.opacity)+style.color.g*scale*style.opacity,
            .18f*(1-style.opacity)+style.color.b*scale*style.opacity};
}
WarningMotion stagedMotion(Vec2 displacement) {
    return WarningMotion::sequence({
        WarningSegment::holdSeconds(2.5),
        WarningSegment::moveSeconds(0.5, displacement),
        WarningSegment::holdSeconds(0.5)
    });
}
}
int runSmokeTest(Window& window,Renderer2D& renderer,const std::filesystem::path& output) {
    BattleConfig config;
    config.autoDemo=false;
    BattleWorld world(config);
    HalfPlaneAttack half(config.arena);
    half.start({1,0,-700},HalfPlaneSide::Positive,0,stagedMotion({-120,0}));
    world.addAttack(half);
    OutsideCircleAttack circle(config.arena);
    circle.start({500,368},130,0,stagedMotion({150,0}));
    world.addAttack(circle);
    LineAttack beam(config.arena);
    beam.start({0,1,-300},80,0,stagedMotion({0,100}));
    world.addAttack(beam);
    const auto draw=[&] { renderer.draw(world.snapshot(),window.width(),window.height(),false,false); };
    const auto matches=[&](float x,float y,Color c) {
        return renderer.pixelMatches(x,y,window.width(),window.height(),c.r,c.g,c.b);
    };
    const auto style=renderer.warningStyle();
    ticks(world,20);
    draw();
    require(matches(696,500,expected(style,1)),"Initial hold must preserve the original half-plane mask");
    require(matches(716,368,{1,.84f,.38f}),"Initial hold must preview the upcoming movement direction");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-initial.bmp"),window.width(),window.height());
    ticks(world,295); // Total 315 ticks: a quarter of the single 60-tick movement is complete.
    draw();
    require(matches(200,200,expected(style,1)),"Single warning color mismatch");
    require(matches(1100,500,expected(style,2)),"Two overlapping warnings must darken");
    require(matches(1100,325,expected(style,3)),"Three overlapping warnings must darken again");
    require(matches(537,420,{.12f,.15f,.18f}),"Safe disk should remain clear when no other hazard covers it");
    require(matches(600,325,expected(style,1)),"Another attack inside a safe disk must remain visible");
    require(matches(686,368,{1,.84f,.38f}),"Moving warning must display its direction arrow");
    const auto p=world.snapshot().player;
    require(matches(p.x+7,p.y,{.25f,.9f,.8f}),"Player color mismatch");
    renderer.captureBmp(output,window.width(),window.height());

    // Order-independent overlap counting, not painter's-order alpha artifacts.
    auto reordered=world.snapshot();
    std::reverse(reordered.attacks.begin(),reordered.attacks.end());
    renderer.draw(reordered,window.width(),window.height(),false,false);
    require(matches(1100,325,expected(style,3)),"Overlap shading must not depend on attack order");

    renderer.setWarningColor({.28f,.46f,.90f});
    draw();
    require(matches(200,200,expected(renderer.warningStyle(),1)),"Warning color API did not update actual pixels");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-blue.bmp"),window.width(),window.height());
    renderer.setWarningStyle(style);
    ticks(world,75); // Total 390 ticks: movement is complete, halfway through the final hold.
    draw();
    require(matches(650,500,expected(style,2)),"Moving half-plane must update its rendered mask");
    require(matches(686,368,expected(style,2)),"Final hold must hide arrows and retain its warning fill");
    require(world.snapshot().resolvedAttacks==0 && world.snapshot().hp==5,
            "Final hold must not resolve damage prematurely");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-settled.bmp"),window.width(),window.height());
    ticks(world,30); // Exact impact, only after the complete final hold.
    draw();
    require(world.snapshot().resolvedAttacks==3,"All attacks must resolve once after their trailing holds");
    require(!matches(686,368,{1,.84f,.38f}),"Movement arrow must disappear at impact");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-impact.bmp"),window.width(),window.height());
    renderer.draw(world.snapshot(),960,720,true,true);
    world.reset();
    draw();
    require(matches(200,200,{.12f,.15f,.18f}),"Reset must remove all custom warnings");
    require(matches(p.x+7,p.y,{.25f,.9f,.8f}),"Reset must restore player");
    BattleWorld demoWorld;
    bool circleWave=false;
    for(int i=0;i<2000 && !circleWave;++i) {
        for(const auto& attack:demoWorld.snapshot().attacks)
            circleWave=circleWave || attack.kind==AttackKind::OutsideCircle;
        if(!circleWave) demoWorld.step({});
    }
    require(circleWave,"Default demo must advance to its circle/laser wave");
    ticks(demoWorld,315);
    renderer.draw(demoWorld.snapshot(),window.width(),window.height(),false,false);
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-demo.bmp"),window.width(),window.height());

    BattleConfig rotationConfig;
    rotationConfig.autoDemo=false;
    rotationConfig.maxHp=100;
    BattleWorld rotatingWorld(rotationConfig);
    RotatingLineAttack rotating(rotationConfig.arena,{2,3,120,2,10});
    rotating.start({640,368},{0,1,-368},40,90);
    rotatingWorld.addAttack(rotating);
    ticks(rotatingWorld,2);
    renderer.draw(rotatingWorld.snapshot(),window.width(),window.height(),false,false);
    require(matches(900,368,expected(style,1)),"Post-warning rotation pause must remain visibly warned");
    require(rotatingWorld.snapshot().resolvedAttacks==0,"Rotation pause must not activate collision");
    ticks(rotatingWorld,3);
    renderer.draw(rotatingWorld.snapshot(),window.width(),window.height(),false,false);
    require(matches(900,368,{1,.34f,.24f}),"Rotating laser must become damaging only after pause");
    ticks(rotatingWorld,60);
    renderer.draw(rotatingWorld.snapshot(),window.width(),window.height(),false,false);
    require(matches(780,508,{1,.34f,.24f}) && matches(780,228,{.12f,.15f,.18f}),
            "Actual rotating shader mask must follow the clockwise 45-degree line");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-rotating.bmp"),window.width(),window.height());
    ticks(rotatingWorld,61);
    renderer.draw(rotatingWorld.snapshot(),window.width(),window.height(),false,false);
    require(matches(640,500,{.12f,.15f,.18f}),"Rotating laser must disappear in harmless recovery");

    rotatingWorld.reset();
    rotating.start({640,368},{0,1,-368},40,-90);
    rotatingWorld.addAttack(rotating);
    ticks(rotatingWorld,65);
    renderer.draw(rotatingWorld.snapshot(),window.width(),window.height(),false,false);
    require(matches(780,228,{1,.34f,.24f}) && matches(780,508,{.12f,.15f,.18f}),
            "Actual rotating shader mask must follow counterclockwise angular velocity");
    require(glGetError()==GL_NO_ERROR,"OpenGL error during graphics smoke test");
    window.present();
    std::cout<<"PASS: four shapes, staged motion, pause, clockwise/counterclockwise rotation, overlap, color API, resize, reset\n"
             <<"Capture: "<<output.string()<<'\n';
    return 0;
}
} // namespace demo
