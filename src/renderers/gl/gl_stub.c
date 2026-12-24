// Auto-generated C stub for the three.gl.Gl extern service (native test linking).
// Returns zeros; the real implementations are the JS/Wasm glue (docs/renderer-webgl.md).
#include <stdint.h>
#include <stddef.h>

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
void gl_bindBuffer(GlContext ctx, int32_t target, uint64_t buffer) {}
void gl_bindBufferBase(GlContext ctx, int32_t target, int32_t index, uint64_t buffer) {}
void gl_bindFramebuffer(GlContext ctx, int32_t target, uint64_t framebuffer) {}
void gl_bindRenderbuffer(GlContext ctx, int32_t target, uint64_t renderbuffer) {}
void gl_bindTexture(GlContext ctx, int32_t target, uint64_t texture) {}
void gl_bindVertexArray(GlContext ctx, uint64_t array) {}
void gl_blendColor(GlContext ctx, double red, double green, double blue, double alpha) {}
void gl_blendEquation(GlContext ctx, int32_t mode) {}
void gl_blendEquationSeparate(GlContext ctx, int32_t mode_rgb, int32_t mode_alpha) {}
void gl_blendFunc(GlContext ctx, int32_t sfactor, int32_t dfactor) {}
void gl_blendFuncSeparate(GlContext ctx, int32_t sfactor_rgb, int32_t dfactor_rgb, int32_t sfactor_alpha, int32_t dfactor_alpha) {}
void gl_clear(GlContext ctx, int32_t mask) {}
void gl_clearBufferfv(GlContext ctx, int32_t buffer, int32_t drawbuffer, float* values, size_t values_len) {}
void gl_clearBufferiv(GlContext ctx, int32_t buffer, int32_t drawbuffer, int32_t* values, size_t values_len) {}
void gl_clearBufferuiv(GlContext ctx, int32_t buffer, int32_t drawbuffer, uint32_t* values, size_t values_len) {}
void gl_clearBufferfi(GlContext ctx, int32_t buffer, int32_t drawbuffer, double depth, int32_t stencil) {}
void gl_clearColor(GlContext ctx, double red, double green, double blue, double alpha) {}
void gl_clearDepth(GlContext ctx, double depth) {}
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
void gl_viewport(GlContext ctx, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_bufferData(GlContext ctx, int32_t target, uint8_t* data, size_t data_len, int32_t usage) {}
void gl_bufferDataSize(GlContext ctx, int32_t target, int64_t size, int32_t usage) {}
void gl_bufferSubData(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len) {}
void gl_bufferSubDataRange(GlContext ctx, int32_t target, int64_t dst_byte_offset, uint8_t* src_data, size_t src_data_len, int64_t src_offset, int64_t length) {}
void gl_attachShader(GlContext ctx, uint64_t program, uint64_t shader) {}
void gl_bindAttribLocation(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) {}
void gl_compileShader(GlContext ctx, uint64_t shader) {}
uint64_t gl_createProgram(GlContext ctx) { return 0; }
uint64_t gl_createShader(GlContext ctx, int32_t kind) { return 0; }
void gl_deleteProgram(GlContext ctx, uint64_t program) {}
void gl_deleteShader(GlContext ctx, uint64_t shader) {}
void gl_detachShader(GlContext ctx, uint64_t program, uint64_t shader) {}
int32_t gl_getAttribLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) { return 0; }
int64_t gl_getProgramParameter(GlContext ctx, uint64_t program, int32_t pname) { return 0; }
int64_t gl_getShaderParameter(GlContext ctx, uint64_t shader, int32_t pname) { return 0; }
int64_t gl_getProgramInfoLog(GlContext ctx, uint64_t program, uint8_t* out, size_t out_len) { return 0; }
int64_t gl_getShaderInfoLog(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) { return 0; }
int64_t gl_getShaderSource(GlContext ctx, uint64_t shader, uint8_t* out, size_t out_len) { return 0; }
PrecisionFormat gl_getShaderPrecisionFormat(GlContext ctx, int32_t shader_type, int32_t precision_type) { PrecisionFormat r = {0}; return r; }
ActiveInfo gl_getActiveAttrib(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) { ActiveInfo r = {0}; return r; }
ActiveInfo gl_getActiveUniform(GlContext ctx, uint64_t program, int32_t index, uint8_t* name, size_t name_len) { ActiveInfo r = {0}; return r; }
uint64_t gl_getUniformLocation(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) { return 0; }
int32_t gl_getUniformBlockIndex(GlContext ctx, uint64_t program, uint8_t* name, size_t name_len) { return 0; }
void gl_linkProgram(GlContext ctx, uint64_t program) {}
void gl_shaderSource(GlContext ctx, uint64_t shader, uint8_t* source, size_t source_len) {}
void gl_uniformBlockBinding(GlContext ctx, uint64_t program, int32_t block_index, int32_t block_binding) {}
void gl_useProgram(GlContext ctx, uint64_t program) {}
void gl_uniform1f(GlContext ctx, uint64_t location, double x) {}
void gl_uniform1fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {}
void gl_uniform1i(GlContext ctx, uint64_t location, int32_t x) {}
void gl_uniform1iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {}
void gl_uniform1ui(GlContext ctx, uint64_t location, uint32_t v) {}
void gl_uniform1uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {}
void gl_uniform2f(GlContext ctx, uint64_t location, double x, double y) {}
void gl_uniform2fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {}
void gl_uniform2i(GlContext ctx, uint64_t location, int32_t x, int32_t y) {}
void gl_uniform2iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {}
void gl_uniform2ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y) {}
void gl_uniform2uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {}
void gl_uniform3f(GlContext ctx, uint64_t location, double x, double y, double z) {}
void gl_uniform3fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {}
void gl_uniform3i(GlContext ctx, uint64_t location, int32_t x, int32_t y, int32_t z) {}
void gl_uniform3iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {}
void gl_uniform3ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z) {}
void gl_uniform3uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {}
void gl_uniform4f(GlContext ctx, uint64_t location, double x, double y, double z, double w) {}
void gl_uniform4fv(GlContext ctx, uint64_t location, float* v, size_t v_len) {}
void gl_uniform4i(GlContext ctx, uint64_t location, int32_t x, int32_t y, int32_t z, int32_t w) {}
void gl_uniform4iv(GlContext ctx, uint64_t location, int32_t* v, size_t v_len) {}
void gl_uniform4ui(GlContext ctx, uint64_t location, uint32_t x, uint32_t y, uint32_t z, uint32_t w) {}
void gl_uniform4uiv(GlContext ctx, uint64_t location, uint32_t* v, size_t v_len) {}
void gl_uniformMatrix2fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {}
void gl_uniformMatrix3fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {}
void gl_uniformMatrix4fv(GlContext ctx, uint64_t location, int32_t transpose, float* value, size_t value_len) {}
void gl_generateMipmap(GlContext ctx, int32_t target) {}
void gl_texParameterf(GlContext ctx, int32_t target, int32_t pname, double param) {}
void gl_texParameteri(GlContext ctx, int32_t target, int32_t pname, int32_t param) {}
void gl_texStorage2D(GlContext ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height) {}
void gl_texStorage3D(GlContext ctx, int32_t target, int32_t levels, int32_t internalformat, int32_t width, int32_t height, int32_t depth) {}
void gl_texImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t format, int32_t kind, uint64_t source) {}
void gl_texImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texSubImage2DSource(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t format, int32_t kind, uint64_t source) {}
void gl_copyTexSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_copyTexSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t x, int32_t y, int32_t width, int32_t height) {}
void gl_texSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, int32_t kind, uint8_t* pixels, size_t pixels_len) {}
void gl_texElementSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t x, int32_t y, uint64_t image, int32_t width, int32_t height) {}
void gl_compressedTexImage2D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexImage3D(GlContext ctx, int32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t depth, int32_t border, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexSubImage2D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
void gl_compressedTexSubImage3D(GlContext ctx, int32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset, int32_t width, int32_t height, int32_t depth, int32_t format, uint8_t* data, size_t data_len, int64_t src_offset, int64_t src_length) {}
uint64_t gl_createFramebuffer(GlContext ctx) { return 0; }
uint64_t gl_createRenderbuffer(GlContext ctx) { return 0; }
uint64_t gl_createTexture(GlContext ctx) { return 0; }
void gl_deleteFramebuffer(GlContext ctx, uint64_t framebuffer) {}
void gl_deleteRenderbuffer(GlContext ctx, uint64_t renderbuffer) {}
void gl_deleteTexture(GlContext ctx, uint64_t texture) {}
void gl_framebufferRenderbuffer(GlContext ctx, int32_t target, int32_t attachment, int32_t renderbuffer_target, uint64_t renderbuffer) {}
void gl_framebufferTexture2D(GlContext ctx, int32_t target, int32_t attachment, int32_t textarget, uint64_t texture, int32_t level) {}
void gl_framebufferTextureLayer(GlContext ctx, int32_t target, int32_t attachment, uint64_t texture, int32_t level, int32_t layer) {}
void gl_readBuffer(GlContext ctx, int32_t src) {}
void gl_renderbufferStorage(GlContext ctx, int32_t target, int32_t internalformat, int32_t width, int32_t height) {}
void gl_renderbufferStorageMultisample(GlContext ctx, int32_t target, int32_t samples, int32_t internalformat, int32_t width, int32_t height) {}
void gl_blitFramebuffer(GlContext ctx, int32_t src_x0, int32_t src_y0, int32_t src_x1, int32_t src_y1, int32_t dst_x0, int32_t dst_y0, int32_t dst_x1, int32_t dst_y1, int32_t mask, int32_t filter) {}
void gl_invalidateFramebuffer(GlContext ctx, int32_t target, int32_t* attachments, size_t attachments_len) {}
void gl_drawBuffers(GlContext ctx, int32_t* buffers, size_t buffers_len) {}
uint64_t gl_createBuffer(GlContext ctx) { return 0; }
uint64_t gl_createVertexArray(GlContext ctx) { return 0; }
void gl_deleteBuffer(GlContext ctx, uint64_t buffer) {}
void gl_deleteVertexArray(GlContext ctx, uint64_t array) {}
void gl_disableVertexAttribArray(GlContext ctx, int32_t index) {}
void gl_enableVertexAttribArray(GlContext ctx, int32_t index) {}
void gl_vertexAttrib1fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib2fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib3fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttrib4fv(GlContext ctx, int32_t index, float* value, size_t value_len) {}
void gl_vertexAttribDivisor(GlContext ctx, int32_t index, int32_t divisor) {}
void gl_vertexAttribIPointer(GlContext ctx, int32_t index, int32_t size, int32_t kind, int32_t stride, int64_t offset) {}
void gl_vertexAttribPointer(GlContext ctx, int32_t index, int32_t size, int32_t kind, int32_t normalized, int32_t stride, int64_t offset) {}
void gl_drawArrays(GlContext ctx, int32_t mode, int32_t first, int32_t count) {}
void gl_drawArraysInstanced(GlContext ctx, int32_t mode, int32_t first, int32_t count, int32_t instance_count) {}
void gl_drawElements(GlContext ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset) {}
void gl_drawElementsInstanced(GlContext ctx, int32_t mode, int32_t count, int32_t kind, int64_t offset, int32_t instance_count) {}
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
