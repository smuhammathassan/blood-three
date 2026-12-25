// Auto-generated C stub for the three.gl.Gl extern service (native test linking).
// Returns zeros; the real implementations are the JS/Wasm glue (docs/renderer-webgl.md).
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

// ---- recording facility for tests (all symbols match the gl_* ffi pattern) ----
// Event kinds: 1 bindFramebuffer, 2 bindTexture, 3 clear, 4 viewport,
// 5 drawArrays, 6 drawElements, 7 drawArraysInstanced, 8 drawElementsInstanced,
// 9 framebufferTexture2D, 10 drawBuffers, 11 useProgram, 12 clearDepth,
// 13 shaderSource (a = source len, d = offset into source buffer, obj = shader),
// 14 compileShader (obj = shader), 15 enableVertexAttribArray (a = index),
// 16 vertexAttribPointer (a = index, b = size, c = type, d = offset),
// 17 clearColor (a/b/c = float bits r/g/b, d = alpha float bits),
// 18 vertexAttribDivisor (a = index, b = divisor),
// 19 bindVertexArray (obj = array),
// 20 bufferData (a = byte len, b = target, obj = bound buffer),
// 21 copyTexSubImage2D, 22 blitFramebuffer,
// 23 texSubImage2D (a = target, b = level, c = xoffset, d = yoffset,
//    obj = (width<<48)|(height<<32)|(format<<16)|type; data len/hash in accessors),
// 24 compressedTexSubImage2D (same layout; data len/hash in accessors).
typedef struct { int32_t kind; int32_t a, b, c; int64_t d; uint64_t obj; } GlRecEvent;
#define GL_REC_MAX 8192
#define GL_REC_SRC_MAX 4194304
static GlRecEvent gl_rec_events[GL_REC_MAX];
static int32_t gl_rec_len = 0;
static char gl_rec_source_buf[GL_REC_SRC_MAX];
static int32_t gl_rec_source_used = 0;
static int32_t gl_rec_source_event_count = 0;
static uint64_t gl_rec_next_fbo = 1;
static uint64_t gl_rec_next_rbo = 1;
static uint64_t gl_rec_next_tex = 1;
static uint64_t gl_rec_next_buf = 1;
static uint64_t gl_rec_next_vao = 1;
static uint64_t gl_rec_bound_array_buffer = 0;
static uint64_t gl_rec_bound_element_buffer = 0;
static int32_t gl_rec_armed = 0;
static int32_t gl_num_shaders = 0;
static int32_t gl_num_programs = 0;
static void gl_rec_reset_values(void);

static void gl_rec_push(int32_t kind, int32_t a, int32_t b, int32_t c, int64_t d, uint64_t obj) {
    if (gl_rec_len < GL_REC_MAX) {
        GlRecEvent* e = &gl_rec_events[gl_rec_len++];
        e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d; e->obj = obj;
    }
}
// gl_rec_reset clears the event log, the shader source buffer and recorded uniform
// values, but keeps the program/shader reflection tables: cached programs (not
// re-created after the reset) keep valid handles and uniform locations, so their
// uniform uploads are still recorded. Handles stay monotonic across resets.
void gl_rec_reset(void) { gl_rec_len = 0; gl_rec_armed = 1; gl_rec_next_fbo = 1; gl_rec_next_rbo = 1; gl_rec_next_tex = 1; gl_rec_next_buf = 1; gl_rec_next_vao = 1; gl_rec_bound_array_buffer = 0; gl_rec_bound_element_buffer = 0; gl_rec_source_used = 0; gl_rec_source_event_count = 0; gl_rec_reset_values(); }
int32_t gl_rec_count(void) { return gl_rec_len; }
int32_t gl_rec_kind(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].kind : 0; }
int32_t gl_rec_a(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].a : 0; }
int32_t gl_rec_b(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].b : 0; }
int32_t gl_rec_c(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].c : 0; }
int64_t gl_rec_d(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].d : 0; }
uint64_t gl_rec_obj(int32_t i) { return (i >= 0 && i < gl_rec_len) ? gl_rec_events[i].obj : 0; }
int32_t gl_rec_source_events(void) { return gl_rec_source_event_count; }
int32_t gl_rec_source_len(int32_t i) {
    if (i < 0 || i >= gl_rec_len || gl_rec_events[i].kind != 13) return 0;
    return gl_rec_events[i].a;
}
static int32_t gl_rec_mem_contains(const char* hay, int32_t hay_len, const uint8_t* needle, int32_t needle_len) {
    if (needle_len <= 0) return 1;
    if (needle_len > hay_len) return 0;
    for (int32_t i = 0; i + needle_len <= hay_len; i++) {
        int32_t ok = 1;
        for (int32_t j = 0; j < needle_len; j++) {
            if (hay[i + j] != (const char)needle[j]) { ok = 0; break; }
        }
        if (ok) return 1;
    }
    return 0;
}
int32_t gl_rec_source_contains(int32_t i, const uint8_t* needle, size_t needle_len) {
    if (i < 0 || i >= gl_rec_len || gl_rec_events[i].kind != 13) return 0;
    int64_t off = gl_rec_events[i].d;
    int32_t len = gl_rec_events[i].a;
    if (off < 0 || off + len > GL_REC_SRC_MAX) return 0;
    return gl_rec_mem_contains(gl_rec_source_buf + off, len, needle, (int32_t)needle_len);
}
int32_t gl_rec_any_source_contains(const uint8_t* needle, size_t needle_len) {
    for (int32_t i = 0; i < gl_rec_len; i++) {
        if (gl_rec_events[i].kind == 13) {
            if (gl_rec_source_contains(i, needle, needle_len)) return 1;
        }
    }
    return 0;
}

// ---- synthetic shader reflection / uniform value tracking (armed only) ----
#define GL_MAX_PROGRAMS 256
#define GL_MAX_SHADERS 512
#define GL_MAX_ATTRIBS 32
#define GL_MAX_UNIFORMS 512
#define GL_MAX_STRUCTS 32
#define GL_MAX_FIELDS 16
#define GL_MAX_MACROS 256
#define GL_NAME_MAX 128
#define GL_MAX_UNI_VALUES 1024

typedef struct { char name[GL_NAME_MAX]; int32_t type; int32_t size; } GlAttribRec;
typedef struct { char name[GL_NAME_MAX]; int32_t type; int32_t size; uint64_t loc; } GlUniformRec;
typedef struct { int32_t kind; int32_t src_off; int32_t src_len; } GlShaderRec;
typedef struct {
    uint64_t handle;
    int32_t nAttribs, nUniforms;
    GlAttribRec attribs[GL_MAX_ATTRIBS];
    GlUniformRec uniforms[GL_MAX_UNIFORMS];
    uint64_t vert, frag;
} GlProgramRec;

