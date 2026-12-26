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
  `src/renderers/gl/gl_backend.c`, the Phase B native backend that includes the
  recording stub `gl_stub.c` and falls back to it when EGL is absent, so
  `blood check` / `blood test` need no driver):

  ```blood
  Package {
      name: "three"
      version: "0.1.0"
      src: "src"
      caps: [.Stdio]
      ffi: .Some { value: Ffi {
          symbols: ["gl_*", "three_*", "blood_*"]
          common: Link { c_sources: ["src/renderers/gl/gl_backend.c"] }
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

## Renderer status and remaining gaps (Round 28; full sweep v7 clean — webgl 298/298, common 188/188, renderers recursive 1,041/1,041, 25/25 fresh EGL, 0 failed / 0 refused)

**Landed in Round 28 (Waves 1–2):**
- **`DrawDescriptor` cache + `setProgramFast`** (`WebGLRendererPipeline.blood`): caches
  resolved program & material-prop slots per `(material_id, geometry_id, variantBits)`
  with full invalidation guards (material/geometry/params/lights versions,
  `WebGLPrograms.releaseVersion`, per-material `explicitVersion`, `clippingEpoch`,
  `wireframe`, `vertexColors` + `color.itemSize`, `toneMapped`/`toneMapping`,
  `outputColorSpace`, default RT vs renderTarget, `fog`, clipping counts, `tangent`,
  index presence/version/count) + O(1) `bindingProgramVec`.
- **Material-id draw variant & subsystem fast paths**: `renderObjects` hoists
  `drawMaterial` per bucket; `WebGLAttributes` numeric `geoIndexCache`
  (`getIndexFast`/`updateAndGetIndexFast`); `WebGLState.EnabledCapabilities` bitmask;
  `WebGLUniforms` cached numeric slots; dirty-versioned `syncFromPipeline()` +
  zero-alloc `copyFrom`; `WebGLPipeline.placeholder()`; view-based
  `renderBackgroundWithCamera`/`setupLightsView` (eliminates per-frame Scene tree
  clone); shadow-pass O(N) path index + in-place depth `MaterialParams` cache;
  `WebGLLights` `spotLightMatrix` truncation + zero-alloc stack-index `setupView`;
  id-0 `WebGLGeometries` hashed-key (`"h<hash>/"`) disposal; `WebGLPrograms.releaseProgram`
  destroy-before-pop fix + post-release recompilation.
- **Post-upload CPU texture drop**: `replayTextureUnits` frees CPU pixel `Vec<u8>`
  buffers from renderer copies once `WebGLTextures.isUploadedAtVersion` confirms
  upload (skips `.Video`, preserves metadata, re-uploads cleanly on version bump).
- Measured (stub GL, 1200 meshes): `fullframe` shadows off **695.5 µs** / 133 allocs /
  **91.3 KB** (R25: 2.42 ms / 962 / 1.03 MB); shadows on **808.7 µs** / 164 allocs /
  **146.5 KB** (R25: 4.84 ms / 1 798 / 1.16 MB); `renderBufferDirectFull` **445.4 ns**;
  300-mesh real EGL front-end **0.20–0.27 ms** (**5–6%** of frame; raster 94–95%).

This file documents the FFI contract; the Blood-side implementation status of the
WebGL renderer layer is (Phase A/B/C/D/E status summary is at the end of this
section and in the "Phase B" / "Round 25/26/27" sections below):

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

**Landed in w110 / renderer-gaps pass + w113 audit-36 fixes (`WebGLRendererPipeline.blood`,
`WebGLRenderer.blood`, `webgl/WebGLMorphtargets.blood`, `webgl/WebGLUniforms.blood`, `gl/gl_stub.c`):**

- **Unlit uniform colour space (A33-8)** — `unlitUniformColorSpace(renderer)` mirrors
  `getUnlitUniformColorSpace` (UniformsUtils.js): no render target →
  `renderer.outputColorSpace` (default sRGB); render target bound → working space
  (linear-sRGB; the port's `WebGLRenderTarget` has no `isXRRenderTarget` flag).
  `renderBackground` passes it as `BackgroundRenderParams.colorSpace`, and
  `setProgram` passes it to `refreshFogUniforms` for both built-in and custom fog
  materials. Built-in materials now compile with `USE_FOG` (three.js `Material.fog`
  defaults to true; the port's base `Material` has no `fog` field).
- **Id-0 geometry registry** — `geometryUid(geometry)` returns the explicit non-zero
  `id`, else a content fingerprint (attributes + index + morph attributes) with the
  high bit set (`GEOMETRY_SYNTHETIC_ID_BASE`). `upsertGeometry` and the
  `registerMesh*` / `registerLine` / `registerPoints` / `registerSprite` helpers
  normalize id-0 geometry copies, so distinct id-0 geometries get distinct
  `geometryIndexById` / `geometriesById` slots and distinct `WebGLGeometries` entries.
- **Facade mirrors** — `syncFromPipeline()` (called after `render()` and `compile()`)
  refreshes `state`, `programCache` (`pipeline.programs`), `renderLists`,
  `bindingStates`, `renderStates`, `properties`, `attributes`, `geometries`,
  `objects`, `environments`, `extensions`, `clipping`, `morphtargets`, `background`
  (plus the existing `info`, `textures`, `shadowMap`). `capabilities` is owned by the
  facade and read by the pipeline, so it is always live. The mirrors are snapshots:
  only `shadowMap.*` / `background.premultipliedAlpha` are pushed facade → pipeline
  at the start of `render()`; other facade-side mutations between frames are not
  forwarded.
- **Animation loop host wiring** — `WebGLRenderer.setAnimationLoopHost(context,
  requestFrame, cancelFrame)` installs the host rAF bridge on the owned
  `WebGLAnimation` (the port replacement for `animation.setContext(self)`). With a
  host installed, `setAnimationLoop(Some(cb))` starts the loop
  (`animation.isAnimating`, `animation.requestId`) and `onAnimationFrame(time, frame)`
  delegates to `WebGLAnimation.onAnimationFrame` (re-requests the next frame, then
  invokes the callback). Without a host the loop stores the callback but stays idle.
- **BatchedMesh non-extension loop** — when `WEBGL_multi_draw` is absent, each
  per-range draw uploads the `_gl_DrawID` uniform (`UniformInput.i64(drawIndex)`) so
  `gl_DrawID` selects the batching matrix / indirect entry, matching
  `WebGLRenderer.js:1339-1343`.
- **Morph texture registration** — `WebGLMorphtargets.update` now allocates a distinct
  synthetic texture id per geometry entry (`MorphTextureData.texture_id`).
  `setProgram` registers a `TextureRef` of kind `.DataArray` built by
  `morphTextureRef` (`DataArrayTexture`-shaped RGBA/FLOAT 2D array, depth = morph
  target count, f64 → f32 LE bytes) under that id, so `replayTextureUnits` uploads
  it through `WebGLTextures` (`texImage3D` / `texStorage3D`) and binds a real handle
  for `morphTargetsTexture`.
- **Precision / ExtensionInfo** — `getProgram` fills `RendererInfo.precision` from
  `capabilities.precision` (plus `maxPrecisionHighp/Mediump` and
  `logarithmicDepthBuffer`) and `ExtensionInfo` from
  `extensions.has('WEBGL_clip_cull_distance' | 'WEBGL_multi_draw' |
  'KHR_parallel_shader_compile')`.
- **Gl ops** — the 11 previously missing `gl.*` names (queries, transform feedback,
  `getContextAttributes`, `makeXRCompatible`, `getSupportedExtensions`) are already
  declared in `Gl.blood` (all 114 `gl.*` names used by three.js's WebGL renderer are
  covered), implemented in `gl_stub.c`, and exercised by `Gl_tests.exercise_all`.
- **Tests** — `src/renderers/WebGLRendererGaps_tests.blood` (9/9, incl. audit-36
  setClearColor+clear colour space); FramePath G4
  updated to assert the sRGB-encoded clear colour (three.js
  `WebGLBackground.setClear` → `getRGB(..., outputColorSpace)`).

- **DFG LUT** — `setProgram`'s material refresh sets `dfgLUT` for every material
  whose uniform map declares it (three.js `WebGLRenderer.js:2764-2767`
  `m_uniforms.dfgLUT.value = getDFGLUT()`). `WebGLPipeline.ensureDFGLUT()` lazily
  builds `getDFGLUT()`, registers it as a `.Data` `TextureRef` under the synthetic id
  `DFG_LUT_TEXTURE_ID` (high bit set, since `getDFGLUT()` leaves `Texture.id == 0`)
  and caches it in `dfgLUTTextureId`; the `dfgLUT` sampler therefore binds a real
  non-zero 16x16 RG16F 2D handle instead of texture 0.
- **Clear colour colour space** — `WebGLRenderer._setClear` now converts the clear
  colour through `unlitUniformColorSpace(r)` (`getRGB(..., unlitCS)`) like
  `WebGLBackground.setClear`, so `setClearColor()` / `setClearAlpha()` / `clear()`
  encode to the output colour space on the canvas and stay linear when a render
  target is bound (premultiplied alpha is applied as in WebGLState).

**Landed after the w110/w113 pass (w134 → w142, w136, `304a3d6`):**

- **w134 / w140 display-node quad passes** (section below): `buildNodeQuadShader`
  (node graph → GLSL, MRT via `OutputStruct`), `renderNodeMaterialQuad`,
  `copyTextureToTexture` (GPU `copyTexSubImage2D`/`blitFramebuffer` + CPU DataTexture /
  CompressedTexture + mipmaps), `NodeFrame` display-node `updateBefore` dispatch,
  `TemporalReprojectNode.executePlan` / `DenoiseNode.executePlan`, real camera
  snapshot passed into `executePlan`, PBR quad build options (pipeline lights +
  lighting model/variants), Denoise resize second filter; `QuadMesh.renderNodeMaterial`,
  `Bindings.updateFor*`; gl_stub kinds 21–24 + upload hash.
- **w136 `testbugfix`**: `WebGLTextures` re-uploads when the source fingerprint changes,
  `WebGLRenderer.initTexture` uses the real texture id + targets, `compile` pushes
  live `targetScene` lights before scene lights, `WebGLUniforms` uploads recursive
  struct / struct-array members (WebGLTextures 19/19, WebGLRenderer 16/16, Pipeline
  33/33, FramePath 5/5, Gaps 9/9, AUDIT33 15/15, Pmrem 17/17, webgl 239/239).
- **`304a3d6`**: `compilePipeline` targetScene light push order fixed
  (`WebGLRenderer_tests` 16/16), `EffectComposer` buffer aliasing / `FullScreenQuad.render`
  / `setRenderTarget` auto view in postprocessing (39/39).
- **AUDIT-43 (fixed)** — the quad-pass API is landed and tested; the generated
  shaders had two P0 validity bugs (fixed by **w148**): **P0-1** `buildNodeQuadShader`
  emitted `b.vars`-less `nodeVarN` temporaries; **P0-2** Denoise passes whose output
  struct was wrapped in a `StackNode` were emitted as single-output `gl_FragColor`
  instead of MRT (`layout(location = N) out`); **P1-1** texture id 0 skipped
  (`renderNodeMaterialQuad`); **P1-2** synthetic quad material ids shared the
  pipeline's material-id tables; **P1-3** MRT attachments all used
  `target.texture_options.format`. **w153** closed the follow-ups: TemporalReproject
  resolve/seed are real 2-output MRT graphs (`OutputStruct( vec4 color, float
  frameWeight )`) with full-size accumulate copies, Denoise registers per-attachment
  target formats (`RGFormat` for `alpha`/`normal`/`depth`, `FloatType` for `depth`;
  temporal 4 outputs, alpha filter 2, prepare values + guides), MSAA quad targets are
  resolved after the draw (`p.nodeQuadMultisampleResolves`), and `CubeRenderTarget`'s
  equirect mapping is left at the cube default. The QuadPass tests were strengthened
  (24 blocks) and `ShaderValidity_tests` (w150) validates emitted shader text.
- **AUDIT-44 (fixed by w156 `quadglslfix`)** — real quad-shader checker + negative
  control over emitted display-node GLSL: `saturate` is not valid GLSL → `clamp`;
  the `uv` varying is `vUv`; duplicated `b.vars` declarations deduped; loop header
  emitted before the body; gnd declarations ordered before use; valid Denoise tap
  ids; `tr_uniform` creates stable ids (1,289→20 uniforms instead of one uniform per
  call); synthetic id alignment. glslc-validated **all display + standard shaders:
  0 errors**. QuadPass + ShaderValidity 32/32.
- **AUDIT-45 (fixed by w167 `condfix`)** — glslc pass over all display + standard
  shaders: 0 compile errors; **P0** `ConditionalNode` statement branches (assign /
  var / stack / loop / nested if used as an `If()` body) were emitted as `// return`
  comments → now emitted as real statements inside `if`/`else`; Denoise
  variance/filter/resolve accumulations are real accumulations; **P1** resolve shader
  434 KB → 297 KB (named `trNeighbor`/`trNeighborC` vars instead of re-expanded
  neighbour expressions); gnd validity test added (ConditionalNode 5/5, Denoise
  17/17, Temporal 17/17, ShaderValidity 9/9, QuadPass 24/24).
