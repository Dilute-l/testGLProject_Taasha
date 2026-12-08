#pragma once

#include <windows.h>
#include <array>
#include <string>

namespace demo {

class Window {
public:
    explicit Window(bool hidden = false);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void pump();
    void present() const;
    void setTitle(const std::wstring& title) const;
    bool down(int key) const { return keys_[key]; }
    bool pressed(int key) const { return pressed_[key]; }
    bool running() const { return running_; }
    bool focused() const { return focused_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    static LRESULT CALLBACK procedure(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
    void initialize(bool hidden);
    void destroy();

    HWND hwnd_ = nullptr;
    HDC dc_ = nullptr;
    HGLRC context_ = nullptr;
    std::array<bool, 256> keys_{};
    std::array<bool, 256> pressed_{};
    int width_ = 1152;
    int height_ = 448;
    bool running_ = true;
    bool focused_ = false;
};

} // namespace demo
