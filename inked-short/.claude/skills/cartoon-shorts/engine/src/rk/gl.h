// The only file that knows which system we are on: a hidden OpenGL 4.1 context, no window.
#pragma once
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#elif defined(_WIN32)
#ifndef APIENTRY
#define APIENTRY __stdcall
#endif
#include <GL/glcorearb.h>
// Here the system hands out every OpenGL function one by one at run time. A new gl... call in the engine needs its name in this list.
#define RK_GL_FUNCTIONS(X) \
  X(PFNGLACTIVETEXTUREPROC, glActiveTexture) X(PFNGLATTACHSHADERPROC, glAttachShader) X(PFNGLBINDBUFFERPROC, glBindBuffer) X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
  X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) X(PFNGLBINDTEXTUREPROC, glBindTexture) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
  X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate) X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) X(PFNGLBUFFERDATAPROC, glBufferData) \
  X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) X(PFNGLCLEARPROC, glClear) X(PFNGLCLEARCOLORPROC, glClearColor) X(PFNGLCOLORMASKPROC, glColorMask) \
  X(PFNGLCOMPILESHADERPROC, glCompileShader) X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLCREATESHADERPROC, glCreateShader) X(PFNGLCULLFACEPROC, glCullFace) \
  X(PFNGLDELETESHADERPROC, glDeleteShader) X(PFNGLDEPTHFUNCPROC, glDepthFunc) X(PFNGLDEPTHMASKPROC, glDepthMask) X(PFNGLDISABLEPROC, glDisable) \
  X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray) X(PFNGLDRAWARRAYSPROC, glDrawArrays) X(PFNGLDRAWBUFFERPROC, glDrawBuffer) \
  X(PFNGLDRAWELEMENTSPROC, glDrawElements) X(PFNGLDRAWELEMENTSINSTANCEDPROC, glDrawElementsInstanced) X(PFNGLENABLEPROC, glEnable) \
  X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
  X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) X(PFNGLGENBUFFERSPROC, glGenBuffers) X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
  X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) X(PFNGLGENTEXTURESPROC, glGenTextures) X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
  X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) X(PFNGLGETERRORPROC, glGetError) X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
  X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) X(PFNGLGETSHADERIVPROC, glGetShaderiv) X(PFNGLGETSTRINGPROC, glGetString) \
  X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) X(PFNGLLINKPROGRAMPROC, glLinkProgram) X(PFNGLPIXELSTOREIPROC, glPixelStorei) \
  X(PFNGLPOLYGONOFFSETPROC, glPolygonOffset) X(PFNGLREADBUFFERPROC, glReadBuffer) X(PFNGLREADPIXELSPROC, glReadPixels) \
  X(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample) X(PFNGLSHADERSOURCEPROC, glShaderSource) X(PFNGLTEXIMAGE2DPROC, glTexImage2D) \
  X(PFNGLTEXPARAMETERFPROC, glTexParameterf) X(PFNGLTEXPARAMETERIPROC, glTexParameteri) X(PFNGLUNIFORM1FPROC, glUniform1f) X(PFNGLUNIFORM1IPROC, glUniform1i) \
  X(PFNGLUNIFORM1IVPROC, glUniform1iv) X(PFNGLUNIFORM2FPROC, glUniform2f) X(PFNGLUNIFORM3FPROC, glUniform3f) X(PFNGLUNIFORM4FPROC, glUniform4f) \
  X(PFNGLUNIFORM4FVPROC, glUniform4fv) X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) X(PFNGLUSEPROGRAMPROC, glUseProgram) X(PFNGLVERTEXATTRIB3FPROC, glVertexAttrib3f) \
  X(PFNGLVERTEXATTRIBDIVISORPROC, glVertexAttribDivisor) X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) X(PFNGLVIEWPORTPROC, glViewport)
#define X(TYPE, NAME) extern TYPE NAME;
RK_GL_FUNCTIONS(X)
#undef X
#else
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <GL/glcorearb.h>
#endif
namespace rk {
bool makeContext();            // hidden GL context, current on this thread
unsigned program(const char* vs, const char* fs, const char* name);
}
