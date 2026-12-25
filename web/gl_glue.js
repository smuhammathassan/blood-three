// web/gl_glue.js
//
// Browser / Wasm host glue for the `three.gl.Gl` extern service
// (src/renderers/gl/Gl.blood, contract in docs/renderer-webgl.md).
//
// `createGlue()` returns an object with `imports` — an import object holding
// all 173 `gl_*` functions the Blood wasm module (wasm32-unknown-unknown,
// --emit cdylib, --export-memory) imports. Every function forwards to a real
// WebGL2RenderingContext looked up from the `GlContext { handle: u64 }` first
// argument.
//
// ABI notes (see docs/renderer-webgl.md and docs/renderer-webgl-glue-notes.md):
//  - ctx: GlContext is one u64 -> BigInt. 0n = invalid.
//  - GLenum/GLint/GLsizei/GLbitfield/GLboolean -> i32 -> number.
//  - GLfloat/GLclampf/GLdouble -> f64 -> number.
//  - GLintptr/GLsizeiptr -> i64 -> BigInt.  Returns i64 -> BigInt.
//  - GLuint object handles -> u64 -> BigInt. 0n = null (WebGL null).
//  - [u8] / [f32] / [i32] / [u32] slices -> (ptr: number, len: number) where
//    len is the ELEMENT count and ptr is a byte offset into wasm linear memory.
//  - [u8] out buffers: UTF-8 bytes written in place; op returns BigInt(bytes).
//  - Struct returns (PrecisionFormat, ActiveInfo): wasm32 C ABI returns structs
//    larger than 8 bytes through a hidden leading sret pointer (first wasm arg
//    is a number, ctx follows as BigInt).  If the compiler instead uses
//    multi-value returns the JS function is called without the hidden pointer
//    and returns an Array, which WebAssembly JS API turns into the multi-value
//    result.  Both forms are handled at call time.
//
// Typed-array views over wasm memory are created fresh on every call, so a
// `memory.grow` between calls never leaves a stale/detached view behind.

const TD = new TextDecoder('utf-8');
const TE = new TextEncoder();

/** Names tried (in order) for an exported no-argument/ctx entry in the wasm. */
export const ENTRY_CANDIDATES = [
  'three_webgl_demo',
  'three_demo',
  'three_main',
  'blood_main',
  'main',
];

