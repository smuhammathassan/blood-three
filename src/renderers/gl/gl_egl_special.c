// Hand-written gl_* dispatch wrappers for the non-trivial WebGL2 ops (strings,
// structs, object handles, pointer+offset variants, WebGL-only overloads).
// Included by gl_backend.c. Every wrapper falls back to the recording stub
// (gl_stub_*) when the real EGL/GL backend is not active, keeping the stub's
// exact recording semantics.
#include <stdlib.h>

static const char* gl_cstr_dup(const uint8_t* s, size_t n) {
    char* p = (char*)malloc(n + 1);
    if (!p) return NULL;
    if (n > 0 && s) memcpy(p, s, n);
    p[n] = 0;
    return p;
}

// ---- depth clear (desktop GL glClearDepth is invalid on GLES3) ----
// glClearDepth takes GLdouble and exists only in desktop GL; GLES3 has
// glClearDepthf (GLfloat). Mesa's eglGetProcAddress still returns a non-NULL
// stub for glClearDepth in a GLES context, which raises GL_INVALID_OPERATION
// (0x502) and does nothing. So on GLES always prefer glClearDepthf; on desktop
// GL prefer glClearDepth and fall back to glClearDepthf if it is missing.
void gl_clearDepth(GlContext ctx, double depth) {
    if (!gl_backend_active_real()) { gl_stub_clearDepth(ctx, depth); return; }
    if (gl_backend_is_gles) {
        if (gl_api.glClearDepthf) { gl_api.glClearDepthf((GLfloat)depth); return; }
        if (gl_api.glClearDepth) gl_api.glClearDepth((GLdouble)depth);
        return;
    }
    if (gl_api.glClearDepth) { gl_api.glClearDepth((GLdouble)depth); return; }
    if (gl_api.glClearDepthf) gl_api.glClearDepthf((GLfloat)depth);
}

// ---- strings ----

void gl_shaderSource(GlContext ctx, uint64_t shader, uint8_t* source, size_t source_len) {
    if (!gl_backend_active_real()) { gl_stub_shaderSource(ctx, shader, source, source_len); return; }
    if (!gl_api.glShaderSource) return;
    const char* s = gl_cstr_dup(source, source_len);
    if (!s) return;
    GLint len = (GLint)source_len;
    gl_api.glShaderSource((GLuint)shader, 1, &s, &len);
    free((void*)s);
}

void gl_bindAttribLocation(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) { gl_stub_bindAttribLocation(ctx, program, index, name, name_len); return; }
    if (!gl_api.glBindAttribLocation) return;
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return;
    gl_api.glBindAttribLocation((GLuint)program, (GLuint)index, s);
    free((void*)s);
}

int32_t gl_getAttribLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getAttribLocation(ctx, program, name, name_len);
    if (!gl_api.glGetAttribLocation) return -1;
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return -1;
    GLint r = gl_api.glGetAttribLocation((GLuint)program, s);
    free((void*)s);
    return (int32_t)r;
}

int32_t gl_getUniformBlockIndex(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getUniformBlockIndex(ctx, program, name, name_len);
    if (!gl_api.glGetUniformBlockIndex) return 0;
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return 0;
    GLuint r = gl_api.glGetUniformBlockIndex((GLuint)program, s);
    free((void*)s);
    return (int32_t)r;
}

// Uniform locations are real GL GLint values (-1 = not found). Blood uses u64
// handles where 0 = null, so the backend returns loc + 1 and the uniform*
// wrappers subtract 1 again (location 0 is a valid GL location).
uint64_t gl_getUniformLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getUniformLocation(ctx, program, name, name_len);
    if (!gl_api.glGetUniformLocation) return 0;
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return 0;
    GLint loc = gl_api.glGetUniformLocation((GLuint)program, s);
    free((void*)s);
    if (loc < 0) return 0;
    return (uint64_t)((uint32_t)loc + 1u);
}

void gl_transformFeedbackVaryings(GlContext ctx, uint64_t program, uint8_t* varyings, size_t varyings_len, int32_t buffer_mode) {
    if (!gl_backend_active_real()) { gl_stub_transformFeedbackVaryings(ctx, program, varyings, varyings_len, buffer_mode); return; }
    if (!gl_api.glTransformFeedbackVaryings) return;
    const char* names[64];
    int32_t n = 0;
    size_t i = 0;
    while (i < varyings_len && n < 64) {
        const char* start = (const char*)varyings + i;
        size_t len = 0;
        while (i + len < varyings_len && varyings[i + len] != 0) len++;
        names[n++] = start; // the NUL-separated list is already NUL terminated at each entry
        i += len + 1;
    }
    gl_api.glTransformFeedbackVaryings((GLuint)program, (GLsizei)n, names, (GLenum)buffer_mode);
}

int64_t gl_getShaderInfoLog(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getShaderInfoLog(ctx, shader, out, out_len);
    if (!gl_api.glGetShaderInfoLog || !out || out_len == 0) return 0;
    GLsizei written = 0;
    gl_api.glGetShaderInfoLog((GLuint)shader, (GLsizei)out_len, &written, (GLchar*)out);
    return written > 0 ? (int64_t)written : 0;
}