- **w157 `stubfix`** — `QuadMesh.render` is real (draws through
  `renderNodeMaterialQuad`; `QuadMesh.renderCommon` goes through `renderScene`);
  `CubeRenderTarget.bindRenderer`/`unbindRenderer` attach a pipeline so the id-only
  `fromEquirectangularTexture(renderer_id, texture_id)` overload delegates to the
  real six-face GPU conversion (without a bound pipeline it returns `false`);
  `CubeMapGenerator.fromTextureWith`/`renderWith`/`compile*With` and
  `PMREMGenerator.*With` are real renderer/pipeline entry points.
- **w163 perf round 14** — texture upload ~9× faster (allocs 8.3× fewer, bytes 2.4×
  fewer: no image-data clones, no property-bag clones, xxh64 source fingerprint),
  `WebGLUniforms.upload` 2.4× faster (allocs 18.6× fewer, bytes 13× fewer),
  `EffectComposer.render_dt` ~13% faster; `WebGLRendererFramePath_tests` and related
  suites 147/147.
- **Audits 46–61** — landed (reports in [audits/](audits/); AUDIT-58 = PASS with 5 P2
  fixed by w243/w247; AUDIT-59 fixed by w248-a59fix; AUDIT-60 P1s fixed by w246-a60fix;
  AUDIT-61 = PASS core with findings resolved by w256/w258/w259, remaining minor
  P2-3/4/5 notes):
  - AUDIT-46 (perf 17-era) → fixes in w176/w182/w184/w188 (perf round 20/21,
    `setProgram` write-back, BindingStates duplicate-id first-wins, RenderList rank,
    `key_cache` fingerprint poison).
  - AUDIT-47 (Round 20, w182-a47render) → `indexObjectPaths` duplicate-id first-wins
    (P2, fixed in w182).
  - AUDIT-51 (w182–w188) → P1 assignment-in-expression in physical-all WGSL fixed by
    w194 (statement emission); smoothstep/TAAU/history/iridescence statements
    verified.
  - AUDIT-52/53/54 (Phase A f32, VPS runner) → PASS; P2s folded into w199–w211.
  - AUDIT-55/56 (w209-nodebox) → boxing PASS; P1 unnamed `VarNode` identity fixed by
    w227-varid.
  - **AUDIT-57 (w213-perf23C, report at `b20afc8`) — both P1s + P2 FIXED by
    w230-a57fix**: (1) light payload `valueVersion` fast path never fired with lights
    because `WebGLLights.setup` appended -> `setup` now **truncates every per-type
    state array** (`directional`, `directionalShadow`, `directionalShadowMap`,
    `directionalShadowMatrix`, `spot`, `spotLightMap`, `spotShadow`, `spotShadowMap`,
    `spotLightMatrix`, `rectArea`, `point`, `pointShadow`, `pointShadowMap`,
    `pointShadowMatrix`, `hemi`) before pushing, so the length is exactly this frame's
    layout count (no growth, no stale light uniforms, shrink is automatic) and the
    fast path fires; (2) **P1-NEW** uniform upload view path corrupted array-of-scalar
    / vec2–4 / mat2 uniforms (`applySetterView` `.V1fArray`…`.V4fArray` read `v.nums`
    only, so fixed payloads uploaded zeros; `applySetter` `.M2`/`.M2Array` likewise)
    -> fixed-input array / mat2 / matrix-array uploads read the `v.fixed` payload; P2
    scratch material `version` drift on alphaTest -> `copyMaterialInto` restores the
    scratch `version`. `fullframe_bench` (stub, 1200 meshes) allocs/frame **1196 →
    961** (off) / **4124 → 1797** (on), bytes **1.03 MB / 1.16 MB** (was 1.25 / 2.06),
    checksums unchanged. w230: webgl 244, common 183, all renderer suites pass.
    See [audits/AUDIT-57.md](audits/AUDIT-57.md).
  - **AUDIT-58 (report at `495df66`, on `5da8f0e`) — PASS, 5 P2 notes, no P0/P1**:
    `Texture.to_copy` carries `pmremVersion` (three.js clone resets 0) and copies base
    `compareFunction`; `MaterialReferenceNode` ignores explicit-material texture refs
    (only `material_props` snapshot resolves); `NodeMaterial.setup_environment` always
    `'texture'` for envMap (stale comment); wrapper `get_node_type` returns
    `'texture'`/`'cubeTexture'` not `vec4`; matcapUV/gradientMap `.context(...)` gaps.
    w231 (GLSL) + w237 (WGSL) closed the matcapUV context. **Fixed by w243-a58fix
    (`f6f67a9`) / w247**: `Texture.to_copy` resets `pmremVersion` to 0;
    `MaterialReferenceNode` resolves an explicit-material texture ref from the context
    material; `setup_environment` uses the `cubeTexture` path for a cube-flagged
    envMap; wrapper `get_node_type` returns the setup node type (`vec4`/`float`/`color`).
    Remaining (see [PORT_DEBT.md](PORT_DEBT.md) "Audit-58 P2 notes"): gradientMap
    `.context` unmodelled, explicit standard-material texture refs unrepresentable,
    `TextureNode` type always `vec4`.
  - **AUDIT-59 (report at `d3bbde3`) — P1s + P2s FIXED by w248-a59fix (`0dca39d`)**:
    P1-1 `copyMaterialInto` restored the scratch material version and dropped the source
    `material.version` (so `needsUpdate`/`setAlphaTest` never recompiled) -> `c.version =
    m.version` in `copyMaterialInto`/`copyMaterial`; P1-2 `WebGLLights.setupView`
    indexed lights in traversal order while `setup` sorted them -> `setupView` now
    sorts lights like `setup`; P2-1 `V1fArray` 1-element `F64Vec` uploaded nothing ->
    uploads; P2-2 `destroyGeometryById` decremented `info.memory.geometries` on
    untracked/double dispose -> decrement guarded. Fullframe allocs **962 / 1798**
    (off/on), bytes 1.03 / 1.16 MB, checksums unchanged; webgl **293** incl. audit
    probes, common 183. Remaining notes: `setupView` `lights.clone()` allocation per
    frame; `spotLightMatrix` can grow past the layout count when spots have neither
    shadow nor map (mirrors three.js); shadow-only registration
    (`registerShadowLight` without `registerLight`) no longer reaches the main pass;
    id-0 geometry keys not freed by `destroyGeometryById(0)`. See
    [audits/AUDIT-59.md](audits/AUDIT-59.md).
  - **w238-geodispose — GL buffer leak fixed**: `WebGLAttributes.removeByPrefix(ctx,
    "<id>/")` deletes every fingerprinted key under a geometry id (not just one) and
    `WebGLGeometries` calls it + `WebGLAttributes.invalidateGeometryMemo(id)` on
    geometry dispose, so disposed geometries release all GL buffers and the
    `geometryAttributeKeyCached` memo cannot return a stale key after a same-version
    attribute replacement. Limitation: geometry `id == 0` keys hash under `"0/"`, so
    `removeByPrefix("0/")` would also drop sibling default-id geometries (three.js
    uses a WeakMap); internal code assigns real ids before registration.
  - **w239/w240 tests (independent)**: webgl **287/290+** passing (290 blocks in
    tree; docs agent did not re-run): `WebGLLights` setup / change / shrink (stale
    uniforms removed), `WebGLUniforms` fixed-input array / mat2 / matrix-array
    uploads, light updates across frames, alphaTest scratch-version restore,
    `WebGLGeometries` `destroyGeometryById` / `removeByPrefix` (sibling ids 61 vs 610
    survive), `WebGLAttributes` memo invalidation, `WebGLState` and `WebGLShadowMap`
    suites.

**Phase A/B/C/D/E + perf rounds 12/20/23B/23C/27 (pointers):**

- **Phase A — f32 attribute storage (DONE)** — `AttributeArray.F32` is the default
  for geometry generators, helpers, `InterleavedBuffer`, objects, loaders and
  `GaussianSplatUtils`; `WebGLAttributes` / `WebGLAttributeUtils` upload/hash native
  f32 bytes with no per-element conversion (`attributeFingerprint` hashes native f32
  bits; F32 and f64-rounded F64 attributes fingerprint identically). Memory 8 → 4 B
  per float element. Full notes: [PORT_DEBT.md](PORT_DEBT.md) Phase A.
- **Phase B — native headless GL backend (DONE)** — see "Phase B — native headless
  GL backend (`gl_backend.c`)" below: real EGL/llvmpipe rendering, GLES3 fixes,
  `GlEgl.blood`, stub fallback, `GlEgl_tests` 6/6 + `GlEglBackend_tests` 17/17,
  `tools/render_vps.sh` + [VPS.md](VPS.md). The recording stub remains the default
  fallback when EGL is absent and the backend the renderer tests force
  (`gl_rec_reset`).
- **Phase C — NodeKind boxing (DONE-ish)** — `Node` 768 → 360 B, `NodeKind` 488 →
  80 B (w209); w194 WGSL statement emission (assignment-as-expression eliminated);
  w227 unnamed `VarNode` unique token. WGSL standard graph bytes 116.7 → 63.2 MB,
  physical 147.8 → 69.1 MB, physical-all 302.3 → 154.5 MB; checksums basic
  2302142040 / standard 2190910860 / physical 1461277740 / physical-all 730560930 /
  cached frame 1020. Remaining ideas: `Mat3`/`Mat4` boxing, update-type strings.
- **Phase D — numeric keys/enums on hot paths (DONE-ish)** — Round 12 (w160), Round
  20 (w176: `setProgram` stack/cold-path split, allocation-free matrix uniforms,
  `renderObjects` scratch reuse), Round 23B (w197: numeric `WebGLBindingStates`
  store, `attributeFingerprint` memo, cached uniform node indices, `propsViewInto`,
  light-payload cache + view setters, shadow-pass views/no clones, boundingSphere
  memo, texture replay without copies, `findObjectByIdView`), Round 23C (w213:
  renderPipeline/renderScene in-place lists, scratch material, views). Numbers:
  `fullframe_bench` (stub, 1200 meshes) allocs/frame 42,029 → 1,196 → **961** (off) /
  96,366 → 4,124 → **1,797** (on), bytes 30.3 → 1.25 → **1.03 MB** / 107.9 → 2.06 →
  **1.16 MB** (w230-a57fix; checksums unchanged); `render_bench` `renderObjects`
  100 items 133 → 55 µs, `projectObject+sort` 1000 meshes 272 → 94 µs (faster than
  three.js 157.6 µs), checksums unchanged (100 / 1000 / 600 / 100); real-frame
  front-end 0.55–1.01 ms = **11 %** of the frame, raster 89 %. Remaining ideas (low
  whole-frame payoff): draw descriptor cache, index key string, remaining
  render-orchestration bytes.
