#include "game/BattleWorld.h"
#include "SmokeTest.h"
#include "platform/Window.h"
#include "render/Renderer2D.h"

#include <GL/gl.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
demo::InputFrame readInput(const demo::Window& window) {
    return {
        static_cast<float>(window.down('D') || window.down(VK_RIGHT)) -
        static_cast<float>(window.down('A') || window.down(VK_LEFT)),
        static_cast<float>(window.down('S') || window.down(VK_DOWN)) -
        static_cast<float>(window.down('W') || window.down(VK_UP)),
        window.down(VK_SHIFT)
    };
}
} // namespace

int main(int argc, char** argv) {
    const bool smoke = argc >= 2 && std::string(argv[1]) == "--smoke-test";
    try {
        demo::Window window(smoke);
        demo::Renderer2D renderer;
        std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n'
                  << "Renderer: " << glGetString(GL_RENDERER) << '\n';
        if (smoke)
            return demo::runSmokeTest(window, renderer, argc >= 3 ? argv[2] : "preview.bmp");

        window.setTitle(L"Attack Demo | WASD / Arrows: move | Shift: slow | Space: pause | R: restart");
        demo::BattleWorld world;
        bool paused = false;
        bool debug = false;
        double accumulator = 0;
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();
        while (window.running()) {
            window.pump();
            if (!window.running() || window.pressed(VK_ESCAPE)) break;
            const auto now = Clock::now();
            double elapsed = std::chrono::duration<double>(now - previous).count();
            previous = now;
            if (window.pressed(VK_SPACE)) paused = !paused;
            if (window.pressed(VK_F1)) debug = !debug;
            if (window.pressed('R')) { world.reset(); paused = false; accumulator = 0; elapsed = 0; }
            const bool suspended = paused || !window.focused() || window.width() == 0 || window.height() == 0;
            if (suspended) {
                accumulator = 0;
            } else {
                accumulator += std::min(elapsed, 0.25);
                constexpr double step = 1.0 / demo::BattleConfig::tickRate;
                while (accumulator >= step) {
                    world.step(readInput(window));
                    accumulator -= step;
                }
            }
            if (window.width() > 0 && window.height() > 0) {
                renderer.draw(world.snapshot(), window.width(), window.height(),
                              paused || !window.focused(), debug);
                window.present();
            }
            Sleep(suspended ? 16 : 1);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        if (!smoke) MessageBoxA(nullptr, error.what(), "Attack Demo - error", MB_OK | MB_ICONERROR);
        return 1;
    }
}