int64_t gl_getProgramInfoLog(GlContext ctx, uint64_t program, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getProgramInfoLog(ctx, program, out, out_len);
    if (!gl_api.glGetProgramInfoLog || !out || out_len == 0) return 0;
    GLsizei written = 0;
    gl_api.glGetProgramInfoLog((GLuint)program, (GLsizei)out_len, &written, (GLchar*)out);
    return written > 0 ? (int64_t)written : 0;
}

int64_t gl_getShaderSource(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getShaderSource(ctx, shader, out, out_len);
    if (!gl_api.glGetShaderSource || !out || out_len == 0) return 0;
    GLsizei written = 0;
    gl_api.glGetShaderSource((GLuint)shader, (GLsizei)out_len, &written, (GLchar*)out);
    return written > 0 ? (int64_t)written : 0;
}

int64_t gl_getTranslatedShaderSource(GlContext ctx, uint64_t ext, uint64_t shader, uint8_t* out, size_t out_len) {
    (void)ext; (void)shader; (void)out; (void)out_len;
    if (!gl_backend_active_real()) return gl_stub_getTranslatedShaderSource(ctx, ext, shader, out, out_len);
    return 0;
}

// ---- reflection structs ----

PrecisionFormat gl_getShaderPrecisionFormat(GlContext ctx, int32_t shader_type, int32_t precision_type) {
    if (!gl_backend_active_real()) return gl_stub_getShaderPrecisionFormat(ctx, shader_type, precision_type);
    PrecisionFormat r = {0, 0, 0};
    if (!gl_api.glGetShaderPrecisionFormat) return r;
    GLint range[2] = {0, 0};
    GLint prec = 0;
    gl_api.glGetShaderPrecisionFormat((GLenum)shader_type, (GLenum)precision_type, range, &prec);
    r.range_min = range[0];
    r.range_max = range[1];
    r.precision = prec;
    return r;
}

ActiveInfo gl_getActiveAttrib(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getActiveAttrib(ctx, program, index, name, name_len);
    ActiveInfo r = {0, 0, 0};
    if (!gl_api.glGetActiveAttrib) return r;
    GLchar buf[512];
    GLsizei len = 0;
    GLint size = 0;
    GLenum type = 0;
    buf[0] = 0;
    gl_api.glGetActiveAttrib((GLuint)program, (GLuint)index, (GLsizei)sizeof(buf), &len, &size, &type, buf);
    if (len < 0) len = 0;
    if (len >= (GLsizei)sizeof(buf)) len = (GLsizei)sizeof(buf) - 1;
    size_t n = (size_t)len;
    if (n > name_len) n = name_len;
    if (n > 0 && name) memcpy(name, buf, n);
    r.size = size;
    r.kind = (int32_t)type;
    r.name_len = (int32_t)len;
    return r;
}

ActiveInfo gl_getActiveUniform(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getActiveUniform(ctx, program, index, name, name_len);
    ActiveInfo r = {0, 0, 0};
    if (!gl_api.glGetActiveUniform) return r;
    GLchar buf[512];
    GLsizei len = 0;
    GLint size = 0;
    GLenum type = 0;
    buf[0] = 0;
    gl_api.glGetActiveUniform((GLuint)program, (GLuint)index, (GLsizei)sizeof(buf), &len, &size, &type, buf);
    if (len < 0) len = 0;
    if (len >= (GLsizei)sizeof(buf)) len = (GLsizei)sizeof(buf) - 1;
    size_t n = (size_t)len;
    if (n > name_len) n = name_len;
    if (n > 0 && name) memcpy(name, buf, n);
    r.size = size;
    r.kind = (int32_t)type;
    r.name_len = (int32_t)len;
    return r;
}

// ---- parameters / errors / extensions ----

static int32_t gl_param_is_float(int32_t pname) {
    switch (pname) {
        case 0x0C22: // COLOR_CLEAR_VALUE
        case 0x0B73: // DEPTH_CLEAR_VALUE
        case 0x0B70: // DEPTH_RANGE
        case 0x0B21: // LINE_WIDTH
        case 0x846E: // ALIASED_LINE_WIDTH_RANGE
        case 0x0B22: // SMOOTH_LINE_WIDTH_RANGE
        case 0x8038: // POLYGON_OFFSET_FACTOR
        case 0x2A00: // POLYGON_OFFSET_UNITS
        case 0x80AA: // SAMPLE_COVERAGE_VALUE
        case 0x8005: // BLEND_COLOR
            return 1;
        default:
            return 0;
    }
}

int64_t gl_getParameter(GlContext ctx, int32_t pname) {
    if (!gl_backend_active_real()) return gl_stub_getParameter(ctx, pname);
    if (pname == GL_VERSION_ || pname == GL_VENDOR_ || pname == GL_RENDERER_ ||
        pname == GL_EXTENSIONS_ || pname == GL_SHADING_LANGUAGE_VERSION_) return 0;
    if (gl_param_is_float(pname)) {
        if (!gl_api.glGetFloatv) return 0;
        GLfloat v[16] = {0};
        gl_api.glGetFloatv((GLenum)pname, v);
        return (int64_t)v[0];
    }
    if (!gl_api.glGetIntegerv) return 0;
    GLint v[16] = {0};
    gl_api.glGetIntegerv((GLenum)pname, v);
    return (int64_t)v[0];
}