- **Phase E — threading + server rendering (DONE)** — process-level frame sharding
  (`bench/render_orbit_bench.blood` + `tools/render_vps.sh` + [VPS.md](VPS.md));
  Blood threads evaluated in Round 23 and not worth it for the front-end. Round 25:
  300 meshes 256x256 4.97 / 7.21 ms (off/on), 640x360 6.27 / 9.37 ms, front-end
  0.55/0.80/0.66/1.01 ms (11 %), threads 1→8 1.8–2.2x. Round 26 levers: shadows
  ~2x, material 1.5–2.9x (Basic 1.0x / Lambert 1.3x / Standard 1.7x / Physical 2.0x
  off; 1.0 / 2.1 / 2.9 / 2.7x on), resolution ~2x, instancing 1.17–1.19x, threads
  2.35x, merged front-end 0.044 ms (was 2.0 ms; merge now competitive ~1.3x baseline
  off). Round 27: `Texture.duplicate()` real-map re-measure, cpuframe checksums
  22809252 / 22633316 / 71072807 / 70669021, raster ~85–90 %. Still untested: Linux
  VPS run, desktop GL 3.3 fallback.
- **Texture.duplicate() note for cloned maps** — Blood's built-in `.clone()` is a
  structural copy that keeps `version == 0`, and `WebGLTextures.setTexture2D` only
  uploads when `version > 0` (same gate as three.js), so a `.clone()` of a fresh
  texture samples black. `Texture.duplicate(t)` (+ `duplicate()` on all 15 subtypes,
  w226) = `Type.default()` + `to_copy`, bumping `version` like three.js `clone()`;
  use it (or `needsUpdate()` after `.clone()`) for cloned maps. The four real-EGL
  benches now use `duplicate()`. See [PORT_DEBT.md](PORT_DEBT.md) "Known
  language-level gaps".
- **Material sweep corrected values (Round 26 w222 + Round 27)** — the original
  Round 26 material sweep had `mat_basic` and `mat_lambert` both reading `45444492`
  because every bench `map` was a version-0 `Texture.clone()` (sampled black), not a
  Lambert/program bug. Corrected (w222, 7-process mins, 640x360): Basic 2.24 ms off /
  2.74 ms on, Lambert 2.92 / 5.46, Standard 3.73 / 7.32, Physical 4.19 / 6.87
  (raster vs Basic 1.0 / 1.3 / 1.7 / 2.0x off; 1.0 / 2.1 / 2.9 / 2.7x on;
  checksums 66441159 / 54513426 / 55199559 / 54844135 off; 66441159 / 54262855 /
  55007056 / 54664068 on); corrected baseline 3.71 / 5.94 ms, checksums 71072807 /
  70669021. Round 27's full 20-config raster run reproduces all those checksums
  exactly (single-run timings under load: Basic 3.06 / 3.58 ms, Lambert 4.99 / 5.86,
  Standard 3.96 / 8.72, Physical 4.78 / 8.00; instanced 3.49 / 12.69, merged 4.61 /
  6.98; baseline 640x360 3.94 / 6.58, 256x256 3.22, 1280x720 7.14, checksums
  71072807 / 70669021 / 22809252 / 284376423).

**Remaining gaps (after w110 + w111 + audit-36 fixes; updated at `18a47c9`; see the
audit list above for the w230/w238/w243/w248 fixes):**

- **Plain `registerMesh` still drops material maps** — `WebGLRendererPipeline.registerMesh`
  only stores `materialParamsForBase(material)` (opacity / side / alphaTest) when the
  material id is not already registered. A `MeshStandardMaterial` (or any material with
  `map` / `normalMap` / `roughnessMap` / `metalnessMap` / `envMap` / roughness /
  metalness / envMapIntensity) passed through plain `registerMesh` is rendered as
  `kind = .Basic` with no maps and no PBR parameters. This is a silent foot-gun that
  differs from three.js (where `WebGLRenderer` reads the material object directly).
  Use `registerMeshStandard(mesh, mat)`, `registerMeshWithMaterialParams(mesh, mat, params)`,
  `registerMeshFromObjectWithParams(mesh, mat, params)`, or the matching
  `registerInstancedMeshStandard` / `registerInstancedMeshWithParams` helpers — these
  derive the full `MaterialParams` (maps + PBR values) from the real material.
- **Material texture binding is fixed** (audit-35's "sampler uniforms bind texture 0"
  is resolved): `WebGLUniforms` `sampler_tex` / `sampler_tex_at` accept the `.I64`
  texture ids stored by `refreshUniformsCommon`, `replayTextureUnits` resolves them
  through `TextureRef` and uploads/binds real GL handles (AUDIT33 A35-1..4).
- **`scene.environment` uploads** — the `TextureRef` for `scene.environment` is built
  with `from_texture` on a base `Texture`; cube / data / compressed environment
  sources only upload when registered with their real `TextureRef` subtype (the
  registered cube alias is flat). `registerMaterialSlot` also flattens material maps
  to a base `Texture`.
- **`scene.environment` PMREM** — implemented for equirectangular, cube and scene
  (`fromSceneGpu` 6-face CubeCamera capture, w115) environments, plus
  `material.envMap` and `backgroundBlurriness > 0` (`BackgroundBlurGenerator` GPU
  path, w115), and non-blurred equirectangular `scene.background` → cube render
  target (`CreateCube`, w117) — see the dedicated sections below.
- **BatchedMesh** — `registerBatchedMesh` stores the batch ranges and textures, but
  batching matrix / indirect / color `DataArrayTexture` uploads are caller-supplied
  handles (`setBatchingTextures`); the port's `BatchedMesh` does not fill
  `_multiDrawStarts/Counts/Count` itself (set them or `to_copy` a populated batch).
  No instanced-batching indirect path.
- **Morph targets** — `instanced` morph branch (`InstancedMesh.morphTexture`) only
  returns the entry id; the instanced morph texture itself is not uploaded, and
  `morphTargetsTextureSize` is not set from the entry. Morph entries are keyed by
  `geometry.id`, so id-0 geometries still share one entry (register geometries with
  explicit ids).
- **InstancedMesh public registration** — the facade has no `registerInstancedMesh`
  wrapper; call it on the pipeline: `r.pipeline.registerInstancedMesh(mesh)` (base
  `MaterialParams`), `registerInstancedMeshWithParams(mesh, mat, params)` or
  `registerInstancedMeshStandard(mesh, mat)` (full PBR material params + maps).
  `registerInstancedMesh` is exercised by AUDIT33 A35-3.
- **Facade push-back** — only `shadowMap` settings and `background.premultipliedAlpha`
  are pushed facade → pipeline before a frame; mutations to the other facade mirrors
  (`r.state`, `r.programCache`, …) are not forwarded.
- **Display-node quad passes (TSL display nodes)** — implemented (w134). The
  WebGL pipeline now executes display-node pass plans:
  1. `WebGLRenderer.renderNodeMaterialQuad( p, material_node, target, quad_mesh,
     width, height )` (pipeline method `WebGLPipeline.renderNodeMaterialQuad` with
     the same arguments) — `buildNodeQuadShader` builds the material's GLSL from its
     node graph (`fragmentNode` directly, or `NodeMaterial.build_with_builder` for a
     full node material): builder `NodeUniform`s become `uniform` declarations +
     `ShaderMaterial` uniform values, sampled `TextureNode`s become `nmTex<N>`
     samplers bound to their texture ids (original names with spaces/slashes are
     rewritten), `OutputStruct` graphs become MRT `layout(location = N) out` outputs
     with GLSL3, everything else writes `gl_FragColor`. The generated program is
     registered as a `ShaderMaterial` and drawn with `drawFullscreenQuadCount`
     (`drawFullscreenQuad` + `WebGLState.drawBuffers( count )`, so every
     `layout(location = N)` output is written) into
     `ensureNodeTargetFramebuffer( target )` (all `count` colour attachments + the
     depth texture when present, per-attachment format/type from the registered
     texture descriptors), restoring framebuffer / viewport / material caches.
     Multisampled node targets (`samples > 0`, no
     `WEBGL_multisampled_render_to_texture`) draw into the multisampled framebuffer
     and are resolved after the draw with `WebGLTextures.updateMultisampleRenderTarget`
     (`blitFramebuffer COLOR_BUFFER_BIT` per attachment); counter
     `p.nodeQuadMultisampleResolves`.
  2. `WebGLRenderer.copyTextureToTexture( p, srcTextureId, dstTextureId, srcRegion,
     dstPosition, level )` (pipeline wrapper without the renderer) — render-target /
     depth textures are copied GPU-side via the scratch `_srcFramebuffer` /
     `_dstFramebuffer`: `framebufferTexture2D` + `copyTexSubImage2D` for level-0
     colour copies, `blitFramebuffer( COLOR_BUFFER_BIT )` for level != 0 and
     `blitFramebuffer( DEPTH_BUFFER_BIT )` for depth textures; `srcRegion` is
     `Vector4( minX, minY, maxX, maxY )`, `dstPosition` `Vector2( x, y )`. GL stub
     records the calls as event kinds 21 (`copyTexSubImage2D`) / 22
     (`blitFramebuffer`). CPU-side textures (level 0, non-depth, not a render-target
     texture, no uploaded properties) take the three.js upload path instead: the
     destination is bound, `pixelStorei` flip/premultiply/alignment set, then
     `texSubImage2D( TEXTURE_2D, 0, dstX, dstY, w, h, glFormat, glType, image.data )`
     for `DataTexture` (and plain image sources) or
     `compressedTexSubImage2D( ..., image.width, image.height, glFormat, image.data )`
     for `CompressedTexture` (mip 0), followed by `generateMipmap` when
     `generateMipmaps && mipmapsAutoUpdate`; GL stub records kinds 23 / 24 plus the
     last upload byte length / hash (`gl_rec_last_upload_len/hash`).
  3. `NodeFrame.update_before_display()` — display nodes registered via
     `add_display_node( id, updateBeforeType )` are scheduled with the FRAME / RENDER /
     OBJECT bookkeeping and return the due ids. `WebGLPipeline.registerTemporalReprojectNode`
     / `registerDenoiseNode` register a node with `p.nodeFrame`;
     `renderPipeline` calls `WebGLRenderer.updateNodeFrameDisplayNodes` before the
     shadow / scene passes, which runs `TemporalReprojectNode.executePlan` /
     `DenoiseNode.executePlan` (state machine + `renderNodeMaterialQuad` for every
     planned pass + `copyTextureToTexture` for every planned copy) at the drawing
     buffer size. The render camera is converted to a `ReprojectionCamera`
     (`display_camera_snapshot`: matrixWorld / matrixWorldInverse / projectionMatrix /
     projectionMatrixInverse / orthographic flag) and passed through
     `updateNodeFrameDisplayNodes` → `executePlan( pipeline, w, h, camera )`, so
     `updateBeforeWithCamera` runs with the real camera: denoise jitter / jitterDelta /
     view-height / footprint / camera world + previous view/projection matrices and
     `_historyValid`; temporal reproject `Reprojection.update` + `update_camera`
     camera / previous-camera uniforms. `DenoiseNode` runs the JS second `_filter`
     chain when the input texture size changes between frames
     (`resizeRefilters`, merged plan at the new size). History rebinding / ping-pong
     swap state is applied by the state machine; counters: `p.displayPassesRun`,
     `p.displayQuadPasses`, `p.displayTextureCopies`, `p.displayHistorySwaps`,
     `p.nodeQuadDraws`, `p.nodeQuadShaders`, `p.textureCopies`,
     `p.copiedTextureSrc/Dst`, `p.nodeQuadMultisampleResolves`.
     `registerTemporalReprojectNode` registers the history/resolve attachments
     (RGBA/HalfFloat colour + RedFormat/HalfFloat frame weight) and
     `TemporalReprojectNode.executePlan` refreshes their descriptors to the current
     target size before the passes / copies; the seed and resolve materials are real
     2-output MRT graphs (`OutputStruct( vec4 color, float frameWeight )`: colour ->
     textures[0], frame weight -> textures[1]; accumulate copies both textures into
     history). `registerDenoiseNode` / `refreshDenoiseNodeTargets` register every
     Denoise target attachment with the format/type of its layout kind (JS
     `createTarget`: `value`/`color`/`fast`/`output`/`normalSpecular` RGBA/HalfFloat,
     `alpha`/`normal` RGFormat/HalfFloat, `depth` RGFormat/FloatType; temporal 4
     outputs, alpha filter 2, prepare values (+ guides when non-temporal)).
     `updateNodeFrameDisplayNodes` only bumps `nodeFrame.render_id` when the host has
     not already advanced it for the current render (`p.lastDisplayRenderId`), so
     RENDER-type display nodes are not skipped on alternating frames.
  4. `QuadMesh.renderNodeMaterial( pipeline, material_node, target, width, height )`
     binds the material and draws through `renderNodeMaterialQuad`; `QuadMesh.render`
     still only records the renderer id (AUDIT-41 item 7, unchanged). `Bindings.updateForRender` /
     `updateForCompute` / `updateSharedForRender` record their passes and counters
     (`renderUpdates`, `computeUpdates`, `sharedUpdates`, last ids).
  `buildNodeQuadShader` receives real `NodeMaterialBuildOptions` from
  `node_quad_build_options( material, p.lightInputs )`: registered pipeline lights are
  converted to `LightsGraphEntry` values and synced into a traversable
  `LightsNode` (`LightsNode.sync( entries, "physical" )`; `LightsNode.setup` builds
  the lighting graph from the entries), PBR node materials
  (`MeshStandardNodeMaterial` / `MeshPhysicalNodeMaterial`, identified by
  `material.type`) get the physical lighting model + metalness/roughness variant
  slots + a lighting context, so a PBR quad emits `lightColor<N>` uniforms and the
  direct/total/outgoing light + Roughness/Metalness/DiffuseContribution flow. TSL
  `color` uniforms are declared as `vec3` in the generated GLSL.
  Limitations: `display_camera_snapshot` leaves `near` / `far` at the
  `ReprojectionCamera` defaults (the flattened `three.cameras.Camera` carries no
  near/far); the denoise second filter is triggered by an input-size change between
  frames (not by a pass-node resize during the same first frame); temporal reproject
  uses the CPU `Reprojection` state (no TSL history node graph); the recording stub
  is the backend the quad-pass tests exercise (the native EGL backend exists since
  Phase B and the real-EGL benches drive the normal `render()` path). Generated quad
  shaders now declare
  every assigned temporary and emit Stack-wrapped `OutputStruct` graphs as MRT
  (AUDIT-43 P0-1/P0-2 fixed by w148); w153 closed the remaining follow-ups (Temporal
  resolve/seed 2-output MRT + full-size accumulate copies, Denoise per-attachment
  target format registration, MSAA quad-target resolve, `CubeRenderTarget`
  equirect mapping left at the cube default); w156 (audit-44) fixed `saturate`→
  `clamp`, `uv`→`vUv`, `b.vars` dedupe, loop header order, gnd declaration order,
  Denoise tap ids and `tr_uniform` bloat (1,289→20 uniforms); w167 (audit-45) fixed
  `ConditionalNode` statement branches, real Denoise accumulations and the resolve
  shader size (434→297 KB).
