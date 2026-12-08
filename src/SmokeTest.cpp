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
}
int runSmokeTest(Window& window,Renderer2D& renderer,const std::filesystem::path& output) {
    BattleConfig config;
    config.autoDemo=false;
    BattleWorld world(config);
    HalfPlaneAttack half(config.arena);
    half.start({1,0,-700},HalfPlaneSide::Positive,0,{{-120,0}});
    world.addAttack(half);
    OutsideCircleAttack circle(config.arena);
    circle.start({500,368},130,0,{{150,0}});
    world.addAttack(circle);
    LineAttack beam(config.arena);
    beam.start({0,1,-300},80,0,{{0,100}});
    world.addAttack(beam);
    ticks(world,60);
    const auto draw=[&] { renderer.draw(world.snapshot(),window.width(),window.height(),false,false); };
    const auto matches=[&](float x,float y,Color c) {
        return renderer.pixelMatches(x,y,window.width(),window.height(),c.r,c.g,c.b);
    };
    draw();
    const auto style=renderer.warningStyle();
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
    ticks(world,120);
    draw();
    require(matches(650,500,expected(style,2)),"Moving half-plane must update its rendered mask");
    ticks(world,60); // Exact impact, after reaching each movement endpoint.
    draw();
    require(!matches(686,368,{1,.84f,.38f}),"Movement arrow must disappear at impact");
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-impact.bmp"),window.width(),window.height());
    renderer.draw(world.snapshot(),960,720,true,true);
    world.reset();
    draw();
    require(matches(200,200,{.12f,.15f,.18f}),"Reset must remove all custom warnings");
    require(matches(p.x+7,p.y,{.25f,.9f,.8f}),"Reset must restore player");
    BattleWorld demoWorld;
    ticks(demoWorld,500);
    renderer.draw(demoWorld.snapshot(),window.width(),window.height(),false,false);
    renderer.captureBmp(output.parent_path()/(output.stem().string()+"-demo.bmp"),window.width(),window.height());
    require(glGetError()==GL_NO_ERROR,"OpenGL error during graphics smoke test");
    window.present();
    std::cout<<"PASS: three shapes, moving masks/arrows, circle hole, overlap depth/order, color API, resize, reset\n"
             <<"Capture: "<<output.string()<<'\n';
    return 0;
}
} // namespace demo
