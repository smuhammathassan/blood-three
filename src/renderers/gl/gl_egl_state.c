// EGL surfaceless + Mesa llvmpipe backend state and initialisation (Phase B).
// Included by gl_backend.c after gl_stub.c / gl_egl_api.inc.
//
// Runtime selection (first gl_* call or three_gl_init / three_gl_backend_available):
//   THREE_GL_STUB=1        -> recording stub
//   THREE_GL_BACKEND=stub  -> recording stub
//   THREE_GL_BACKEND=egl   -> try EGL (falls back to stub if unavailable)
//   (unset / auto)         -> try EGL when libEGL can be loaded, else stub
//   THREE_GL_DRIVER=llvmpipe -> exported as GALLIUM_DRIVER before EGL init
//   LP_NUM_THREADS         -> read by Mesa llvmpipe (not touched here)
// gl_rec_reset() always switches to the recording stub so the existing stub
// regression tests keep asserting on recorded events even on a Linux box that
// has Mesa installed.
#include <dlfcn.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int32_t gl_backend_mode = 0;    // 0 uninit, 1 stub, 2 real (EGL/GL)
static int32_t gl_backend_is_gles = 0; // 1 when the active context is OpenGL ES 3.x
static int32_t gl_backend_forced = 0;  // 0 auto, 1 stub, 2 egl
static int32_t gl_backend_tried = 0;
static char gl_backend_info[256] = "stub";
static char gl_backend_reason[192] = "not initialised";
static int32_t gl_backend_atexit_set = 0;

// ---- EGL entry points (dlopen) ----
static void* gl_egl_lib = NULL;
static void* gl_gl_lib = NULL;
static void* gl_egl_dpy = NULL;
static void* gl_egl_ctx = NULL;
static void* gl_egl_surf = NULL;
static void* (*p_eglGetProcAddress)(const char*) = NULL;
static void* (*p_eglGetPlatformDisplay)(uint32_t, void*, const int32_t*) = NULL;
static void* (*p_eglGetPlatformDisplayEXT)(uint32_t, void*, const int32_t*) = NULL;
static void* (*p_eglGetDisplay)(void*) = NULL;
static uint32_t (*p_eglInitialize)(void*, int32_t*, int32_t*) = NULL;
static uint32_t (*p_eglBindAPI)(uint32_t) = NULL;
static uint32_t (*p_eglChooseConfig)(void*, const int32_t*, void**, int32_t, int32_t*) = NULL;
static void* (*p_eglCreateContext)(void*, void*, void*, const int32_t*) = NULL;
static uint32_t (*p_eglMakeCurrent)(void*, void*, void*, void*) = NULL;
static uint32_t (*p_eglDestroyContext)(void*, void*) = NULL;
static uint32_t (*p_eglDestroySurface)(void*, void*) = NULL;
static uint32_t (*p_eglTerminate)(void*) = NULL;
static int32_t (*p_eglGetError)(void) = NULL;
static void* (*p_eglCreatePbufferSurface)(void*, void*, const int32_t*) = NULL;

static void* gl_dlopen_any(const char* const* names) {
    for (int i = 0; names[i]; i++) {
        void* h = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
        if (h) return h;
    }
    return NULL;
}

static void* gl_dlsym_any(void* lib, const char* name) {
    if (!lib) return NULL;
    return dlsym(lib, name);
}

static void* gl_load_gl_fn(void* lib, const char* name) {
    (void)lib;
    void* p = gl_gl_lib ? dlsym(gl_gl_lib, name) : NULL;
    if (!p && p_eglGetProcAddress) p = p_eglGetProcAddress(name);
    return p;
}

static void gl_backend_set_reason(const char* s) {
    if (!s) s = "";
    size_t n = strlen(s);
    if (n >= sizeof(gl_backend_reason)) n = sizeof(gl_backend_reason) - 1;
    memcpy(gl_backend_reason, s, n);
    gl_backend_reason[n] = 0;
}

void three_gl_shutdown(void);

