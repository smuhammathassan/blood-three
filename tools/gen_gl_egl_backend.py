#!/usr/bin/env python3
"""Generate the mechanical parts of the native GL backend (Phase B).

Reads src/renderers/gl/gl_stub.c (the recording stub / FFI contract) and writes:

  src/renderers/gl/gl_stub_rename.h     #define gl_x gl_stub_x  (every service symbol)
  src/renderers/gl/gl_stub_unrename.h   #undef gl_x
  src/renderers/gl/gl_egl_api.inc       X-macro list of real GL entry points + loader
  src/renderers/gl/gl_egl_wrappers.inc  simple gl_* dispatch wrappers (real api or stub)

Hand-written companions: gl_egl_types.h, gl_egl_special.c, gl_egl_core.c,
gl_egl_helpers.c, gl_backend.c.  Re-run after changing gl_stub.c / Gl.blood:

  python3 tools/gen_gl_egl_backend.py
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GLDIR = os.path.join(ROOT, "src", "renderers", "gl")
STUB = os.path.join(GLDIR, "gl_stub.c")

# Functions that need hand-written wrappers (strings, structs, handles, pointers
# with offsets, WebGL-only overloads). Implemented in gl_egl_special.c.
SPECIAL = {
    "gl_getUniformLocation", "gl_getShaderInfoLog", "gl_getProgramInfoLog",
    "gl_getShaderSource", "gl_getShaderPrecisionFormat", "gl_getActiveAttrib",
    "gl_getActiveUniform", "gl_getParameter", "gl_getParameterInts",
    "gl_getParameterString", "gl_getSupportedExtensions", "gl_getExtension",
    "gl_getExtensionEnum", "gl_getContextAttributes", "gl_makeXRCompatible",
    "gl_createQuery", "gl_getQueryParameter", "gl_fenceSync", "gl_fenceSync",
    "gl_clientWaitSync", "gl_deleteSync", "gl_shaderSource",
    "gl_bindAttribLocation", "gl_getAttribLocation", "gl_getUniformBlockIndex",
    "gl_transformFeedbackVaryings", "gl_texImage2DSource",
    "gl_texSubImage2DSource", "gl_texElementSubImage2D", "gl_bufferData",
    "gl_bufferSubData", "gl_bufferSubDataRange", "gl_texImage2D",
    "gl_texImage3D", "gl_compressedTexImage2D", "gl_compressedTexImage3D",
    "gl_compressedTexSubImage2D", "gl_compressedTexSubImage3D",
    "gl_drawBuffers", "gl_invalidateFramebuffer", "gl_getBufferSubData",
    "gl_multiDrawArraysWEBGL", "gl_multiDrawElementsWEBGL", "gl_clipControlEXT",
    "gl_framebufferTexture2DMultisampleEXT",
    "gl_renderbufferStorageMultisampleEXT", "gl_getTranslatedShaderSource",
    # uniform arrays: real GL takes an explicit element count (derived from the
    # slice length) that the WebGL-style stub signature does not pass
    "gl_uniform1fv", "gl_uniform1iv", "gl_uniform1uiv", "gl_uniform2fv",
    "gl_uniform2iv", "gl_uniform2uiv", "gl_uniform3fv", "gl_uniform3iv",
    "gl_uniform3uiv", "gl_uniform4fv", "gl_uniform4iv", "gl_uniform4uiv",
    "gl_uniformMatrix2fv", "gl_uniformMatrix3fv", "gl_uniformMatrix4fv",
    # stub-only helpers / WebGL overloads with no same-named GL entry point
    "gl_getProgramParameter", "gl_getShaderParameter", "gl_canvas",
    "gl_canvasWidth", "gl_canvasHeight", "gl_isContextLost", "gl_bufferDataSize",
    # DSA create/delete (glCreateBuffer/glDeleteTexture/...) are desktop GL 4.5
    # only: GLES3 and desktop GL 3.3 need glGen*/glDelete* fallbacks.
    "gl_createBuffer", "gl_createFramebuffer", "gl_createRenderbuffer",
    "gl_createTexture", "gl_createVertexArray",
    "gl_deleteBuffer", "gl_deleteFramebuffer", "gl_deleteRenderbuffer",
    "gl_deleteTexture", "gl_deleteVertexArray",
    # glClearDepth (GLdouble) is desktop GL only; GLES3 has glClearDepthf (GLfloat)
    # and Mesa's eglGetProcAddress returns a non-NULL no-op stub for glClearDepth
    # that raises GL_INVALID_OPERATION. Hand-written so GLES uses ClearDepthf.
    "gl_clearDepth",
}

# Real GL prototypes used by the hand-written special wrappers. Kept in sync
# with gl_egl_special.c (anything missing shows up as an unresolved symbol).
SPECIAL_GL = [
    "void glGetShaderiv(GLuint a0, GLenum a1, GLint* a2)",
    "void glGetProgramiv(GLuint a0, GLenum a1, GLint* a2)",
    "void glGetShaderInfoLog(GLuint a0, GLsizei a1, GLsizei* a2, GLchar* a3)",
    "void glGetProgramInfoLog(GLuint a0, GLsizei a1, GLsizei* a2, GLchar* a3)",
    "void glGetShaderSource(GLuint a0, GLsizei a1, GLsizei* a2, GLchar* a3)",
    "void glGetShaderPrecisionFormat(GLenum a0, GLenum a1, GLint* a2, GLint* a3)",
    "void glGetActiveAttrib(GLuint a0, GLuint a1, GLsizei a2, GLsizei* a3, GLint* a4, GLenum* a5, GLchar* a6)",
    "void glGetActiveUniform(GLuint a0, GLuint a1, GLsizei a2, GLsizei* a3, GLint* a4, GLenum* a5, GLchar* a6)",
    "GLint glGetUniformLocation(GLuint a0, const GLchar* a1)",
    "void glGetIntegerv(GLenum a0, GLint* a1)",
    "void glGetFloatv(GLenum a0, GLfloat* a1)",
    "void glGetBooleanv(GLenum a0, GLboolean* a1)",
    "const GLubyte* glGetString(GLenum a0)",
    "const GLubyte* glGetStringi(GLenum a0, GLuint a1)",
    "GLenum glGetError(void)",
    "void glGenQueries(GLsizei a0, GLuint* a1)",
    "void glGenBuffers(GLsizei a0, GLuint* a1)",
    "void glGenFramebuffers(GLsizei a0, GLuint* a1)",
    "void glGenRenderbuffers(GLsizei a0, GLuint* a1)",
    "void glGenTextures(GLsizei a0, GLuint* a1)",
    "void glGenVertexArrays(GLsizei a0, GLuint* a1)",
    "void glDeleteBuffers(GLsizei a0, const GLuint* a1)",
    "void glDeleteFramebuffers(GLsizei a0, const GLuint* a1)",
    "void glDeleteRenderbuffers(GLsizei a0, const GLuint* a1)",
    "void glDeleteTextures(GLsizei a0, const GLuint* a1)",
    "void glDeleteVertexArrays(GLsizei a0, const GLuint* a1)",
    "void glGetQueryObjectuiv(GLuint a0, GLenum a1, GLuint* a2)",
    "void glGetQueryObjectiv(GLuint a0, GLenum a1, GLint* a2)",
    "void* glFenceSync(GLenum a0, GLbitfield a1)",
    "GLenum glClientWaitSync(void* a0, GLbitfield a1, uint64_t a2)",
    "void glDeleteSync(void* a0)",
    "void glShaderSource(GLuint a0, GLsizei a1, const GLchar* const* a2, const GLint* a3)",
    "void glBindAttribLocation(GLuint a0, GLuint a1, const GLchar* a2)",
    "GLint glGetAttribLocation(GLuint a0, const GLchar* a1)",
    "GLuint glGetUniformBlockIndex(GLuint a0, const GLchar* a1)",
    "void glTransformFeedbackVaryings(GLuint a0, GLsizei a1, const GLchar* const* a2, GLenum a3)",
    "void glBufferData(GLenum a0, GLsizeiptr a1, const void* a2, GLenum a3)",
    "void glBufferSubData(GLenum a0, GLintptr a1, GLsizeiptr a2, const void* a3)",
    "void glTexImage2D(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4, GLint a5, GLenum a6, GLenum a7, const void* a8)",
    "void glTexImage3D(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLenum a7, GLenum a8, const void* a9)",
    "void glCompressedTexImage2D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLint a5, GLsizei a6, const void* a7)",
    "void glCompressedTexImage3D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLsizei a7, const void* a8)",
    "void glCompressedTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLsizei a7, const void* a8)",
    "void glCompressedTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLsizei a9, const void* a10)",
    "void glDrawBuffers(GLsizei a0, const GLenum* a1)",
    "void glInvalidateFramebuffer(GLenum a0, GLsizei a1, const GLenum* a2)",
    "void glGetBufferSubData(GLenum a0, GLintptr a1, GLsizeiptr a2, void* a3)",
    "void glMultiDrawArrays(GLenum a0, const GLint* a1, const GLsizei* a2, GLsizei a3)",
    "void glMultiDrawElements(GLenum a0, const GLsizei* a1, GLenum a2, const void* const* a3, GLsizei a4)",
    "void glClipControl(GLenum a0, GLenum a1)",
    "void glFramebufferTexture2DMultisample(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLsizei a5)",
    "void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4)",
    "void glReadPixels(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, void* a6)",
    "void glPixelStorei(GLenum a0, GLint a1)",
    "void glUniform1fv(GLint a0, GLsizei a1, const GLfloat* a2)",
    "void glUniform1iv(GLint a0, GLsizei a1, const GLint* a2)",
    "void glUniform1uiv(GLint a0, GLsizei a1, const GLuint* a2)",
    "void glUniform2fv(GLint a0, GLsizei a1, const GLfloat* a2)",
    "void glUniform2iv(GLint a0, GLsizei a1, const GLint* a2)",
    "void glUniform2uiv(GLint a0, GLsizei a1, const GLuint* a2)",
    "void glUniform3fv(GLint a0, GLsizei a1, const GLfloat* a2)",
    "void glUniform3iv(GLint a0, GLsizei a1, const GLint* a2)",
    "void glUniform3uiv(GLint a0, GLsizei a1, const GLuint* a2)",
    "void glUniform4fv(GLint a0, GLsizei a1, const GLfloat* a2)",
    "void glUniform4iv(GLint a0, GLsizei a1, const GLint* a2)",
    "void glUniform4uiv(GLint a0, GLsizei a1, const GLuint* a2)",
    "void glUniformMatrix2fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat* a3)",
    "void glUniformMatrix3fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat* a3)",
    "void glUniformMatrix4fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat* a3)",
    "void glFinish(void)",
    "void glFlush(void)",
    # GLES3 alternatives for desktop-only entry points (see gl_egl_special.c):
    # glClearDepthf/glClearDepth, glMapBufferRange/glUnmapBuffer (GLES has no
    # glGetBufferSubData), glClipControlEXT (EXT_clip_control), and
    # glFramebufferTexture2DMultisampleEXT (EXT_multisampled_render_to_texture).
    "void glClearDepth(GLdouble a0)",
    "void glClearDepthf(GLfloat a0)",
    "void* glMapBufferRange(GLenum a0, GLintptr a1, GLsizeiptr a2, GLbitfield a3)",
    "GLboolean glUnmapBuffer(GLenum a0)",
    "void glClipControlEXT(GLenum a0, GLenum a1)",
    "void glFramebufferTexture2DMultisampleEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLsizei a5)",
]

# Params that are GLboolean in real GL (stub passes i32).
BOOL_PARAMS = {"normalized", "transpose", "flag"}


def parse_stub():
    src = open(STUB).read()
    pat = re.compile(
        r"^([A-Za-z_][A-Za-z0-9_]*[ \t]*\**)\s*(gl_[A-Za-z0-9_]+)\s*\(([^)]*)\)\s*\{",
        re.M,
    )
    fns = {}
    for m in pat.finditer(src):
        ret, name, params = m.group(1).strip(), m.group(2), m.group(3).strip()
        if ret.startswith("static") or name.startswith("gl_rec_"):
            continue
        plist = []
        for part in ([x.strip() for x in params.split(",") if x.strip()] if params else []):
            ctype, pname = part.rsplit(" ", 1)
            plist.append((ctype.replace(" ", ""), pname))
        fns[name] = (ret, plist)
    return fns


def gl_name(stub_name):
    """gl_createShader -> glCreateShader; returns (camel_with_gl, field)."""
    x = stub_name[3:]
    camel = x[0].upper() + x[1:]
    return "gl" + camel, camel


def gl_type(ctype, pname, fname):
    if ctype == "int32_t":
        if pname in BOOL_PARAMS or fname == "gl_colorMask":
            return "GLboolean"
        return "GLint"
    if ctype == "int64_t":
        if pname in ("dst_byte_offset", "src_byte_offset", "offset"):
            return "GLintptr"
        return "GLsizeiptr"
    if ctype == "uint32_t":
        return "GLuint"
    if ctype == "uint64_t":
        if pname == "location":
            return "GLint"
        return "GLuint"
    if ctype == "double":
        return "GLfloat"
    if ctype == "float*":
        return "const GLfloat*"
    if ctype == "int32_t*":
        return "const GLint*"
    if ctype == "uint32_t*":
        return "const GLuint*"
    if ctype == "uint8_t*":
        return "const void*"
    raise SystemExit("unhandled type %s %s in %s" % (ctype, pname, fname))


def gl_arg(ctype, pname, fname):
    if ctype == "int32_t":
        if pname in BOOL_PARAMS or fname == "gl_colorMask":
            return "(GLboolean)%s" % pname
        return "(GLint)%s" % pname
    if ctype == "int64_t":
        if fname.startswith("gl_vertexAttrib") or fname.startswith("gl_drawElements"):
            return "(const void*)(intptr_t)%s" % pname
        return "(int64_t)%s" % pname
    if ctype == "uint32_t":
        return "(GLuint)%s" % pname
    if ctype == "uint64_t":
        if pname == "location":
            return "(GLint)(int32_t)(location - 1u)"
        return "(GLuint)%s" % pname
    if ctype == "double":
        return "(GLfloat)%s" % pname
    if ctype == "float*":
        return "(const GLfloat*)%s" % pname
    if ctype == "int32_t*":
        return "(const GLint*)%s" % pname
    if ctype == "uint32_t*":
        return "(const GLuint*)%s" % pname
    if ctype == "uint8_t*":
        if fname == "gl_readPixels":
            return "(void*)%s" % pname
        return "(const void*)%s" % pname
    raise SystemExit("unhandled arg %s %s in %s" % (ctype, pname, fname))


def parse_proto(p):
    m = re.match(r"^(.*?)\s+(gl[A-Za-z0-9_]+)\((.*)\)$", p)
    ret, name, params = m.group(1).strip(), m.group(2), m.group(3).strip()
    plist = []
    if params and params != "void":
        for part in [x.strip() for x in params.split(",") if x.strip()]:
            ctype, pname = part.rsplit(" ", 1)
            plist.append((ctype.strip(), pname))
    return ret, name, plist


def main():
    fns = parse_stub()

    # ---- rename headers ----
    with open(os.path.join(GLDIR, "gl_stub_rename.h"), "w") as f:
        f.write("// Auto-generated by tools/gen_gl_egl_backend.py - do not edit.\n")
        f.write("// Renames every recording-stub entry point so gl_backend.c can export the\n")
        f.write("// real gl_* dispatch symbols under the original names.\n")
        f.write("#ifndef THREE_GL_STUB_RENAME_H\n#define THREE_GL_STUB_RENAME_H\n")
        for n in sorted(fns):
            f.write("#define %s gl_stub_%s\n" % (n, n[3:]))
        # gl_rec_reset is re-exported by gl_backend.c (it also forces stub mode).
        f.write("#define gl_rec_reset gl_stub_rec_reset\n")
        f.write("#endif\n")
    with open(os.path.join(GLDIR, "gl_stub_unrename.h"), "w") as f:
        f.write("// Auto-generated by tools/gen_gl_egl_backend.py - do not edit.\n")
        for n in sorted(fns):
            f.write("#undef %s\n" % n)
        f.write("#undef gl_rec_reset\n")

    # ---- X-macro list of GL entry points ----
    protos = {}  # GL name -> (ret, name, plist)
    generated = []
    for n in sorted(fns):
        if n in SPECIAL:
            continue
        ret, plist = fns[n]
        greal, field = gl_name(n)
        gret = {"void": "void", "int32_t": "GLint", "int64_t": "int64_t",
                "uint64_t": "GLuint"}[ret]
        gplist = []
        for ctype, pname in plist:
            if ctype == "GlContext" or ctype == "size_t":
                continue
            t = gl_type(ctype, pname, n)
            if n == "gl_readPixels" and pname == "pixels":
                t = "void*"
            if ctype == "int64_t" and pname == "offset" and (n.startswith("gl_vertexAttrib") or n.startswith("gl_drawElements")):
                t = "const void*"
            gplist.append((t, pname))
        protos[greal] = (gret, greal, gplist)
        generated.append((n, ret, plist, greal, field))

    for p in SPECIAL_GL:
        ret, name, plist = parse_proto(p)
        if name not in protos:
            protos[name] = (ret, name, plist)

    with open(os.path.join(GLDIR, "gl_egl_api.inc"), "w") as f:
        f.write("// Auto-generated by tools/gen_gl_egl_backend.py - do not edit.\n")
        f.write("// Real GL entry points resolved with dlsym/eglGetProcAddress at init.\n")
        f.write("#define THREE_GL_FUNCS(X) \\\n")
        for name in sorted(protos):
            ret, _, plist = protos[name]
            params = ", ".join("%s a%d" % (t, i) for i, (t, _) in enumerate(plist)) or "void"
            f.write("    X(%s, %s, (%s)) \\\n" % (ret, name, params))
        f.write("\n")
        f.write("typedef struct GlApi {\n")
        for name in sorted(protos):
            ret, _, plist = protos[name]
            params = ", ".join("%s a%d" % (t, i) for i, (t, _) in enumerate(plist)) or "void"
            f.write("    %s (*%s)(%s);\n" % (ret, name, params))
        f.write("} GlApi;\n")
        f.write("static GlApi gl_api;\n")
        f.write("static int32_t gl_api_missing = 0;\n")
        f.write("static int32_t gl_api_loaded = 0;\n")
        f.write("typedef void* (*GlLoadFn)(void* lib, const char* name);\n")
        f.write("static void gl_api_load(GlLoadFn load) {\n")
        f.write("    if (gl_api_loaded) return;\n")
        f.write("    gl_api_missing = 0;\n")
        for name in sorted(protos):
            f.write('    gl_api.%s = (%s (*)(%s))load(NULL, "%s");\n' % (
                name, protos[name][0],
                ", ".join(t for t, _ in protos[name][2]) or "void", name))
            f.write("    if (!gl_api.%s) gl_api_missing++;\n" % name)
        f.write("    gl_api_loaded = 1;\n")
        f.write("}\n")

    # ---- generated wrappers ----
    with open(os.path.join(GLDIR, "gl_egl_wrappers.inc"), "w") as f:
        f.write("// Auto-generated by tools/gen_gl_egl_backend.py - do not edit.\n")
        f.write("// Simple dispatch wrappers: real GL when the EGL backend is active, otherwise\n")
        f.write("// the recording stub (exact same semantics as before Phase B).\n")
        for n, ret, plist, greal, field in generated:
            sig = ", ".join("%s %s" % (t, p) for t, p in plist)
            f.write("%s %s(%s) {\n" % (ret, n, sig))
            if ret == "void":
                f.write("    if (!gl_backend_active_real()) { gl_stub_%s(%s); return; }\n" % (
                    n[3:], ", ".join(p for _, p in plist)))
            else:
                f.write("    if (!gl_backend_active_real()) return (%s)gl_stub_%s(%s);\n" % (
                    ret, n[3:], ", ".join(p for _, p in plist)))
            call_args = []
            for ctype, pname in plist:
                if ctype in ("GlContext", "size_t"):
                    continue
                call_args.append(gl_arg(ctype, pname, n))
            call = "gl_api.%s(%s)" % (greal, ", ".join(call_args))
            if ret == "void":
                f.write("    if (gl_api.%s) %s;\n" % (greal, call))
            else:
                f.write("    if (!gl_api.%s) return (%s)0;\n" % (greal, ret))
                f.write("    return (%s)%s;\n" % (ret, call))
            f.write("}\n\n")

    print("generated %d simple wrappers, %d special, %d GL entry points" % (
        len(generated), len(fns) - len(generated), len(protos)))


if __name__ == "__main__":
    main()
