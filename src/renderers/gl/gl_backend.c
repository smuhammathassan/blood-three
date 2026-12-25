// Native GL backend for the three.gl.Gl extern service (Phase B).
//
// One translation unit compiled into the package (package.blood common c_sources):
//   1. gl_stub.c is included with every gl_* service symbol renamed to gl_stub_*
//      (gl_stub_rename.h) - the recording stub stays bit-for-bit the same logic.
//   2. gl_egl_api.inc  - real GL entry points (dlsym/eglGetProcAddress, no
//                        link-time dependency on EGL/GL).
//   3. gl_egl_state.c  - EGL surfaceless (Mesa llvmpipe) context + env fallback.
//   4. gl_egl_special.c / gl_egl_wrappers.inc - the real gl_* entry points that
//      dispatch to the EGL/GL backend when it is active, else to gl_stub_*.
//   5. gl_egl_helpers.c - three_gl_* helpers (readback, PPM) + gl_rec_reset.
//
// See docs/renderer-webgl.md ("Phase B - native headless GL backend").
#include "gl_egl_types.h"
#include "gl_stub_rename.h"
#include "gl_stub.c"
#include "gl_stub_unrename.h"
#include "gl_egl_api.inc"

static int gl_backend_active_real(void);
static void gl_backend_force_stub(void);

#include "gl_egl_state.c"
#include "gl_egl_special.c"
#include "gl_egl_wrappers.inc"
#include "gl_egl_helpers.c"