- **PMREM background** — covered by the recording-stub test `PMREM background:
  ENVMAP_TYPE_PMREM define, PMREM handle bound at box draw, lod uniforms`
  (`WebGLRendererPmrem_tests.blood`): a PMREM cube `scene.backgroundTexture` is bound
  directly (no generation), the `backgroundCube` program emits `ENVMAP_TYPE_PMREM`,
  `ENVMAP_MAX_LOD 5.0`, `ENVMAP_SIZE 128.0`, `backgroundIntensity` /
  `backgroundRotation` uniforms upload, and the PMREM cube handle is bound as
  `samplerCube` at the box draw.
- **Misc** — material arrays / groups, custom sort comparators,
  `Material.onBeforeRender` / `scene.onBeforeRender`, and program variants (full
  re-selection) stay simplified; rect-area LTC tables are not in `UniformsLib`; the
  recording stub remains the default/fallback backend and what the tests force
  (`gl_rec_reset`), while the native EGL/llvmpipe backend (`gl_backend.c`, Phase B)
  is real and exercised by `GlEgl_tests`/`GlEglBackend_tests` and the four real-EGL
  benches; AUDIT-43/44/45 are fixed (w148/w153/w156/w167), audits 46–57 landed and
  fixed (audit-57 P1s/P2 by w230-a57fix), AUDIT-58 P2s fixed by w243/w247, AUDIT-59
  fixed by w248-a59fix, AUDIT-60 P1s fixed by w246-a60fix. `src/renderers/webgl` has
  **294** blocks (w248 reported 293 incl. audit probes; w254-testa59 added 7 audit-59
  regression test blocks in `WebGLRendererPipeline_tests`, `WebGLLights_tests`,
  `WebGLUniforms_tests`, `WebGLGeometries_tests`, committed in `1cef156`; w258-pmremfix
  made `copyTextureOwned`/`copyTextureRef`/`registerMaterialSlot`/`textureSlotRef`
  carry `pmremVersion`, fixing PMREM/background-blur regeneration and the 2 stale
  `Pmrem` tests — `WebGLRendererPmrem_tests` **17/17**; renderers recursive **1,009**
  blocks; webgl **294/294** in sweep v6 at `18a47c9`).

### `scene.environment` / PMREM — implemented (w111)

