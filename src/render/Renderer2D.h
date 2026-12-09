#pragma once
#include "game/BattleWorld.h"
#include <filesystem>
#include <vector>

namespace demo {
struct Color { float r, g, b; };
struct WarningStyle {
    Color color{0.86f, 0.30f, 0.29f};
    float opacity = 0.70f;
    float overlapDarkening = 0.62f; // Each additional overlapping warning multiplies its tint by this.
};
class Renderer2D {
public:
    Renderer2D();
    ~Renderer2D();
    Renderer2D(const Renderer2D&) = delete;
    Renderer2D& operator=(const Renderer2D&) = delete;
    void setWarningColor(Color color);
    void setWarningStyle(WarningStyle style);
    WarningStyle warningStyle() const { return warningStyle_; }
    void draw(const BattleSnapshot& scene, int width, int height, bool paused, bool debug);
    void captureBmp(const std::filesystem::path& path, int width, int height) const;
    Color readPixel(float x, float y, int width, int height) const;
    bool pixelMatches(float x, float y, int width, int height, float r, float g, float b) const;
private:
    struct Vertex { float x, y, r, g, b; };
    void flush(unsigned int program);
    void rectangle(Rect rect, Color color);
    void outline(Rect rect, float thickness, Color color);
    void polygon(const Polygon& points, Color color);
    void outline(const Polygon& points, float thickness, Color color);
    void line(Vec2 from, Vec2 to, float thickness, Color color);
    void circle(Vec2 center, float radius, Color color);
    void ring(Vec2 center, float radius, float thickness, Color color);
    void arrow(const AttackSnapshot& attack);
    void rotationArrow(const AttackSnapshot& attack);
    void drawDanger(const BattleSnapshot& scene);
    unsigned int vao_ = 0, vbo_ = 0, program_ = 0, dangerProgram_ = 0;
    Rect arena_{64, 144, 1152, 448};
    WarningStyle warningStyle_;
    std::vector<Vertex> vertices_;
};
} // namespace demo