int32_t gl_getParameterInts(GlContext ctx, int32_t pname, int32_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getParameterInts(ctx, pname, out, out_len);
    if (!gl_api.glGetIntegerv || !out || out_len == 0) return 0;
    GLint tmp[64];
    memset(tmp, 0, sizeof(tmp));
    gl_api.glGetIntegerv((GLenum)pname, tmp);
    size_t n = out_len < 64 ? out_len : 64;
    for (size_t i = 0; i < n; i++) out[i] = (int32_t)tmp[i];
    return (int32_t)n;
}

int64_t gl_getParameterString(GlContext ctx, int32_t pname, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getParameterString(ctx, pname, out, out_len);
    if (!gl_api.glGetString || !out || out_len == 0) return 0;
    const GLubyte* s = gl_api.glGetString((GLenum)pname);
    if (!s) return 0;
    return gl_copy_str((const char*)s, out, out_len);
}

int64_t gl_getSupportedExtensions(GlContext ctx, uint8_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getSupportedExtensions(ctx, out, out_len);
    if (!out || out_len == 0) return 0;
    size_t used = 0;
    if (gl_api.glGetStringi && gl_api.glGetIntegerv) {
        GLint n = 0;
        gl_api.glGetIntegerv((GLenum)GL_NUM_EXTENSIONS_, &n);
        for (GLint i = 0; i < n && used + 1 < out_len; i++) {
            const GLubyte* s = gl_api.glGetStringi((GLenum)GL_EXTENSIONS_, (GLuint)i);
            if (!s) continue;
            size_t len = strlen((const char*)s);
            if (used > 0 && used + 1 < out_len) out[used++] = '\n';
            if (len > out_len - used) len = out_len - used;
            memcpy(out + used, s, len);
            used += len;
        }
        return (int64_t)used;
    }
    if (gl_api.glGetString) {
        const GLubyte* s = gl_api.glGetString((GLenum)GL_EXTENSIONS_);
        if (!s) return 0;
        size_t len = strlen((const char*)s);
        if (len > out_len) len = out_len;
        memcpy(out, s, len);
        return (int64_t)len;
    }
    return 0;
}

uint64_t gl_getExtension(GlContext ctx, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getExtension(ctx, name, name_len);
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return 0;
    static const char* const whitelist[] = {
        "EXT_color_buffer_float", "EXT_color_buffer_half_float",
        "OES_texture_float_linear", "OES_texture_half_float_linear",
        "EXT_float_blend", "EXT_texture_filter_anisotropic",
        "EXT_texture_filter_anisotropic", "WEBGL_multi_draw",
        "EXT_clip_control", "KHR_parallel_shader_compile",
        "WEBGL_debug_renderer_info", "WEBGL_debug_shaders",
        "OES_vertex_array_object", "EXT_blend_minmax", "EXT_frag_depth",
        NULL
    };
    uint64_t h = 0;
    for (int i = 0; whitelist[i]; i++) {
        if (strcmp(s, whitelist[i]) == 0) { h = 1; break; }
    }
    free((void*)s);
    return h;
}

int32_t gl_getExtensionEnum(GlContext ctx, uint64_t ext, uint8_t* name, size_t name_len) {
    if (!gl_backend_active_real()) return gl_stub_getExtensionEnum(ctx, ext, name, name_len);
    (void)ext;
    const char* s = gl_cstr_dup(name, name_len);
    if (!s) return 0;
    int32_t v = 0;
    if (strcmp(s, "MAX_TEXTURE_MAX_ANISOTROPY_EXT") == 0) v = 0x84FF;
    else if (strcmp(s, "COMPRESSED_RGBA_S3TC_DXT5_EXT") == 0) v = 0x83F3;
    else if (strcmp(s, "LOWER_LEFT_EXT") == 0) v = 0x8CA1;
    else if (strcmp(s, "UPPER_LEFT_EXT") == 0) v = 0x8CA2;
    else if (strcmp(s, "VERTEX_ARRAY_BINDING_OES") == 0) v = 0x85B5;
    free((void*)s);
    return v;
}

int32_t gl_getContextAttributes(GlContext ctx, int32_t* out, size_t out_len) {
    if (!gl_backend_active_real()) return gl_stub_getContextAttributes(ctx, out, out_len);
    static const int32_t attrs[8] = { 1, 1, 1, 0, 1, 0, 0, 0 };
    // alpha, depth, stencil, antialias(no MSAA on llvmpipe), premultipliedAlpha,
    // preserveDrawingBuffer, failIfMajorPerformanceCaveat, desynchronized
    size_t n = out_len < 8 ? out_len : 8;
    if (out) for (size_t i = 0; i < n; i++) out[i] = attrs[i];
    return (int32_t)n;
}

int32_t gl_makeXRCompatible(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_makeXRCompatible(ctx);
    return 0;
}

