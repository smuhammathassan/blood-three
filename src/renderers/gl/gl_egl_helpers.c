// three_gl_* helpers (readback / PPM output) and the gl_rec_reset override.
// Included by gl_backend.c after gl_egl_special.c / gl_egl_wrappers.inc.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Reading pixels back from the currently bound framebuffer (the FBO created by
// WebGLRenderer; llvmpipe renders into it). Row 0 is the bottom row (GL
// convention) - three_gl_write_ppm's flip_y handles PPM's top-down order.
int32_t three_gl_read_pixels_rgba(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return 0;
    if (w <= 0 || h <= 0 || !out) return 0;
    if ((size_t)w * (size_t)h * 4u > out_len) return 0;
    if (!gl_api.glReadPixels) return 0;
    if (gl_api.glPixelStorei) gl_api.glPixelStorei(GL_PACK_ALIGNMENT_, 1);
    gl_api.glReadPixels(x, y, w, h, GL_RGBA_, GL_UNSIGNED_BYTE_, (void*)out);
    return 1;
}

// Writes an RGBA8 buffer (as returned by three_gl_read_pixels_rgba) as a binary
// PPM (P6, RGB) file. flip_y != 0 writes rows top-down (PPM order).
int32_t three_gl_write_ppm(uint8_t* path, size_t path_len, int32_t w, int32_t h, uint8_t* rgba, size_t rgba_len, int32_t flip_y) {
    if (w <= 0 || h <= 0 || !rgba || !path) return 0;
    if ((size_t)w * (size_t)h * 4u > rgba_len) return 0;
    if (path_len == 0 || path_len >= 1000) return 0;
    char p[1024];
    memcpy(p, path, path_len);
    p[path_len] = 0;
    FILE* f = fopen(p, "wb");
    if (!f) return 0;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    uint8_t* row = (uint8_t*)malloc((size_t)w * 3u);
    if (!row) { fclose(f); return 0; }
    for (int32_t yy = 0; yy < h; yy++) {
        int32_t sy = flip_y ? (h - 1 - yy) : yy;
        const uint8_t* src = rgba + (size_t)sy * (size_t)w * 4u;
        for (int32_t xx = 0; xx < w; xx++) {
            row[xx * 3] = src[xx * 4];
            row[xx * 3 + 1] = src[xx * 4 + 1];
            row[xx * 3 + 2] = src[xx * 4 + 2];
        }
        if (fwrite(row, 1, (size_t)w * 3u, f) != (size_t)w * 3u) { free(row); fclose(f); return 0; }
    }
    free(row);
    if (fclose(f) != 0) return 0;
    return 1;
}

// The stub regression tests call gl_rec_reset() to start recording: that means
// the recording stub must be the active backend from then on (even when Mesa is
// installed and auto-selection would have picked EGL).
void gl_rec_reset(void) {
    gl_backend_force_stub();
    gl_stub_rec_reset();
}