three.js `WebGLEnvironments.getPMREM(texture)` generates a PMREM cube render target
when the environment is an equirectangular or cube map that is not already a PMREM
texture (or when a render-target texture's `pmremVersion` changed): it renders the
source into a `WebGLCubeRenderTarget` (equirect/cubemap copy pass), then runs the
PMREM convolution passes into a cube render target with only the prefiltered mip
levels (`maxLod = log2(size) - LOD_MIN`, `isPMREMTexture = true`, half-float RGBA,
`CubeReflectionMapping`; note r189dev uses a cube render target with a mip chain
sampled as `ENVMAP_TYPE_PMREM` (`envMapMaxLod` / `envMapSize`), not the older cubeUV
2D-array layout), and caches the target in `pmremMaps`.

What the Blood renderer does now:

- `src/extras/PMREMGenerator.blood` implements the real GPU pipeline on top of the
  renderer pipeline / recording GL stub: `allocateTargetGpu`, `getSourceTargetGpu`,
  `fromEquirectangularGpu`, `fromCubemapGpu`, `fromSceneGpu`, `applyPmremGpu`
  (`PMREMGGXConvolution` for sharp levels, `PMREMGGXIntegration` for the last
  `INTEGRATION_LEVELS` levels), `blurGpu` (`PMREMSphericalGaussianBlur`, two golden-angle
  passes), `compileEquirectangularShaderGpu` / `compileCubemapShaderGpu`,
  `disposeGpu`, plus the embedded GLSL for all five PMREM shaders and `cube_vert`.
  Cube targets are allocated through `WebGLTextures.setupRenderTarget` (6 faces × mip
  levels framebuffers); every pass draws the cube geometry into each face framebuffer
  via `WebGLRenderer.drawFullscreenQuad`, so the GL stub records the shader sources,
  framebuffer binds and draws.
- `WebGLPipeline` owns `pmremGenerator`, `pmremTargets` (generated target descriptors),
  `environmentTexture` (resolved sampler descriptor) and counters
  `pmremGenerations` / `pmremDraws` / `pmremFramebufferBinds` / `pmremPasses`.
- PMREM generation is **lazy**: `renderBackground` only generates when the current
  render list has an environment-consuming material (Standard/Physical/Lambert/Phong
  with no own `envMap`), matching three.js `environments.get(material.envMap ||
  environment, usePMREM)`. `material.envMap` with an equirect/cube mapping on a
  Standard/Physical material is also routed through the PMREM generator and cached in
  `environments.pmremMaps`.
- `getProgram` / `setProgram` sample the resolved PMREM texture (`isPMREMTexture = true`,
  `isRenderTargetTexture = true`, `CubeReflectionMapping`, `envMapIsCube = false`,
  `envMapMaxLod` = mip count − 1, `envMapSize` = face size), register its `TextureRef`
  and bind the generated cube handle; the raw source id is never bound directly.
- `pmremVersion`-driven regeneration reuses the cached PMREM target (same texture id)
  when the source is a render-target texture whose `pmremVersion` changed.
- `pmremFallbacks` stays 0 for equirectangular and cube sources (the counter remains
  for future unsupported subtypes); the old "PMREMGenerator is not implemented"
  warning is gone.

What the Blood renderer does now (w115):

- `PMREMGenerator.fromSceneGpu(g, r, p, scene, sigma, near, far, size, depthBuffer,
  position)` runs the real scene capture: a `CubeCamera(near, far, sourceTarget)` is
  positioned at `position` and each of its six perspective cameras renders the scene
  through `WebGLRenderer.renderPipeline` with the source cube target's face
  framebuffer bound via `setRenderTargetInternal` (autoClear forced on, a null
  background replaced by the renderer clear color, mipmaps frozen for faces 0-4 and
  generated on face 5, caller render target / autoClear / scene.background restored
  afterwards). `g.sceneCaptureFaces` counts captured faces. The optional spherical
  Gaussian blur (`PMREMSphericalGaussianBlur`) and GGX convolution / integration
  passes then run on the captured source target.
- `src/extras/BackgroundBlurGenerator.blood` gained the GPU path
  (`fromTextureGpu`, `copySourceGpu`, `drawCubePassGpu`, `ensureGpuMaterials`,
  `disposeGpu`) with the embedded `BackgroundBlurEquirectangularToCubemap`,
  `BackgroundBlurCubemapToCubemap` and `BackgroundBlur` GLSL. `renderBackground`
  implements `WebGLBackground.getBlurred` for `scene.backgroundBlurriness > 0` on cube
  and equirectangular backgrounds (not PMREM textures): it generates the blurred cube
  render target (size from `blurParams`, source cube target from image detail), caches
  the entry per source texture (`backgroundBlurEntries`: texture id, `pmremVersion`,
  blurriness, target ids), reuses the target when the size matches, regenerates when
  the blurriness or `pmremVersion` changes, and binds the blurred cube texture for the
  background box draw (with `backgroundBlurriness` / `backgroundIntensity` /
  `backgroundRotation` uniforms). `backgroundBlurGenerations` / `backgroundBlurReuses`
  / `backgroundBlurDraws` / `backgroundBlurPasses` count the work; the blurred texture
  id is also stored in `background.blurredMaps`.
- `material.envMap` with an equirectangular / cube mapping on a Standard/Physical
  material is converted through the PMREM generator and the generated PMREM cube is
  bound as the material's `envMap` sampler (tested).

What the Blood renderer does now (w117 — equirectangular background):

- `renderBackground` implements `environments.get(background)` -> `CreateCube`
  (`WebGLCubeRenderTarget.fromEquirectangularTexture`) for non-blurred equirectangular
  `scene.background` textures: `ensureBackgroundCubeTarget` allocates a cube render
  target of size `texture.image.height` (`createEquirectCubeTargetGpu`, texture type /
  colorSpace / minFilter / magFilter / generateMipmaps copied from the source, mapping
  mapped to `CubeReflectionMapping` / `CubeRefractionMapping`), registers the
  `CubemapFromEquirect` copy shader material (`tEquirect` sampler, `equirectUv`
  lookup), and renders all 6 cube faces through `drawEquirectCubePassGpu` on the
  pipeline render path (`drawFullscreenQuad` into each face framebuffer; source
  texture bound with `LinearFilter` during conversion to avoid blurred poles). The
  cube geometry is three.js `BoxGeometry(5,5,5)` (positions ±5) and each of the 6
  face draws uses a real per-face camera: 90° perspective projection
  (`equirectCubeProjectionMatrix`) plus the CubeCamera lookAt view rotation
  (`equirectCubeFaceViewMatrix`, faces +x,-x,+y,-y,+z,-z), with `modelViewMatrix`
  updated per draw. Every face therefore rasterizes its full [-1, 1]² NDC viewport
  and `vWorldDirection = position` (normalized) covers that face's direction range
  for `equirectUv`. The background cube box is a separate unit cube
  (`ensureBackgroundBoxGeometry`, ±0.5) centered on the scene camera and drawn with
  the scene camera's view/projection (`gl_Position.z = gl_Position.w`), as in
  `WebGLBackground`. Covered by the `equirect cube pass: per-face CubeCamera
  projection fills full NDC of all six faces` and `background box draw uses unit
  cube with the scene camera view/projection` tests (AUDIT-39 P1-1). The
  generated cube is registered in `environments.cubeMaps` and the background box draw
  binds the generated cube handle (never the raw source texture). Counters:
  `backgroundCubeGenerations` / `backgroundCubeReuses` / `backgroundCubeDraws` /
  `backgroundCubeFramebufferBinds` / `backgroundCubePasses` (plus test-only
  `backgroundCubeFaceViews` / `backgroundCubeFaceProjections`).
- Cache entries (`backgroundCubeEntries`, `backgroundCubeTargets`) are keyed by
  source texture id and record texture version, mapping and `backgroundRotation`;
  the target is reused when unchanged (same-size target reused and redrawn when the
  version, mapping or rotation changes). Pre-registered cubes
  (`environments.registerCube`) still win when no generated entry exists.
- `backgroundIntensity` / `backgroundRotation` / `backgroundBlurriness` uniforms are
  passed to the `backgroundCube` shader; blurred equirect (`backgroundBlurriness > 0`)
  and raw / PMREM cube backgrounds keep using their existing paths.
- Other texture background kinds: any non-env-mapped `Texture` (including
  `DataTexture`, `VideoTexture`, `CompressedTexture` with `UVMapping`) is drawn with
  the plane background shader via its resolved texture id; cube-mapped textures use
  the box path. Only equirectangular-mapped textures go through the cube conversion.
  `DataTexture`/`VideoTexture` with equirectangular mapping are converted the same way
  as any equirect `Texture` (readiness is `source.height > 0`).

Remaining gaps:

- The equirect→cube render target is created with `depthBuffer = false`
  (`createEquirectCubeTargetGpu`), whereas three.js `WebGLCubeRenderTarget` uses the
  `RenderTarget` default (`depthBuffer: true`). No visual effect for the copy pass
  (identity depth test), but it is a port deviation.
- `DataTexture` / `VideoTexture` upload/update paths themselves are not exercised by
  the background conversion (only their texture descriptors); the recording stub
  remains the default/fallback GL backend (tests force it), the native EGL backend
  is real since Phase B.
- `BackgroundBlur` edge cases: blurred backgrounds built from DataTexture /
  VideoTexture sources and from PMREM textures (three.js `getBlurred` skips
  `isPMREMTexture`) keep the documented limits; background blur cache interplay with
  `backgroundRotation` and `backgroundIntensity` changes is covered only through the
  cache key (id / `pmremVersion` / blurriness).
- `gl_stub.c` records uniform values and draws but returns zeros for queries (no
  driver state); `gl_glue.js` is the real browser WebGL2 implementation and is not
  exercised natively; the native headless backend is `gl_backend.c` (Phase B).

## Phase B — native headless GL backend (`gl_backend.c`)

The `three.gl.Gl` extern service no longer has to be served by a browser: the
package links `src/renderers/gl/gl_backend.c` (instead of `gl_stub.c`), a single
translation unit that implements every `gl_*` symbol with a runtime switch:

- **real backend** — an EGL surfaceless context (`EGL_PLATFORM_SURFACELESS_MESA`)
  on Mesa llvmpipe (OpenGL ES 3.0 first, desktop GL 3.3 core second). `libEGL`
  and `libGLESv2`/`libGL` are `dlopen()`ed on first use and every GL entry point
  is resolved with `dlsym`/`eglGetProcAddress`, so there is **no link-time
  dependency on EGL/GL** and the same binary builds and runs on macOS.
- **recording stub** — `gl_stub.c`, included unchanged with its entry points
  renamed to `gl_stub_*` by the generated `gl_stub_rename.h`; every wrapper
  forwards to it when the real backend is not active, so the recorded events,
  handles, reflection and uniform tracking are identical to before Phase B.

### Files

| file | role |
|---|---|
| `src/renderers/gl/gl_backend.c` | the only C source in `package.blood`; includes the pieces below in order |
| `src/renderers/gl/gl_stub.c` | recording stub (unchanged logic) |
| `src/renderers/gl/gl_stub_rename.h` / `gl_stub_unrename.h` | generated `#define gl_x gl_stub_x` / `#undef` for all 173 service symbols + `gl_rec_reset` |
| `src/renderers/gl/gl_egl_types.h` | GL/EGL typedefs and constants (no system GL headers) |
| `src/renderers/gl/gl_egl_api.inc` | generated `GlApi` function-pointer table + `gl_api_load()` |
| `src/renderers/gl/gl_egl_state.c` | EGL display/context creation, env selection, backend name/reason, `three_gl_init/shutdown/backend_*` |
| `src/renderers/gl/gl_egl_special.c` | hand-written wrappers for string/struct/handle/pointer+offset/WebGL-only ops |
| `src/renderers/gl/gl_egl_wrappers.inc` | generated simple dispatch wrappers (94 ops) |
| `src/renderers/gl/gl_egl_helpers.c` | `three_gl_read_pixels_rgba`, `three_gl_write_ppm`, `gl_rec_reset` override |
| `src/renderers/gl/GlEgl.blood` | `extern service three.gl.GlEgl` exposing the `three_gl_*` helpers to Blood |
| `src/renderers/gl/GlEgl_tests.blood` | dispatch / fallback / readback tests |
| `tools/gen_gl_egl_backend.py` | regenerates the four generated files from `gl_stub.c` |
| `bench/render_cpu_bench.blood` | `bench_render_cpu.main`: renders 64 boxes into a 256x256 `WebGLRenderTarget`, reads back, writes PPM |
| `bench/render_cpu_frame_bench.blood` | `bench_render_cpu_frame.main` (`bench/run.sh cpuframe`): Round 23 full-frame characterization — 300 meshes / 4 material families / 5 lights / 2 DataTextures at 256x256 and 640x360, shadows off/on, real EGL or stub front-end (`THREE_GL_STUB=1`), PPM per config |

After changing `gl_stub.c` (or the Gl service) run
`python3 tools/gen_gl_egl_backend.py` and re-check the generated wrappers.

### Backend selection

Selection happens once, on the first `gl_*` call (or explicitly through
`three_gl_init` / `GlEgl.init` / `GlEgl.backend_available`):

| env | effect |
|---|---|
| `THREE_GL_STUB=1` | force the recording stub |
| `THREE_GL_BACKEND=stub` | force the recording stub |
| `THREE_GL_BACKEND=egl` | try EGL; if it cannot be initialised, fall back to the stub (reason reported by `three_gl_backend_reason`) |
| unset / `auto` | try EGL when `libEGL` loads, else the stub |
| `THREE_GL_DRIVER=llvmpipe` | exported as `GALLIUM_DRIVER` before EGL init (Mesa picks llvmpipe automatically on surfaceless) |
| `LP_NUM_THREADS=N` | read by Mesa llvmpipe directly (worker threads; default = cores) |

`gl_rec_reset()` (called by every stub regression test) always switches to the
recording stub, so existing renderer tests keep asserting recorded events even
on a Linux box that has Mesa installed. `GlEgl.backend_force(mode)` selects
`0 = auto`, `1 = stub`, `2 = EGL` at runtime and returns 1 when EGL is active.

### GLES3 vs desktop GL entry points

The primary context is OpenGL ES 3.x, so the backend never routes to desktop-GL
names that Mesa's `eglGetProcAddress` still resolves to a non-NULL stub raising
`GL_INVALID_OPERATION` (0x502) and doing nothing. `gl_backend_is_gles` records
which API is active and the hand-written wrappers in `gl_egl_special.c` adapt:

| WebGL/GL service op | GLES3 path | desktop GL path |
|---|---|---|
| `clearDepth` | `glClearDepthf` (GLfloat, double cast) | `glClearDepth` (GLdouble), `glClearDepthf` fallback |
| `getBufferSubData` | `glMapBufferRange` (READ) + `memcpy` + `glUnmapBuffer` | `glGetBufferSubData`, map fallback |
| `clipControlEXT` | `glClipControlEXT` (EXT_clip_control) | `glClipControl`, `glClipControlEXT` fallback |
| `framebufferTexture2DMultisampleEXT` | `glFramebufferTexture2DMultisampleEXT` (EXT_multisampled_render_to_texture), else plain `glFramebufferTexture2D` | `glFramebufferTexture2DMultisample`, else `glFramebufferTexture2D` |
| `getQueryParameter` | `glGetQueryObjectuiv` only (`glGetQueryObjectiv` is desktop-only) | `glGetQueryObjectuiv`, then `glGetQueryObjectiv` |

`glDepthRange`, `glPolygonMode` and `glPointSize` are desktop-only names that do
not exist in the GL service/stub surface (so no wrapper loads them);
`glLineWidth` is valid in GLES3 but widths > 1 raise `GL_INVALID_VALUE` on
strict implementations (Mesa llvmpipe clamps to 1). `glMultiDrawArrays` /
`glMultiDrawElements` are desktop GL 2.0 / GLES 3.2 + `EXT_multi_draw_arrays`:
Mesa GLES 3.2 provides them; on a GLES3 context without them the pointers are
NULL and `multiDraw*WEBGL` is a silent no-op. Finally, GLES3 `readPixels` only
guarantees the `GL_RGBA` / `GL_UNSIGNED_BYTE` pair — `three_gl_read_pixels_rgba`
always reads RGBA8, and callers must not expect other format/type combinations
to work on the GLES path (desktop GL is more permissive).

`GlEgl.backend_name()` reports `stub` or
`egl:gles3:<GL_RENDERER> | <GL_VERSION> | <GL_VENDOR>`; `GlEgl.backend_reason()`
reports why EGL was not used (`libEGL not found`, `eglInitialize failed (...)`,
`THREE_GL_STUB=1`, ...).

### Semantics of the real backend

- **Objects/handles**: GL names (shaders, programs, buffers, textures, FBOs,
  RBOs, VAOs, queries) are 32-bit; they are passed through zero-extended to
  `u64` (`0` stays null). `gl_create*` / `gl_delete*` use `glGen*` / `glDelete*`:
  the DSA `glCreateBuffer`/`glCreateFramebuffer`/... entry points exist only in
  desktop GL 4.5 and are not exported by Mesa's GLES/GL3.3 libs (they returned
  `0`, which silently broke every FBO/texture/buffer on the first real run).
