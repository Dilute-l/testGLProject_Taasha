#pragma once
#include <filesystem>
namespace demo {
class Window;
class Renderer2D;
int runSmokeTest(Window& window, Renderer2D& renderer, const std::filesystem::path& output);
}
