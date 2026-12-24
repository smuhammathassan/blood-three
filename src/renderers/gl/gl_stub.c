// Auto-generated C stub for the three.gl.Gl extern service (native test linking).
// Returns zeros; the real implementations are the JS/Wasm glue (docs/renderer-webgl.md).
#include <stdint.h>
#include <stddef.h>

typedef struct { uint64_t handle; } GlContext;
typedef struct { int32_t range_min, range_max, precision; } PrecisionFormat;
typedef struct { int32_t size, kind; uint32_t name_len; } ActiveInfo;

uint64_t gl_canvas(GlContext move ctx) { return 0; }
int32_t gl_canvasWidth(GlContext move ctx) { return 0; }
int32_t gl_canvasHeight(GlContext move ctx) { return 0; }
int32_t gl_isContextLost(GlContext move ctx) { return 0; }
void gl_finish(GlContext move ctx) {}
void gl_flush(GlContext move ctx) {}
void gl_activeTexture(GlContext move ctx, int32_t texture) {}
void gl_bindBuffer(GlContext move ctx, int32_t target, uint64_t buffer) {}
void gl_bindBufferBase(GlContext move ctx, int32_t target, int32_t index, uint64_t buffer) {}
void gl_bindFramebuffer(GlContext move ctx, int32_t target, uint64_t framebuffer) {}
void gl_bindRenderbuffer(GlContext move ctx, int32_t target, uint64_t renderbuffer) {}
void gl_bindTexture(GlContext move ctx, int32_t target, uint64_t texture) {}
void gl_bindVertexArray(GlContext move ctx, uint64_t array) {}
void gl_blendColor(GlContext move ctx, double red, double green, double blue, double alpha) {}
void gl_blendEquation(GlContext move ctx, int32_t mode) {}
void gl_blendEquationSeparate(GlContext move ctx, int32_t mode_rgb, int32_t mode_alpha) {}
void gl_blendFunc(GlContext move ctx, int32_t sfactor, int32_t dfactor) {}
void gl_blendFuncSeparate(GlContext move ctx, int32_t sfactor_rgb, int32_t dfactor_rgb, int32_t sfactor_alpha, int32_t dfactor_alpha) {}
void gl_clearColor(GlContext move ctx, double red, double green, double blue, double alpha) {}
void gl_clearDepth(GlContext move ctx, double depth) {}
void gl_clearStencil(GlContext move ctx, int32_t s) {}
void gl_colorMask(GlContext move ctx, int32_t red, int32_t green, int32_t blue, int32_t alpha) {}
void gl_cullFace(GlContext move ctx, int32_t mode) {}
void gl_depthFunc(GlContext move ctx, int32_t func) {}
void gl_depthMask(GlContext move ctx, int32_t flag) {}
void gl_disable(GlContext move ctx, int32_t cap) {}
void gl_enable(GlContext move ctx, int32_t cap) {}
void gl_frontFace(GlContext move ctx, int32_t mode) {}
void gl_lineWidth(GlContext move ctx, double width) {}
void gl_pixelStorei(GlContext move ctx, int32_t pname, int32_t param) {}
void gl_polygonOffset(GlContext move ctx, double factor, double units) {}
void gl_scissor(GlContext move ctx, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_stencilFunc(GlContext move ctx, int32_t func, int32_t ref, int32_t mask) {}
void gl_stencilMask(GlContext move ctx, int32_t mask) {}
void gl_stencilOp(GlContext move ctx, int32_t fail, int32_t zfail, int32_t zpass) {}
void gl_viewport(GlContext move ctx, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_bufferData(GlContext move ctx, int32_t target, const uint8_t* data, size_t data_len, int32_t usage) {}
void gl_bufferDataSize(GlContext move ctx, int32_t target, int64_t size, int32_t usage) {}
void gl_bufferSubData(GlContext move ctx, int32_t target, int64_t dst_byte_offset, const uint8_t* src_data, size_t src_data_len) {}
void gl_bufferSubDataRange(GlContext move ctx, int32_t target, int64_t dst_byte_offset, const uint8_t* src_data, size_t src_data_len, int64_t src_offset, int64_t length) {}
void gl_attachShader(GlContext move ctx, uint64_t program, uint64_t shader) {}
void gl_bindAttribLocation(GlContext move ctx, uint64_t program, int32_t index, const uint8_t* name, size_t name_len) {}
void gl_compileShader(GlContext move ctx, uint64_t shader) {}
uint64_t gl_createProgram(GlContext move ctx) { return 0; }
uint64_t gl_createShader(GlContext move ctx, int32_t kind) { return 0; }
void gl_deleteProgram(GlContext move ctx, uint64_t program) {}
void gl_deleteShader(GlContext move ctx, uint64_t shader) {}
void gl_detachShader(GlContext move ctx, uint64_t program, uint64_t shader) {}
int32_t gl_getAttribLocation(GlContext move ctx, uint64_t program, const uint8_t* name, size_t name_len) { return 0; }
int64_t gl_getProgramParameter(GlContext move ctx, uint64_t program, int32_t pname) { return 0; }
int64_t gl_getShaderParameter(GlContext move ctx, uint64_t shader, int32_t pname) { return 0; }
int64_t gl_getProgramInfoLog(GlContext move ctx, uint64_t program, const uint8_t* mut out, size_t mut out_len) { return 0; }
int64_t gl_getShaderInfoLog(GlContext move ctx, uint64_t shader, const uint8_t* mut out, size_t mut out_len) { return 0; }
int64_t gl_getShaderSource(GlContext move ctx, uint64_t shader, const uint8_t* mut out, size_t mut out_len) { return 0; }
PrecisionFormat gl_getShaderPrecisionFormat(GlContext move ctx, int32_t shader_type, int32_t precision_type) { PrecisionFormat r = {0}; return r; }
ActiveInfo gl_getActiveAttrib(GlContext move ctx, uint64_t program, int32_t index, const uint8_t* mut name, size_t mut name_len) { ActiveInfo r = {0}; return r; }
ActiveInfo gl_getActiveUniform(GlContext move ctx, uint64_t program, int32_t index, const uint8_t* mut name, size_t mut name_len) { ActiveInfo r = {0}; return r; }
uint64_t gl_getUniformLocation(GlContext move ctx, uint64_t program, const uint8_t* name, size_t name_len) { return 0; }
int32_t gl_getUniformBlockIndex(GlContext move ctx, uint64_t program, const uint8_t* name, size_t name_len) { return 0; }
void gl_linkProgram(GlContext move ctx, uint64_t program) {}
void gl_shaderSource(GlContext move ctx, uint64_t shader, const uint8_t* source, size_t source_len) {}
void gl_uniformBlockBinding(GlContext move ctx, uint64_t program, int32_t block_index, int32_t block_binding) {}
void gl_useProgram(GlContext move ctx, uint64_t program) {}
void gl_uniform1f(GlContext move ctx, uint64_t location, double x) {}
void gl_uniform1fv(GlContext move ctx, uint64_t location, const float* v, size_t v_len) {}
void gl_uniform1i(GlContext move ctx, uint64_t location, int32_t x) {}
void gl_uniform1iv(GlContext move ctx, uint64_t location, const int32_t* v, size_t v_len) {}
void gl_uniform1ui(GlContext move ctx, uint64_t location, uint32_t v) {}
void gl_uniform1uiv(GlContext move ctx, uint64_t location, const uint32_t* v, size_t v_len) {}
void gl_uniform2f(GlContext move ctx, uint64_t location, double x, double y) {}
void gl_uniform2fv(GlContext move ctx, uint64_t location, const float* v, size_t v_len) {}
void gl_uniform2i(GlContext move ctx, uint64_t location, int32_t x, int32_t y) {}
void gl_uniform2iv(GlContext move ctx, uint64_t location, const int32_t* v, size_t v_len) {}
void gl_uniform2ui(GlContext move ctx, uint64_t location, uint32_t x, uint32_t y) {}
void gl_uniform2uiv(GlContext move ctx, uint64_t location, const uint32_t* v, size_t v_len) {}
void gl_uniform3f(GlContext move ctx, uint64_t location, double x, double y, double z) {}
void gl_uniform3fv(GlContext move ctx, uint64_t location, const float* v, size_t v_len) {}
void gl_uniform3i(GlContext move ctx, uint64_t location, int32_t x, int32_t y, int32_t z) {}
void gl_uniform3iv(GlContext move ctx, uint64_t location, const int32_t* v, size_t v_len) {}
void gl_uniform3ui(GlContext move ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z) {}
void gl_uniform3uiv(GlContext move ctx, uint64_t location, const uint32_t* v, size_t v_len) {}
void gl_uniform4f(GlContext move ctx, uint64_t location, double x, double y, double z, double w) {}
void gl_uniform4fv(GlContext move ctx, uint64_t location, const float* v, size_t v_len) {}
void gl_uniform4i(GlContext move ctx, uint64_t location, int32_t x, int32_t y, int32_t z, int32_t w) {}
void gl_uniform4iv(GlContext move ctx, uint64_t location, const int32_t* v, size_t v_len) {}
void gl_uniform4ui(GlContext move ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z, uint32_t w) {}
void gl_uniform4uiv(GlContext move ctx, uint64_t location, const uint32_t* v, size_t v_len) {}
void gl_uniformMatrix2fv(GlContext move ctx, uint64_t location, int32_t transpose, const float* value, size_t value_len) {}
void gl_uniformMatrix3fv(GlContext move ctx, uint64_t location, int32_t transpose, const float* value, size_t value_len) {}
void gl_uniformMatrix4fv(GlContext move ctx, uint64_t location, int32_t transpose, const float* value, size_t value_len) {}
void gl_generateMipmap(GlContext move ctx, int32_t target) {}
void gl_texParameterf(GlContext move ctx, int32_t target, int32_t pname, double param) {}
void gl_texParameteri(GlContext move ctx, int32_t target, int32_t pname, int32_t param) {}
void gl_texStorage2D(GlContext move ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height) {}
void gl_texStorage3D(GlContext move ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height, int32_t depth) {}
void gl_texImage2D(GlContext move ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, int32_t format, int32_t kind, const uint8_t* pixels, size_t pixels_len) {}
void gl_texImage2DSource(GlContext move ctx, int32_t target, int32_t level, int32_t internalformat, int32_t format, int32_t kind, uint64_t source) {}
void gl_texImage3D(GlContext move ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, int32_t format, int32_t kind, const uint8_t* pixels, size_t pixels_len) {}
void gl_texSubImage2D(GlContext move ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, int32_t kind, const uint8_t* pixels, size_t pixels_len) {}
void gl_texSubImage2DSource(GlContext move ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t format, int32_t kind, uint64_t source) {}
void gl_texSubImage3D(GlContext move ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, int32_t kind, const uint8_t* pixels, size_t pixels_len) {}
void gl_texElementSubImage2D(GlContext move ctx, int32_t target, int32_t level, int32_t x, int32_t y, uint64_t image, int32_t width, int32_t height) {}
void gl_compressedTexImage2D(GlContext move ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, const uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexImage3D(GlContext move ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, const uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexSubImage2D(GlContext move ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, const uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexSubImage3D(GlContext move ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, const uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
uint64_t gl_createFramebuffer(GlContext move ctx) { return 0; }
uint64_t gl_createRenderbuffer(GlContext move ctx) { return 0; }
uint64_t gl_createTexture(GlContext move ctx) { return 0; }
void gl_deleteFramebuffer(GlContext move ctx, uint64_t framebuffer) {}
void gl_deleteRenderbuffer(GlContext move ctx, uint64_t renderbuffer) {}
void gl_deleteTexture(GlContext move ctx, uint64_t texture) {}
void gl_framebufferRenderbuffer(GlContext move ctx, int32_t target, int32_t attachment, int32_t renderbuffer_target, uint64_t renderbuffer) {}
void gl_framebufferTexture2D(GlContext move ctx, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level) {}
void gl_renderbufferStorage(GlContext move ctx, int32_t target, int32_t internalformat, int32_t width, int32_t height) {}
void gl_renderbufferStorageMultisample(GlContext move ctx, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {}
void gl_blitFramebuffer(GlContext move ctx, int32_t src_x0, int32_t src_y0, int32_t src_x1, int32_t src_y1, int32_t dst_x0, int32_t dst_y0, int32_t dst_x1, int32_t dst_y1, int32_t mask, int32_t filter) {}
void gl_invalidateFramebuffer(GlContext move ctx, int32_t target, const int32_t* attachments, size_t attachments_len) {}
void gl_drawBuffers(GlContext move ctx, const int32_t* buffers, size_t buffers_len) {}
uint64_t gl_createBuffer(GlContext move ctx) { return 0; }
uint64_t gl_createVertexArray(GlContext move ctx) { return 0; }
void gl_deleteBuffer(GlContext move ctx, uint64_t buffer) {}
void gl_deleteVertexArray(GlContext move ctx, uint64_t array) {}
void gl_disableVertexAttribArray(GlContext move ctx, int32_t index) {}
void gl_enableVertexAttribArray(GlContext move ctx, int32_t index) {}
void gl_vertexAttrib1fv(GlContext move ctx, int32_t index, const float* value, size_t value_len) {}
void gl_vertexAttrib2fv(GlContext move ctx, int32_t index, const float* value, size_t value_len) {}
void gl_vertexAttrib3fv(GlContext move ctx, int32_t index, const float* value, size_t value_len) {}
void gl_vertexAttrib4fv(GlContext move ctx, int32_t index, const float* value, size_t value_len) {}
void gl_vertexAttribDivisor(GlContext move ctx, int32_t index, int32_t divisor) {}
void gl_vertexAttribIPointer(GlContext move ctx, int32_t index, int32_t size, int32_t kind, int32_t stride, int64_t offset) {}
void gl_vertexAttribPointer(GlContext move ctx, int32_t index, int32_t size, int32_t kind, int32_t normalized, int32_t stride, int64_t offset) {}
void gl_drawArrays(GlContext move ctx, int32_t mode, int32_t first, int32_t count) {}
void gl_drawArraysInstanced(GlContext move ctx, int32_t mode, int32_t first, int32_t count, int32_t instance_count) {}
void gl_drawElements(GlContext move ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset) {}
void gl_drawElementsInstanced(GlContext move ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset, int32_t instance_count) {}
int32_t gl_getError(GlContext move ctx) { return 0; }
int64_t gl_getParameter(GlContext move ctx, int32_t pname) { return 0; }
int32_t gl_getParameterInts(GlContext move ctx, int32_t pname, const int32_t* mut out, size_t mut out_len) { return 0; }
int64_t gl_getParameterString(GlContext move ctx, int32_t pname, const uint8_t* mut out, size_t mut out_len) { return 0; }
uint64_t gl_getExtension(GlContext move ctx, const uint8_t* name, size_t name_len) { return 0; }
int32_t gl_getExtensionEnum(GlContext move ctx, uint64_t ext, const uint8_t* name, size_t name_len) { return 0; }
void gl_multiDrawArraysWEBGL(GlContext move ctx, uint64_t ext, int32_t mode, const int32_t* firsts, size_t firsts_len, int32_t firsts_offset, const int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t drawcount) {}
void gl_multiDrawElementsWEBGL(GlContext move ctx, uint64_t ext, int32_t mode, const int32_t* counts, size_t counts_len, int32_t counts_offset, int32_t kind, const int32_t* offsets, size_t offsets_len, int32_t offsets_offset, int32_t drawcount) {}
void gl_clipControlEXT(GlContext move ctx, uint64_t ext, int32_t origin, int32_t depth) {}
void gl_framebufferTexture2DMultisampleEXT(GlContext move ctx, uint64_t ext, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level, int32_t samples) {}
void gl_renderbufferStorageMultisampleEXT(GlContext move ctx, uint64_t ext, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {}
int64_t gl_getTranslatedShaderSource(GlContext move ctx, uint64_t ext, uint64_t shader, const uint8_t* mut out, size_t mut out_len) { return 0; }
