# WebGL2 renderer FFI contract (`three.gl`)

`src/renderers/gl/Gl.blood` declares `three.gl.Gl`, an `extern service` that
covers every WebGL2 call made by `three/src/renderers/webgl/*.js` (three.js
r189dev), plus the extension-object calls and a few context/canvas helpers.
This document is the contract between the Blood side and the JS (or native)
glue that implements the `gl_*` imports.

## Service shape

```blood
namespace three.gl

@repr(C) @derive(Copy) pub struct GlContext { pub handle: u64 = 0 }
@repr(C) @derive(Copy) pub struct PrecisionFormat { pub range_min: i32, pub range_max: i32, pub precision: i32 }
@repr(C) @derive(Copy) pub struct ActiveInfo { pub size: i32, pub kind: i32, pub name_len: i32 }

extern service Gl {
    fn createShader(move ctx: GlContext, kind: i32) -> u64 = "gl_createShader"
    ...
}
```

- Each op is named in camelCase after the WebGL method and lowers to the C /
  Wasm import `gl_<op>` (e.g. `Gl.shaderSource` -> `gl_shaderSource`).
  `Gl_tests.blood` has `exercise_all`, which calls every op once so
  `blood check` type-checks the complete signature set.
- Every op takes `move ctx: GlContext` as its first argument. `GlContext` is a
  `@repr(C)` struct holding one `u64`, so it is passed **by value** (one 64-bit
  value). `ctx.handle == 0` is reserved as invalid.
- The service is declared in the shared package, so the package manifest must
  enable FFI for the symbols. This is **already wired** in `package.blood`:
  `caps: [.Stdio]` plus the `ffi` block below (the `common: Link` names
  `src/renderers/gl/gl_stub.c`, the native link stub that returns zeros so
  `blood check` / `blood test` need no driver):

  ```blood
  Package {
      name: "three"
      version: "0.1.0"
      src: "src"
      caps: [.Stdio]
      ffi: .Some { value: Ffi {
          symbols: ["gl_*", "three_*", "blood_*"]
          common: Link { c_sources: ["src/renderers/gl/gl_stub.c"] }
      } }
  }
  ```

  For a `wasm32-unknown-unknown` build the imports must stay undefined until
  the JS glue supplies them, and the linear memory must be exported:

  ```blood
  ffi: .Some { value: Ffi {
      symbols: ["gl_*", "three_*", "blood_*"]
      common: Link { ld_flags: ["--allow-undefined", "--export-memory"] }
  } }
  ```

  (Building for Wasm also needs `wasm-ld`, located via `$BLOOD_WASM_LD` or
  `PATH`; see `blood guide ffi`.)

## Type mapping

| WebGL2 IDL | Blood type | JS side receives |
|---|---|---|
| `GLenum`, `GLint`, `GLsizei`, `GLbitfield`, `GLboolean` | `i32` | number |
| `GLfloat`, `GLclampf`, `GLdouble` | `f64` | number |
| `GLintptr`, `GLsizeiptr` (byte offsets / sizes) | `i64` | BigInt (Wasm) |
| `GLuint` object handle (buffer, texture, program, shader, framebuffer, renderbuffer, vertex array, query, sampler, transform feedback, uniform location, extension object) | `u64` | BigInt; `0` = `null` |
| `GLuint` scalar (`uniform*ui`) | `u32` | number |
| `DOM element` (canvas, image, video, ...) | `u64` opaque handle | BigInt; `0` = `null` |
| string input (names, shader source) | `[u8]` UTF-8 slice | `(ptr: i32, len: i32)` |
| string output (info logs, `VERSION`, shader source) | `mut out: [u8]` + return `i64` | `(ptr, len)`; returns bytes written |
| typed array, fixed element type (`uniform*fv`, `uniformMatrix*fv`, `vertexAttrib*fv`) | `[f32]` | `(ptr, count)` -> `new Float32Array(mem, ptr, count)` |
| typed array, int (`uniform*iv`, `drawBuffers`, `invalidateFramebuffer`, `multiDraw*`) | `[i32]` | `(ptr, count)` -> `new Int32Array(mem, ptr, count)` |
| typed array, uint (`uniform*uiv`) | `[u32]` | `(ptr, count)` -> `new Uint32Array(mem, ptr, count)` |
| typed array, raw bytes (`bufferData`, `bufferSubData`, `texImage*`, `texSubImage*`, `compressedTex*`) | `[u8]` | `(ptr, len_bytes)` -> `new Uint8Array(mem, ptr, len_bytes)` |
| boolean (`colorMask`, `depthMask`, `vertexAttribPointer` normalized, `uniformMatrix*fv` transpose) | `i32` | `0` = false, non-zero = true |