export function createGlue() {
  /** @type {Map<number, {gl: WebGL2RenderingContext, canvas: any, canvasHandle: bigint}>} */
  const contexts = new Map();
  /** @type {Map<number, any>} */ // handle -> WebGL object / DOM element
  const handles = new Map();
  /** @type {WeakMap<object, bigint>} */ // DOM element -> handle
  const elementHandles = new WeakMap();
  /** @type {WeakMap<object, bigint>} */ // WebGL2 context -> handle
  const ctxHandles = new WeakMap();
  let nextHandle = 1n;
  /** @type {WebAssembly.Memory | null} */
  let mem = null;

  // ------------------------------------------------------------------ handles

  function reg(o) {
    if (o === null || o === undefined) return 0n;
    const id = nextHandle++;
    handles.set(Number(id), o);
    return id;
  }
  function objOf(h) {
    if (h === 0n || h === 0) return null;
    const o = handles.get(Number(h));
    return o === undefined ? null : o;
  }
  function forget(h) {
    if (h !== 0n && h !== 0) handles.delete(Number(h));
  }
  /** Register a DOM element (canvas, img, video, ImageBitmap, ...) -> u64. */
  function registerElement(el) {
    if (!el) return 0n;
    let h = elementHandles.get(el);
    if (h === undefined) {
      h = reg(el);
      elementHandles.set(el, h);
    }
    return h;
  }

  // ------------------------------------------------------------------- memory

  function attachMemory(m) {
    if (!m || !(m.buffer instanceof ArrayBuffer)) {
      throw new Error('gl_glue: attachMemory expects the wasm exported WebAssembly.Memory (build with --export-memory)');
    }
    mem = m;
  }
  function needMem() {
    if (!mem) throw new Error('gl_glue: wasm memory is not attached yet (call glue.attachMemory(instance.exports.memory))');
    return mem.buffer;
  }
  /** Fresh UTF-8 view over a (ptr, len) slice. */
  function readBytes(ptr, len) {
    if (len === 0) return new Uint8Array(0);
    return new Uint8Array(needMem(), ptr, len);
  }
  /** (ptr, len) -> JS string (UTF-8, not NUL terminated). */
  function readStr(ptr, len) {
    if (len === 0) return '';
    return TD.decode(new Uint8Array(needMem(), ptr, len));
  }
  function readF32(ptr, count) {
    return new Float32Array(needMem(), ptr, count);
  }
  function readI32(ptr, count) {
    return new Int32Array(needMem(), ptr, count);
  }
  function readU32(ptr, count) {
    return new Uint32Array(needMem(), ptr, count);
  }
  /** Write bytes (or a string, UTF-8 encoded) into wasm memory; returns count. */
  function writeBytes(ptr, len, src) {
    const b = typeof src === 'string' ? TE.encode(src) : src;
    const n = Math.min(b.length, len);
    if (n > 0) new Uint8Array(needMem(), ptr, n).set(b.subarray(0, n));
    return n;
  }
  /** Write a string into an out [u8] buffer; returns BigInt(bytes written). */
  function writeStr(ptr, len, s) {
    return BigInt(writeBytes(ptr, len, s == null ? '' : String(s)));
  }
  /** Write an array of numbers into an out [i32] buffer; returns count. */
  function writeI32(ptr, len, arr) {
    const n = Math.min(arr.length, len);
    if (n > 0) new Int32Array(needMem(), ptr, n).set(arr.subarray ? arr.subarray(0, n) : arr.slice(0, n));
    return n;
  }

  // -------------------------------------------------------------- conversions

  function C(h) {
    const rec = contexts.get(Number(h));
    if (!rec) throw new Error(`gl_glue: unknown GlContext handle ${String(h)}`);
    return rec.gl;
  }
  function ctxRec(h) {
    const rec = contexts.get(Number(h));
    if (!rec) throw new Error(`gl_glue: unknown GlContext handle ${String(h)}`);
    return rec;
  }
  // WebGL null-able data: empty slice -> null (texImage2D(..., null) allocates).
  function dataOrNull(ptr, len) {
    return len === 0 ? null : new Uint8Array(needMem(), ptr, len);
  }
  // Data that WebGL does not accept as null (bufferData, bufferSubData, ...):
  // empty slice -> empty Uint8Array.
  function dataOrEmpty(ptr, len) {
    return len === 0 ? new Uint8Array(0) : new Uint8Array(needMem(), ptr, len);
  }
  function num(v) {
    if (typeof v === 'bigint') return Number(v);
    if (typeof v === 'boolean') return v ? 1 : 0;
    return Number(v);
  }
  function big(v) {
    if (typeof v === 'boolean') return v ? 1n : 0n;
    if (typeof v === 'bigint') return v;
    const x = Number(v);
    return Number.isFinite(x) ? BigInt(Math.trunc(x)) : 0n;
  }

  // -------------------------------------------------------------- createContext

  /**
   * Create a WebGL2RenderingContext on `canvas` and register it under a fresh
   * u64 handle. Returns the handle (0n if WebGL2 is unavailable).
   */
  function createContext(canvas, attributes = {}) {
    const attrs = {
      alpha: true,
      depth: true,
      stencil: true,
      antialias: true,
      premultipliedAlpha: true,
      preserveDrawingBuffer: false,
      powerPreference: 'default',
      failIfMajorPerformanceCaveat: false,
      ...attributes,
    };
    const gl = canvas.getContext('webgl2', attrs);
    if (!gl) return 0n;
    const known = ctxHandles.get(gl);
    if (known !== undefined) return known;
    const handle = nextHandle++;
    const canvasHandle = registerElement(canvas);
    contexts.set(Number(handle), { gl, canvas, canvasHandle });
    ctxHandles.set(gl, handle);
    return handle;
  }
  function getContext(handle) {
    const rec = contexts.get(Number(handle));
    return rec ? rec.gl : null;
  }
  function getCanvas(handle) {
    const rec = contexts.get(Number(handle));
    return rec ? rec.canvas : null;
  }
  /** Release a context handle (does not lose the context). */
  function destroyContext(handle) {
    const rec = contexts.get(Number(handle));
    if (!rec) return;
    contexts.delete(Number(handle));
    ctxHandles.delete(rec.gl);
    handles.delete(Number(handle));
  }

  // ----------------------------------------------------------- struct returns

  // wasm32 C ABI: structs > 8 bytes are returned via a hidden leading pointer
  // (sret). `a[0]` is then a number and `a[1]` (ctx) is a BigInt.
  function isSret(a) {
    return typeof a[0] === 'number' && typeof a[1] === 'bigint';
  }
  function writeStruct(sretPtr, values) {
    const v = new Int32Array(needMem(), sretPtr, values.length);
    for (let k = 0; k < values.length; k++) v[k] = values[k] | 0;
    return sretPtr;
  }
  function activeInfo(method) {
    return function (...a) {
      const sret = isSret(a);
      const o = sret ? 1 : 0;
      const gl = C(a[o]);
      const info = gl[method](objOf(a[o + 1]), a[o + 2]);
      let vals = [0, 0, 0];
      if (info) {
        const enc = TE.encode(info.name);
        const cap = a[o + 4];
        if (cap > 0 && enc.length > 0) {
          const n = Math.min(enc.length, cap);
          new Uint8Array(needMem(), a[o + 3], n).set(enc.subarray(0, n));
        }
        vals = [info.size, info.type, enc.length];
      }
      return sret ? writeStruct(a[0], vals) : vals;
    };
  }
  // ---------------------------------------------------------------- gl imports

  const f = {
    // ---- context / canvas extras ----
    gl_canvas(ctx) { return ctxRec(ctx).canvasHandle; },
    gl_canvasWidth(ctx) { return ctxRec(ctx).canvas.width | 0; },
    gl_canvasHeight(ctx) { return ctxRec(ctx).canvas.height | 0; },
    gl_isContextLost(ctx) { return C(ctx).isContextLost() ? 1 : 0; },
    gl_finish(ctx) { C(ctx).finish(); },
    gl_flush(ctx) { C(ctx).flush(); },

    // ---- state ----
    gl_activeTexture(ctx, texture) { C(ctx).activeTexture(texture); },
    gl_bindBuffer(ctx, target, buffer) { C(ctx).bindBuffer(target, objOf(buffer)); },
    gl_bindBufferBase(ctx, target, index, buffer) { C(ctx).bindBufferBase(target, index, objOf(buffer)); },
    gl_bindFramebuffer(ctx, target, framebuffer) { C(ctx).bindFramebuffer(target, objOf(framebuffer)); },
    gl_bindRenderbuffer(ctx, target, renderbuffer) { C(ctx).bindRenderbuffer(target, objOf(renderbuffer)); },
    gl_bindTexture(ctx, target, texture) { C(ctx).bindTexture(target, objOf(texture)); },
    gl_bindVertexArray(ctx, array) { C(ctx).bindVertexArray(objOf(array)); },
    gl_blendColor(ctx, red, green, blue, alpha) { C(ctx).blendColor(red, green, blue, alpha); },
    gl_blendEquation(ctx, mode) { C(ctx).blendEquation(mode); },
    gl_blendEquationSeparate(ctx, modeRGB, modeAlpha) { C(ctx).blendEquationSeparate(modeRGB, modeAlpha); },
    gl_blendFunc(ctx, sfactor, dfactor) { C(ctx).blendFunc(sfactor, dfactor); },
    gl_blendFuncSeparate(ctx, srgb, drgb, salpha, dalpha) { C(ctx).blendFuncSeparate(srgb, drgb, salpha, dalpha); },
    gl_clear(ctx, mask) { C(ctx).clear(mask); },
    gl_clearBufferfv(ctx, buffer, drawbuffer, ptr, count) { C(ctx).clearBufferfv(buffer, drawbuffer, readF32(ptr, count)); },
    gl_clearBufferiv(ctx, buffer, drawbuffer, ptr, count) { C(ctx).clearBufferiv(buffer, drawbuffer, readI32(ptr, count)); },
    gl_clearBufferuiv(ctx, buffer, drawbuffer, ptr, count) { C(ctx).clearBufferuiv(buffer, drawbuffer, readU32(ptr, count)); },
    gl_clearBufferfi(ctx, buffer, drawbuffer, depth, stencil) { C(ctx).clearBufferfi(buffer, drawbuffer, depth, stencil); },
    gl_clearColor(ctx, red, green, blue, alpha) { C(ctx).clearColor(red, green, blue, alpha); },
    gl_clearDepth(ctx, depth) { C(ctx).clearDepth(depth); },
    gl_clearStencil(ctx, s) { C(ctx).clearStencil(s); },
    gl_colorMask(ctx, red, green, blue, alpha) { C(ctx).colorMask(red !== 0, green !== 0, blue !== 0, alpha !== 0); },
    gl_cullFace(ctx, mode) { C(ctx).cullFace(mode); },
    gl_depthFunc(ctx, func) { C(ctx).depthFunc(func); },
    gl_depthMask(ctx, flag) { C(ctx).depthMask(flag !== 0); },
    gl_disable(ctx, cap) { C(ctx).disable(cap); },
    gl_enable(ctx, cap) { C(ctx).enable(cap); },
    gl_frontFace(ctx, mode) { C(ctx).frontFace(mode); },
    gl_lineWidth(ctx, width) { C(ctx).lineWidth(width); },
    gl_pixelStorei(ctx, pname, param) { C(ctx).pixelStorei(pname, param); },
    gl_polygonOffset(ctx, factor, units) { C(ctx).polygonOffset(factor, units); },
    gl_scissor(ctx, x, y, width, height) { C(ctx).scissor(x, y, width, height); },
    gl_stencilFunc(ctx, func, ref, mask) { C(ctx).stencilFunc(func, ref, mask); },
    gl_stencilMask(ctx, mask) { C(ctx).stencilMask(mask); },
    gl_stencilOp(ctx, fail, zfail, zpass) { C(ctx).stencilOp(fail, zfail, zpass); },
    gl_viewport(ctx, x, y, width, height) { C(ctx).viewport(x, y, width, height); },

    // ---- buffers ----
    gl_bufferData(ctx, target, dataPtr, dataLen, usage) {
      C(ctx).bufferData(target, dataOrEmpty(dataPtr, dataLen), usage);
    },
    gl_bufferDataSize(ctx, target, size, usage) {
      C(ctx).bufferData(target, Number(size), usage);
    },
    gl_bufferSubData(ctx, target, dstByteOffset, srcPtr, srcLen) {
      C(ctx).bufferSubData(target, Number(dstByteOffset), dataOrEmpty(srcPtr, srcLen));
    },
    gl_bufferSubDataRange(ctx, target, dstByteOffset, srcPtr, srcLen, srcOffset, length) {
      C(ctx).bufferSubData(target, Number(dstByteOffset), dataOrEmpty(srcPtr, srcLen), Number(srcOffset), Number(length));
    },

    // ---- programs / shaders ----
    gl_attachShader(ctx, program, shader) { C(ctx).attachShader(objOf(program), objOf(shader)); },
    gl_bindAttribLocation(ctx, program, index, namePtr, nameLen) {
      C(ctx).bindAttribLocation(objOf(program), index, readStr(namePtr, nameLen));
    },
    gl_compileShader(ctx, shader) { C(ctx).compileShader(objOf(shader)); },
    gl_createProgram(ctx) { return reg(C(ctx).createProgram()); },
    gl_createShader(ctx, kind) { return reg(C(ctx).createShader(kind)); },
    gl_deleteProgram(ctx, program) { C(ctx).deleteProgram(objOf(program)); forget(program); },
    gl_deleteShader(ctx, shader) { C(ctx).deleteShader(objOf(shader)); forget(shader); },
    gl_detachShader(ctx, program, shader) { C(ctx).detachShader(objOf(program), objOf(shader)); },
    gl_getAttribLocation(ctx, program, namePtr, nameLen) {
      return C(ctx).getAttribLocation(objOf(program), readStr(namePtr, nameLen)) | 0;
    },
    gl_getProgramParameter(ctx, program, pname) {
      return big(C(ctx).getProgramParameter(objOf(program), pname));
    },
    gl_getShaderParameter(ctx, shader, pname) {
      return big(C(ctx).getShaderParameter(objOf(shader), pname));
    },
    gl_getProgramInfoLog(ctx, program, outPtr, outLen) {
      return writeStr(outPtr, outLen, C(ctx).getProgramInfoLog(objOf(program)));
    },
    gl_getShaderInfoLog(ctx, shader, outPtr, outLen) {
      return writeStr(outPtr, outLen, C(ctx).getShaderInfoLog(objOf(shader)));
    },
    gl_getShaderSource(ctx, shader, outPtr, outLen) {
      return writeStr(outPtr, outLen, C(ctx).getShaderSource(objOf(shader)));
    },
    gl_getShaderPrecisionFormat(...a) {
      const sret = isSret(a);
      const o = sret ? 1 : 0;
      const pf = C(a[o]).getShaderPrecisionFormat(a[o + 1], a[o + 2]);
      const vals = pf ? [pf.rangeMin | 0, pf.rangeMax | 0, pf.precision | 0] : [0, 0, 0];
      return sret ? writeStruct(a[0], vals) : vals;
    },
    gl_getActiveAttrib: activeInfo('getActiveAttrib'),
    gl_getActiveUniform: activeInfo('getActiveUniform'),
    gl_getUniformLocation(ctx, program, namePtr, nameLen) {
      return reg(C(ctx).getUniformLocation(objOf(program), readStr(namePtr, nameLen)));
    },
    gl_getUniformBlockIndex(ctx, program, namePtr, nameLen) {
      return C(ctx).getUniformBlockIndex(objOf(program), readStr(namePtr, nameLen)) | 0;
    },
    gl_linkProgram(ctx, program) { C(ctx).linkProgram(objOf(program)); },
    gl_shaderSource(ctx, shader, srcPtr, srcLen) {
      C(ctx).shaderSource(objOf(shader), readStr(srcPtr, srcLen));
    },
    gl_uniformBlockBinding(ctx, program, blockIndex, blockBinding) {
      C(ctx).uniformBlockBinding(objOf(program), blockIndex, blockBinding);
    },
    gl_useProgram(ctx, program) { C(ctx).useProgram(objOf(program)); },

    // ---- uniforms ----
    gl_uniform1f(ctx, loc, x) { C(ctx).uniform1f(objOf(loc), x); },
    gl_uniform1fv(ctx, loc, ptr, count) { C(ctx).uniform1fv(objOf(loc), readF32(ptr, count)); },
    gl_uniform1i(ctx, loc, x) { C(ctx).uniform1i(objOf(loc), x); },
    gl_uniform1iv(ctx, loc, ptr, count) { C(ctx).uniform1iv(objOf(loc), readI32(ptr, count)); },
    gl_uniform1ui(ctx, loc, v) { C(ctx).uniform1ui(objOf(loc), v >>> 0); },
    gl_uniform1uiv(ctx, loc, ptr, count) { C(ctx).uniform1uiv(objOf(loc), readU32(ptr, count)); },
    gl_uniform2f(ctx, loc, x, y) { C(ctx).uniform2f(objOf(loc), x, y); },
    gl_uniform2fv(ctx, loc, ptr, count) { C(ctx).uniform2fv(objOf(loc), readF32(ptr, count)); },
    gl_uniform2i(ctx, loc, x, y) { C(ctx).uniform2i(objOf(loc), x, y); },
    gl_uniform2iv(ctx, loc, ptr, count) { C(ctx).uniform2iv(objOf(loc), readI32(ptr, count)); },
    gl_uniform2ui(ctx, loc, x, y) { C(ctx).uniform2ui(objOf(loc), x >>> 0, y >>> 0); },
    gl_uniform2uiv(ctx, loc, ptr, count) { C(ctx).uniform2uiv(objOf(loc), readU32(ptr, count)); },
    gl_uniform3f(ctx, loc, x, y, z) { C(ctx).uniform3f(objOf(loc), x, y, z); },
    gl_uniform3fv(ctx, loc, ptr, count) { C(ctx).uniform3fv(objOf(loc), readF32(ptr, count)); },
    gl_uniform3i(ctx, loc, x, y, z) { C(ctx).uniform3i(objOf(loc), x, y, z); },
    gl_uniform3iv(ctx, loc, ptr, count) { C(ctx).uniform3iv(objOf(loc), readI32(ptr, count)); },
    gl_uniform3ui(ctx, loc, x, y, z) { C(ctx).uniform3ui(objOf(loc), x >>> 0, y >>> 0, z >>> 0); },
    gl_uniform3uiv(ctx, loc, ptr, count) { C(ctx).uniform3uiv(objOf(loc), readU32(ptr, count)); },
    gl_uniform4f(ctx, loc, x, y, z, w) { C(ctx).uniform4f(objOf(loc), x, y, z, w); },
    gl_uniform4fv(ctx, loc, ptr, count) { C(ctx).uniform4fv(objOf(loc), readF32(ptr, count)); },
    gl_uniform4i(ctx, loc, x, y, z, w) { C(ctx).uniform4i(objOf(loc), x, y, z, w); },
    gl_uniform4iv(ctx, loc, ptr, count) { C(ctx).uniform4iv(objOf(loc), readI32(ptr, count)); },
    gl_uniform4ui(ctx, loc, x, y, z, w) { C(ctx).uniform4ui(objOf(loc), x >>> 0, y >>> 0, z >>> 0, w >>> 0); },
    gl_uniform4uiv(ctx, loc, ptr, count) { C(ctx).uniform4uiv(objOf(loc), readU32(ptr, count)); },
    gl_uniformMatrix2fv(ctx, loc, transpose, ptr, count) { C(ctx).uniformMatrix2fv(objOf(loc), transpose !== 0, readF32(ptr, count)); },
    gl_uniformMatrix3fv(ctx, loc, transpose, ptr, count) { C(ctx).uniformMatrix3fv(objOf(loc), transpose !== 0, readF32(ptr, count)); },
    gl_uniformMatrix4fv(ctx, loc, transpose, ptr, count) { C(ctx).uniformMatrix4fv(objOf(loc), transpose !== 0, readF32(ptr, count)); },

    // ---- textures ----
    gl_generateMipmap(ctx, target) { C(ctx).generateMipmap(target); },
    gl_texParameterf(ctx, target, pname, param) { C(ctx).texParameterf(target, pname, param); },
    gl_texParameteri(ctx, target, pname, param) { C(ctx).texParameteri(target, pname, param); },
    gl_texStorage2D(ctx, target, levels, internalformat, width, height) {
      C(ctx).texStorage2D(target, levels, internalformat, width, height);
    },
    gl_texStorage3D(ctx, target, levels, internalformat, width, height, depth) {
      C(ctx).texStorage3D(target, levels, internalformat, width, height, depth);
    },
    gl_texImage2D(ctx, target, level, internalformat, width, height, border, format, type, ptr, len) {
      C(ctx).texImage2D(target, level, internalformat, width, height, border, format, type, dataOrNull(ptr, len));
    },
    gl_texImage2DSource(ctx, target, level, internalformat, format, type, source) {
      C(ctx).texImage2D(target, level, internalformat, format, type, objOf(source));
    },
    gl_texImage3D(ctx, target, level, internalformat, width, height, depth, border, format, type, ptr, len) {
      C(ctx).texImage3D(target, level, internalformat, width, height, depth, border, format, type, dataOrNull(ptr, len));
    },
    gl_texSubImage2D(ctx, target, level, xoffset, yoffset, width, height, format, type, ptr, len) {
      C(ctx).texSubImage2D(target, level, xoffset, yoffset, width, height, format, type, dataOrNull(ptr, len));
    },
    gl_texSubImage2DSource(ctx, target, level, xoffset, yoffset, format, type, source) {
      C(ctx).texSubImage2D(target, level, xoffset, yoffset, format, type, objOf(source));
    },
    gl_copyTexSubImage2D(ctx, target, level, xoffset, yoffset, x, y, width, height) {
      C(ctx).copyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
    },
    gl_copyTexSubImage3D(ctx, target, level, xoffset, yoffset, zoffset, x, y, width, height) {
      C(ctx).copyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height);
    },
    gl_texSubImage3D(ctx, target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, ptr, len) {
      C(ctx).texSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, dataOrNull(ptr, len));
    },
    gl_texElementSubImage2D(ctx, target, level, x, y, image, width, height) {
      // Non-standard element upload used by some engines' texture paths; only
      // forward when the context actually provides it, otherwise no-op.
      const gl = C(ctx);
      if (typeof gl.texElementSubImage2D === 'function') {
        gl.texElementSubImage2D(target, level, x, y, objOf(image), { width, height });
      }
    },
    gl_compressedTexImage2D(ctx, target, level, internalformat, width, height, border, ptr, len, srcOffset, srcLength) {
      C(ctx).compressedTexImage2D(target, level, internalformat, width, height, border, dataOrEmpty(ptr, len), Number(srcOffset), Number(srcLength));
    },
    gl_compressedTexImage3D(ctx, target, level, internalformat, width, height, depth, border, ptr, len, srcOffset, srcLength) {
      C(ctx).compressedTexImage3D(target, level, internalformat, width, height, depth, border, dataOrEmpty(ptr, len), Number(srcOffset), Number(srcLength));
    },
    gl_compressedTexSubImage2D(ctx, target, level, xoffset, yoffset, width, height, format, ptr, len, srcOffset, srcLength) {
      C(ctx).compressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, dataOrEmpty(ptr, len), Number(srcOffset), Number(srcLength));
    },
    gl_compressedTexSubImage3D(ctx, target, level, xoffset, yoffset, zoffset, width, height, depth, format, ptr, len, srcOffset, srcLength) {
      C(ctx).compressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, dataOrEmpty(ptr, len), Number(srcOffset), Number(srcLength));
    },

    // ---- framebuffers / renderbuffers ----
    gl_createFramebuffer(ctx) { return reg(C(ctx).createFramebuffer()); },
    gl_createRenderbuffer(ctx) { return reg(C(ctx).createRenderbuffer()); },
    gl_createTexture(ctx) { return reg(C(ctx).createTexture()); },
    gl_deleteFramebuffer(ctx, framebuffer) { C(ctx).deleteFramebuffer(objOf(framebuffer)); forget(framebuffer); },
    gl_deleteRenderbuffer(ctx, renderbuffer) { C(ctx).deleteRenderbuffer(objOf(renderbuffer)); forget(renderbuffer); },
    gl_deleteTexture(ctx, texture) { C(ctx).deleteTexture(objOf(texture)); forget(texture); },
    gl_framebufferRenderbuffer(ctx, target, attachment, rbTarget, renderbuffer) {
      C(ctx).framebufferRenderbuffer(target, attachment, rbTarget, objOf(renderbuffer));
    },
    gl_framebufferTexture2D(ctx, target, attachment, textarget, texture, level) {
      C(ctx).framebufferTexture2D(target, attachment, textarget, objOf(texture), level);
    },
    gl_framebufferTextureLayer(ctx, target, attachment, texture, level, layer) {
      C(ctx).framebufferTextureLayer(target, attachment, objOf(texture), level, layer);
    },
    gl_readBuffer(ctx, src) { C(ctx).readBuffer(src); },
    gl_renderbufferStorage(ctx, target, internalformat, width, height) {
      C(ctx).renderbufferStorage(target, internalformat, width, height);
    },
    gl_renderbufferStorageMultisample(ctx, target, samples, internalformat, width, height) {
      C(ctx).renderbufferStorageMultisample(target, samples, internalformat, width, height);
    },
    gl_blitFramebuffer(ctx, sx0, sy0, sx1, sy1, dx0, dy0, dx1, dy1, mask, filter) {
      C(ctx).blitFramebuffer(sx0, sy0, sx1, sy1, dx0, dy0, dx1, dy1, mask, filter);
    },
    gl_invalidateFramebuffer(ctx, target, ptr, count) {
      C(ctx).invalidateFramebuffer(target, readI32(ptr, count));
    },
    gl_drawBuffers(ctx, ptr, count) {
      C(ctx).drawBuffers(readI32(ptr, count));
    },

    // ---- buffers / vertex arrays (objects) ----
    gl_createBuffer(ctx) { return reg(C(ctx).createBuffer()); },
    gl_createVertexArray(ctx) { return reg(C(ctx).createVertexArray()); },
    gl_deleteBuffer(ctx, buffer) { C(ctx).deleteBuffer(objOf(buffer)); forget(buffer); },
    gl_deleteVertexArray(ctx, array) { C(ctx).deleteVertexArray(objOf(array)); forget(array); },

    // ---- vertex attributes ----
    gl_disableVertexAttribArray(ctx, index) { C(ctx).disableVertexAttribArray(index); },
    gl_enableVertexAttribArray(ctx, index) { C(ctx).enableVertexAttribArray(index); },
    gl_vertexAttrib1fv(ctx, index, ptr, count) { C(ctx).vertexAttrib1fv(index, readF32(ptr, count)); },
    gl_vertexAttrib2fv(ctx, index, ptr, count) { C(ctx).vertexAttrib2fv(index, readF32(ptr, count)); },
    gl_vertexAttrib3fv(ctx, index, ptr, count) { C(ctx).vertexAttrib3fv(index, readF32(ptr, count)); },
    gl_vertexAttrib4fv(ctx, index, ptr, count) { C(ctx).vertexAttrib4fv(index, readF32(ptr, count)); },
    gl_vertexAttribDivisor(ctx, index, divisor) { C(ctx).vertexAttribDivisor(index, divisor); },
    gl_vertexAttribIPointer(ctx, index, size, type, stride, offset) {
      C(ctx).vertexAttribIPointer(index, size, type, stride, Number(offset));
    },
    gl_vertexAttribPointer(ctx, index, size, type, normalized, stride, offset) {
      C(ctx).vertexAttribPointer(index, size, type, normalized !== 0, stride, Number(offset));
    },

    // ---- drawing ----
    gl_drawArrays(ctx, mode, first, count) { C(ctx).drawArrays(mode, first, count); },
    gl_drawArraysInstanced(ctx, mode, first, count, instanceCount) {
      C(ctx).drawArraysInstanced(mode, first, count, instanceCount);
    },
    gl_drawElements(ctx, mode, count, type, offset) {
      C(ctx).drawElements(mode, count, type, Number(offset));
    },
    gl_drawElementsInstanced(ctx, mode, count, type, offset, instanceCount) {
      C(ctx).drawElementsInstanced(mode, count, type, Number(offset), instanceCount);
    },

    // ---- queries ----
    gl_createQuery(ctx) { return reg(C(ctx).createQuery()); },
    gl_deleteQuery(ctx, query) { C(ctx).deleteQuery(objOf(query)); forget(query); },
    gl_beginQuery(ctx, target, query) { C(ctx).beginQuery(target, objOf(query)); },
    gl_endQuery(ctx, target) { C(ctx).endQuery(target); },
    gl_getQueryParameter(ctx, query, pname) { return big(C(ctx).getQueryParameter(objOf(query), pname)); },
    // ---- transform feedback ----
    gl_beginTransformFeedback(ctx, primitiveMode) { C(ctx).beginTransformFeedback(primitiveMode); },
    gl_endTransformFeedback(ctx) { C(ctx).endTransformFeedback(); },
    gl_transformFeedbackVaryings(ctx, program, ptr, len, bufferMode) {
      const s = readStr(ptr, len);
      const varyings = s.length === 0 ? [] : s.split('\0');
      C(ctx).transformFeedbackVaryings(objOf(program), varyings, bufferMode);
    },
    gl_getError(ctx) { return C(ctx).getError() | 0; },
    gl_getParameter(ctx, pname) { return big(C(ctx).getParameter(pname)); },
    gl_getParameterInts(ctx, pname, outPtr, outLen) {
      const v = C(ctx).getParameter(pname);
      if (v === null || v === undefined) return 0;
      if (typeof v === 'number' || typeof v === 'boolean') {
        return writeI32(outPtr, outLen, [num(v)]);
      }
      // ArrayLike (Int32Array, Float32Array, Uint32Array, ...) -> i32 out
      const n = Math.min(v.length >>> 0, outLen);
      if (n > 0) {
        const out = new Int32Array(needMem(), outPtr, n);
        for (let k = 0; k < n; k++) out[k] = num(v[k]);
      }
      return n;
    },
    gl_getParameterString(ctx, pname, outPtr, outLen) {
      const v = C(ctx).getParameter(pname);
      if (typeof v !== 'string') return 0n;
      return writeStr(outPtr, outLen, v);
    },
    gl_readPixels(ctx, x, y, width, height, format, type, ptr, len) {
      const buf = len > 0 ? new Uint8Array(needMem(), ptr, len) : null;
      C(ctx).readPixels(x, y, width, height, format, type, buf);
    },
    gl_getBufferSubData(ctx, target, srcByteOffset, ptr, len) {
      const dst = new Uint8Array(needMem(), ptr, len);
      C(ctx).getBufferSubData(target, Number(srcByteOffset), dst);
    },

    // ---- sync objects ----
    gl_fenceSync(ctx, condition, flags) { return reg(C(ctx).fenceSync(condition, flags)); },
    gl_clientWaitSync(ctx, sync, flags, timeout) {
      return C(ctx).clientWaitSync(objOf(sync), flags, Number(timeout)) | 0;
    },
    gl_deleteSync(ctx, sync) { C(ctx).deleteSync(objOf(sync)); forget(sync); },

    // ---- context attributes / XR ----
    gl_getContextAttributes(ctx, outPtr, outLen) {
      const a = C(ctx).getContextAttributes() || {};
      const vals = [
        a.alpha, a.depth, a.stencil, a.antialias,
        a.premultipliedAlpha, a.preserveDrawingBuffer,
        a.failIfMajorPerformanceCaveat, a.desynchronized,
      ].map((x) => (x ? 1 : 0));
      return writeI32(outPtr, outLen, vals);
    },
    gl_makeXRCompatible(ctx) {
      const gl = C(ctx);
      if (typeof gl.makeXRCompatible !== 'function') return 0;
      try {
        const p = gl.makeXRCompatible();
        if (p && typeof p.catch === 'function') p.catch(() => {});
        return 1;
      } catch (err) {
        return 0;
      }
    },

    // ---- extensions ----
    gl_getSupportedExtensions(ctx, outPtr, outLen) {
      const ext = C(ctx).getSupportedExtensions() || [];
      return writeStr(outPtr, outLen, ext.join('\n'));
    },
    gl_getExtension(ctx, namePtr, nameLen) {
      return reg(C(ctx).getExtension(readStr(namePtr, nameLen)));
    },
    gl_getExtensionEnum(ctx, ext, namePtr, nameLen) {
      const o = objOf(ext);
      if (!o) return 0;
      const v = o[readStr(namePtr, nameLen)];
      return typeof v === 'number' ? v | 0 : 0;
    },
    gl_multiDrawArraysWEBGL(ctx, ext, mode, firstsPtr, firstsLen, firstsOffset, countsPtr, countsLen, countsOffset, drawcount) {
      const o = objOf(ext);
      if (!o || typeof o.multiDrawArraysWEBGL !== 'function') return;
      o.multiDrawArraysWEBGL(mode, readI32(firstsPtr, firstsLen), firstsOffset, readI32(countsPtr, countsLen), countsOffset, drawcount);
    },
    gl_multiDrawElementsWEBGL(ctx, ext, mode, countsPtr, countsLen, countsOffset, type, offsetsPtr, offsetsLen, offsetsOffset, drawcount) {
      const o = objOf(ext);
      if (!o || typeof o.multiDrawElementsWEBGL !== 'function') return;
      o.multiDrawElementsWEBGL(mode, readI32(countsPtr, countsLen), countsOffset, type, readI32(offsetsPtr, offsetsLen), offsetsOffset, drawcount);
    },
    gl_clipControlEXT(ctx, ext, origin, depth) {
      const o = objOf(ext);
      if (o && typeof o.clipControlEXT === 'function') o.clipControlEXT(origin, depth);
    },
    gl_framebufferTexture2DMultisampleEXT(ctx, ext, target, attachment, textarget, texture, level, samples) {
      const o = objOf(ext);
      if (o && typeof o.framebufferTexture2DMultisampleEXT === 'function') {
        o.framebufferTexture2DMultisampleEXT(target, attachment, textarget, objOf(texture), level, samples);
      }
    },
    gl_renderbufferStorageMultisampleEXT(ctx, ext, target, samples, internalformat, width, height) {
      const o = objOf(ext);
      if (o && typeof o.renderbufferStorageMultisampleEXT === 'function') {
        o.renderbufferStorageMultisampleEXT(target, samples, internalformat, width, height);
      }
    },
    gl_getTranslatedShaderSource(ctx, ext, shader, outPtr, outLen) {
      const o = objOf(ext);
      if (!o || typeof o.getTranslatedShaderSource !== 'function') return 0n;
      return writeStr(outPtr, outLen, o.getTranslatedShaderSource(objOf(shader)));
    },
  };
  // Import object: the wasm import module name is not fixed by the contract
  // ("env" for wasm32-unknown-unknown cdylibs), so answer every module name.
  const imports = new Proxy({ env: f }, {
    get(target, prop) {
      if (prop === 'env') return f;
      if (prop in target) return target[prop];
      return f;
    },
    has() { return true; },
  });

  return {
    imports,
    funcs: f,
    contexts,
    handles,
    attachMemory,
    createContext,
    getContext,
    getCanvas,
    destroyContext,
    registerElement,
    // memory helpers (exported for the Blood side's entry/demo code and tests)
    readStr,
    readBytes,
    readF32,
    readI32,
    readU32,
    writeStr,
    writeBytes,
    writeI32,
    get memory() { return mem; },
  };
}