// ---- object creation / deletion ----
// glCreateBuffer/glCreateFramebuffer/... (direct state access) exist only in
// desktop GL 4.5; GLES 3.x and desktop GL 3.3 have glGen*/glDelete* only.
// WebGL2 has no DSA either, so always use glGen*/glDelete*.
uint64_t gl_createBuffer(GlContext ctx) {
    if (!gl_backend_active_real()) return (uint64_t)gl_stub_createBuffer(ctx);
    GLuint id = 0;
    if (gl_api.glGenBuffers) gl_api.glGenBuffers(1, &id);
    return (uint64_t)id;
}

uint64_t gl_createFramebuffer(GlContext ctx) {
    if (!gl_backend_active_real()) return (uint64_t)gl_stub_createFramebuffer(ctx);
    GLuint id = 0;
    if (gl_api.glGenFramebuffers) gl_api.glGenFramebuffers(1, &id);
    return (uint64_t)id;
}

uint64_t gl_createRenderbuffer(GlContext ctx) {
    if (!gl_backend_active_real()) return (uint64_t)gl_stub_createRenderbuffer(ctx);
    GLuint id = 0;
    if (gl_api.glGenRenderbuffers) gl_api.glGenRenderbuffers(1, &id);
    return (uint64_t)id;
}

uint64_t gl_createTexture(GlContext ctx) {
    if (!gl_backend_active_real()) return (uint64_t)gl_stub_createTexture(ctx);
    GLuint id = 0;
    if (gl_api.glGenTextures) gl_api.glGenTextures(1, &id);
    return (uint64_t)id;
}

uint64_t gl_createVertexArray(GlContext ctx) {
    if (!gl_backend_active_real()) return (uint64_t)gl_stub_createVertexArray(ctx);
    GLuint id = 0;
    if (gl_api.glGenVertexArrays) gl_api.glGenVertexArrays(1, &id);
    return (uint64_t)id;
}

void gl_deleteBuffer(GlContext ctx, uint64_t buffer) {
    if (!gl_backend_active_real()) { gl_stub_deleteBuffer(ctx, buffer); return; }
    if (!buffer) return;
    GLuint id = (GLuint)buffer;
    if (gl_api.glDeleteBuffers) gl_api.glDeleteBuffers(1, &id);
}

void gl_deleteFramebuffer(GlContext ctx, uint64_t framebuffer) {
    if (!gl_backend_active_real()) { gl_stub_deleteFramebuffer(ctx, framebuffer); return; }
    if (!framebuffer) return;
    GLuint id = (GLuint)framebuffer;
    if (gl_api.glDeleteFramebuffers) gl_api.glDeleteFramebuffers(1, &id);
}

void gl_deleteRenderbuffer(GlContext ctx, uint64_t renderbuffer) {
    if (!gl_backend_active_real()) { gl_stub_deleteRenderbuffer(ctx, renderbuffer); return; }
    if (!renderbuffer) return;
    GLuint id = (GLuint)renderbuffer;
    if (gl_api.glDeleteRenderbuffers) gl_api.glDeleteRenderbuffers(1, &id);
}

void gl_deleteTexture(GlContext ctx, uint64_t texture) {
    if (!gl_backend_active_real()) { gl_stub_deleteTexture(ctx, texture); return; }
    if (!texture) return;
    GLuint id = (GLuint)texture;
    if (gl_api.glDeleteTextures) gl_api.glDeleteTextures(1, &id);
}

void gl_deleteVertexArray(GlContext ctx, uint64_t array) {
    if (!gl_backend_active_real()) { gl_stub_deleteVertexArray(ctx, array); return; }
    if (!array) return;
    GLuint id = (GLuint)array;
    if (gl_api.glDeleteVertexArrays) gl_api.glDeleteVertexArrays(1, &id);
}

// ---- queries / sync ----

uint64_t gl_createQuery(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_createQuery(ctx);
    if (!gl_api.glGenQueries) return 0;
    GLuint q = 0;
    gl_api.glGenQueries(1, &q);
    return (uint64_t)q;
}

int64_t gl_getQueryParameter(GlContext ctx, uint64_t query, int32_t pname) {
    if (!gl_backend_active_real()) return gl_stub_getQueryParameter(ctx, query, pname);
    if (!query) return 0;
    GLuint u = 0;
    if (gl_api.glGetQueryObjectuiv) {
        gl_api.glGetQueryObjectuiv((GLuint)query, (GLenum)pname, &u);
        return (int64_t)u;
    }
    // glGetQueryObjectiv is desktop GL only (Mesa's GLES stub raises 0x502).
    if (!gl_backend_is_gles && gl_api.glGetQueryObjectiv) {
        GLint i = 0;
        gl_api.glGetQueryObjectiv((GLuint)query, (GLenum)pname, &i);
        return (int64_t)i;
    }
    return 0;
}

#define GL_SYNC_MAX 64
static void* gl_sync_table[GL_SYNC_MAX];