### Slices: pointer + length

Blood `[T]` slices cross the C ABI as `(ptr, len)` where `len` is the number
of **elements**. An empty slice (`len == 0`) must be treated as `null` for
WebGL arguments that accept `null` (e.g. `texImage2D(..., null)` to allocate
storage without uploading pixels). `ptr` is a Wasm linear-memory offset
(`u32`/`i32`); the JS glue must re-create typed-array views after
`memory.grow` (never cache views across calls).

The `[u8]` raw-byte ops are used where WebGL accepts any `ArrayBufferView`:

- `bufferData(ctx, target, data, usage)` / `bufferSubData(ctx, target, dstByteOffset, srcData)`:
  pass a byte view of the attribute/index data. `bufferSubDataRange(...,
  srcOffset, length)` takes offsets **in bytes** into that byte view.
- `texImage2D` / `texImage3D` / `texSubImage2D` / `texSubImage3D` and the
  `compressedTex*` family: pass the pixel buffer as bytes; the glue wraps it
  in `Uint8Array` and hands it to WebGL (WebGL determines element size from
  `format`/`type`). `src_offset` / `src_length` are in bytes; `0, 0` means
  "the whole view" (matches the WebGL2 defaults used by three.js).

### Strings

- Inputs (`shaderSource`, `bindAttribLocation`, `getAttribLocation`,
  `getUniformLocation`, `getUniformBlockIndex`, `getExtension`,
  `getExtensionEnum`) are `[u8]`: UTF-8 bytes, **not** NUL-terminated. Decode
  with `new TextDecoder().decode(new Uint8Array(mem, ptr, len))` (or copy
  into a JS string manually).
- Outputs (`getShaderInfoLog`, `getProgramInfoLog`, `getShaderSource`,
  `getParameterString`, `getTranslatedShaderSource`) write UTF-8 into the
  caller's `mut out: [u8]` and return the number of bytes written (`0` for
  `null`/empty). Write at most `out.len()` bytes; the return value should be
  the number of bytes actually written. Suggested Blood buffer size: 4 KiB for
  logs, 256 B for `VERSION`, 64 KiB for shader source.

## The context and the canvas

The Blood side owns only an opaque `GlContext { handle: u64 }`. The JS glue
owns the real `WebGL2RenderingContext` and the canvas:

- **Supply a canvas:** the host creates the canvas (or receives it from the
  page), calls `canvas.getContext('webgl2', attributes)` and registers the
  resulting context under a fresh non-zero `u64` handle. Blood stores that
  handle in `GlContext.handle` and passes it to every op; the glue looks the
  context up (`contexts.get(Number(ctx))`) and forwards the call.
- `gl_canvas(ctx) -> u64` returns the canvas element's opaque handle (used
  when a texture upload needs the canvas as a source), `gl_canvasWidth(ctx)`
  and `gl_canvasHeight(ctx)` return `canvas.width` / `canvas.height`
  (three.js reads `gl.canvas.width/height` in `WebGLState` and
  `WebGLTextures`).
- DOM sources (`HTMLImageElement`, `HTMLCanvasElement`, `HTMLVideoElement`,
  `ImageBitmap`, `OffscreenCanvas`) are also passed as `u64` handles
  (`texImage2DSource`, `texSubImage2DSource`, `texElementSubImage2D`). The
  glue keeps a handle table for registered elements (`registerElement(el) ->
  u64` is glue-side API, not part of `Gl`).
- `gl_isContextLost(ctx) -> i32` returns 1 when `gl.isContextLost()` is true;
  `gl_finish` / `gl_flush` forward to `gl.finish()` / `gl.flush()`.

A minimal glue skeleton:

