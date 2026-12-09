#include "render/Renderer2D.h"
#include "render/GlApi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

namespace demo {
namespace {
constexpr Color floorColor{0.12f, 0.15f, 0.18f};
constexpr float tau = 6.28318530718f;
struct Viewport { int x, y, width, height; };
Viewport viewportFor(int width, int height, Rect arena) {
    const float scale = std::min(width / arena.width, height / arena.height);
    const int w = std::max(1, static_cast<int>(arena.width * scale));
    const int h = std::max(1, static_cast<int>(arena.height * scale));
    return {(width - w) / 2, (height - h) / 2, w, h};
}
GLuint compile(GLenum type, const char* source) {
    const GLuint shader = gl::CreateShader(type);
    gl::ShaderSource(shader, 1, &source, nullptr);
    gl::CompileShader(shader);
    GLint ok = 0;
    gl::GetShaderiv(shader, gl::compileStatus, &ok);
    if (!ok) {
        std::array<char, 4096> log{};
        gl::GetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        gl::DeleteShader(shader);
        throw std::runtime_error(std::string("Shader compile failed: ") + log.data());
    }
    return shader;
}
GLuint createProgram(const char* fragmentSource) {
    constexpr auto vertexSource = R"(#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec3 color;
uniform vec4 uArena;
out vec2 worldPosition;
out vec3 vertexColor;
void main() {
    vec2 p = (position-uArena.xy)/uArena.zw;
    gl_Position = vec4(p.x*2.0-1.0, 1.0-p.y*2.0, 0.0, 1.0);
    worldPosition = position;
    vertexColor = color;
})";
    const GLuint vertex = compile(gl::vertexShader, vertexSource);
    GLuint fragment = 0, program = 0;
    try {
        fragment = compile(gl::fragmentShader, fragmentSource);
        program = gl::CreateProgram();
        gl::AttachShader(program, vertex);
        gl::AttachShader(program, fragment);
        gl::LinkProgram(program);
        GLint ok = 0;
        gl::GetProgramiv(program, gl::linkStatus, &ok);
        if (!ok) {
            std::array<char, 4096> log{};
            gl::GetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error(std::string("Shader link failed: ") + log.data());
        }
    } catch (...) {
        if (program) gl::DeleteProgram(program);
        if (fragment) gl::DeleteShader(fragment);
        gl::DeleteShader(vertex);
        throw;
    }
    gl::DeleteShader(vertex);
    gl::DeleteShader(fragment);
    return program;
}
bool unit(float value) { return std::isfinite(value) && value >= 0 && value <= 1; }
void validateColor(Color c) {
    if (!unit(c.r) || !unit(c.g) || !unit(c.b)) throw std::invalid_argument("Color channels must be in [0,1]");
}
}

Renderer2D::Renderer2D() {
    gl::load();
    constexpr auto colorFragment = R"(#version 330 core
in vec3 vertexColor;
out vec4 outputColor;
void main() { outputColor=vec4(vertexColor,1.0); }
)";
    // Evaluate analytic shapes per fragment. Count first, shade once: independent of draw order,
    // no seams from triangulation and no painting over another attack's warning inside a safe disk.
    constexpr auto dangerFragment = R"(#version 330 core