uint64_t gl_fenceSync(GlContext ctx, int32_t condition, int32_t flags) {
    if (!gl_backend_active_real()) return gl_stub_fenceSync(ctx, condition, flags);
    if (!gl_api.glFenceSync) return 0;
    void* s = gl_api.glFenceSync((GLenum)condition, (GLbitfield)flags);
    if (!s) return 0;
    for (int i = 0; i < GL_SYNC_MAX; i++) {
        if (!gl_sync_table[i]) { gl_sync_table[i] = s; return (uint64_t)(i + 1); }
    }
    gl_api.glDeleteSync(s);
    return 0;
}

int32_t gl_clientWaitSync(GlContext ctx, uint64_t sync, int32_t flags, int64_t timeout) {
    if (!gl_backend_active_real()) return gl_stub_clientWaitSync(ctx, sync, flags, timeout);
    if (!gl_api.glClientWaitSync || sync == 0 || sync > GL_SYNC_MAX) return 0x911A; // GL_ALREADY_SIGNALED
    void* s = gl_sync_table[sync - 1];
    if (!s) return 0x911A;
    return (int32_t)gl_api.glClientWaitSync(s, (GLbitfield)flags, timeout > 0 ? (uint64_t)timeout : 0u);
}

void gl_deleteSync(GlContext ctx, uint64_t sync) {
    if (!gl_backend_active_real()) { gl_stub_deleteSync(ctx, sync); return; }
    if (sync == 0 || sync > GL_SYNC_MAX) return;
    void* s = gl_sync_table[sync - 1];
    if (s && gl_api.glDeleteSync) gl_api.glDeleteSync(s);
    gl_sync_table[sync - 1] = NULL;
}

// ---- buffers / textures with pointer+offset variants ----

void gl_bufferData(GlContext ctx, int32_t target, uint8_t* data, size_t data_len, int32_t usage) {
    if (!gl_backend_active_real()) { gl_stub_bufferData(ctx, target, data, data_len, usage); return; }
    if (!gl_api.glBufferData) return;
    gl_api.glBufferData((GLenum)target, (GLsizeiptr)data_len, data_len > 0 ? (const void*)data : NULL, (GLenum)usage);
}

void gl_bufferSubData(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len) {
    if (!gl_backend_active_real()) { gl_stub_bufferSubData(ctx, target, dst_byte_offset, src_data, src_data_len); return; }
    if (!gl_api.glBufferSubData) return;
    gl_api.glBufferSubData((GLenum)target, (GLintptr)dst_byte_offset, (GLsizeiptr)src_data_len, (const void*)src_data);
}

void gl_bufferSubDataRange(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len, int64_t src_offset, int64_t length) {
    if (!gl_backend_active_real()) { gl_stub_bufferSubDataRange(ctx, target, dst_byte_offset, src_data, src_data_len, src_offset, length); return; }
    if (!gl_api.glBufferSubData) return;
    size_t off = src_offset > 0 ? (size_t)src_offset : 0;
    size_t len = length > 0 ? (size_t)length : (src_data_len > off ? src_data_len - off : 0);
    if (off > src_data_len) return;
    if (off + len > src_data_len) len = src_data_len - off;
    gl_api.glBufferSubData((GLenum)target, (GLintptr)dst_byte_offset, (GLsizeiptr)len, src_data ? (const void*)(src_data + off) : NULL);
}

void gl_texImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {
    if (!gl_backend_active_real()) { gl_stub_texImage2D(ctx, target, level, internalformat, width, height, border, format, kind, pixels, pixels_len); return; }
    if (!gl_api.glTexImage2D) return;
    gl_api.glTexImage2D((GLenum)target, (GLint)level, (GLint)internalformat, (GLsizei)width, (GLsizei)height, (GLint)border, (GLenum)format, (GLenum)kind, (pixels && pixels_len > 0) ? (const void*)pixels : NULL);
}

void gl_texImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {
    if (!gl_backend_active_real()) { gl_stub_texImage3D(ctx, target, level, internalformat, width, height, depth, border, format, kind, pixels, pixels_len); return; }
    if (!gl_api.glTexImage3D) return;
    gl_api.glTexImage3D((GLenum)target, (GLint)level, (GLint)internalformat, (GLsizei)width, (GLsizei)height, (GLsizei)depth, (GLint)border, (GLenum)format, (GLenum)kind, (pixels && pixels_len > 0) ? (const void*)pixels : NULL);
}

static const uint8_t* gl_upload_ptr(uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length, size_t* out_len) {
    size_t off = src_offset > 0 ? (size_t)src_offset : 0;
    if (off > data_len) { *out_len = 0; return NULL; }
    size_t len = src_length > 0 ? (size_t)src_length : data_len - off;
    if (off + len > data_len) len = data_len - off;
    *out_len = len;
    return data ? data + off : NULL;
}

void gl_compressedTexImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {
    if (!gl_backend_active_real()) { gl_stub_compressedTexImage2D(ctx, target, level, internalformat, width, height, border, data, data_len, src_offset, src_length); return; }
    if (!gl_api.glCompressedTexImage2D) return;
    size_t len = 0;
    const uint8_t* p = gl_upload_ptr(data, data_len, src_offset, src_length, &len);
    gl_api.glCompressedTexImage2D((GLenum)target, (GLint)level, (GLenum)internalformat, (GLsizei)width, (GLsizei)height, (GLint)border, (GLsizei)len, (const void*)p);
}