```js
export function createGlue(imports) {
  const contexts = new Map();      // u64 handle -> WebGL2RenderingContext
  const handles = new Map();       // u64 handle -> WebGL object / DOM element
  let nextHandle = 1n;

  function ctxOf(h) { return contexts.get(Number(h)); }
  function objOf(h) { return h === 0n ? null : handles.get(Number(h)) ?? null; }
  function reg(o) { if (!o) return 0n; const id = nextHandle++; handles.set(Number(id), o); return id; }
  function bytes(mem, ptr, len) { return len === 0 ? null : new Uint8Array(mem.buffer, ptr, len); }
  function str(mem, ptr, len) { return new TextDecoder().decode(new Uint8Array(mem.buffer, ptr, len)); }
  function outStr(mem, ptr, len, s) {
    const b = new TextEncoder().encode(s ?? '');
    const n = Math.min(b.length, len);
    new Uint8Array(mem.buffer, ptr, n).set(b.subarray(0, n));
    return BigInt(n);
  }
  // Memory: pass the exported WebAssembly.Memory as `mem`.
  // Each import follows the Blood signature, e.g.:
  //   gl_createShader(ctx, kind) -> reg(gl.createShader(kind))
  //   gl_shaderSource(ctx, shader, ptr, len) -> gl.shaderSource(objOf(shader), str(mem, ptr, len))
  //   gl_texImage2D(ctx, target, level, ifmt, w, h, border, fmt, type, ptr, len)
  //     -> gl.texImage2D(target, level, ifmt, w, h, border, fmt, type, bytes(mem, ptr, len))
  //   gl_getShaderInfoLog(ctx, shader, outPtr, outLen) -> outStr(mem, outPtr, outLen, gl.getShaderInfoLog(objOf(shader)))
}
```

Handles: Wasm `u64` crosses the JS boundary as a `BigInt`; map handles to JS
objects (or encode small integers directly). `0n` always means `null`.

## Ops that differ from raw WebGL2

These exist because WebGL overloads or returns non-primitive values; the glue
should forward them to the obvious WebGL2 call:

| Blood op | WebGL2 call |
|---|---|
| `bufferData(ctx, target, data, usage)` | `gl.bufferData(target, byteView, usage)` |
| `bufferDataSize(ctx, target, size, usage)` | `gl.bufferData(target, Number(size), usage)` |
| `bufferSubData(ctx, target, dstByteOffset, srcData)` | `gl.bufferSubData(target, Number(dstByteOffset), byteView)` |
| `bufferSubDataRange(ctx, target, dstByteOffset, srcData, srcOffset, length)` | `gl.bufferSubData(target, Number(dstByteOffset), byteView, Number(srcOffset), Number(length))` |
| `texImage2D(...9 args..., pixels)` | `gl.texImage2D(target, level, ifmt, w, h, border, fmt, type, bytes)` |
| `texImage2DSource(ctx, target, level, ifmt, fmt, type, source)` | `gl.texImage2D(target, level, ifmt, fmt, type, elementOf(source))` |
| `texSubImage2DSource(ctx, target, level, x, y, fmt, type, source)` | `gl.texSubImage2D(target, level, x, y, fmt, type, elementOf(source))` |
| `texElementSubImage2D(ctx, target, level, x, y, image, w, h)` | `gl.texElementSubImage2D(target, level, x, y, elementOf(image), { width: w, height: h })` if present, else no-op |
| `compressedTex*` (with `srcOffset`, `srcLength`) | pass `Number(srcOffset)`, `Number(srcLength)` (0, 0 = full view) |
| `getParameter(ctx, pname) -> i64` | `Number(gl.getParameter(pname))` (booleans -> 1/0) |
| `getParameterInts(ctx, pname, out) -> i32` | `gl.getParameter(pname)` array (e.g. `VIEWPORT`, `SCISSOR_BOX`) copied into `out` as i32; returns count written |
| `getParameterString(ctx, pname, out) -> i64` | `gl.getParameter(pname)` string (e.g. `VERSION`) written as UTF-8; returns bytes written |
| `getProgramParameter` / `getShaderParameter` -> `i64` | `Number(gl.getProgramParameter(...))`; `true`/`false` -> `1`/`0` (three.js compares `=== false`, i.e. `== 0`) |
| `getShaderPrecisionFormat(...) -> PrecisionFormat` | fill `{ range_min: f.rangeMin, range_max: f.rangeMax, precision: f.precision }` returned by value |
| `getActiveAttrib` / `getActiveUniform` -> `ActiveInfo` | `info = gl.getActiveAttrib(program, i)`; write `info.name` UTF-8 into `name`, return `{ size, kind: info.type, name_len: byteLen(info.name) }` |
| `getExtension(ctx, name) -> u64` | `reg(gl.getExtension(name))` (0 if unsupported) |
| `getExtensionEnum(ctx, ext, name) -> i32` | `Number(extObj[name] ?? 0)` (e.g. `MAX_TEXTURE_MAX_ANISOTROPY_EXT`, `COMPRESSED_RGBA_S3TC_DXT5_EXT`, `LOWER_LEFT_EXT`) |
| `multiDrawArraysWEBGL(ctx, ext, mode, firsts, firstsOffset, counts, countsOffset, drawcount)` | `ext.multiDrawArraysWEBGL(mode, int32View(firsts), firstsOffset, int32View(counts), countsOffset, drawcount)` |
| `multiDrawElementsWEBGL(ctx, ext, mode, counts, countsOffset, type, offsets, offsetsOffset, drawcount)` | `ext.multiDrawElementsWEBGL(mode, int32View(counts), countsOffset, type, int32View(offsets), offsetsOffset, drawcount)` |
| `clipControlEXT(ctx, ext, origin, depth)` | `ext.clipControlEXT(origin, depth)` |
| `framebufferTexture2DMultisampleEXT(ctx, ext, target, attachment, textarget, texture, level, samples)` | `ext.framebufferTexture2DMultisampleEXT(target, attachment, textarget, objOf(texture), level, samples)` |
| `renderbufferStorageMultisampleEXT(ctx, ext, target, samples, ifmt, w, h)` | `ext.renderbufferStorageMultisampleEXT(target, samples, ifmt, w, h)` |
| `getTranslatedShaderSource(ctx, ext, shader, out) -> i64` | `ext.getTranslatedShaderSource(objOf(shader))` written to `out` |
| `canvas`, `canvasWidth`, `canvasHeight`, `isContextLost`, `finish`, `flush` | glue-side context/canvas helpers (not WebGL methods) |

## GL constants

`Gl` declares **methods only**. WebGL enum constants (e.g. `gl.TRIANGLES`,
`gl.RGBA`, `gl.UNSIGNED_SHORT`, `gl.MAX_TEXTURE_SIZE`, ...) are plain numbers
in three.js and are not part of this FFI; the renderer port should read them
from `three.constants` / a dedicated GL constants table (or receive them as
`i32` arguments), not from `Gl`.

## Testing without a driver

`src/renderers/gl/Gl_tests.blood` contains `exercise_all(ctx)`, a
`needs { Gl }` function that calls every op once. It is type-checked by
`blood check` but never executed by the tests (calling an op links against
the `gl_*` symbols, which only exist in the glue). The two `test` blocks
assert struct defaults and that `provide { Gl }` wires the extern provider.
`blood check` / `blood test` need the `ffi: .Some { value: Ffi { symbols:
["gl_*", "three_*", "blood_*"] } }` line in `package.blood` (the `three_*`
wildcard admits the `@export("three_webgl_demo")` wasm entry); without the
`gl_*` wildcard the compiler rejects the `extern service`.

## Renderer status and remaining gaps (HEAD `70c5de0`)

This file documents the FFI contract; the Blood-side implementation status of the
WebGL renderer layer is:

**Landed in w92 / audit-33 fixes (`57aa3cc`, `src/renderers/WebGLRendererPipeline.blood`,
`webgl/*`):**

- Attribute / index / VAO / render-target cache keys are interpolated per
  geometry/attribute (`"${geometryId}/$name"`, …) instead of constant strings, and
  `AttributeRef` carries a content fingerprint so changed data re-uploads and re-points
  the VAO. Distinct geometries get distinct VAOs, cached across frames.
- **Single draw path**: `renderObjectDraw` → `renderBufferDirectFull` is the only draw
  path (indexed → `drawElements` / `drawElementsInstanced`, non-indexed →
  `drawArrays` / `drawArraysInstanced`); no duplicate draw calls.