- **Uniform locations**: a real GL location can be `0`, which Blood reserves for
  `null`. `gl_getUniformLocation` returns `loc + 1` (0 when GL returns `-1`) and
  the `gl_uniform*` / `gl_uniformMatrix*` wrappers subtract 1 again.
- **FBO rendering**: `WebGLRenderer` already creates and binds its own
  framebuffers (`WebGLRenderTarget` views) and sets the viewport; the EGL
  context is created surfaceless (`EGL_KHR_surfaceless_context`, or a 1x1
  pbuffer fallback), so there is no default-framebuffer swapchain. Render into a
  `WebGLRenderTarget` and read back with `readRenderTargetPixels` or
  `three_gl_read_pixels_rgba`.
- **Strings** are copied to NUL-terminated C strings (`shaderSource`,
  `bindAttribLocation`, `getAttribLocation`, `getUniformLocation`,
  `getUniformBlockIndex`, `transformFeedbackVaryings`, `getExtension*`); info
  logs and shader sources are copied back into the caller's buffer and return
  the bytes written.
- **Reflection**: `getProgramParameter`/`getShaderParameter` use
  `glGetProgramiv`/`glGetShaderiv`; `getActiveAttrib`/`getActiveUniform` use
  `glGetActiveAttrib`/`glGetActiveUniform` (512-byte name buffer);
  `getShaderPrecisionFormat` fills `PrecisionFormat`.
- **Extensions**: `gl_getExtension` returns a handle for a small whitelist
  (`EXT_color_buffer_float`, `EXT_color_buffer_half_float`,
  `OES_texture_float_linear`, `OES_texture_half_float_linear`, `EXT_float_blend`,
  `EXT_texture_filter_anisotropic`, `WEBGL_multi_draw`, `EXT_clip_control`,
  `KHR_parallel_shader_compile`, `WEBGL_debug_renderer_info`,
  `WEBGL_debug_shaders`, `OES_vertex_array_object`, `EXT_blend_minmax`,
  `EXT_frag_depth`) and 0 for everything else. `gl_getExtensionEnum` knows
  `MAX_TEXTURE_MAX_ANISOTROPY_EXT`, `COMPRESSED_RGBA_S3TC_DXT5_EXT`,
  `LOWER_LEFT_EXT`, `UPPER_LEFT_EXT`, `VERTEX_ARRAY_BINDING_OES`.
  `EXT_multisampled_render_to_texture` is intentionally not offered (llvmpipe
  has no MSAA path worth enabling here); multisample renderbuffers fall back to
  `glRenderbufferStorageMultisample` / `glRenderbufferStorage`.
- **No DOM**: `canvas`/`canvasWidth`/`canvasHeight` return 0, `isContextLost`
  returns 0, `texImage2DSource`/`texSubImage2DSource`/`texElementSubImage2D`
  and `getTranslatedShaderSource` are no-ops, `makeXRCompatible` returns 0,
  `getContextAttributes` reports `antialias = 0`.
- **Optional GL entry points** are null-checked: GLES 3.0 lacks
  `glGetBufferSubData` (3.1+), `glMultiDrawArrays/glMultiDrawElements`
  (desktop GL 1.4), `glClipControl` (GL 4.5 / EXT), and
  `glFramebufferTexture2DMultisample` (ARB); the corresponding WebGL ops become
  safe no-ops when the resolved API lacks them.
- **Queries / sync**: `createQuery` uses `glGenQueries`; `getQueryParameter`
  uses `glGetQueryObjectuiv` (or `iv`); `fenceSync`/`clientWaitSync`/`deleteSync`
  keep a 64-entry handle table for `GLsync` pointers.
- **Readback helpers** (`GlEgl`): `read_pixels_rgba(x, y, w, h, out)` sets
  `GL_PACK_ALIGNMENT = 1` and calls `glReadPixels(RGBA, UNSIGNED_BYTE)` on the
  bound framebuffer (returns 0 on the stub backend or a short buffer).
  `write_ppm(path, w, h, pixels, flip_y)` writes a binary PPM (`P6`) from RGBA8
  pixels (pure writer, works on any backend; `flip_y != 0` turns GL's bottom-up
  rows into PPM's top-down order).

### Running on macOS (Apple Silicon, Homebrew Mesa 26.3.3)

```sh
brew install mesa            # 26.3.3 bottle; pulls llvm (1.7 GB), z3, molten-vk; ~1.8 GB installed
export PATH="$HOME/.blood/bin:$PATH"
export THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe LP_NUM_THREADS=8
blood run --release bench_render_cpu.main
blood test src/renderers/gl/GlEgl_tests.blood
```

Mesa installs `libEGL.dylib`, `libGLESv2.dylib`, `libGL.dylib` into
`/opt/homebrew/lib/` (symlinks into `Cellar/mesa/26.3.3/lib/`), which are
already in the backend's `dlopen` candidate list (`/opt/homebrew/lib/...` and
`/usr/local/lib/...`), so no env path is needed. `EGL_PLATFORM_SURFACELESS_MESA`
+ `EGL_KHR_surfaceless_context` work on macOS; the context comes up as GLES 3.2
(`libGLESv2`), desktop GL 3.3 core is the fallback pass. `LP_NUM_THREADS` is
read by llvmpipe directly.

Measured on this Mac (8 GB Apple Silicon, macOS 26 / arm64, Mesa 26.3.3,
llvmpipe LLVM 23.1.8 128-bit, 2026-12-26), `bench_render_cpu` 64 boxes →
256×256 RGBA8 RT:

| metric | value |
|---|---|
| backend string | `egl:gles3:llvmpipe (LLVM 23.1.8, 128 bits) \| OpenGL ES 3.2 Mesa 26.3.3 \| Mesa` |
| frame1_ms (JIT + uploads + draw) | 8.6 – 11.1 ms (first-ever run after a rebuild 109 ms) |
| steady median / best | 0.60 – 0.63 ms / 0.59 – 0.60 ms |
| readback_ms (256×256 RGBA) | 0.42 – 0.53 ms |
| pixels_lit / checksum | 8464 / 65536, checksum 55224318 (identical across runs & thread counts) |
| PPM | `three_render_cpu.ppm`, 196 623 B (`P6\n256 256\n255\n` + 196 608 B RGB), MD5 `69ff7b4bcc2781ee08ddc08d09e000e9` |
| bench RSS (max) | ~109 MB (`/usr/bin/time -l`; the ~410 MB figure includes the `blood` compiler) |
| LP_NUM_THREADS 1 / 4 / 8 | frame1 13.9 / 10.3 / 10.3 ms, steady 0.70 / 0.67 / 0.72 ms (scene too small to scale; readback varies) |

The PPM shows the 8×8 grid of boxes in their material colours on the
`(0.1, 0.2, 0.3)` background (`0x1a334d`, 57 072 background pixels). The image
is deterministic (same checksum for 1/4/8 threads and repeated runs).

### Running on Linux (VPS / PC) with Mesa llvmpipe

```sh
# Debian/Ubuntu: EGL loader, Mesa drivers (llvmpipe/swrast), GLVND GL, GLES
sudo apt-get install -y libegl1 libgl1 libgl1-mesa-dri libgles2

cd blood-three
export PATH="$HOME/.blood/bin:$PATH"
# auto-detects EGL when libEGL.so.1 is present; force it explicitly for clarity:
export THREE_GL_BACKEND=egl
export GALLIUM_DRIVER=llvmpipe
export LP_NUM_THREADS=$(nproc)

# Phase B bench: 64 boxes -> 256x256 WebGLRenderTarget, 1 compile frame + 5 steady
# frames, readback, PPM written to ./three_render_cpu.ppm
blood run --release bench_render_cpu.main
# or: bench/run.sh rendercpu

# Real-backend dispatch/readback tests (plus the stub fallback tests):
blood test src/renderers/gl/GlEgl_tests.blood

# Existing stub regression tests must stay green (gl_rec_reset forces the stub):
THREE_GL_STUB=1 blood test src/renderers/webgl
THREE_GL_STUB=1 blood test src/renderers/WebGLRendererPipeline_tests.blood
```

`dlopen` needs `libEGL.so.1` (glvnd) and `libGLESv2.so.2` (preferred: three.js
WebGL2 shaders are `#version 300 es`) or `libGL.so.1` / `libOpenGL.so.0`; on
glibc >= 2.34 `dlopen` lives in libc, older distros need `-ldl` in the link
flags. The bench prints the backend name from `GL_RENDERER` / `GL_VERSION`
(e.g. `egl:gles3:Mesa llvmpipe (LLVM 15.0.7, 256 bits) | OpenGL ES 3.2 Mesa ... | Mesa`),
frame-1 ms (shader compile + uploads + draw), steady median/best ms, readback
ms, lit-pixel count and a pixel checksum. A non-zero `pixels_lit` and checksum
confirm real rasterization; `frame1_ms` is dominated by llvmpipe's GLSL→LLVM
JIT and is the number the shader warm-cache work should target.

### Real CPU rendering characterization — full frame (Round 23, Mesa 26.3.3 llvmpipe)

`bench/render_cpu_frame_bench.blood` (`bench/run.sh cpuframe`) renders a realistic
full-frame scene through the normal `WebGLRenderer.render` path: **300 meshes**
(12 groups x 25; Box 1x1x1 + Sphere 0.6 8x6, scale 0.86), materials 5/10 Standard
(pool 24, 8 with `map`), 2/10 Physical (clearcoat, `map`), 2/10 Lambert, 1/10 Basic,
two 32x32 RGBA DataTextures, 5 lights (ambient, key directional with a 512x512 PCF
shadow, fill directional, 2 point), `PerspectiveCamera(50, w/h)` at (0, 4.5, 21),
frustum culling on. Coverage 32 % at 256x256 / 21 % at 640x360. Configs: 256x256 and
640x360, shadows off / on. Per config: frame 1 (JIT + uploads), 8 steady frames timed
around `render()`, 3 sync frames timed as `render()` + `readRenderTargetPixels`, plus
`projectObject + sortRenderList` alone; the same binary with `THREE_GL_STUB=1` gives
the front-end (no rasterization). Measured on the 8-core Apple Silicon box, 8 GB,
load average 4.4–7.0 during runs (min/median of 4–6 processes; ±30 % noise):

| config | calls / tris | frame1 warm | steady render() | readback (raster flush) | pure readback | **frame_total** | stub front-end | raster + driver |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 256x256 shadows off | 284 / 12 656 | 38.8 ms | 3.05 ms | 2.00 | 0.036 | **5.17 ms** (5.2–10.0) | 1.06 ms | 4.11 ms (80 %) |
| 256x256 shadows on | 360 / 15 948 | 55.1 ms | 8.45 ms | 2.10 | 0.021 | **11.28 ms** (11.3–23.3) | 4.35 ms | 6.93 ms (61 %) |
| 640x360 shadows off | 300 / 13 392 | 3.50 ms | 3.15 ms | 2.36 | 0.031 | **6.27 ms** (6.3–10.2) | 1.39 ms | 4.88 ms (78 %) |
| 640x360 shadows on | 376 / 16 684 | 8.84 ms | 10.38 ms | 2.98 | 0.049 | **14.04 ms** (14.0–18.3) | 4.76 ms | 9.28 ms (66 %) |

