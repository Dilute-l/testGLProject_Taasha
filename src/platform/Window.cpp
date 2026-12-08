#include "platform/Window.h"

#include <GL/gl.h>
#include <stdexcept>

namespace demo {
namespace {
constexpr wchar_t className[] = L"HalfScreenOpenGLDemo";
using CreateContext = HGLRC(WINAPI*)(HDC, HGLRC, const int*);
using SwapInterval = BOOL(WINAPI*)(int);

bool validProc(PROC proc) {
    return proc && proc != reinterpret_cast<PROC>(1) &&
           proc != reinterpret_cast<PROC>(2) && proc != reinterpret_cast<PROC>(3) &&
           proc != reinterpret_cast<PROC>(-1);
}
}

Window::Window(bool hidden) {
    try { initialize(hidden); }
    catch (...) { destroy(); throw; }
}

void Window::initialize(bool hidden) {
    // Prevent Windows DPI virtualization from stretching the framebuffer.
    SetProcessDPIAware();
    WNDCLASSW windowClass{};
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = className;
    if (!RegisterClassW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        throw std::runtime_error("Unable to register the window class");

    RECT bounds{0, 0, width_, height_};
    AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd_ = CreateWindowExW(0, className, L"Attack Demo - OpenGL 3.3",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        bounds.right - bounds.left, bounds.bottom - bounds.top,
        nullptr, nullptr, windowClass.hInstance, this);
    if (!hwnd_) throw std::runtime_error("Unable to create the window");
    dc_ = GetDC(hwnd_);
    if (!dc_) throw std::runtime_error("Unable to acquire the window device context");

    PIXELFORMATDESCRIPTOR format{};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    format.cAlphaBits = 8;
    const int pixelFormat = ChoosePixelFormat(dc_, &format);
    if (!pixelFormat || !SetPixelFormat(dc_, pixelFormat, &format))
        throw std::runtime_error("Unable to select an OpenGL pixel format");

    context_ = wglCreateContext(dc_);
    if (!context_ || !wglMakeCurrent(dc_, context_))
        throw std::runtime_error("Unable to create the bootstrap OpenGL context");
    const auto contextProc = wglGetProcAddress("wglCreateContextAttribsARB");
    if (!validProc(contextProc))
        throw std::runtime_error("OpenGL 3.3 is unavailable. Install your GPU's OpenGL driver.");
    const auto createContext = reinterpret_cast<CreateContext>(contextProc);
    constexpr int attributes[] = {
        0x2091, 3, // WGL_CONTEXT_MAJOR_VERSION_ARB
        0x2092, 3, // WGL_CONTEXT_MINOR_VERSION_ARB
        0x9126, 1, // WGL_CONTEXT_PROFILE_MASK_ARB: CORE_PROFILE_BIT_ARB
        0
    };
    HGLRC modern = createContext(dc_, nullptr, attributes);
    if (!modern) throw std::runtime_error("Unable to create an OpenGL 3.3 core context");
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(context_);
    context_ = modern;
    if (!wglMakeCurrent(dc_, context_))
        throw std::runtime_error("Unable to activate the OpenGL 3.3 core context");
    const auto swapProc = wglGetProcAddress("wglSwapIntervalEXT");
    if (validProc(swapProc)) reinterpret_cast<SwapInterval>(swapProc)(hidden ? 0 : 1);
    if (!hidden) {
        ShowWindow(hwnd_, SW_SHOW);
        SetForegroundWindow(hwnd_);
        SetFocus(hwnd_);
    }
}

Window::~Window() { destroy(); }

void Window::destroy() {
    if (context_) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(context_);
        context_ = nullptr;
    }
    if (dc_ && hwnd_) { ReleaseDC(hwnd_, dc_); dc_ = nullptr; }
    if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
}

void Window::pump() {
    pressed_.fill(false);
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) running_ = false;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void Window::present() const { SwapBuffers(dc_); }
void Window::setTitle(const std::wstring& title) const { SetWindowTextW(hwnd_, title.c_str()); }

LRESULT CALLBACK Window::procedure(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self) return DefWindowProcW(hwnd, message, wparam, lparam);
    switch (message) {
    case WM_CLOSE: self->running_ = false; return 0;
    case WM_SIZE:
        self->width_ = LOWORD(lparam);
        self->height_ = HIWORD(lparam);
        return 0;
    case WM_SETFOCUS: self->focused_ = true; return 0;
    case WM_KILLFOCUS:
        self->focused_ = false;
        self->keys_.fill(false);
        return 0;
    case WM_KEYDOWN:
        if (wparam < self->keys_.size()) {
            if (!self->keys_[wparam]) self->pressed_[wparam] = true;
            self->keys_[wparam] = true;
        }
        return 0;
    case WM_KEYUP:
        if (wparam < self->keys_.size()) self->keys_[wparam] = false;
        return 0;
    case WM_ERASEBKGND: return 1;
    default: return DefWindowProcW(hwnd, message, wparam, lparam);
    }
}

} // namespace demo