- `WebGLTextures` upload/bind path and `scene.environment` resolution
  (`WebGLEnvironments.getPmrem`) are wired; material map / environment uploads go
  through `WebGLTextures`.
- `InstancedMesh`: `updateGeometry` uploads `instanceMatrix`, sets the
  `instanceMatrix` attribute and divisors, and draws with `drawElementsInstanced`.
- `shadowMap.*` / `premultipliedAlpha` facade↔pipeline sync (`syncFromPipeline`),
  plus VSM blur draws, custom `ShaderMaterial` / `RawShaderMaterial` program linking
  (`registerShaderMaterial`), background mesh draws (`background` / `backgroundCube`
  ShaderLib), `compile` / `compileAsync`, transmission target reuse, and
  `Object3D.onBeforeRender` / `onAfterRender` hooks.
- Tests: `AUDIT33_tests.blood` 11/11, `WebGLRendererFramePath_tests.blood` 4/4,
  `WebGLRendererPipeline_tests.blood` 27/27; audit-35 measured the renderer area at
  703 picked / 702 passed / 1 failed (only the `WGSLNodeBuilder` test).

**Remaining gaps (audit-35 P0/P1, some still open after `70c5de0`):**

- **Material sampler uniforms bind texture 0** — `refreshUniformsCommon` stores
  textures as `Uniform(.I64(textureId))`, but `UniformInput.from_uniform` maps `.I64`
  to `UniformInput.i64` (not `.tex`), so `replayTextureUnits` sees `v.tex == 0` and
  binds `EMPTY_TEXTURE` for `map`, `normalMap`, `envMap`, … Only `texvec` uniforms
  (shadow maps) carry real ids. `registerMesh` also does not derive `MaterialParams`
  from the material's maps (`materialParamsForBase` copies only opacity/side/alphaTest).
- **`scene.environment`** — substituted for every material kind (three.js only
  Standard/Lambert/Phong), no PMREM/intensity/environmentRotation, and the
  `TextureRef` is built with `from_texture` (kind `.Regular`, no images), so cube /
  data / compressed textures never upload (`registerMaterialSlot` also flattens to a
  base `Texture`).
- **Background clear colour space** (A33-8) — `rp.colorSpace` / fog use
  `.LinearSrgb` instead of `getUnlitUniformColorSpace`; output/fog colour space not
  matched.
- **Id-0 geometry registry** — the scene-graph registry is keyed by `object.id`, which
  defaults to `0`; unregistered `"Mesh"`/`"Line"`/`"Points"`/`"Sprite"` objects (and
  objects sharing id 0) fall back to the empty geometry / base material.
- **Facade mirrors** — `WebGLRenderer` keeps a copy of the pipeline subsystems and
  syncs back via `syncFromPipeline` after `render()`; facade fields set between
  frames (`shadowMap.*`, clear colour, textures) rely on that mirror.
- **`setAnimationLoop` host wiring** — `WebGLAnimation` needs the host rAF bridge
  (`setCallbacks` with `requestFrame`/`cancelFrame`) and a host tick calling
  `onAnimationFrame(time, frame)`; there is no built-in loop driver.
- **BatchedMesh** — registered (`registerBatchedMesh`) but `renderBufferDirectFull`
  has no batched multiDraw/indirect branch; it draws once as a normal mesh.
- **Morph targets** — `WebGLMorphtargets.update` returns a synthetic texture id that is
  never uploaded; skin/batching texture handles default to 0 until registered.
- **InstancedMesh public registration** — no `registerInstancedMesh`; callers must
  register the mesh and rewrite the registry entry (pipeline supports it).
- **Misc** — `getProgram` hard-codes `precision = "highp"` and an empty
  `ExtensionInfo`; rect-area LTC tables are not in `UniformsLib`; material arrays /
  groups, custom sort comparators, `Material.onBeforeRender` / `scene.onBeforeRender`,
  and program variants (full re-selection) stay simplified; `Gl` still misses 11
  three.js `gl.*` names (queries, transform feedback, `getContextAttributes`,
  `makeXRCompatible`, `getSupportedExtensions`); only a recording stub (no real GL
  driver) has been exercised.