void gl_compressedTexImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {
    if (!gl_backend_active_real()) { gl_stub_compressedTexImage3D(ctx, target, level, internalformat, width, height, depth, border, data, data_len, src_offset, src_length); return; }
    if (!gl_api.glCompressedTexImage3D) return;
    size_t len = 0;
    const uint8_t* p = gl_upload_ptr(data, data_len, src_offset, src_length, &len);
    gl_api.glCompressedTexImage3D((GLenum)target, (GLint)level, (GLenum)internalformat, (GLsizei)width, (GLsizei)height, (GLsizei)depth, (GLint)border, (GLsizei)len, (const void*)p);
}

void gl_compressedTexSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {
    if (!gl_backend_active_real()) { gl_stub_compressedTexSubImage2D(ctx, target, level, xoffset, yoffset, width, height, format, data, data_len, src_offset, src_length); return; }
    if (!gl_api.glCompressedTexSubImage2D) return;
    size_t len = 0;
    const uint8_t* p = gl_upload_ptr(data, data_len, src_offset, src_length, &len);
    gl_api.glCompressedTexSubImage2D((GLenum)target, (GLint)level, (GLint)xoffset, (GLint)yoffset, (GLsizei)width, (GLsizei)height, (GLenum)format, (GLsizei)len, (const void*)p);
}

void gl_compressedTexSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {
    if (!gl_backend_active_real()) { gl_stub_compressedTexSubImage3D(ctx, target, level, xoffset, yoffset, zoffset, width, height, depth, format, data, data_len, src_offset, src_length); return; }
    if (!gl_api.glCompressedTexSubImage3D) return;
    size_t len = 0;
    const uint8_t* p = gl_upload_ptr(data, data_len, src_offset, src_length, &len);
    gl_api.glCompressedTexSubImage3D((GLenum)target, (GLint)level, (GLint)xoffset, (GLint)yoffset, (GLint)zoffset, (GLsizei)width, (GLsizei)height, (GLsizei)depth, (GLenum)format, (GLsizei)len, (const void*)p);
}

// DOM-element texture sources do not exist in a headless process.
void gl_texImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t format, int32_t kind, uint64_t source) {
    if (!gl_backend_active_real()) { gl_stub_texImage2DSource(ctx, target, level, internalformat, format, kind, source); return; }
}

void gl_texSubImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t format, int32_t kind, uint64_t source) {
    if (!gl_backend_active_real()) { gl_stub_texSubImage2DSource(ctx, target, level, xoffset, yoffset, format, kind, source); return; }
}

void gl_texElementSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t x, int32_t y, uint64_t image, int32_t width, int32_t height) {
    if (!gl_backend_active_real()) { gl_stub_texElementSubImage2D(ctx, target, level, x, y, image, width, height); return; }
}

// ---- framebuffer / draw helpers ----

void gl_drawBuffers(GlContext ctx, int32_t* buffers, size_t buffers_len) {
    if (!gl_backend_active_real()) { gl_stub_drawBuffers(ctx, buffers, buffers_len); return; }
    if (gl_api.glDrawBuffers) gl_api.glDrawBuffers((GLsizei)buffers_len, (const GLenum*)buffers);
}

void gl_invalidateFramebuffer(GlContext ctx, int32_t target, int32_t* attachments, size_t attachments_len) {
    if (!gl_backend_active_real()) { gl_stub_invalidateFramebuffer(ctx, target, attachments, attachments_len); return; }
    if (gl_api.glInvalidateFramebuffer) gl_api.glInvalidateFramebuffer((GLenum)target, (GLsizei)attachments_len, (const GLenum*)attachments);
}

// glGetBufferSubData is desktop GL only: on GLES Mesa's eglGetProcAddress stub
// raises GL_INVALID_OPERATION. GLES3 has glMapBufferRange, so map/copy/unmap.
#define GL_MAP_READ_BIT_ 0x0001
void gl_getBufferSubData(GlContext ctx, int32_t target, int64_t src_byte_offset, uint8_t* dst_data, size_t dst_data_len) {
    if (!gl_backend_active_real()) { gl_stub_getBufferSubData(ctx, target, src_byte_offset, dst_data, dst_data_len); return; }
    if (!gl_backend_is_gles && gl_api.glGetBufferSubData) {
        gl_api.glGetBufferSubData((GLenum)target, (GLintptr)src_byte_offset, (GLsizeiptr)dst_data_len, (void*)dst_data);
        return;
    }
    if (gl_api.glMapBufferRange && gl_api.glUnmapBuffer && dst_data) {
        void* p = gl_api.glMapBufferRange((GLenum)target, (GLintptr)src_byte_offset, (GLsizeiptr)dst_data_len, GL_MAP_READ_BIT_);
        if (p) {
            memcpy((void*)dst_data, p, dst_data_len);
            gl_api.glUnmapBuffer((GLenum)target);
        }
        return;
    }
    if (gl_api.glGetBufferSubData) gl_api.glGetBufferSubData((GLenum)target, (GLintptr)src_byte_offset, (GLsizeiptr)dst_data_len, (void*)dst_data);
}