static int32_t gl_egl_make_context(int32_t is_gles) {
    void* cfg = NULL;
    int32_t cfg_attribs[9];
    int n = 0;
    cfg_attribs[n++] = EGL_SURFACE_TYPE_;
    cfg_attribs[n++] = EGL_PBUFFER_BIT_;
    cfg_attribs[n++] = EGL_RENDERABLE_TYPE_;
    cfg_attribs[n++] = is_gles ? EGL_OPENGL_ES3_BIT_ : EGL_OPENGL_BIT_;
    cfg_attribs[n++] = EGL_NONE_;
    if (p_eglChooseConfig) {
        void* configs[1];
        int32_t ncfg = 0;
        if (p_eglChooseConfig(gl_egl_dpy, cfg_attribs, configs, 1, &ncfg) == 1 && ncfg > 0) cfg = configs[0];
    }
    if (!p_eglBindAPI || p_eglBindAPI(is_gles ? EGL_OPENGL_ES_API_ : EGL_OPENGL_API_) != 1) return 0;
    int32_t ctx_attribs[16];
    int k = 0;
    if (is_gles) {
        ctx_attribs[k++] = EGL_CONTEXT_CLIENT_VERSION_;
        ctx_attribs[k++] = 3;
        ctx_attribs[k++] = EGL_NONE_;
    } else {
        ctx_attribs[k++] = EGL_CONTEXT_MAJOR_VERSION_;
        ctx_attribs[k++] = 3;
        ctx_attribs[k++] = EGL_CONTEXT_MINOR_VERSION_;
        ctx_attribs[k++] = 3;
        ctx_attribs[k++] = EGL_CONTEXT_OPENGL_PROFILE_MASK_;
        ctx_attribs[k++] = EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_;
        ctx_attribs[k++] = EGL_NONE_;
    }
    if (!p_eglCreateContext || !p_eglMakeCurrent) return 0;
    void* ctx = p_eglCreateContext(gl_egl_dpy, cfg, EGL_NO_CONTEXT_, ctx_attribs);
    if (!ctx) ctx = p_eglCreateContext(gl_egl_dpy, NULL, EGL_NO_CONTEXT_, ctx_attribs);
    if (!ctx) return 0;
    // Preferred: EGL_KHR_surfaceless_context.
    if (p_eglMakeCurrent(gl_egl_dpy, EGL_NO_SURFACE_, EGL_NO_SURFACE_, ctx) == 1) {
        gl_egl_ctx = ctx;
        gl_egl_surf = NULL;
        return 1;
    }
    // Fallback: 1x1 pbuffer.
    if (cfg && p_eglCreatePbufferSurface) {
        int32_t pb[5];
        pb[0] = EGL_WIDTH_; pb[1] = 1; pb[2] = EGL_HEIGHT_; pb[3] = 1; pb[4] = EGL_NONE_;
        void* surf = p_eglCreatePbufferSurface(gl_egl_dpy, cfg, pb);
        if (surf && p_eglMakeCurrent(gl_egl_dpy, surf, surf, ctx) == 1) {
            gl_egl_ctx = ctx;
            gl_egl_surf = surf;
            return 1;
        }
        if (surf && p_eglDestroySurface) p_eglDestroySurface(gl_egl_dpy, surf);
    }
    if (p_eglDestroyContext) p_eglDestroyContext(gl_egl_dpy, ctx);
    return 0;
}

static const char* gl_safe_str(const GLubyte* s) { return s ? (const char*)s : "?"; }