- Deterministic: checksums `21762754 / 21612629 / 68563815 / 68266204`, PPM MD5s
  `5dd91209…` (256 sh0), `ce72b212…` (256 sh1), `fbba8993…` (640 sh0), `487f7507…`
  (640 sh1), identical for LP_NUM_THREADS 1/2/4/8 and across runs; background pixel
  `13,18,26`; pixels_lit 21 205/65 536 and 47 892/230 400. PPMs 196 623 B / 691 215 B.
- RSS: **197 MB max** real EGL vs 24 MB stub (`/usr/bin/time -l`, bench only).
- Front-end = stub steady (1.06–4.76 ms); `projectObject+sort` is 0.44–0.52 ms; the
  rest of the front-end is per-draw submission, uniform packing and the shadow pass.
  Raster + driver = frame_total − front-end: **78–80 % of the frame without shadows,
  61–66 % with the shadow pass** (the shadow pass also doubles the front-end).
- Thread scaling (`LP_NUM_THREADS` 1/2/4/8, frame_total min): 256 off 8.75/8.25/6.06/
  5.67 ms, 256 on 16.48/13.91/11.22/12.18, 640 off 12.94/9.26/9.10/7.21, 640 on
  23.05/17.68/16.25/15.41 → **~1.5–2x from 1 to 8 workers** (raster-only 1.6–2.0x);
  the serial front-end caps it and 2–4 threads already capture most of the gain.
- Shader warm cache (`frame1_ms`): fresh `MESA_SHADER_CACHE_DIR` run 1 = 588 ms
  (no-shadow set) / 951 ms (shadow set), run 2 = 40 / 88 ms (10–15x); with
  `MESA_SHADER_CACHE_DISABLE=1` every process pays 407–519 / 723–839 ms; default
  warm cache `~/.cache/mesa_shader_cache` = 36–42 / 49–59 ms. Cache dir 2.3 MB.
  Remaining warm frame1 is program link + buffer/texture upload + FBO creation.
- `blood profile --release --sample` on the real-EGL bench: 84.2 % `__psynch_cvwait`
  (llvmpipe worker threads idle-waiting), 11.7 % unsymbolized Mesa/LLVM, ~1–2 % Blood
  → llvmpipe dominates wall samples and is opaque to the sampler. Stub front-end
  profile (`THREE_GL_STUB=1 BENCH_CPU_REPEAT=12 … --sample`, 2 740 samples,
  ALLOCATOR_BOUND): `_tlv_get_addr` 15.6 %, `_platform_memmove` 9.8 %,
  `_xzm_free` 5.3 % self, **`uploadLightUniforms` 4.6 % self / 65.1 % incl.** (the
  per-draw light-uniform payload rebuild; most `drop<…>` / `buf_grow_val` / `tlv`
  samples are its children), `buf_free_bytes` 3.2 %/16.0 %, `findObjectById` value
  copies (~14 % of memmove). Same #1 hotspot as Round 22's 1200-mesh profile, now
  larger in share on a smaller scene.

**VPS guidance**

```sh
export THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe
export LP_NUM_THREADS=$(nproc)          # cap at 8; 2–4 already capture most of the gain
# keep Mesa's shader cache ON (default ~/.cache/mesa_shader_cache); point it at a
# persistent dir if $HOME is not persistent between deploys:
# export MESA_SHADER_CACHE_DIR=/var/cache/mesa_shader_cache
blood run --release bench_render_cpu_frame.main   # real EGL, or THREE_GL_STUB=1 for front-end
```

- Expected throughput for this 300-mesh PBR scene on 8 cores: **640x360 ≈ 160 fps
  without shadows / ≈ 70 fps with a 512x512 PCF shadow; 256x256 ≈ 190 / 90 fps**;
  64 Basic boxes at 256x256 = 0.57 ms steady (>1000 fps). A VPS with fewer or slower
  cores will be proportionally slower (front-end is single-threaded; raster scales
  1.5–2x with threads).
- First frame after a deploy / shader change: ~0.5–1 s (llvmpipe JIT); warm-cache
  processes: 40–90 ms first frame. Memory ~200 MB RSS incl. Mesa/LLVM.
- Honest limits: 21–32 % frame coverage (per-draw cost dominates, not fill); no
  MSAA; llvmpipe rasterization lands in the first readback; 640x360 with shadows is
  14 ms on this box, so a full-screen 1080p PBR scene would be ~9x the pixels —
  budget ~100 ms+/frame there and shard frames across processes for offline video.
- **Batch/video runner (Round 24):** `bench/render_orbit_bench.blood`
  (`bench/run.sh renderorbit`) renders an orbiting-camera animation of the same
  300-mesh scene frame by frame to `three_orbit_<iiii>.ppm`; frames depend only
  on their absolute index, so shards across processes/VPS instances are
  byte-identical to a sequential run. `tools/render_vps.sh` builds/runs it with
  the env above, shards via `--shard I/K` / `FRAME_START|END|STEP`, and can
  encode with ffmpeg. Full Ubuntu VPS runbook: **`docs/VPS.md`** (install,
  env table, Round 23/24 performance, sharding, memory sizing, limits,
  troubleshooting).

### Round 25 — re-measured after perf round 23B (w214-rebench)

Same benches/scene as Rounds 23/24, re-run on shared HEAD `bbfdf13` (after w197
perf 23B + Phase A F32), Mesa 26.3.3 llvmpipe, load average 5.5–6.5, warm default
shader cache. Full tables in `bench/RESULTS.md` Round 25.

| config (300 meshes) | **frame_total min** (R23) | stub front-end (R23) | raster min (share) | steady render() med |
|---|---:|---:|---:|---:|
| 256x256 shadows off | **4.97 ms** (5.17) | 0.55 ms (1.06) | 4.42 ms (89 %) | 2.77 ms |
| 256x256 shadows on | **7.21 ms** (11.28) | 0.80 ms (4.35) | 6.41 ms (89 %) | 7.18 ms |
| 640x360 shadows off | **6.27 ms** (6.27) | 0.66 ms (1.39) | 5.61 ms (89 %) | 3.10 ms |
| 640x360 shadows on | **9.37 ms** (14.04) | 1.01 ms (4.76) | 8.36 ms (89 %) | 8.84 ms |

- Front-end (stub steady) dropped **48–82 %** (1.06/4.35/1.39/4.76 →
  0.55/0.80/0.66/1.01 ms); `projectObject+sort` is 0.06–0.075 ms (was 0.44–0.52).
  Whole-frame: shadow configs 1.5–1.6x faster, no-shadow flat-to-4 % (raster-bound).
- **Front-end is now ~11 % of every config; llvmpipe raster + driver is 89 %**
  (was 20–39 % front-end in Round 23). Further Blood-side work moves real frames
  by < 11 %; the levers left are draw-call count (instancing/merging) and shader
  cost (Standard → Lambert/Basic).
- `fullframe_bench` (stub, 1200 meshes): no-shadow best 5.66 → **2.42 ms** (2.34x),
  shadow best 17.02 → **4.84 ms** (3.52x); allocs 42 029 → 2 342 and 96 366 → 5 561
  (−94 %), bytes 30 → 2.6 MB / 108 → 3.4 MB; checksums unchanged.
- Thread scaling (`LP_NUM_THREADS` T1/T4/T8 mins, frame_total): 256 off 8.51/5.07/
  4.74, 256 on 13.62/7.25/7.33, 640 off 12.06/6.96/5.57, 640 on 17.56/10.18/8.39 →
  1.8–2.2x (raster-only 1.9–2.3x); 2–4 workers capture most.
- Orbit bench (24 frames 640x360, T8): shadows on 408–459 ms total / 14.0–16.6 ms
  steady median (R24: 450–588 / 15.4–17.0); shadows off 227–269 ms; stub 1.17–1.76
  ms/frame (R24: 5.18); RSS 136 / 103 / 16 MB. PPM MD5s byte-identical to Round 24
  (`487f7507…` etc.); combined checksums moved only by F32 accumulation
  (8064790270792416 / 2193485462182548). Shards still byte-identical.
- Static bench RSS 238 MB max real EGL (was 197 MB), stub 23.5 MB.
- Deterministic checksums/PPMs unchanged: `21762754 / 21612629 / 68563815 /
  68266204`; PPM MD5s `5dd91209… / ce72b212… / fbba8993… / 487f7507…`.
- WGSL checksums re-recorded (w194): basic 2302142040, standard 2193663210,
  physical 1462359560, physical-all 730786740 (superseded after w209/w227 by
  basic 2302142040, standard 2190910860, physical 1461277740, physical-all
  730560930, cached frame 1020 — see Round 27 addendum in `bench/RESULTS.md`).
- Verified: `GlEgl_tests` + `GlEglBackend_tests` 23/23 real EGL; `bench_render_cpu`
  real checksum 55224318 / 8464 lit; `bench_render_orbit` real + stub; `bash -n
  tools/render_vps.sh`, `sh -n bench/run.sh` clean. Still open: Linux VPS run,
  desktop GL 3.3 fallback.

### Round 26 — where the remaining raster time goes (w215-rastertune)

New bench `bench/raster_bench.blood` (entry `bench_raster.main`, `bench/run.sh
raster`) renders the same 300-mesh / 5-light scene through real EGL/llvmpipe and
varies one lever at a time. 8 threads, warm cache, 7 processes, min frame_total
(render + readback) at 640x360 unless noted; front-end = stub steady `render()`.
Full tables and the ranked lever list are in `bench/RESULTS.md` Round 26 and
`docs/VPS.md` §4.3.

| variant (640x360) | calls / tris | front-end (stub) | frame_total min (med) | raster | vs baseline |
|---|---:|---:|---:|---:|---:|
| baseline, shadows off | 300 / 13 392 | 0.55 ms | **3.36 (5.45) ms** | 2.81 ms | 1.00x |
| instanced (8 InstancedMesh draws, all cast on) | 8 / 13 392 | 0.08 ms | **2.88 (3.79) ms** | 2.80 ms | 1.17x |
| merged (`mergeGeometries`, 4 draws) | 4 / 13 392 | 2.00 ms | **4.47 (5.11) ms** | 2.46 ms | 0.75x (slower) |
| baseline, shadows on 512 (100 casters) | 376 / 16 684 | 0.75 ms | **6.71 (8.24) ms** | 5.96 ms | 0.50x (2.0x cost) |
| instanced, shadows on (all 300 instances cast) | 16 / 26 784 | 0.12 ms | **5.62 (7.47) ms** | 5.50 ms | 0.60x |
| merged, shadows on | 8 / 26 784 | 1.85 ms | **7.09 (10.21) ms** | 5.24 ms | 0.47x |
| mat_basic / lambert / standard / physical, off | 300 | 0.32–0.38 ms | 2.50 / 2.98 / 3.56 / 3.82 ms | 2.18 / 2.60 / 3.21 / 3.46 ms | raster 1.0 / 1.19 / 1.47 / 1.59x |
| mat_basic / lambert / standard / physical, on | 376 | 0.52–0.60 ms | 2.86 / 5.10 / 5.59 / 5.75 ms | 2.34 / 4.50 / 4.99 / 5.21 ms | raster 1.0 / 1.92 / 2.13 / 2.23x |
| baseline 256x256 / 1280x720, off | 284 / 300 | 0.62 / 0.71 ms | 2.83 / 6.78 ms | 2.21 / 6.07 ms | fill: 4.7 ns/px + 1.7 ms fixed |
| shadows on 256 / 512 / 1024 map | 376 | 0.75–0.76 ms | 6.74 / 6.71 / 7.67 ms | 5.98 / 5.96 / 6.92 ms | map size weak lever |
| shadows on 512, 0 / 34 / 100 casters | 300 / 327 / 376 | 0.61–0.75 ms | 5.46 / 5.83 / 6.71 ms | 4.85 / 5.21 / 5.96 ms | +2.04 ms is PCF receive shader |