static GlShaderRec gl_shaders[GL_MAX_SHADERS];
static GlProgramRec gl_programs[GL_MAX_PROGRAMS];
static double gl_rec_last_clear[4] = { -1.0, -1.0, -1.0, -1.0 };
static int32_t gl_rec_upload_len_v = 0;
static int32_t gl_rec_upload_hash_v = 0;

typedef struct { char name[GL_NAME_MAX]; int32_t count; double vals[16]; } GlUniformValue;
static GlUniformValue gl_uniform_values[GL_MAX_UNI_VALUES];
static int32_t gl_num_uniform_values = 0;

static void gl_rec_reset_values(void) {
    gl_rec_last_clear[0] = gl_rec_last_clear[1] = gl_rec_last_clear[2] = gl_rec_last_clear[3] = -1.0;
    gl_rec_upload_len_v = 0;
    gl_rec_upload_hash_v = 0;
    gl_num_uniform_values = 0;
}
double gl_rec_clear_color(int32_t i) { return (i >= 0 && i < 4) ? gl_rec_last_clear[i] : -1.0; }
int32_t gl_rec_last_upload_len(void) { return gl_rec_upload_len_v; }
int32_t gl_rec_last_upload_hash(void) { return gl_rec_upload_hash_v; }
static void gl_rec_note_upload(const uint8_t* data, int32_t len) {
    int32_t h = 0;
    for (int32_t i = 0; i < len; i++) h = (h * 31 + (int32_t)data[i]) & 0x7fffffff;
    gl_rec_upload_len_v = len;
    gl_rec_upload_hash_v = h;
}
double gl_rec_uniform_value(uint8_t* name, size_t name_len, int32_t index) {
    char nm[GL_NAME_MAX];
    size_t n = name_len < GL_NAME_MAX - 1 ? name_len : GL_NAME_MAX - 1;
    memcpy(nm, name, n); nm[n] = 0;
    if (index < 0 || index >= 16) return -1.0;
    for (int i = 0; i < gl_num_uniform_values; i++) {
        if (strcmp(gl_uniform_values[i].name, nm) == 0) {
            if (index < gl_uniform_values[i].count) return gl_uniform_values[i].vals[index];
            return -1.0;
        }
    }
    return -1.0;
}

static GlShaderRec* gl_find_shader(uint64_t h) {
    for (int i = 0; i < gl_num_shaders; i++) if ((uint64_t)(0x9000 + i) == h) return &gl_shaders[i];
    return NULL;
}
static GlProgramRec* gl_find_program(uint64_t h) {
    for (int i = 0; i < gl_num_programs; i++) if (gl_programs[i].handle == h) return &gl_programs[i];
    return NULL;
}

typedef struct { char name[64]; char val[64]; } GlMacro;
static GlMacro gl_macros[GL_MAX_MACROS];
static int32_t gl_num_macros = 0;
typedef struct { char name[64]; int32_t nfields; char ftype[GL_MAX_FIELDS][24]; char fname[GL_MAX_FIELDS][64]; } GlStructDef;
static GlStructDef gl_structs[GL_MAX_STRUCTS];
static int32_t gl_num_structs = 0;
typedef struct { int32_t parent; int32_t active; int32_t taken; } GlCond;
static GlCond gl_conds[64];
static int32_t gl_num_conds = 0;

static const char* gl_macro_get(const char* name) {
    for (int i = 0; i < gl_num_macros; i++) if (strcmp(gl_macros[i].name, name) == 0) return gl_macros[i].val;
    return NULL;
}
static void gl_macro_set(const char* name, const char* val) {
    for (int i = 0; i < gl_num_macros; i++) if (strcmp(gl_macros[i].name, name) == 0) {
        strncpy(gl_macros[i].val, val, 63); gl_macros[i].val[63] = 0; return;
    }
    if (gl_num_macros < GL_MAX_MACROS) {
        strncpy(gl_macros[gl_num_macros].name, name, 63); gl_macros[gl_num_macros].name[63] = 0;
        strncpy(gl_macros[gl_num_macros].val, val, 63); gl_macros[gl_num_macros].val[63] = 0;
        gl_num_macros++;
    }
}
static void gl_macro_undef(const char* name) {
    for (int i = 0; i < gl_num_macros; i++) if (strcmp(gl_macros[i].name, name) == 0) {
        gl_macros[i] = gl_macros[gl_num_macros - 1]; gl_num_macros--; return;
    }
}
static int gl_struct_index(const char* name) {
    for (int i = 0; i < gl_num_structs; i++) if (strcmp(gl_structs[i].name, name) == 0) return i;
    return -1;
}

static void gl_ex_ws(const char** pp) { while (**pp == ' ' || **pp == '\t' || **pp == '\r') (*pp)++; }
static int gl_expr_or(const char** pp);
static int gl_ex_primary(const char** pp) {
    gl_ex_ws(pp);
    if (**pp == '(') { (*pp)++; int v = gl_expr_or(pp); gl_ex_ws(pp); if (**pp == ')') (*pp)++; return v; }
    if (**pp == '!') { (*pp)++; return !gl_ex_primary(pp); }
    if (**pp == '-') { (*pp)++; return -gl_ex_primary(pp); }
    if (strncmp(*pp, "defined", 7) == 0 && !(isalnum((unsigned char)(*pp)[7]) || (*pp)[7] == '_')) {
        *pp += 7; gl_ex_ws(pp);
        int paren = 0; if (**pp == '(') { paren = 1; (*pp)++; }
        gl_ex_ws(pp);
        char name[64]; int n = 0;
        while (isalnum((unsigned char)**pp) || **pp == '_') { if (n < 63) name[n++] = **pp; (*pp)++; }
        name[n] = 0;
        if (paren) { gl_ex_ws(pp); if (**pp == ')') (*pp)++; }
        return gl_macro_get(name) != NULL;
    }
    if (isdigit((unsigned char)**pp)) {
        int v = 0;
        while (isdigit((unsigned char)**pp)) { v = v * 10 + (**pp - '0'); (*pp)++; }
        return v;
    }
    if (isalpha((unsigned char)**pp) || **pp == '_') {
        char name[64]; int n = 0;
        while (isalnum((unsigned char)**pp) || **pp == '_') { if (n < 63) name[n++] = **pp; (*pp)++; }
        name[n] = 0;
        const char* v = gl_macro_get(name);
        if (!v) return 0;
        if (v[0] == 0) return 1;
        const char* q = v;
        return gl_ex_primary(&q);
    }
    return 0;
}
static int gl_ex_mul(const char** pp) {
    int v = gl_ex_primary(pp);
    for (;;) {
        gl_ex_ws(pp);
        if (**pp == '*') { (*pp)++; v *= gl_ex_primary(pp); }
        else if (**pp == '/') { (*pp)++; int d = gl_ex_primary(pp); v = d ? v / d : 0; }
        else break;
    }
    return v;
}
static int gl_ex_add(const char** pp) {
    int v = gl_ex_mul(pp);
    for (;;) {
        gl_ex_ws(pp);
        if (**pp == '+') { (*pp)++; v += gl_ex_mul(pp); }
        else if (**pp == '-') { (*pp)++; v -= gl_ex_mul(pp); }
        else break;
    }
    return v;
}
static int gl_ex_cmp(const char** pp) {
    int v = gl_ex_add(pp);
    gl_ex_ws(pp);
    if ((*pp)[0] == '>' && (*pp)[1] == '=') { *pp += 2; return v >= gl_ex_add(pp); }
    if ((*pp)[0] == '<' && (*pp)[1] == '=') { *pp += 2; return v <= gl_ex_add(pp); }
    if ((*pp)[0] == '=' && (*pp)[1] == '=') { *pp += 2; return v == gl_ex_add(pp); }
    if ((*pp)[0] == '!' && (*pp)[1] == '=') { *pp += 2; return v != gl_ex_add(pp); }
    if (**pp == '>') { (*pp)++; return v > gl_ex_add(pp); }
    if (**pp == '<') { (*pp)++; return v < gl_ex_add(pp); }
    return v;
}
static int gl_ex_and(const char** pp) {
    int v = gl_ex_cmp(pp);
    for (;;) {
        gl_ex_ws(pp);
        if ((*pp)[0] == '&' && (*pp)[1] == '&') { *pp += 2; int r = gl_ex_cmp(pp); v = v && r; }
        else break;
    }
    return v;
}
static int gl_expr_or(const char** pp) {
    int v = gl_ex_and(pp);
    for (;;) {
        gl_ex_ws(pp);
        if ((*pp)[0] == '|' && (*pp)[1] == '|') { *pp += 2; int r = gl_ex_and(pp); v = v || r; }
        else break;
    }
    return v;
}
static int gl_eval_expr(const char* s) { const char* p = s; return gl_expr_or(&p); }