static int32_t gl_egl_try_init(void) {
    const char* e = getenv("THREE_GL_STUB");
    if (e && strcmp(e, "1") == 0) { gl_backend_set_reason("THREE_GL_STUB=1"); return 0; }
    e = getenv("THREE_GL_BACKEND");
    if (e && strcmp(e, "stub") == 0) { gl_backend_set_reason("THREE_GL_BACKEND=stub"); return 0; }
    if (gl_backend_forced == 1) { gl_backend_set_reason("forced stub"); return 0; }
    e = getenv("THREE_GL_DRIVER");
    if (e && *e) setenv("GALLIUM_DRIVER", e, 1);

    static const char* const egl_names[] = {
        "libEGL.so.1", "libEGL.so", "/opt/homebrew/lib/libEGL.dylib",
        "/usr/local/lib/libEGL.dylib", "libEGL.dylib", NULL
    };
    gl_egl_lib = gl_dlopen_any(egl_names);
    if (!gl_egl_lib) { gl_backend_set_reason("libEGL not found"); return 0; }
    p_eglGetProcAddress = (void* (*)(const char*))gl_dlsym_any(gl_egl_lib, "eglGetProcAddress");
    p_eglGetPlatformDisplay = (void* (*)(uint32_t, void*, const int32_t*))gl_dlsym_any(gl_egl_lib, "eglGetPlatformDisplay");
    p_eglGetDisplay = (void* (*)(void*))gl_dlsym_any(gl_egl_lib, "eglGetDisplay");
    p_eglInitialize = (uint32_t (*)(void*, int32_t*, int32_t*))gl_dlsym_any(gl_egl_lib, "eglInitialize");
    p_eglBindAPI = (uint32_t (*)(uint32_t))gl_dlsym_any(gl_egl_lib, "eglBindAPI");
    p_eglChooseConfig = (uint32_t (*)(void*, const int32_t*, void**, int32_t, int32_t*))gl_dlsym_any(gl_egl_lib, "eglChooseConfig");
    p_eglCreateContext = (void* (*)(void*, void*, void*, const int32_t*))gl_dlsym_any(gl_egl_lib, "eglCreateContext");
    p_eglMakeCurrent = (uint32_t (*)(void*, void*, void*, void*))gl_dlsym_any(gl_egl_lib, "eglMakeCurrent");
    p_eglDestroyContext = (uint32_t (*)(void*, void*))gl_dlsym_any(gl_egl_lib, "eglDestroyContext");
    p_eglDestroySurface = (uint32_t (*)(void*, void*))gl_dlsym_any(gl_egl_lib, "eglDestroySurface");
    p_eglTerminate = (uint32_t (*)(void*))gl_dlsym_any(gl_egl_lib, "eglTerminate");
    p_eglGetError = (int32_t (*)(void))gl_dlsym_any(gl_egl_lib, "eglGetError");
    p_eglCreatePbufferSurface = (void* (*)(void*, void*, const int32_t*))gl_dlsym_any(gl_egl_lib, "eglCreatePbufferSurface");
    if (p_eglGetProcAddress) {
        p_eglGetPlatformDisplayEXT = (void* (*)(uint32_t, void*, const int32_t*))p_eglGetProcAddress("eglGetPlatformDisplayEXT");
    }
    if (!p_eglInitialize || !p_eglCreateContext || !p_eglMakeCurrent) {
        gl_backend_set_reason("libEGL missing required entry points");
        return 0;
    }

    gl_egl_dpy = NULL;
    if (p_eglGetPlatformDisplay) gl_egl_dpy = p_eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA_, EGL_DEFAULT_DISPLAY_, NULL);
    if (!gl_egl_dpy && p_eglGetPlatformDisplayEXT) gl_egl_dpy = p_eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA_, EGL_DEFAULT_DISPLAY_, NULL);
    if (!gl_egl_dpy && p_eglGetDisplay) gl_egl_dpy = p_eglGetDisplay(EGL_DEFAULT_DISPLAY_);
    if (!gl_egl_dpy) { gl_backend_set_reason("egl display unavailable (no EGL_PLATFORM surfaceless?)"); return 0; }
    int32_t maj = 0, min = 0;
    if (p_eglInitialize(gl_egl_dpy, &maj, &min) != 1) {
        char buf[96];
        snprintf(buf, sizeof(buf), "eglInitialize failed (eglGetError=0x%x)", p_eglGetError ? (unsigned)p_eglGetError() : 0u);
        gl_backend_set_reason(buf);
        gl_egl_dpy = NULL;
        return 0;
    }

    static const char* const gles_names[] = {
        "libGLESv2.so.2", "libGLESv2.so.2.0.0", "libGLESv2.so",
        "/opt/homebrew/lib/libGLESv2.dylib", "libGLESv2.dylib", NULL
    };
    static const char* const gl_names[] = {
        "libGL.so.1", "libGL.so", "libOpenGL.so.0",
        "/opt/homebrew/lib/libGL.dylib", "libGL.dylib", NULL
    };

    // 1) OpenGL ES 3.0 (three.js WebGL2 shaders are GLSL ES 3.00), 2) desktop GL 3.3 core.
    for (int32_t pass = 0; pass < 2; pass++) {
        int32_t is_gles = pass == 0;
        if (!gl_egl_make_context(is_gles)) continue;
        gl_gl_lib = gl_dlopen_any(is_gles ? gles_names : gl_names);
        gl_api_loaded = 0;
        gl_api_load(gl_load_gl_fn);
        if (gl_api.glGetString) {
            const char* ver = gl_safe_str(gl_api.glGetString(GL_VERSION_));
            const char* ren = gl_safe_str(gl_api.glGetString(GL_RENDERER_));
            const char* ven = gl_safe_str(gl_api.glGetString(GL_VENDOR_));
            snprintf(gl_backend_info, sizeof(gl_backend_info), "egl:%s:%s | %s | %s",
                     is_gles ? "gles3" : "gl3.3", ren, ver, ven);
            gl_backend_is_gles = is_gles ? 1 : 0;
            gl_backend_set_reason("");
            gl_backend_atexit_set = 1;
            return 1;
        }
        // Context made current but GL entry points missing: tear down and try the other API.
        gl_api_loaded = 0;
        memset(&gl_api, 0, sizeof(gl_api));
        if (gl_gl_lib) { dlclose(gl_gl_lib); gl_gl_lib = NULL; }
        if (p_eglMakeCurrent) p_eglMakeCurrent(gl_egl_dpy, EGL_NO_SURFACE_, EGL_NO_SURFACE_, EGL_NO_CONTEXT_);
        if (gl_egl_ctx && p_eglDestroyContext) p_eglDestroyContext(gl_egl_dpy, gl_egl_ctx);
        if (gl_egl_surf && p_eglDestroySurface) p_eglDestroySurface(gl_egl_dpy, gl_egl_surf);
        gl_egl_ctx = NULL;
        gl_egl_surf = NULL;
    }
    if (p_eglTerminate) p_eglTerminate(gl_egl_dpy);
    gl_egl_dpy = NULL;
    gl_backend_set_reason("EGL context creation failed (no GLES3/GL3.3 context)");
    return 0;
}