- Baseline checksums match `render_cpu_frame_bench` exactly (`68563815` off,
  `68266204` on, `21762754` 256x256, `274294025` 1280x720).
- **Levers ranked:** shadows off 2.0x; Physical→Basic 1.5x off / 2.0x on;
  resolution 720p→360p 2.0x (raster = 1.7 ms + 4.7 ns/px → 1080p ≈ 12 ms off /
  ~15 ms on extrapolated); InstancedMesh 1.17–1.19x (front-end 7.3x lower);
  merged geometry cuts raster ~1.14x but is a net loss today; `LP_NUM_THREADS`
  1→8 = 2.35x (T2 1.6x, T4 2.0x); fewer casters 100→34→0 = 1.15x/1.23x; shadow
  map 1024→512 1.14x; warm shader cache ~10x on frame 1 (379–709 → 35–74 ms).
- **Port gap found (fixed afterwards):** `updateObjectGeometryById` handed an owned
  `BufferGeometry` copy to `WebGLObjects.updateGeometry` once per unique geometry
  per frame. For 4 merged geometries (12 816 vertices, F64 attributes) that copy
  cost ~1.7–2.0 ms/frame (55 % of the merged frame_total, visible on the stub too);
  baseline/instanced share 2 tiny geometry ids and pay nothing. Fixed in the
  Round 23C wave (w213): merged front-end is now **0.044 ms** (was 2.0 ms), making
  merged static geometry competitive (~1.3x baseline off).
- **Observation (explained + corrected by w222/Round 27):** the sweep's `mat_lambert`
  checksum equaled `mat_basic` (45444492, off and on) because every bench `map` was
  a version-0 `Texture.clone()` that sampled black (Lambert program was correct);
  corrected checksums and numbers are in Round 27 and in the "Material sweep
  corrected values" pointer above. Round 26's baseline/instanced/merged/resolution/
  shadow tables were also measured with the black map — Round 27 re-measured all 20
  raster configs with real maps (baseline 640x360 off checksum 71072807, on
  70669021; 1280x720 284376423; instanced 55615197 / 54915696; merged 55615055 /
  54915589).
- **Env:** `LP_TILE_SIZE` does not exist in Mesa 26.3.3; `GALLIUM_DRIVER=llvmpipe`
  (or `THREE_GL_DRIVER=llvmpipe`) is the only working driver here —
  `softpipe`/`swrast` fail EGL init (`0x3001`) and fall back to stub;
  `LP_NATIVE_VECTOR_WIDTH=256` works (reports 256 bits) but no steady gain
  (4.41 / 6.58 ms) and a new cold JIT; `MESA_SHADER_CACHE_DISABLE=1` costs
  403 / 709 ms frame 1 every process; desktop GL 3.3 still cannot be forced by
  env, so GLES3 vs GL3.3 speed is unmeasured.
- Bench binary RSS ~288 MB for all 20 configs in one process (compiler ~1 GB
  during the build, not the renderer). Verified in a fresh scratch copy:
  `GlEgl_tests` + `GlEglBackend_tests` 23/23 real EGL, `bench_render_cpu`
  checksum 55224318 / 8464 lit, `bench/run.sh raster` exit 0 (real + stub +
  `BENCH_RASTER_SET=base`), `sh -n bench/run.sh`, `bash -n tools/render_vps.sh`.

### Round 27 — `Texture.duplicate()` (three.js `clone()` semantics) + real-map re-measure (w226-texclone)

The Round 26 material sweep exposed that `dt.texture.clone()` in the benches kept
`version == 0` (Blood's built-in `.clone()` is a structural copy; the compiler
reserves the `clone` method name), so `WebGLTextures.setTexture2D`'s `version > 0`
gate never uploaded any bench `map` and every map sampled black in Rounds 23–26.
Fix: `Texture.duplicate(t)` + `duplicate()` on all 15 subtypes (`Type.default()` +
`to_copy`, bumps `version` like three.js `new + copy`); the four real-EGL benches
now use it. Full notes in [PORT_DEBT.md](PORT_DEBT.md) "Known language-level gaps".

`render_cpu_frame_bench` (real EGL/llvmpipe, single warm-cache run, 8 threads):

| config | frame1 | steady med (best) | **frame_total** | pixels_lit | checksum (old black-map) | PPM MD5 |
|---|---:|---:|---:|---:|---|---|
| 256x256 off | 45.7 ms | 2.319 (2.194) | **3.897 ms** | 21 205 | **22809252** (21762754) | `36f16980…` |
| 256x256 on | 48.9 ms | 5.630 (3.183) | **6.013 ms** | 21 205 | **22633316** (21612629) | `537ed6ae…` |
| 640x360 off | 2.6 ms | 2.275 (2.084) | **5.006 ms** | 47 892 | **71072807** (68563815) | `4b1c0cd3…` |
| 640x360 on | 5.0 ms | 4.817 (3.700) | **7.226 ms** | 47 892 | **70669021** (68266204) | `8a4648f4…` |

- Times are one process under load (compare with Round 25's 8-process mins
  4.97 / 7.21 / 6.27 / 9.37 ms only loosely; same band). Real map sampling cost on
  llvmpipe is small at this scene (only 8/24 Standard + all Physical pool materials
  are mapped, 32x32 RGBA SRGB with mipmaps); raster remains ~85–90 % of frame_total.
- `render_orbit_bench` (640x360, shadows on, 3 frames single run): frame 0000
  `249.975 ms` (cold) checksum 70669021 / MD5 `8a4648f4…` (identical to cpuframe
  640x360 on); frame 0001 6.821 ms / 70772881; frame 0002 6.442 ms / 70838591;
  shadows off frame 0000 147.168 ms / 71072807. The old 24-frame
  `combined_checksum`s are superseded.
- `raster_bench` full 20-config run reproduces w222's corrected material-sweep
  checksums exactly (Basic 66441159, Lambert 54513426 / 54262855, Standard 55199559 /
  55007056, Physical 54844135 / 54664068) and the new baselines (71072807 / 70669021
  / 22809252 / 284376423); ranking unchanged (Basic < Standard ≈ Lambert < Physical
  off; with shadows Basic ≪ Lambert < Physical < Standard).
- `fullframe_bench` (stub) checksums unchanged (`0.435 / -0.682 / 36.435 / 701.610 /
  1671.870 / 1852.350`). `bench_render_cpu` real checksum 55224318 / 8464 lit.
- Verified: `src/textures` 60/60, `WebGLTextures` 19/19, `src/renderers/webgl`
  244/244, `GlEgl_tests` 6/6 real EGL; real-EGL benches exit 0 with the outputs above.

### Limitations / known gaps

- No MSAA: llvmpipe's multisample support is not used (`samples > 0` render
  targets fall back to single-sample storage via the multisample RBO path);
  `antialias` is reported false.
- No DOM element texture sources (image/video/canvas uploads are no-ops), no
  default-framebuffer presentation/swap, no `WEBGL_debug_shaders` translation.
- `WEBGL_multi_draw` is only functional when the GL library exports
  `glMultiDrawArrays`/`glMultiDrawElements` (desktop GL), not on GLES3.
- Single-threaded use only: one implicit context, no per-`GlContext` handle
  mapping (the `ctx` argument is ignored), no locking around the stub tables or
  the GL state; `three_gl_shutdown` tears the context down (also via `atexit`).
- Shader JIT startup cost on llvmpipe is large per process: cold first frame is
  ~0.6 s (no-shadow program set) + ~0.95 s (shadow set) for the 300-mesh bench.
  Mesa's disk cache is on by default (`~/.cache/mesa_shader_cache`, 2.3 MB for that
  scene) and cuts the next process's first frame to ~40 / ~90 ms; `LP_NUM_THREADS`
  and `MESA_SHADER_CACHE_*` tuning is left to the caller (see the Round 23 section).
- llvmpipe defers most rasterization to the first readback: `render()` alone
  measures 3–10 ms for the 300-mesh bench while the following `glReadPixels` waits
  2–4 ms; a second readback is 0.03 ms. Time frames as `render()` + readback.
- No in-process multi-context / Blood threads: one implicit context, serial GL
  submit. Frame sharding is done across processes (`bench/render_orbit_bench.blood`
  `--shard I/K` + `tools/render_vps.sh`, Rounds 24–27; shards byte-identical to a
  sequential run).
- **Verification status (2026-12-26, macOS + Homebrew Mesa 26.3.3):**
  end-to-end EGL/llvmpipe render verified — see the measured table above.
  `GlEgl_tests.blood` 6/6 (FBO clear + readback really runs on EGL), full
  `src/renderers/webgl` suite 244/244 with EGL auto-selected, `WebGLRenderer_tests`
  16/16, `WebGLRendererFramePath_tests` 5/5, `WebGLRendererQuadPass_tests` 24/24.
  Stub fallback still verified: with `THREE_GL_STUB=1` or no Mesa
  (`backend_available() == 0`, reason `libEGL not found`) the bench exits 0 with
  "stub backend unavailable" and the same tests pass.
- First real run bug fixed: the generated wrappers called desktop-GL-4.5 DSA
  `glCreateFramebuffer`/`glCreateTexture`/`glCreateBuffer`/... which Mesa's
  `libGLESv2.dylib` does not export (dlsym and `eglGetProcAddress` both NULL),
  so every create returned 0 and the render came back all zeros. Those wrappers
  (and the matching `glDelete*`) are now hand-written in `gl_egl_special.c` on
  `glGen*`/`glDelete*`; the generator (`SPECIAL` / `SPECIAL_GL`) was updated and
  the `.inc` files regenerated.
- One test assumption fixed: `WebGLRenderer: default construction` asserts stub
  zero handles and did not force the stub; it now calls `GlEglR.backend_force(1)`
  at the start so it passes both with and without Mesa.
- **Round 23 (w196-cpuframe):** full-frame real-EGL characterization done — see the
  next section. `bench_render_cpu_frame.main` real + `THREE_GL_STUB=1` both exit 0,
  `GlEgl_tests.blood` 6/6 both modes, `bench_render_cpu.main` real (frame1 12.1 ms,
  steady 0.57 ms, checksum 55224318) and stub (skipped, exit 0). Real-backend
  shadow-on rendering verified for the first time (was untested in w193):
  pixels_lit 21 205 / 47 892, deterministic PPMs. Note for bench authors: keep
  `r.pipeline` inside the renderer for `setSize`/`setRenderTarget`/`render` (the
  `fullframe_bench` move-the-pipeline dance around `setRenderTarget` leaves the RT
  bound to a throwaway pipeline on the real backend and reads back zeros).
- Not yet exercised: desktop GL 3.3 core fallback pass (GLES3 always succeeds
  first on Mesa), and Linux VPS (same code path; runbook `docs/VPS.md` above
  unchanged). Real EGL is exercised on macOS + Homebrew Mesa 26.3.3 only.
- **Audit-57 P1s were open at `545372a`** (see [audits/AUDIT-57.md](audits/AUDIT-57.md)):
  the uniform view upload path (`applySetterView` `.V1fArray`…`.V4fArray`/`.M2`/
  `.M2Array`) read `v.nums` only, so `v.fixed` array/mat2 payloads uploaded zeros;
  and the light-payload `valueVersion` fast path never fired with lights
  (`WebGLLights.setup` appended) so light values could go stale. Tests/benches in the
  audit reproduced these on the stub GL record. **Both fixed by w230-a57fix** (see
  the audit list above; `WebGLLights.setup` truncates per-type arrays, fixed-input
  array/mat2/matrix-array uploads, scratch `version` restored).
