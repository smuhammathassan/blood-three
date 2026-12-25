// Minimal GL/EGL type + constant definitions for the native headless backend.
// No system GL/EGL headers are included: the backend dlopen()s libEGL/libGL(ES)
// at runtime, so the package has no link-time dependency on EGL or GL and builds
// unchanged on macOS (where libEGL is normally absent -> recording stub).
#ifndef THREE_GL_EGL_TYPES_H
#define THREE_GL_EGL_TYPES_H

#include <stdint.h>
#include <stddef.h>

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef int GLint;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef double GLdouble;
typedef char GLchar;
typedef unsigned char GLubyte;
typedef int64_t GLint64;
typedef uint64_t GLuint64;
typedef intptr_t GLintptr;
typedef intptr_t GLsizeiptr;

// GL constants used by the backend itself (the Blood side passes its own enums).
#define GL_FALSE 0
#define GL_TRUE_ 1
#define GL_NO_ERROR_ 0
#define GL_PACK_ALIGNMENT_ 0x0D05
#define GL_UNSIGNED_BYTE_ 0x1401
#define GL_RGBA_ 0x1908
#define GL_VERSION_ 0x1F02
#define GL_VENDOR_ 0x1F00
#define GL_RENDERER_ 0x1F01
#define GL_EXTENSIONS_ 0x1F03
#define GL_NUM_EXTENSIONS_ 0x821D
#define GL_SHADING_LANGUAGE_VERSION_ 0x8B8C

// EGL constants (EGL 1.4/1.5 core + EGL_MESA_platform_surfaceless).
#define EGL_DEFAULT_DISPLAY_ ((void*)0)
#define EGL_NO_DISPLAY_ ((void*)0)
#define EGL_NO_CONTEXT_ ((void*)0)
#define EGL_NO_SURFACE_ ((void*)0)
#define EGL_PLATFORM_SURFACELESS_MESA_ 0x31DD
#define EGL_OPENGL_ES_API_ 0x30A0
#define EGL_OPENGL_API_ 0x30A2
#define EGL_CONTEXT_CLIENT_VERSION_ 0x3098
#define EGL_CONTEXT_MAJOR_VERSION_ 0x3098
#define EGL_CONTEXT_MINOR_VERSION_ 0x30FB
#define EGL_CONTEXT_OPENGL_PROFILE_MASK_ 0x30FD
#define EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_ 0x00000001
#define EGL_SURFACE_TYPE_ 0x3033
#define EGL_PBUFFER_BIT_ 0x0001
#define EGL_RENDERABLE_TYPE_ 0x3040
#define EGL_OPENGL_ES3_BIT_ 0x0040
#define EGL_OPENGL_BIT_ 0x0008
#define EGL_WIDTH_ 0x3057
#define EGL_HEIGHT_ 0x3056
#define EGL_NONE_ 0x3038

#endif