static void gl_backend_atexit(void) {
    if (gl_backend_mode == 2) three_gl_shutdown();
}

static int gl_backend_active_real(void) {
    if (!gl_backend_tried) {
        gl_backend_tried = 1;
        if (gl_egl_try_init()) {
            gl_backend_mode = 2;
            if (gl_backend_atexit_set) atexit(gl_backend_atexit);
        } else {
            gl_backend_mode = 1;
            strncpy(gl_backend_info, "stub", sizeof(gl_backend_info) - 1);
        }
    }
    return gl_backend_mode == 2;
}

static void gl_backend_force_stub(void) {
    if (gl_backend_mode == 2) three_gl_shutdown();
    gl_backend_forced = 1;
    gl_backend_mode = 1;
    gl_backend_tried = 1;
    strncpy(gl_backend_info, "stub", sizeof(gl_backend_info) - 1);
    gl_backend_set_reason("forced stub (gl_rec_reset)");
}

// ---- public helpers (three_gl_*, declared in src/renderers/gl/GlEgl.blood) ----

int32_t three_gl_init(void) { return gl_backend_active_real() ? 1 : 0; }

int32_t three_gl_backend_available(void) { return gl_backend_active_real() ? 1 : 0; }

int32_t three_gl_backend_force(int32_t mode) {
    // 0 = auto, 1 = stub, 2 = egl
    if (mode != 0 && mode != 1 && mode != 2) mode = 0;
    if (gl_backend_mode == 2 && mode != 2) three_gl_shutdown();
    gl_backend_forced = mode;
    gl_backend_tried = 0;
    gl_backend_mode = 0;
    return gl_backend_active_real() ? 1 : 0;
}

void three_gl_shutdown(void) {
    if (gl_backend_mode == 2) {
        if (gl_api.glFinish) gl_api.glFinish();
        if (p_eglMakeCurrent && gl_egl_dpy) p_eglMakeCurrent(gl_egl_dpy, EGL_NO_SURFACE_, EGL_NO_SURFACE_, EGL_NO_CONTEXT_);
        if (gl_egl_ctx && p_eglDestroyContext && gl_egl_dpy) p_eglDestroyContext(gl_egl_dpy, gl_egl_ctx);
        if (gl_egl_surf && p_eglDestroySurface && gl_egl_dpy) p_eglDestroySurface(gl_egl_dpy, gl_egl_surf);
        if (gl_egl_dpy && p_eglTerminate) p_eglTerminate(gl_egl_dpy);
        gl_egl_ctx = NULL;
        gl_egl_surf = NULL;
        gl_egl_dpy = NULL;
        if (gl_gl_lib) { dlclose(gl_gl_lib); gl_gl_lib = NULL; }
        if (gl_egl_lib) { dlclose(gl_egl_lib); gl_egl_lib = NULL; }
        gl_api_loaded = 0;
        memset(&gl_api, 0, sizeof(gl_api));
    }
    gl_backend_is_gles = 0;
    gl_backend_mode = 1;
    gl_backend_tried = 1;
    strncpy(gl_backend_info, "stub", sizeof(gl_backend_info) - 1);
}

static int64_t gl_copy_str(const char* s, uint8_t* out, size_t out_len) {
    if (!s) s = "";
    size_t n = strlen(s);
    if (!out || out_len == 0) return 0;
    if (n > out_len) n = out_len;
    memcpy(out, s, n);
    return (int64_t)n;
}

int64_t three_gl_backend_name(uint8_t* out, size_t out_len) {
    gl_backend_active_real();
    return gl_copy_str(gl_backend_mode == 2 ? gl_backend_info : "stub", out, out_len);
}

int64_t three_gl_backend_reason(uint8_t* out, size_t out_len) {
    gl_backend_active_real();
    return gl_copy_str(gl_backend_reason, out, out_len);
}
