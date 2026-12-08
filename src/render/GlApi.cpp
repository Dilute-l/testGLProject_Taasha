#include "render/GlApi.h"

#include <stdexcept>
#include <string>

namespace demo::gl {

#define DEMO_DEFINE_GL(result, name, args) name##Proc name = nullptr;
DEMO_GL_FUNCTIONS(DEMO_DEFINE_GL)
#undef DEMO_DEFINE_GL

namespace {
PROC address(const char* name) {
    PROC proc = wglGetProcAddress(name);
    if (!proc || proc == reinterpret_cast<PROC>(1) || proc == reinterpret_cast<PROC>(2) ||
        proc == reinterpret_cast<PROC>(3) || proc == reinterpret_cast<PROC>(-1)) {
        proc = GetProcAddress(GetModuleHandleW(L"opengl32.dll"), name);
    }
    if (!proc) throw std::runtime_error(std::string("Missing OpenGL function: ") + name);
    return proc;
}
}

void load() {
#define DEMO_LOAD_GL(result, name, args) name = reinterpret_cast<name##Proc>(address("gl" #name));
    DEMO_GL_FUNCTIONS(DEMO_LOAD_GL)
#undef DEMO_LOAD_GL
}

} // namespace demo::gl