/**
 * Load a Blood-built wasm module (wasm32-unknown-unknown, cdylib, exported
 * memory, imports `gl_*`) and bind it to `canvas`.
 *
 * @param {string} wasmUrl  URL of the .wasm (e.g. './three.wasm')
 * @param {HTMLCanvasElement|null} canvas
 * @param {{entry?: string, contextAttributes?: object, entryArgs?: (ctx: bigint, glue: object, canvas: any) => any[]}} [options]
 * @returns {Promise<{glue: object, instance: WebAssembly.Instance, exports: object, gl: WebGL2RenderingContext|null, canvas: any, ctxHandle: bigint, entry: string|null, entryResult: any}>}
 */
export async function loadBloodThree(wasmUrl, canvas, options = {}) {
  const glue = createGlue();

  async function instantiate() {
    const response = await fetch(wasmUrl);
    if (!response.ok) throw new Error(`gl_glue: failed to fetch ${wasmUrl} (HTTP ${response.status})`);
    if (typeof WebAssembly.instantiateStreaming === 'function' && !options.noStreaming) {
      try {
        // Clone so we can retry with bytes if streaming fails (wrong MIME type).
        const res = response.clone();
        return await WebAssembly.instantiateStreaming(res, glue.imports);
      } catch (err) {
        // fall through to the ArrayBuffer path; report the byte error if any
      }
    }
    const bytes = await response.arrayBuffer();
    return WebAssembly.instantiate(bytes, glue.imports);
  }

  const result = await instantiate();
  const instance = result instanceof WebAssembly.Instance ? result : result.instance;
  const exports = instance.exports;
  if (!exports.memory) {
    throw new Error('gl_glue: wasm module does not export its memory (build with --export-memory)');
  }
  glue.attachMemory(exports.memory);
  if (typeof exports.__wasm_call_ctors === 'function') exports.__wasm_call_ctors();

  let ctxHandle = 0n;
  let gl = null;
  if (canvas) {
    ctxHandle = glue.createContext(canvas, options.contextAttributes || {});
    if (ctxHandle === 0n) throw new Error('gl_glue: WebGL2 is not available in this browser/canvas');
    gl = glue.getContext(ctxHandle);
  }

  let entry = null;
  if (options.entry) {
    if (typeof exports[options.entry] !== 'function') {
      throw new Error(`gl_glue: exported entry "${options.entry}" not found in wasm module`);
    }
    entry = options.entry;
  } else {
    entry = ENTRY_CANDIDATES.find((n) => typeof exports[n] === 'function') || null;
  }

  let entryResult;
  if (entry) {
    // three_webgl_demo(ctx_handle: u64, canvas_w: u64, canvas_h: u64) takes the
    // canvas size (BigInt) in addition to the context handle; other entries are
    // called with just the context handle unless options.entryArgs overrides it.
    const defaultArgs = entry === 'three_webgl_demo' && canvas
      ? [ctxHandle, BigInt(canvas.width), BigInt(canvas.height)]
      : [ctxHandle];
    const args = options.entryArgs ? options.entryArgs(ctxHandle, glue, canvas) : defaultArgs;
    entryResult = exports[entry](...args);
  }

  return { glue, instance, exports, gl, canvas, ctxHandle, entry, entryResult };
}

export default { createGlue, loadBloodThree, ENTRY_CANDIDATES };