static int32_t gl_glsl_type(const char* t) {
    if (strcmp(t, "float") == 0) return 0x1406;
    if (strcmp(t, "vec2") == 0) return 0x8B50;
    if (strcmp(t, "vec3") == 0) return 0x8B51;
    if (strcmp(t, "vec4") == 0) return 0x8B52;
    if (strcmp(t, "mat2") == 0) return 0x8B5A;
    if (strcmp(t, "mat3") == 0) return 0x8B5B;
    if (strcmp(t, "mat4") == 0) return 0x8B5C;
    if (strcmp(t, "int") == 0) return 0x1404;
    if (strcmp(t, "bool") == 0) return 0x8B56;
    if (strcmp(t, "ivec2") == 0) return 0x8B53;
    if (strcmp(t, "ivec3") == 0) return 0x8B54;
    if (strcmp(t, "ivec4") == 0) return 0x8B55;
    if (strcmp(t, "uint") == 0) return 0x1405;
    if (strcmp(t, "uvec2") == 0) return 0x8DC6;
    if (strcmp(t, "uvec3") == 0) return 0x8DC7;
    if (strcmp(t, "uvec4") == 0) return 0x8DC8;
    if (strcmp(t, "sampler2D") == 0) return 0x8B5E;
    if (strcmp(t, "sampler3D") == 0) return 0x8B5F;
    if (strcmp(t, "samplerCube") == 0) return 0x8B60;
    if (strcmp(t, "sampler2DShadow") == 0) return 0x8B62;
    if (strcmp(t, "samplerCubeShadow") == 0) return 0x8DC5;
    if (strcmp(t, "sampler2DArray") == 0) return 0x8DC1;
    if (strcmp(t, "sampler2DArrayShadow") == 0) return 0x8DC4;
    return 0;
}

static int gl_is_ident(char c) { return isalnum((unsigned char)c) || c == '_'; }
static void gl_read_ident(char* p, char* out, int outsz, char** rest) {
    while (*p == ' ' || *p == '\t') p++;
    int n = 0;
    while (gl_is_ident(*p)) { if (n < outsz - 1) out[n++] = *p; p++; }
    out[n] = 0;
    *rest = p;
}

static void gl_prog_add_attrib(GlProgramRec* pr, const char* name, int32_t type) {
    if (pr->nAttribs >= GL_MAX_ATTRIBS) return;
    for (int i = 0; i < pr->nAttribs; i++) if (strcmp(pr->attribs[i].name, name) == 0) return;
    strncpy(pr->attribs[pr->nAttribs].name, name, GL_NAME_MAX - 1);
    pr->attribs[pr->nAttribs].name[GL_NAME_MAX - 1] = 0;
    pr->attribs[pr->nAttribs].type = type;
    pr->attribs[pr->nAttribs].size = 1;
    pr->nAttribs++;
}
static void gl_prog_add_uniform(GlProgramRec* pr, const char* name, int32_t type, int32_t size) {
    if (pr->nUniforms >= GL_MAX_UNIFORMS) return;
    for (int i = 0; i < pr->nUniforms; i++) if (strcmp(pr->uniforms[i].name, name) == 0) return;
    GlUniformRec* u = &pr->uniforms[pr->nUniforms];
    strncpy(u->name, name, GL_NAME_MAX - 1);
    u->name[GL_NAME_MAX - 1] = 0;
    u->type = type;
    u->size = size;
    u->loc = ((uint64_t)(pr - gl_programs + 1) << 32) | (uint64_t)(pr->nUniforms + 1);
    pr->nUniforms++;
}

