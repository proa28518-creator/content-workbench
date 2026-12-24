#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#include "gl.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#ifdef _WIN32
#define X(TYPE, NAME) TYPE NAME = nullptr;
RK_GL_FUNCTIONS(X)
#undef X
extern "C" { __declspec(dllexport) DWORD NvOptimusEnablement = 1; __declspec(dllexport) DWORD AmdPowerXpressRequestHighPerformance = 1; }   // two graphics chips: take the strong one
#endif
namespace rk {
#ifdef __APPLE__
bool makeContext() {
  CGLPixelFormatAttribute a[] = {kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core, kCGLPFAAccelerated, kCGLPFAColorSize, (CGLPixelFormatAttribute)24, (CGLPixelFormatAttribute)0};
  CGLPixelFormatObj pf = nullptr; GLint n = 0; if (CGLChoosePixelFormat(a, &pf, &n) || !pf) return false; CGLContextObj c = nullptr; CGLError e = CGLCreateContext(pf, nullptr, &c); CGLDestroyPixelFormat(pf); return !e && !CGLSetCurrentContext(c);
}
#elif defined(_WIN32)
static PROC entry(const char* name) { PROC p = wglGetProcAddress(name); auto v = (intptr_t)p; return v >= -1 && v <= 3 ? GetProcAddress(GetModuleHandleA("opengl32.dll"), name) : p; }   // the oldest functions stand in the library itself
bool makeContext() {
  WNDCLASSA wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = GetModuleHandleA(nullptr); wc.lpszClassName = "rk_hidden"; RegisterClassA(&wc);
  HWND win = CreateWindowA("rk_hidden", "", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, wc.hInstance, nullptr); HDC dc = win ? GetDC(win) : nullptr; if (!dc) return false;   // never shown
  PIXELFORMATDESCRIPTOR pf = {}; pf.nSize = sizeof pf; pf.nVersion = 1; pf.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER; pf.iPixelType = PFD_TYPE_RGBA; pf.cColorBits = 32; int k = ChoosePixelFormat(dc, &pf); if (!k || !SetPixelFormat(dc, k, &pf)) return false;
  HGLRC old = wglCreateContext(dc); if (!old || !wglMakeCurrent(dc, old)) return false;   // an old-style context is needed to ask for a 4.1 one
  auto create = (HGLRC(WINAPI*)(HDC, HGLRC, const int*))(void*)wglGetProcAddress("wglCreateContextAttribsARB"); const int want[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0}; HGLRC c = create ? create(dc, nullptr, want) : nullptr;   // major, minor, core profile
  wglMakeCurrent(nullptr, nullptr); wglDeleteContext(old); if (!c || !wglMakeCurrent(dc, c)) return false; bool all = true;
#define X(TYPE, NAME) NAME = (TYPE)(void*)entry(#NAME); all = all && NAME;
  RK_GL_FUNCTIONS(X)
#undef X
  return all;
}
#else
bool makeContext() {
  EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY); if (!eglInitialize(d, nullptr, nullptr)) return false; eglBindAPI(EGL_OPENGL_API); EGLint ca[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE}; EGLConfig cfg; EGLint n; if (!eglChooseConfig(d, ca, &cfg, 1, &n) || !n) return false;
  EGLint pa[] = {EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE}, xa[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 1, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE}; EGLSurface s = eglCreatePbufferSurface(d, cfg, pa); EGLContext c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, xa); return c != EGL_NO_CONTEXT && eglMakeCurrent(d, s, s, c);
}
#endif
static GLuint shader(GLenum t, const char* src, const char* name) {
  GLuint s = glCreateShader(t); glShaderSource(s, 1, &src, nullptr); glCompileShader(s); GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { char b[4000]; glGetShaderInfoLog(s, 4000, nullptr, b); fprintf(stderr, "shader %s: %s\n", name, b); exit(1); } return s;
}
unsigned program(const char* vs, const char* fs, const char* name) {
  GLuint p = glCreateProgram(), a = shader(GL_VERTEX_SHADER, vs, name), b = shader(GL_FRAGMENT_SHADER, fs, name); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { char q[4000]; glGetProgramInfoLog(p, 4000, nullptr, q); fprintf(stderr, "link %s: %s\n", name, q); exit(1); } glDeleteShader(a); glDeleteShader(b); return p;
}
}  // namespace rk