void gl_multiDrawArraysWEBGL(GlContext ctx, uint64_t ext, int32_t mode, int32_t* firsts, size_t firsts_len, int32_t firsts_offset, int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t drawcount) {
    (void)ext;
    if (!gl_backend_active_real()) { gl_stub_multiDrawArraysWEBGL(ctx, ext, mode, firsts, firsts_len, firsts_offset, counts, counts_len, counts_offset, drawcount); return; }
    if (!gl_api.glMultiDrawArrays || drawcount <= 0) return;
    if (firsts_offset < 0 || counts_offset < 0) return;
    gl_api.glMultiDrawArrays((GLenum)mode, (const GLint*)firsts + firsts_offset, (const GLsizei*)counts + counts_offset, (GLsizei)drawcount);
}

void gl_multiDrawElementsWEBGL(GlContext ctx, uint64_t ext, int32_t mode, int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t kind, int32_t* offsets, size_t offsets_len, int32_t offsets_offset, int32_t drawcount) {
    (void)ext;
    if (!gl_backend_active_real()) { gl_stub_multiDrawElementsWEBGL(ctx, ext, mode, counts, counts_len, counts_offset, kind, offsets, offsets_len, offsets_offset, drawcount); return; }
    if (!gl_api.glMultiDrawElements || drawcount <= 0) return;
    if (counts_offset < 0 || offsets_offset < 0) return;
    const void* ptrs[64];
    int32_t n = drawcount < 64 ? drawcount : 64;
    for (int32_t i = 0; i < n; i++) ptrs[i] = (const void*)(intptr_t)offsets[offsets_offset + i];
    gl_api.glMultiDrawElements((GLenum)mode, (const GLsizei*)counts + counts_offset, (GLenum)kind, ptrs, (GLsizei)n);
}

// glClipControl is desktop GL 4.5; on GLES it comes from EXT_clip_control
// (glClipControlEXT). Mesa exports both names as the same function when the
// extension is present; prefer the EXT entry point on GLES.
void gl_clipControlEXT(GlContext ctx, uint64_t ext, int32_t origin, int32_t depth) {
    (void)ext;
    if (!gl_backend_active_real()) { gl_stub_clipControlEXT(ctx, ext, origin, depth); return; }
    if (gl_backend_is_gles) {
        if (gl_api.glClipControlEXT) { gl_api.glClipControlEXT((GLenum)origin, (GLenum)depth); return; }
        if (gl_api.glClipControl) gl_api.glClipControl((GLenum)origin, (GLenum)depth);
        return;
    }
    if (gl_api.glClipControl) { gl_api.glClipControl((GLenum)origin, (GLenum)depth); return; }
    if (gl_api.glClipControlEXT) gl_api.glClipControlEXT((GLenum)origin, (GLenum)depth);
}

void gl_framebufferTexture2DMultisampleEXT(GlContext ctx, uint64_t ext, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level, int32_t samples) {
    (void)ext;
    if (!gl_backend_active_real()) { gl_stub_framebufferTexture2DMultisampleEXT(ctx, ext, target, attachment, textarget, texture, level, samples); return; }
    if (gl_backend_is_gles) {
        // GLES3: EXT_multisampled_render_to_texture name; desktop glFramebufferTexture2DMultisample does not exist.
        if (gl_api.glFramebufferTexture2DMultisampleEXT) {
            gl_api.glFramebufferTexture2DMultisampleEXT((GLenum)target, (GLenum)attachment, (GLenum)textarget, (GLuint)texture, (GLint)level, (GLsizei)samples);
            return;
        }
        if (gl_api.glFramebufferTexture2D) {
            gl_api.glFramebufferTexture2D((GLenum)target, (GLenum)attachment, (GLenum)textarget, (GLuint)texture, (GLint)level);
        }
        return;
    }
    if (gl_api.glFramebufferTexture2DMultisample) {
        gl_api.glFramebufferTexture2DMultisample((GLenum)target, (GLenum)attachment, (GLenum)textarget, (GLuint)texture, (GLint)level, (GLsizei)samples);
    } else if (gl_api.glFramebufferTexture2D) {
        gl_api.glFramebufferTexture2D((GLenum)target, (GLenum)attachment, (GLenum)textarget, (GLuint)texture, (GLint)level);
    }
}