static void gl_parse_line(GlProgramRec* pr, char* line, int is_vertex, int* in_struct, int* cur_struct) {
    char* p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == 0 || *p == '\n' || *p == '\r') return;
    int active = (gl_num_conds == 0) ? 1 : gl_conds[gl_num_conds - 1].active;
    if (*p == '#') {
        p++;
        while (*p == ' ' || *p == '\t') p++;
        char dir[32]; char* rest;
        gl_read_ident(p, dir, sizeof(dir), &rest);
        while (*rest == ' ' || *rest == '\t') rest++;
        if (strcmp(dir, "ifdef") == 0 || strcmp(dir, "ifndef") == 0) {
            char name[64]; char* r2;
            gl_read_ident(rest, name, sizeof(name), &r2);
            int cond = gl_macro_get(name) != NULL;
            if (strcmp(dir, "ifndef") == 0) cond = !cond;
            if (gl_num_conds < 64) {
                GlCond* c = &gl_conds[gl_num_conds++];
                c->parent = active; c->active = active && cond; c->taken = cond;
            }
        } else if (strcmp(dir, "if") == 0) {
            int cond = gl_eval_expr(rest);
            if (gl_num_conds < 64) {
                GlCond* c = &gl_conds[gl_num_conds++];
                c->parent = active; c->active = active && cond; c->taken = cond;
            }
        } else if (strcmp(dir, "elif") == 0) {
            if (gl_num_conds > 0) {
                GlCond* c = &gl_conds[gl_num_conds - 1];
                int cond = c->parent && !c->taken && gl_eval_expr(rest);
                c->active = cond;
                if (cond) c->taken = 1;
            }
        } else if (strcmp(dir, "else") == 0) {
            if (gl_num_conds > 0) {
                GlCond* c = &gl_conds[gl_num_conds - 1];
                c->active = c->parent && !c->taken;
                c->taken = 1;
            }
        } else if (strcmp(dir, "endif") == 0) {
            if (gl_num_conds > 0) gl_num_conds--;
        } else if (active) {
            if (strcmp(dir, "define") == 0) {
                char name[64]; char* r2;
                gl_read_ident(rest, name, sizeof(name), &r2);
                while (*r2 == ' ' || *r2 == '\t') r2++;
                char val[64]; int n = 0;
                while (*r2 && *r2 != '\n' && *r2 != '\r' && *r2 != '/' && n < 63) val[n++] = *r2++;
                while (n > 0 && (val[n - 1] == ' ' || val[n - 1] == '\t')) n--;
                val[n] = 0;
                if (name[0]) gl_macro_set(name, val);
            } else if (strcmp(dir, "undef") == 0) {
                char name[64]; char* r2;
                gl_read_ident(rest, name, sizeof(name), &r2);
                if (name[0]) gl_macro_undef(name);
            }
        }
        return;
    }
    if (!active) return;
    if (*in_struct) {
        if (*p == '}') { *in_struct = 0; *cur_struct = -1; return; }
        char ftype[24]; char* r2;
        gl_read_ident(p, ftype, sizeof(ftype), &r2);
        char fname[64]; char* r3;
        gl_read_ident(r2, fname, sizeof(fname), &r3);
        if (ftype[0] && fname[0] && *cur_struct >= 0) {
            GlStructDef* sd = &gl_structs[*cur_struct];
            if (sd->nfields < GL_MAX_FIELDS) {
                strncpy(sd->ftype[sd->nfields], ftype, 23); sd->ftype[sd->nfields][23] = 0;
                strncpy(sd->fname[sd->nfields], fname, 63); sd->fname[sd->nfields][63] = 0;
                sd->nfields++;
            }
        }
        return;
    }
    if (strncmp(p, "struct", 6) == 0 && (p[6] == ' ' || p[6] == '\t')) {
        char sname[64]; char* r2;
        gl_read_ident(p + 6, sname, sizeof(sname), &r2);
        int idx = gl_struct_index(sname);
        if (idx < 0 && gl_num_structs < GL_MAX_STRUCTS) {
            idx = gl_num_structs++;
            strncpy(gl_structs[idx].name, sname, 63); gl_structs[idx].name[63] = 0;
            gl_structs[idx].nfields = 0;
        }
        *cur_struct = idx;
        if (strchr(r2, '{') != NULL) *in_struct = 1;
        return;
    }
    if (strncmp(p, "attribute", 9) == 0 && (p[9] == ' ' || p[9] == '\t')) {
        if (!is_vertex) return;
        char type[24]; char* r2;
        gl_read_ident(p + 9, type, sizeof(type), &r2);
        char name[64]; char* r3;
        gl_read_ident(r2, name, sizeof(name), &r3);
        int32_t ty = gl_glsl_type(type);
        if (name[0] && ty) gl_prog_add_attrib(pr, name, ty);
        return;
    }
    if (strncmp(p, "uniform", 7) == 0 && (p[7] == ' ' || p[7] == '\t')) {
        char type[24]; char* r2;
        gl_read_ident(p + 7, type, sizeof(type), &r2);
        char name[64]; char* r3;
        gl_read_ident(r2, name, sizeof(name), &r3);
        if (!name[0]) return;
        int32_t size = 1; int is_array = 0;
        char* q = r3;
        while (*q == ' ' || *q == '\t') q++;
        if (*q == '[') {
            is_array = 1; q++;
            char expr[128]; int n = 0;
            while (*q && *q != ']' && *q != '\n' && n < 127) expr[n++] = *q++;
            expr[n] = 0;
            size = gl_eval_expr(expr);
            if (size <= 0) size = 1;
        }
        int si = gl_struct_index(type);
        if (si >= 0) {
            GlStructDef* sd = &gl_structs[si];
            int elems = is_array ? size : 1;
            for (int e = 0; e < elems; e++) {
                for (int f = 0; f < sd->nfields; f++) {
                    char uname[GL_NAME_MAX];
                    if (is_array) snprintf(uname, sizeof(uname), "%s[%d].%s", name, e, sd->fname[f]);
                    else snprintf(uname, sizeof(uname), "%s.%s", name, sd->fname[f]);
                    int32_t fty = gl_glsl_type(sd->ftype[f]);
                    if (fty) gl_prog_add_uniform(pr, uname, fty, 1);
                }
            }
        } else {
            int32_t ty = gl_glsl_type(type);
            if (!ty) return;
            if (is_array) {
                char uname[GL_NAME_MAX];
                snprintf(uname, sizeof(uname), "%s[0]", name);
                gl_prog_add_uniform(pr, uname, ty, size);
            } else {
                gl_prog_add_uniform(pr, name, ty, 1);
            }
        }
        return;
    }
}

static void gl_parse_source(GlProgramRec* pr, int32_t off, int32_t len, int is_vertex) {
    if (len <= 0 || off < 0 || off + len > GL_REC_SRC_MAX) return;
    char line[2048];
    int in_struct = 0, cur_struct = -1;
    int32_t p = off, end = off + len;
    while (p < end) {
        int n = 0;
        while (p < end && gl_rec_source_buf[p] != '\n') { if (n < 2047) line[n++] = gl_rec_source_buf[p]; p++; }
        if (p < end) p++;
        line[n] = 0;
        gl_parse_line(pr, line, is_vertex, &in_struct, &cur_struct);
    }
}

static void gl_reflect_program(GlProgramRec* pr) {
    pr->nAttribs = 0;
    pr->nUniforms = 0;
    gl_num_macros = 0;
    gl_num_structs = 0;
    gl_num_conds = 0;
    GlShaderRec* vs = gl_find_shader(pr->vert);
    GlShaderRec* fs = gl_find_shader(pr->frag);
    if (vs) gl_parse_source(pr, vs->src_off, vs->src_len, 1);
    gl_num_conds = 0;
    if (fs) gl_parse_source(pr, fs->src_off, fs->src_len, 0);
    gl_num_conds = 0;
}