in vec2 worldPosition;
uniform int uCount;
uniform vec4 uGeometry[32];
uniform ivec3 uMeta[32]; // kind, phase (1 warning / 2 impact), half-plane sign
uniform vec3 uWarningColor;
uniform float uOpacity;
uniform float uDarkening;
out vec4 outputColor;
void main() {
    int warnings=0;
    int impacts=0;
    for(int i=0;i<uCount;++i) {
        vec4 g=uGeometry[i];
        float d=dot(g.xy,worldPosition)+g.z;
        bool inside=false;
        if(uMeta[i].x==0) inside=d*float(uMeta[i].z)>=0.0;
        else if(uMeta[i].x==1) inside=distance(worldPosition,g.xy)>=g.z;
        else inside=abs(d)<=g.w*0.5;
        if(inside) {
            if(uMeta[i].y==1) ++warnings;
            else ++impacts;
        }
    }
    if(impacts>0) outputColor=vec4(vec3(1.0,0.34,0.24)*pow(0.8,float(impacts-1)),1.0);
    else if(warnings>0) {
        vec3 tint=uWarningColor*pow(uDarkening,float(warnings-1));
        outputColor=vec4(mix(vec3(0.12,0.15,0.18),tint,uOpacity),1.0);
    } else discard;
})";
    program_ = createProgram(colorFragment);
    try { dangerProgram_ = createProgram(dangerFragment); }
    catch (...) { gl::DeleteProgram(program_); throw; }
    gl::GenVertexArrays(1, &vao_);
    gl::GenBuffers(1, &vbo_);
    gl::BindVertexArray(vao_);
    gl::BindBuffer(gl::arrayBuffer, vbo_);
    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex,r)));
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    vertices_.reserve(16000);
}
Renderer2D::~Renderer2D() {
    if (vbo_) gl::DeleteBuffers(1, &vbo_);
    if (vao_) gl::DeleteVertexArrays(1, &vao_);
    if (program_) gl::DeleteProgram(program_);
    if (dangerProgram_) gl::DeleteProgram(dangerProgram_);
}
void Renderer2D::setWarningColor(Color color) { validateColor(color); warningStyle_.color = color; }
void Renderer2D::setWarningStyle(WarningStyle style) {
    validateColor(style.color);
    if (!unit(style.opacity) || !std::isfinite(style.overlapDarkening) ||
        style.overlapDarkening <= 0 || style.overlapDarkening >= 1)
        throw std::invalid_argument("Opacity must be in [0,1]; overlap darkening in (0,1)");
    warningStyle_ = style;
}
void Renderer2D::flush(unsigned int program) {
    if (vertices_.empty()) return;
    gl::UseProgram(program);
    gl::Uniform4f(gl::GetUniformLocation(program,"uArena"), arena_.x, arena_.y, arena_.width, arena_.height);
    gl::BindVertexArray(vao_);
    gl::BindBuffer(gl::arrayBuffer, vbo_);
    gl::BufferData(gl::arrayBuffer, static_cast<std::ptrdiff_t>(vertices_.size()*sizeof(Vertex)), vertices_.data(), gl::streamDraw);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));
    vertices_.clear();
}
void Renderer2D::polygon(const Polygon& points, Color c) {
    if (points.size()<3) return;
    const auto vertex=[c](Vec2 p) { return Vertex{p.x,p.y,c.r,c.g,c.b}; };
    for(std::size_t i=1;i+1<points.size();++i)
        vertices_.insert(vertices_.end(),{vertex(points[0]),vertex(points[i]),vertex(points[i+1])});
}
void Renderer2D::rectangle(Rect r, Color c) { polygon(arenaPolygon(r),c); }
void Renderer2D::line(Vec2 a, Vec2 b, float thickness, Color c) {
    const float dx=b.x-a.x,dy=b.y-a.y,length=std::hypot(dx,dy);
    if(length==0) return;
    const float nx=-dy/length*thickness*.5f,ny=dx/length*thickness*.5f;
    polygon({{a.x+nx,a.y+ny},{a.x-nx,a.y-ny},{b.x-nx,b.y-ny},{b.x+nx,b.y+ny}},c);
}
void Renderer2D::outline(const Polygon& p,float thickness,Color c) {
    for(std::size_t i=0;i<p.size();++i) line(p[i],p[(i+1)%p.size()],thickness,c);
}
void Renderer2D::outline(Rect r,float thickness,Color c) { outline(arenaPolygon(r),thickness,c); }
void Renderer2D::circle(Vec2 p,float radius,Color c) {
    for(int i=0;i<48;++i) {
        const float a=tau*i/48.0f,b=tau*(i+1)/48.0f;
        polygon({p,{p.x+std::cos(a)*radius,p.y+std::sin(a)*radius},
                   {p.x+std::cos(b)*radius,p.y+std::sin(b)*radius}},c);
    }
}
void Renderer2D::ring(Vec2 p,float radius,float thickness,Color c) {
    for(int i=0;i<128;++i) {
        const float a=tau*i/128.0f,b=tau*(i+1)/128.0f;
        line({p.x+std::cos(a)*radius,p.y+std::sin(a)*radius},
             {p.x+std::cos(b)*radius,p.y+std::sin(b)*radius},thickness,c);
    }
}
void Renderer2D::arrow(const AttackSnapshot& attack) {
    const float length=std::hypot(attack.movement.x,attack.movement.y);
    if(attack.phase!=AttackPhase::Telegraph || length<0.001f) return;
    const Vec2 d{attack.movement.x/length,attack.movement.y/length};
    const float margin=std::min(40.0f,std::min(arena_.width,arena_.height)*0.25f);
    const Vec2 origin{std::clamp(attack.arrowOrigin.x,arena_.x+margin,arena_.x+arena_.width-margin),
                      std::clamp(attack.arrowOrigin.y,arena_.y+margin,arena_.y+arena_.height-margin)};
    const Vec2 a{origin.x-d.x*24,origin.y-d.y*24},b{origin.x+d.x*24,origin.y+d.y*24};
    const Vec2 left{b.x-d.x*12-d.y*9,b.y-d.y*12+d.x*9};
    const Vec2 right{b.x-d.x*12+d.y*9,b.y-d.y*12-d.x*9};
    for(float width : {7.0f,3.0f}) {
        const Color c=width>3?Color{.06f,.07f,.08f}:Color{1,.84f,.38f};
        line(a,b,width,c); line(b,left,width,c); line(b,right,width,c);
    }
}
void Renderer2D::rotationArrow(const AttackSnapshot& attack) {
    if (attack.kind != AttackKind::RotatingLine) return;
    circle(attack.center, 4, {.95f,.97f,1});
    if (attack.angularVelocityDegreesPerSecond == 0) return;
    const float direction = attack.angularVelocityDegreesPerSecond > 0 ? 1.0f : -1.0f;
    const float radius = std::clamp(attack.width * .75f, 32.0f, 50.0f);
    const float start = static_cast<float>(std::atan2(attack.line.a, -attack.line.b)) - direction * .8f;
    const float sweep = direction * 1.9f;
    const auto point = [&](float angle) {
        return Vec2{attack.center.x + std::cos(angle)*radius, attack.center.y + std::sin(angle)*radius};
    };
    constexpr Color color{1,.84f,.38f};
    for (int i = 0; i < 28; ++i)
        line(point(start+sweep*i/28.0f),point(start+sweep*(i+1)/28.0f),3,color);
    const float end = start + sweep;
    const auto tip = point(end);
    const Vec2 tangent{-std::sin(end)*direction,std::cos(end)*direction};
    const Vec2 normal{-tangent.y,tangent.x};
    line(tip,{tip.x-tangent.x*11+normal.x*7,tip.y-tangent.y*11+normal.y*7},3,color);
    line(tip,{tip.x-tangent.x*11-normal.x*7,tip.y-tangent.y*11-normal.y*7},3,color);
}
void Renderer2D::drawDanger(const BattleSnapshot& scene) {
    std::array<GLfloat,32*4> geometry{};
    std::array<GLint,32*3> meta{};
    int count=0;
    for(const auto& attack:scene.attacks) {
        if(!isWarningPhase(attack.phase) && attack.phase!=AttackPhase::Impact) continue;
        if(count==32) throw std::length_error("Renderer supports 32 simultaneous active attacks");
        const int g=count*4,m=count*3;
        if(attack.kind==AttackKind::OutsideCircle) {
            geometry[g]=attack.center.x; geometry[g+1]=attack.center.y; geometry[g+2]=attack.radius;
        } else {
            geometry[g]=static_cast<float>(attack.line.a); geometry[g+1]=static_cast<float>(attack.line.b);
            geometry[g+2]=static_cast<float>(attack.line.c); geometry[g+3]=attack.width;
        }
        meta[m]=static_cast<int>(attack.kind);
        meta[m+1]=isWarningPhase(attack.phase)?1:2;
        meta[m+2]=attack.side==HalfPlaneSide::Positive?1:-1;
        ++count;
    }
    if(count==0) return;
    gl::UseProgram(dangerProgram_);
    gl::Uniform1i(gl::GetUniformLocation(dangerProgram_,"uCount"),count);
    gl::Uniform4fv(gl::GetUniformLocation(dangerProgram_,"uGeometry[0]"),count,geometry.data());
    gl::Uniform3iv(gl::GetUniformLocation(dangerProgram_,"uMeta[0]"),count,meta.data());
    const auto c=warningStyle_.color;
    gl::Uniform3f(gl::GetUniformLocation(dangerProgram_,"uWarningColor"),c.r,c.g,c.b);
    gl::Uniform1f(gl::GetUniformLocation(dangerProgram_,"uOpacity"),warningStyle_.opacity);
    gl::Uniform1f(gl::GetUniformLocation(dangerProgram_,"uDarkening"),warningStyle_.overlapDarkening);
    rectangle(arena_,{});
    flush(dangerProgram_);
}
void Renderer2D::draw(const BattleSnapshot& scene,int width,int height,bool paused,bool debug) {
    if(width<=0 || height<=0) return;
    arena_=scene.arena;
    const auto vp=viewportFor(width,height,arena_);
    glDisable(GL_SCISSOR_TEST);
    glViewport(vp.x,vp.y,vp.width,vp.height);
    glClearColor(.025f,.03f,.04f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    glScissor(vp.x,vp.y,vp.width,vp.height);
    vertices_.clear();
    rectangle(arena_,floorColor);
    flush(program_);
    drawDanger(scene);
    for(const auto& attack:scene.attacks) {
        const bool visible=isWarningPhase(attack.phase) || attack.phase==AttackPhase::Impact;
        if(!visible && !debug) continue;
        const Color edge=debug?Color{.9f,.94f,.96f}:Color{1,.57f,.47f};
        if(attack.kind==AttackKind::OutsideCircle) ring(attack.center,attack.radius,2,edge);
        else outline(attack.area,2,edge);
        arrow(attack);
        if (visible) rotationArrow(attack);
    }
    outline(arena_,3,{.42f,.48f,.53f});
    const Color player=scene.damageFlash || !scene.alive ? Color{1,.35f,.29f}:
                       paused?Color{.5f,.6f,.6f}:Color{.25f,.9f,.8f};
    circle(scene.player,scene.playerRadius,player);
    circle(scene.player,3,{.95f,.97f,1});
    if(debug) outline({scene.player.x-scene.playerRadius,scene.player.y-scene.playerRadius,
                       scene.playerRadius*2,scene.playerRadius*2},1,{1,1,1});
    if(!scene.alive) {
        const auto p=scene.player;
        line({p.x-18,p.y-18},{p.x+18,p.y+18},3,{1,.8f,.7f});
        line({p.x-18,p.y+18},{p.x+18,p.y-18},3,{1,.8f,.7f});
    }
    flush(program_);
    glDisable(GL_SCISSOR_TEST);
}
Color Renderer2D::readPixel(float x,float y,int width,int height) const {
    const auto vp=viewportFor(width,height,arena_);
    const int px=vp.x+static_cast<int>((x-arena_.x)*vp.width/arena_.width);
    const int py=vp.y+vp.height-1-static_cast<int>((y-arena_.y)*vp.height/arena_.height);
    std::array<unsigned char,3> pixel{};
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadBuffer(GL_BACK);
    glReadPixels(px,py,1,1,GL_RGB,GL_UNSIGNED_BYTE,pixel.data());
    return {pixel[0]/255.0f,pixel[1]/255.0f,pixel[2]/255.0f};
}
bool Renderer2D::pixelMatches(float x,float y,int w,int h,float r,float g,float b) const {
    const auto c=readPixel(x,y,w,h);
    return std::abs(c.r-r)<4.0f/255 && std::abs(c.g-g)<4.0f/255 && std::abs(c.b-b)<4.0f/255;
}
void Renderer2D::captureBmp(const std::filesystem::path& path,int width,int height) const {
    if(width<=0 || height<=0) throw std::runtime_error("Invalid capture dimensions");
    const std::uint32_t stride=(static_cast<std::uint32_t>(width)*3+3)&~3u;
    const std::uint32_t size=stride*static_cast<std::uint32_t>(height);
    std::vector<unsigned char> pixels(size);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixels.data());
    BITMAPFILEHEADER file{};
    file.bfType=0x4D42; file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER); file.bfSize=file.bfOffBits+size;
    BITMAPINFOHEADER info{};
    info.biSize=sizeof(info);info.biWidth=width;info.biHeight=height;
    info.biPlanes=1;info.biBitCount=24;info.biSizeImage=size;info.biCompression=BI_RGB;
    std::ofstream stream(path,std::ios::binary);
    stream.write(reinterpret_cast<const char*>(&file),sizeof(file));
    stream.write(reinterpret_cast<const char*>(&info),sizeof(info));
    stream.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    if(!stream) throw std::runtime_error("Unable to write screenshot");
}
} // namespace demo