void gl_renderbufferStorageMultisampleEXT(GlContext ctx, uint64_t ext, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {
    (void)ext;
    if (!gl_backend_active_real()) { gl_stub_renderbufferStorageMultisampleEXT(ctx, ext, target, samples, internalformat, width, height); return; }
    if (gl_api.glRenderbufferStorageMultisample) {
        gl_api.glRenderbufferStorageMultisample((GLenum)target, (GLsizei)samples, (GLenum)internalformat, (GLsizei)width, (GLsizei)height);
    } else if (gl_api.glRenderbufferStorage) {
        gl_api.glRenderbufferStorage((GLenum)target, (GLenum)internalformat, (GLsizei)width, (GLsizei)height);
    }
}

// ---- stub-only helpers / WebGL overloads without a same-named GL entry point ----

int64_t gl_getProgramParameter(GlContext ctx, uint64_t program, int32_t pname) {
    if (!gl_backend_active_real()) return gl_stub_getProgramParameter(ctx, program, pname);
    if (!gl_api.glGetProgramiv) return 0;
    GLint v = 0;
    gl_api.glGetProgramiv((GLuint)program, (GLenum)pname, &v);
    return (int64_t)v;
}

int64_t gl_getShaderParameter(GlContext ctx, uint64_t shader, int32_t pname) {
    if (!gl_backend_active_real()) return gl_stub_getShaderParameter(ctx, shader, pname);
    if (!gl_api.glGetShaderiv) return 0;
    GLint v = 0;
    gl_api.glGetShaderiv((GLuint)shader, (GLenum)pname, &v);
    return (int64_t)v;
}

// No DOM canvas in a headless process: canvas handle and size are 0.
uint64_t gl_canvas(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_canvas(ctx);
    return 0;
}

int32_t gl_canvasWidth(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_canvasWidth(ctx);
    return 0;
}

int32_t gl_canvasHeight(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_canvasHeight(ctx);
    return 0;
}

int32_t gl_isContextLost(GlContext ctx) {
    if (!gl_backend_active_real()) return gl_stub_isContextLost(ctx);
    return 0;
}

void gl_bufferDataSize(GlContext ctx, int32_t target, int64_t size, int32_t usage) {
    if (!gl_backend_active_real()) { gl_stub_bufferDataSize(ctx, target, size, usage); return; }
    if (gl_api.glBufferData) gl_api.glBufferData((GLenum)target, (GLsizeiptr)size, NULL, (GLenum)usage);
}

// ---- uniform arrays: WebGL passes the whole typed array, GL wants a count ----

static GLint gl_uloc(uint64_t location) { return (GLint)(int32_t)(location - 1u); }

void gl_uniform1fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform1fv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform1fv) gl_api.glUniform1fv(gl_uloc(location), (GLsizei)v_len, (const GLfloat*)v);
}
void gl_uniform1iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform1iv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform1iv) gl_api.glUniform1iv(gl_uloc(location), (GLsizei)v_len, (const GLint*)v);
}
void gl_uniform1uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform1uiv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform1uiv) gl_api.glUniform1uiv(gl_uloc(location), (GLsizei)v_len, (const GLuint*)v);
}
void gl_uniform2fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform2fv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform2fv) gl_api.glUniform2fv(gl_uloc(location), (GLsizei)(v_len / 2u), (const GLfloat*)v);
}
void gl_uniform2iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform2iv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform2iv) gl_api.glUniform2iv(gl_uloc(location), (GLsizei)(v_len / 2u), (const GLint*)v);
}
void gl_uniform2uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform2uiv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform2uiv) gl_api.glUniform2uiv(gl_uloc(location), (GLsizei)(v_len / 2u), (const GLuint*)v);
}
void gl_uniform3fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform3fv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform3fv) gl_api.glUniform3fv(gl_uloc(location), (GLsizei)(v_len / 3u), (const GLfloat*)v);
}
void gl_uniform3iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform3iv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform3iv) gl_api.glUniform3iv(gl_uloc(location), (GLsizei)(v_len / 3u), (const GLint*)v);
}
void gl_uniform3uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform3uiv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform3uiv) gl_api.glUniform3uiv(gl_uloc(location), (GLsizei)(v_len / 3u), (const GLuint*)v);
}
void gl_uniform4fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform4fv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform4fv) gl_api.glUniform4fv(gl_uloc(location), (GLsizei)(v_len / 4u), (const GLfloat*)v);
}
void gl_uniform4iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform4iv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform4iv) gl_api.glUniform4iv(gl_uloc(location), (GLsizei)(v_len / 4u), (const GLint*)v);
}
void gl_uniform4uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    if (!gl_backend_active_real()) { gl_stub_uniform4uiv(ctx, location, v, v_len); return; }
    if (gl_api.glUniform4uiv) gl_api.glUniform4uiv(gl_uloc(location), (GLsizei)(v_len / 4u), (const GLuint*)v);
}
void gl_uniformMatrix2fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    if (!gl_backend_active_real()) { gl_stub_uniformMatrix2fv(ctx, location, transpose, value, value_len); return; }
    if (gl_api.glUniformMatrix2fv) gl_api.glUniformMatrix2fv(gl_uloc(location), (GLsizei)(value_len / 4u), (GLboolean)transpose, (const GLfloat*)value);
}
void gl_uniformMatrix3fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    if (!gl_backend_active_real()) { gl_stub_uniformMatrix3fv(ctx, location, transpose, value, value_len); return; }
    if (gl_api.glUniformMatrix3fv) gl_api.glUniformMatrix3fv(gl_uloc(location), (GLsizei)(value_len / 9u), (GLboolean)transpose, (const GLfloat*)value);
}
void gl_uniformMatrix4fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    if (!gl_backend_active_real()) { gl_stub_uniformMatrix4fv(ctx, location, transpose, value, value_len); return; }
    if (gl_api.glUniformMatrix4fv) gl_api.glUniformMatrix4fv(gl_uloc(location), (GLsizei)(value_len / 16u), (GLboolean)transpose, (const GLfloat*)value);
}