static void gl_uniform_record(uint64_t loc, const double* vals, int32_t count) {
    if (!gl_rec_armed || loc == 0) return;
    uint64_t prog_idx = (loc >> 32);
    uint64_t uni_idx = (loc & 0xffffffffull);
    if (prog_idx == 0 || prog_idx > (uint64_t)gl_num_programs) return;
    GlProgramRec* pr = &gl_programs[prog_idx - 1];
    if (uni_idx == 0 || uni_idx > (uint64_t)pr->nUniforms) return;
    const char* name = pr->uniforms[uni_idx - 1].name;
    int slot = -1;
    for (int i = 0; i < gl_num_uniform_values; i++) if (strcmp(gl_uniform_values[i].name, name) == 0) { slot = i; break; }
    if (slot < 0) {
        if (gl_num_uniform_values >= GL_MAX_UNI_VALUES) return;
        slot = gl_num_uniform_values++;
        strncpy(gl_uniform_values[slot].name, name, GL_NAME_MAX - 1);
        gl_uniform_values[slot].name[GL_NAME_MAX - 1] = 0;
        gl_uniform_values[slot].count = 0;
    }
    if (count > 16) count = 16;
    for (int i = 0; i < count; i++) gl_uniform_values[slot].vals[i] = vals[i];
    gl_uniform_values[slot].count = count;
}

typedef struct _GlContext { uint64_t handle; } GlContext;
typedef struct { int32_t range_min, range_max, precision; } PrecisionFormat;
typedef struct { int32_t size, kind; int32_t name_len; } ActiveInfo;

uint64_t gl_canvas(GlContext ctx) { return 0; }
int32_t gl_canvasWidth(GlContext ctx) { return 0; }
int32_t gl_canvasHeight(GlContext ctx) { return 0; }
int32_t gl_isContextLost(GlContext ctx) { return 0; }
void gl_finish(GlContext ctx) {}
void gl_flush(GlContext ctx) {}
void gl_activeTexture(GlContext ctx, int32_t texture) {}
void gl_bindBuffer(GlContext ctx, int32_t target, uint64_t buffer) { (void)ctx; if (target == 0x8892) gl_rec_bound_array_buffer = buffer; else if (target == 0x8893) gl_rec_bound_element_buffer = buffer; }
void gl_bindBufferBase(GlContext ctx, int32_t target, int32_t index, uint64_t buffer) {}
void gl_bindFramebuffer(GlContext ctx, int32_t target, uint64_t framebuffer) { (void)ctx; gl_rec_push(1, target, 0, 0, 0, framebuffer); }
void gl_bindRenderbuffer(GlContext ctx, int32_t target, uint64_t renderbuffer) {}
void gl_bindTexture(GlContext ctx, int32_t target, uint64_t texture) { (void)ctx; gl_rec_push(2, target, 0, 0, 0, texture); }
void gl_bindVertexArray(GlContext ctx, uint64_t array) { (void)ctx; gl_rec_push(19, 0, 0, 0, 0, array); }
void gl_blendColor(GlContext ctx, double red, double green, double blue, double alpha) {}
void gl_blendEquation(GlContext ctx, int32_t mode) {}
void gl_blendEquationSeparate(GlContext ctx, int32_t mode_rgb, int32_t mode_alpha) {}
void gl_blendFunc(GlContext ctx, int32_t sfactor, int32_t dfactor) {}
void gl_blendFuncSeparate(GlContext ctx, int32_t sfactor_rgb, int32_t dfactor_rgb, int32_t sfactor_alpha, int32_t dfactor_alpha) {}
void gl_clear(GlContext ctx, int32_t mask) { (void)ctx; gl_rec_push(3, mask, 0, 0, 0, 0); }
void gl_clearBufferfv(GlContext ctx, int32_t buffer, int32_t drawbuffer, float* values, size_t values_len) {}
void gl_clearBufferiv(GlContext ctx, int32_t buffer, int32_t drawbuffer, int32_t* values, size_t values_len) {}
void gl_clearBufferuiv(GlContext ctx, int32_t buffer, int32_t drawbuffer, uint32_t* values, size_t values_len) {}
void gl_clearBufferfi(GlContext ctx, int32_t buffer, int32_t drawbuffer, double depth, int32_t stencil) {}
void gl_clearColor(GlContext ctx, double red, double green, double blue, double alpha) {
    (void)ctx;
    if (gl_rec_armed) {
        gl_rec_last_clear[0] = red; gl_rec_last_clear[1] = green; gl_rec_last_clear[2] = blue; gl_rec_last_clear[3] = alpha;
        float fr = (float)red, fg = (float)green, fb = (float)blue, fa = (float)alpha;
        int32_t ir, ig, ib, ia;
        memcpy(&ir, &fr, 4); memcpy(&ig, &fg, 4); memcpy(&ib, &fb, 4); memcpy(&ia, &fa, 4);
        gl_rec_push(17, ir, ig, ib, (int64_t)ia, 0);
    }
}
void gl_clearDepth(GlContext ctx, double depth) { (void)ctx; gl_rec_push(12, 0, 0, 0, (int64_t)(depth * 1000000.0), 0); }
void gl_clearStencil(GlContext ctx, int32_t s) {}
void gl_colorMask(GlContext ctx, int32_t red, int32_t green, int32_t blue, int32_t alpha) {}
void gl_cullFace(GlContext ctx, int32_t mode) {}
void gl_depthFunc(GlContext ctx, int32_t func) {}
void gl_depthMask(GlContext ctx, int32_t flag) {}
void gl_disable(GlContext ctx, int32_t cap) {}
void gl_enable(GlContext ctx, int32_t cap) {}
void gl_frontFace(GlContext ctx, int32_t mode) {}
void gl_lineWidth(GlContext ctx, double width) {}
void gl_pixelStorei(GlContext ctx, int32_t pname, int32_t param) {}
void gl_polygonOffset(GlContext ctx, double factor, double units) {}
void gl_scissor(GlContext ctx, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_stencilFunc(GlContext ctx, int32_t func, int32_t ref, int32_t mask) {}
void gl_stencilMask(GlContext ctx, int32_t mask) {}
void gl_stencilOp(GlContext ctx, int32_t fail, int32_t zfail, int32_t zpass) {}
void gl_viewport(GlContext ctx, int32_t x, int32_t y, int32_t width, int32_t height) { (void)ctx; gl_rec_push(4, x, y, width, (int64_t)height, 0); }
void gl_bufferData(GlContext ctx, int32_t target, uint8_t* data, size_t data_len, int32_t usage) { (void)ctx; (void)data; (void)usage; uint64_t buf = (target == 0x8893) ? gl_rec_bound_element_buffer : gl_rec_bound_array_buffer; gl_rec_push(20, (int32_t)data_len, target, 0, 0, buf); }
void gl_bufferDataSize(GlContext ctx, int32_t target, int64_t size, int32_t usage) {}
void gl_bufferSubData(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len) {}
void gl_bufferSubDataRange(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len, int64_t src_offset, int64_t length) {}
void gl_attachShader(GlContext ctx, uint64_t program, uint64_t shader) {
    (void)ctx;
    if (!gl_rec_armed) return;
    GlProgramRec* pr = gl_find_program(program);
    GlShaderRec* sh = gl_find_shader(shader);
    if (!pr || !sh) return;
    if (sh->kind == 0x8B31) pr->vert = shader;
    else if (sh->kind == 0x8B30) pr->frag = shader;
}
void gl_bindAttribLocation(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {}
void gl_compileShader(GlContext ctx, uint64_t shader) { (void)ctx; gl_rec_push(14, 0, 0, 0, 0, shader); }
uint64_t gl_createProgram(GlContext ctx) {
    (void)ctx;
    if (!gl_rec_armed || gl_num_programs >= GL_MAX_PROGRAMS) return 0;
    GlProgramRec* pr = &gl_programs[gl_num_programs];
    memset(pr, 0, sizeof(*pr));
    pr->handle = 0xA000ull + (uint64_t)gl_num_programs;
    gl_num_programs++;
    return pr->handle;
}
uint64_t gl_createShader(GlContext ctx, int32_t kind) {
    (void)ctx;
    if (!gl_rec_armed || gl_num_shaders >= GL_MAX_SHADERS) return 0;
    int i = gl_num_shaders++;
    gl_shaders[i].kind = kind;
    gl_shaders[i].src_off = 0;
    gl_shaders[i].src_len = 0;
    return 0x9000ull + (uint64_t)i;
}
void gl_deleteProgram(GlContext ctx, uint64_t program) {}
void gl_deleteShader(GlContext ctx, uint64_t shader) {}
void gl_detachShader(GlContext ctx, uint64_t program, uint64_t shader) {}
int32_t gl_getAttribLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) {
    (void)ctx;
    if (!gl_rec_armed) return 0;
    GlProgramRec* pr = gl_find_program(program);
    if (!pr) return -1;
    for (int i = 0; i < pr->nAttribs; i++) {
        if (strlen(pr->attribs[i].name) == name_len && memcmp(pr->attribs[i].name, name, name_len) == 0) return i;
    }
    return -1;
}
int64_t gl_getProgramParameter(GlContext ctx, uint64_t program, int32_t pname) {
    (void)ctx;
    if (!gl_rec_armed) return 0;
    GlProgramRec* pr = gl_find_program(program);
    if (!pr) return 0;
    if (pname == 0x8B82) return 1;                 // LINK_STATUS
    if (pname == 0x8B86) return pr->nUniforms;     // ACTIVE_UNIFORMS
    if (pname == 0x8B89) return pr->nAttribs;      // ACTIVE_ATTRIBUTES
    return 0;
}
int64_t gl_getShaderParameter(GlContext ctx, uint64_t shader, int32_t pname) {
    (void)ctx; (void)shader;
    if (!gl_rec_armed) return 0;
    if (pname == 0x8B81) return 1;                 // COMPILE_STATUS
    return 0;
}
int64_t gl_getProgramInfoLog(GlContext ctx, uint64_t program, uint8_t* out, size_t out_len) { return 0; }
int64_t gl_getShaderInfoLog(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) { return 0; }
int64_t gl_getShaderSource(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) { return 0; }
PrecisionFormat gl_getShaderPrecisionFormat(GlContext ctx, int32_t shader_type, int32_t precision_type) { PrecisionFormat r = {0}; return r; }
ActiveInfo gl_getActiveAttrib(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {
    (void)ctx;
    ActiveInfo r = {0};
    if (!gl_rec_armed) return r;
    GlProgramRec* pr = gl_find_program(program);
    if (!pr || index < 0 || index >= pr->nAttribs) return r;
    GlAttribRec* a = &pr->attribs[index];
    size_t n = strlen(a->name);
    if (n > name_len) n = name_len;
    if (n > 0 && name) memcpy(name, a->name, n);
    r.size = a->size; r.kind = a->type; r.name_len = (int32_t)strlen(a->name);
    return r;
}
ActiveInfo gl_getActiveUniform(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {
    (void)ctx;
    ActiveInfo r = {0};
    if (!gl_rec_armed) return r;
    GlProgramRec* pr = gl_find_program(program);
    if (!pr || index < 0 || index >= pr->nUniforms) return r;
    GlUniformRec* u = &pr->uniforms[index];
    size_t n = strlen(u->name);
    if (n > name_len) n = name_len;
    if (n > 0 && name) memcpy(name, u->name, n);
    r.size = u->size; r.kind = u->type; r.name_len = (int32_t)strlen(u->name);
    return r;
}
uint64_t gl_getUniformLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) {
    (void)ctx;
    if (!gl_rec_armed) return 0;
    GlProgramRec* pr = gl_find_program(program);
    if (!pr) return 0;
    for (int i = 0; i < pr->nUniforms; i++) {
        if (strlen(pr->uniforms[i].name) == name_len && memcmp(pr->uniforms[i].name, name, name_len) == 0) return pr->uniforms[i].loc;
    }
    return 0;
}
int32_t gl_getUniformBlockIndex(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) { return 0; }
void gl_linkProgram(GlContext ctx, uint64_t program) {
    (void)ctx;
    if (!gl_rec_armed) return;
    GlProgramRec* pr = gl_find_program(program);
    if (pr) gl_reflect_program(pr);
}
void gl_shaderSource(GlContext ctx, uint64_t shader, uint8_t* source, size_t source_len) {
    (void)ctx;
    int32_t off = gl_rec_source_used;
    int32_t len = (int32_t)source_len;
    if (len < 0) len = 0;
    if (off + len > GL_REC_SRC_MAX) len = GL_REC_SRC_MAX - off;
    if (len < 0) len = 0;
    if (len > 0 && source) memcpy(gl_rec_source_buf + off, source, (size_t)len);
    gl_rec_source_used = off + len;
    gl_rec_source_event_count++;
    gl_rec_push(13, len, 0, 0, (int64_t)off, shader);
    if (gl_rec_armed) {
        GlShaderRec* sh = gl_find_shader(shader);
        if (sh) { sh->src_off = off; sh->src_len = len; }
    }
}
void gl_uniformBlockBinding(GlContext ctx, uint64_t program, int32_t block_index, int32_t block_binding) {}
void gl_useProgram(GlContext ctx, uint64_t program) { (void)ctx; gl_rec_push(11, 0, 0, 0, 0, program); }
void gl_uniform1f(GlContext ctx, uint64_t location, double x) {
    (void)ctx;
    double vals[1] = { x };
    gl_uniform_record(location, vals, 1);
}
void gl_uniform1fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform1i(GlContext ctx, uint64_t location, int32_t x) {
    (void)ctx;
    double vals[1] = { (double)x };
    gl_uniform_record(location, vals, 1);
}
void gl_uniform1iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform1ui(GlContext ctx, uint64_t location, uint32_t v) {
    (void)ctx;
    double vals[1] = { (double)v };
    gl_uniform_record(location, vals, 1);
}
void gl_uniform1uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform2f(GlContext ctx, uint64_t location, double x, double y) {
    (void)ctx;
    double vals[2] = { x, y };
    gl_uniform_record(location, vals, 2);
}
void gl_uniform2fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform2i(GlContext ctx, uint64_t location, int32_t x, int32_t y) {
    (void)ctx;
    double vals[2] = { (double)x, (double)y };
    gl_uniform_record(location, vals, 2);
}
void gl_uniform2iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform2ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y) {
    (void)ctx;
    double vals[2] = { (double)x, (double)y };
    gl_uniform_record(location, vals, 2);
}
void gl_uniform2uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform3f(GlContext ctx, uint64_t location, double x, double y, double z) {
    (void)ctx;
    double vals[3] = { x, y, z };
    gl_uniform_record(location, vals, 3);
}
void gl_uniform3fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform3i(GlContext ctx, uint64_t location, int32_t x, int32_t y, int32_t z) {
    (void)ctx;
    double vals[3] = { (double)x, (double)y, (double)z };
    gl_uniform_record(location, vals, 3);
}
void gl_uniform3iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform3ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z) {
    (void)ctx;
    double vals[3] = { (double)x, (double)y, (double)z };
    gl_uniform_record(location, vals, 3);
}
void gl_uniform3uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform4f(GlContext ctx, uint64_t location, double x, double y, double z, double w) {
    (void)ctx;
    double vals[4] = { x, y, z, w };
    gl_uniform_record(location, vals, 4);
}
void gl_uniform4fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform4i(GlContext ctx, uint64_t location, int32_t x, int32_t y, int32_t z, int32_t w) {
    (void)ctx;
    double vals[4] = { (double)x, (double)y, (double)z, (double)w };
    gl_uniform_record(location, vals, 4);
}
void gl_uniform4iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniform4ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z, uint32_t w) {
    (void)ctx;
    double vals[4] = { (double)x, (double)y, (double)z, (double)w };
    gl_uniform_record(location, vals, 4);
}
void gl_uniform4uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {
    (void)ctx;
    double vals[16];
    int32_t n = (int32_t)(v_len > 16 ? 16 : v_len);
    for (int32_t i = 0; i < n; i++) vals[i] = v ? (double)v[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniformMatrix2fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    (void)ctx; (void)transpose;
    double vals[4];
    int32_t n = (int32_t)(value_len > 4 ? 4 : value_len);
    for (int32_t i = 0; i < n; i++) vals[i] = value ? (double)value[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniformMatrix3fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    (void)ctx; (void)transpose;
    double vals[9];
    int32_t n = (int32_t)(value_len > 9 ? 9 : value_len);
    for (int32_t i = 0; i < n; i++) vals[i] = value ? (double)value[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_uniformMatrix4fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {
    (void)ctx; (void)transpose;
    double vals[16];
    int32_t n = (int32_t)(value_len > 16 ? 16 : value_len);
    for (int32_t i = 0; i < n; i++) vals[i] = value ? (double)value[i] : 0.0;
    gl_uniform_record(location, vals, n);
}
void gl_generateMipmap(GlContext ctx, int32_t target) {}
void gl_texParameterf(GlContext ctx, int32_t target, int32_t pname, double param) {}
void gl_texParameteri(GlContext ctx, int32_t target, int32_t pname, int32_t param) {}
void gl_texStorage2D(GlContext ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height) {}
void gl_texStorage3D(GlContext ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height, int32_t depth) {}
void gl_texImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t format, int32_t kind, uint64_t source) {}
void gl_texImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {
    (void)ctx;
    gl_rec_note_upload(pixels, (int32_t)pixels_len);
    uint64_t packed = ((uint64_t)(width & 0xffff) << 48) | ((uint64_t)(height & 0xffff) << 32) | ((uint64_t)(format & 0xffff) << 16) | (uint64_t)(kind & 0xffff);
    gl_rec_push(23, target, level, xoffset, yoffset, packed);
}
void gl_texSubImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t format, int32_t kind, uint64_t source) {}
// kind 21 copyTexSubImage2D: a=target, b=level, c=xoffset, d=yoffset,
// obj = (x<<48)|(y<<32)|(width<<16)|height (16-bit fields).
void gl_copyTexSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t x, int32_t y, int32_t width, int32_t height) {
    (void)ctx;
    uint64_t packed = ((uint64_t)(x & 0xffff) << 48) | ((uint64_t)(y & 0xffff) << 32) | ((uint64_t)(width & 0xffff) << 16) | (uint64_t)(height & 0xffff);
    gl_rec_push(21, target, level, xoffset, yoffset, packed);
}
void gl_copyTexSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_texSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texElementSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t x, int32_t y, uint64_t image, int32_t width, int32_t height) {}
void gl_compressedTexImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {
    (void)ctx;
    int32_t len = src_length > 0 ? (int32_t)src_length : (int32_t)data_len;
    if (src_offset > 0 && (size_t)src_offset + (size_t)len > data_len) len = (int32_t)(data_len - (size_t)src_offset);
    gl_rec_note_upload(data ? data + (src_offset > 0 ? (size_t)src_offset : 0) : 0, len);
    uint64_t packed = ((uint64_t)(width & 0xffff) << 48) | ((uint64_t)(height & 0xffff) << 32) | ((uint64_t)(format & 0xffff) << 16);
    gl_rec_push(24, target, level, xoffset, yoffset, packed);
}
void gl_compressedTexSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
uint64_t gl_createFramebuffer(GlContext ctx) { (void)ctx; return gl_rec_armed ? (0x4000ull + (gl_rec_next_fbo++)) : 0ull; }
uint64_t gl_createRenderbuffer(GlContext ctx) { (void)ctx; return gl_rec_armed ? (0x8000ull + (gl_rec_next_rbo++)) : 0ull; }
uint64_t gl_createTexture(GlContext ctx) { (void)ctx; return gl_rec_armed ? (0xC000ull + (gl_rec_next_tex++)) : 0ull; }
void gl_deleteFramebuffer(GlContext ctx, uint64_t framebuffer) {}
void gl_deleteRenderbuffer(GlContext ctx, uint64_t renderbuffer) {}
void gl_deleteTexture(GlContext ctx, uint64_t texture) {}
void gl_framebufferRenderbuffer(GlContext ctx, int32_t target, int32_t attachment, int32_t renderbuffer_target, uint64_t renderbuffer) {}
void gl_framebufferTexture2D(GlContext ctx, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level) { (void)ctx; gl_rec_push(9, attachment, textarget, level, 0, texture); }
void gl_framebufferTextureLayer(GlContext ctx, int32_t target, int32_t attachment, uint64_t texture, int32_t level, int32_t layer) {}
void gl_readBuffer(GlContext ctx, int32_t src) {}
void gl_renderbufferStorage(GlContext ctx, int32_t target, int32_t internalformat, int32_t width, int32_t height) {}
void gl_renderbufferStorageMultisample(GlContext ctx, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {}
// kind 22 blitFramebuffer: a=mask, b=filter, c=src_x0, d=src_y0,
// obj = (src_x1<<48)|(src_y1<<32)|(dst_x0<<16)|dst_y0 (16-bit fields).
void gl_blitFramebuffer(GlContext ctx, int32_t src_x0, int32_t src_y0, int32_t src_x1, int32_t src_y1, int32_t dst_x0, int32_t dst_y0, int32_t dst_x1, int32_t dst_y1, int32_t mask, int32_t filter) {
    (void)ctx;
    uint64_t packed = ((uint64_t)(src_x1 & 0xffff) << 48) | ((uint64_t)(src_y1 & 0xffff) << 32) | ((uint64_t)(dst_x0 & 0xffff) << 16) | (uint64_t)(dst_y0 & 0xffff);
    gl_rec_push(22, mask, filter, src_x0, src_y0, packed);
}
void gl_invalidateFramebuffer(GlContext ctx, int32_t target, int32_t* attachments, size_t attachments_len) {}
void gl_drawBuffers(GlContext ctx, int32_t* buffers, size_t buffers_len) { (void)ctx; gl_rec_push(10, (int32_t)buffers_len, 0, 0, 0, (buffers_len > 0 && buffers) ? (uint64_t)buffers[0] : 0); }
uint64_t gl_createBuffer(GlContext ctx) { (void)ctx; return gl_rec_armed ? (0xB000ull + (gl_rec_next_buf++)) : 0ull; }
uint64_t gl_createVertexArray(GlContext ctx) { (void)ctx; return gl_rec_armed ? (0x5000ull + (gl_rec_next_vao++)) : 0ull; }
void gl_deleteBuffer(GlContext ctx, uint64_t buffer) {}
void gl_deleteVertexArray(GlContext ctx, uint64_t array) {}
void gl_disableVertexAttribArray(GlContext ctx, int32_t index) {}
void gl_enableVertexAttribArray(GlContext ctx, int32_t index) { (void)ctx; gl_rec_push(15, index, 0, 0, 0, 0); }
void gl_vertexAttrib1fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib2fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib3fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib4fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttribDivisor(GlContext ctx, int32_t index, int32_t divisor) { (void)ctx; gl_rec_push(18, index, divisor, 0, 0, 0); }
void gl_vertexAttribIPointer(GlContext ctx, int32_t index, int32_t size, int32_t kind, int32_t stride, int64_t offset) {}
void gl_vertexAttribPointer(GlContext ctx, int32_t index, int32_t size, int32_t kind, int32_t normalized, int32_t stride, int64_t offset) { (void)ctx; (void)normalized; (void)stride; gl_rec_push(16, index, size, kind, offset, 0); }
void gl_drawArrays(GlContext ctx, int32_t mode, int32_t first, int32_t count) { (void)ctx; gl_rec_push(5, mode, first, count, 0, 0); }
void gl_drawArraysInstanced(GlContext ctx, int32_t mode, int32_t first, int32_t count, int32_t instance_count) { (void)ctx; gl_rec_push(7, mode, first, count, (int64_t)instance_count, 0); }
void gl_drawElements(GlContext ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset) { (void)ctx; gl_rec_push(6, mode, count, kind, offset, 0); }
void gl_drawElementsInstanced(GlContext ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset, int32_t instance_count) { (void)ctx; gl_rec_push(8, mode, count, kind, offset, (uint64_t)instance_count); }
uint64_t gl_createQuery(GlContext ctx) { return 0; }
void gl_deleteQuery(GlContext ctx, uint64_t query) {}
void gl_beginQuery(GlContext ctx, int32_t target, uint64_t query) {}
void gl_endQuery(GlContext ctx, int32_t target) {}
int64_t gl_getQueryParameter(GlContext ctx, uint64_t query, int32_t pname) { return 0; }
void gl_beginTransformFeedback(GlContext ctx, int32_t primitive_mode) {}
void gl_endTransformFeedback(GlContext ctx) {}
void gl_transformFeedbackVaryings(GlContext ctx, uint64_t program, uint8_t* varyings, size_t varyings_len, int32_t buffer_mode) {}
int32_t gl_getError(GlContext ctx) { return 0; }
int64_t gl_getParameter(GlContext ctx, int32_t pname) { return 0; }
int32_t gl_getParameterInts(GlContext ctx, int32_t pname, int32_t* out, size_t out_len) { return 0; }
int64_t gl_getParameterString(GlContext ctx, int32_t pname, uint8_t* out, size_t out_len) { return 0; }
void gl_readPixels(GlContext ctx, int32_t x, int32_t y, int32_t width, int32_t height, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_getBufferSubData(GlContext ctx, int32_t target, int64_t src_byte_offset, uint8_t* dst_data, size_t dst_data_len) {}
uint64_t gl_fenceSync(GlContext ctx, int32_t condition, int32_t flags) { return 0; }
int32_t gl_clientWaitSync(GlContext ctx, uint64_t sync, int32_t flags, int64_t timeout) { return 0; }
void gl_deleteSync(GlContext ctx, uint64_t sync) {}
int32_t gl_getContextAttributes(GlContext ctx, int32_t* out, size_t out_len) { return 0; }
int32_t gl_makeXRCompatible(GlContext ctx) { return 0; }
int64_t gl_getSupportedExtensions(GlContext ctx, uint8_t* out, size_t out_len) { return 0; }
uint64_t gl_getExtension(GlContext ctx, uint8_t* name, size_t name_len) { return 0; }
int32_t gl_getExtensionEnum(GlContext ctx, uint64_t ext, uint8_t* name, size_t name_len) { return 0; }
void gl_multiDrawArraysWEBGL(GlContext ctx, uint64_t ext, int32_t mode, int32_t* firsts, size_t firsts_len, int32_t firsts_offset, int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t drawcount) {}
void gl_multiDrawElementsWEBGL(GlContext ctx, uint64_t ext, int32_t mode, int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t kind, int32_t* offsets, size_t offsets_len, int32_t offsets_offset, int32_t drawcount) {}
void gl_clipControlEXT(GlContext ctx, uint64_t ext, int32_t origin, int32_t depth) {}
void gl_framebufferTexture2DMultisampleEXT(GlContext ctx, uint64_t ext, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level, int32_t samples) {}
void gl_renderbufferStorageMultisampleEXT(GlContext ctx, uint64_t ext, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {}
int64_t gl_getTranslatedShaderSource(GlContext ctx, uint64_t ext, uint64_t shader, uint8_t* out, size_t out_len) { return 0; }
