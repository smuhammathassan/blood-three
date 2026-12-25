# Porting guide and per-module status

Companion to [../README.md](../README.md) and [../CONVENTIONS.md](../CONVENTIONS.md).
This file records, per module, how much of three.js **r189dev** is ported, how many
tests exist, the notable deviations, which files are surface-only stubs, and what the
independent audits found.

All numbers below are a **snapshot** taken **2026-12-25 07:47 WIB, HEAD `3e42f3c`**
(the repo was still being modified while the docs were refreshed, so a few files of
drift are expected; re-run the commands at the bottom of this file). Test counts are
both `*_tests.blood` files and `test "..." { }` blocks.

## Summary

| Dir | three.js `.js` | Blood source | Test files | Test blocks | Blood source lines | Status |
|---|---:|---:|---:|---:|---:|---|
| `src/*.blood` (top level) | 8 | 8 | 2 | 13 | 1,029 | ported |
| `src/math` (+ `interpolants`) | 29 (24 top + 5 interpolants) | 24 | 24 | 249 | 7,121 | ported (interpolants merged) |
| `src/core` | 18 | 18 | 14 | 107 | 3,865 | ported |
| `src/objects` | 14 | 14 | 14 | 103 | 3,824 | ported |
| `src/cameras` | 6 | 6 | 6 | 36 | 847 | ported |
| `src/scenes` | 3 | 3 | 3 | 14 | 227 | ported |
| `src/lights` | 14 (12 top + 2 webgpu) | 12 | 9 | 31 | 945 | ported (webgpu lights in `src/nodes`) |
| `src/geometries` | 22 | 22 | 22 | 89 | 3,437 | ported |
| `src/materials` | 39 (19 top + 20 nodes) | 36 (18 top + 18 nodes) | 20 | 68 | 3,826 | ported top-level + NodeMaterial classes; `Materials.js` barrel and `nodes/manager/*` skipped |
| `src/textures` | 17 | 17 | 5 | 24 | 1,250 | ported (DOM-backed types are placeholders) |
| `src/animation` (+ `tracks`) | 14 (8 top + 6 tracks) | 14 | 8 | 83 | 4,825 | ported |
| `src/audio` | 5 | 5 | 5 | 24 | 921 | stubbed (host model) |
| `src/helpers` | 13 | 13 | 13 | 59 | 1,736 | ported (no GL) |
| `src/loaders` | 19 (16 top + 3 nodes) | 17 | 17 | 43 | 3,523 | ported top-level; `loaders/nodes` not ported |
| `src/extras` | 27 | 26 | 26 | 110 | 4,202 | partial (3 PMREM/Cube/Blur generators are placeholders) |
| `src/renderers` (top) | 5 | 6 | 4 | 42 | 4,242 | partial (facade + targets + `WebGLRendererPipeline`) |
| `src/renderers/gl` | — | 1 + `gl_stub.c` | 1 | 2 | 321 | Blood-only FFI contract (173 `gl_*` ops) |
| `src/renderers/shaders` | 132 | 5 | 5 | 21 | 8,038 | ported (bundled) |
| `src/renderers/webgl` | 30 | 30 | 28 | 232 | 13,343 | partial (GL via `three.gl.Gl`) |
| `src/renderers/common` | 72 (incl. 9 nodes + 3 extras) | 73 (incl. 9 nodes + 3 extras) | 47 | 147 | 12,173 | partial |
| `src/renderers/webgl-fallback` | 12 | 13 | 6 | 45 | 6,100 | partial (backend + buffer renderer + GLSLNodeBuilder + utils) |
| `src/renderers/webgpu` | 39 | 39 | 8 | 86 | 5,281 | partial (pure parts + hook-driven backend lifecycle implemented; WGSLNodeBuilder codegen + JS `wgpu_*` glue missing) |
| `src/renderers/webxr` | 3 | 3 | 1 | 10 | 1,023 | stubbed/partial (state only) |
| `src/nodes` | 225 | 226 | 134 | 417 | 23,033 | partial/ported (see `NODES_CORE.md`) |
| `src/examples/jsm` (35 subdirs + `Addons.blood`) | 489 across 36 subdirs + `Addons.js` | 469 | 317 | 1,473 | 132,828 | partial |
| `src/examples/demo` (Blood-only) | — | 1 | 1 | 8 | 213 | smoke test |
| `src/web` (Blood-only) | — | 1 | 0 | 0 | 90 | wasm entry `WebDemo.blood` (`@export("three_webgl_demo")`) |

Repo totals at snapshot: **1,102** source files + **740** test files = **1,842**
`.blood` files, **323,217 lines** (**248,350** source + **74,867** tests), **3,536**
test blocks. Reference: three.js `src` = 766 `.js` files / 191,157 lines;
`examples/jsm` = 489 `.js` files / 234,868 lines. (The `src/renderers/gl/Gl.blood`,
`src/examples/demo/SceneDemo.blood` and `src/web/WebDemo.blood` files have no
three.js counterpart; coverage counts **1,099** Blood files in mirrored dirs.)

`src/renderers` recursive total: 170 source files, 100 test files, 585 blocks, 50,580
lines (vs 293 `.js` / 72,808 lines in three.js `src/renderers`).

Coverage (`THREE_DIR=…/three sh tools/coverage.sh`, 2026-12-25 07:47):
`TOTAL 1255 three / 1099 blood / 1075 matched / 180 missing` — see
[COVERAGE.md](COVERAGE.md). Missing: `src/` 151 (109 `ShaderChunk`, 18 `ShaderLib`,
5 `math/interpolants`, 2 `lights/webgpu`, 3 `loaders/nodes`, 3 `materials`, 10
`nodes`, 1 `extras/lib/earcut`); `examples/jsm/` 29 (20 `libs`, 3 loaders:
`collada/ColladaComposer`, `lwo/IFFParser`, `lwo/LWO2Parser`; 6 tsl:
`WebGLNodesHandler`, `display/{StereoPassNode,TAAUNode,TransitionNode}`,
`shadows/{TileShadowNode,TileShadowNodeHelper}`).

## Audit summary (session `AUDIT*.md` ledger)

Independent read-only audits ran during the porting wave; their findings are the
honest status of "ported but not yet working":

- **AUDIT-1** (math/core/objects/cameras/scenes/lights/geometries): 97/99 files,
  ~94% methods, 592 tests passing in isolation. Gaps then: `Matrix2`,
  `FrustumArray`, `Vector3.project/unproject`, `fromBufferAttribute`,
  `Raycaster.camera/setFromCamera`, `Frustum.intersectsObject`, `Skeleton.pose`,
  `BatchedMesh` sorting, `CubeCamera` children, `Intersection` fields, Tube/Extrude
  curve stand-in. **Fixed afterwards** (Matrix2, FrustumArray, project/unproject,
  fromBufferAttribute, Raycaster.camera/setFromCamera, Frustum.intersectsObject,
  Skeleton.pose — 133 tests).
- **AUDIT-2** (materials/textures/animation/loaders/extras/helpers/audio/shaders):
  ~80% API / ~72% depth. Gaps: `Material.setValues`/toJSON, NodeMaterials (later
  added), `MaterialLoader` subtype fields (later fixed), `ObjectLoader` returns
  `ParsedNode` not a live scene graph, `PropertyBinding` write-through gaps,
  `BufferGeometryLoader` interleaved/instancing (later fixed), GPU generators
  no-op, audio state-only. Strengths: shaders byte-identical, curves/Earcut/helpers
  complete, mixer faithful.
- **AUDIT-3 / 7 / 9** (renderers): 161→170 renderer files. `WebGLRenderer.render()`
  is wired to `WebGLRendererPipeline`, but: pipeline draws only registered objects
  (live scene graph draws nothing), render targets not fully bound, shadow pass
  counts only, `compile`/`compileAsync` empty, `renderBufferDirectFull` issues both
  drawArrays and drawElements for indexed draws, light uniforms never wired in
  `setProgram`, texture units never replayed, transmission pass RT never allocated,
  readback/copy don't bind target/texture; `Gl` covers 173 ops vs 11 missing three.js
  `gl.*` names. `webgpu` shell ~26%, `webgl-fallback` ~65% (draw path landed later
  per audit-7 C).
- **AUDIT-8 / 11** (nodes, historical): 223/225 three.js node files covered (226
  Blood files); TSL expressions DO generate GLSL end-to-end (`TSLGenerate_tests`
  8/8); at audit time programs did not (`build_node` never called `setup()`, no
  `TextureNode.generate`, no `NodeMaterial.build`, no light graph, `TSLCore` ~15%,
  388/393 node tests passing). **Since fixed:** `build_node` runs per-node `setup`
  (`NodeBuilder.blood:11-14, 477-493`), `TextureNode.generate` exists
  (`TextureNode.blood:216`), `NodeMaterial.build` exists (`NodeMaterial.blood:410`),
  `LightsNode.setup`/`setup_light_node` exist (`LightsNode.blood:366,542`). Still
  open: `build_node` does not invoke `LightsNode`'s `setup` override
  (`LightsNode.blood:535`), `ShadowNode`/`ShadowFilterNode` placeholders, MaterialX
  CPU-only, `TSLCore` ~15%, no `Matrix2` `NodeValue` variant.
- **AUDIT-5 / 6 / 10 / 13** (examples/jsm): families grew from 187 to 410 files
  at those audits and to 469 source files at this snapshot; see the table below.
  Repeated pattern: geometry/CPU math and seeded-RNG parity are high fidelity;
  anything needing the TSL node-graph builder, DOM, WebXR session, WebGPU compute
  or third-party physics engines is a documented stub or delegated to host hooks.
- **AUDIT-15 … AUDIT-20** (follow-ups): WebGPU backend lifecycle and utils
  device-facing methods landed; `tsl/lighting` + `lighting/data`, MaterialX*,
  SVGLoader/TTFLoader, CityGenerator, Simplify/EdgeSplit/Tessellate, Sculptor
  family and MD2CharacterComplex landed; `src/web/WebDemo.blood` wasm entry added;
  `WebGPURenderer` parameters/fallback landed.
- **AUDIT-21** (docs vs code, 2026-12-25): corrected the counts and stale claims
  in this file, README, CONVENTIONS, renderer-webgpu/webgl/glue-notes,
  NODES_CORE and bench/RESULTS (wasm entry exists, WebGPU lifecycle implemented,
  node gaps fixed, coverage regenerated).

## Per-module notes

### Top level (`src/*.blood`)

`constants.blood` (`three.constants`, `REVISION = "189dev"`), `utils.blood`
(`three.utils`), and the entry-bundle namespace maps `Three`, `ThreeCore`,
`ThreeLegacy`, `ThreeNodes`, `ThreeTSL`, `ThreeWebGPU` (each a struct with
`modules()` listing the ported module paths; Blood has no re-export lists). Tests:
`Three_tests.blood` (3 blocks), `utils_tests.blood` (10 blocks).

Deviations: `constants.js` object groups are flattened (`FrontSide`,
`TrianglesDrawMode`, `MOUSE_LEFT`, …); `utils.blood` has no DOM (`createElementNS`
returns a placeholder string), no TypedArray helpers (use `AttributeArray`), console
hooks and the `warnOnce` cache live in a `ConsoleHook` value, and `probeAsync` /
`yieldToMain` / `enhanceLogMessage` are not ported.

### `src/math` — 24 files vs 29 three.js

Ported: all 24 top-level math files including `Matrix2.blood` and
`FrustumArray.blood`; the five `interpolants/*` files are merged into
`Interpolant.blood` (Discrete, Linear, Cubic, QuaternionLinear, Bezier).
24 test files, 249 blocks.

Deviations: `@derive(Copy)` on math structs, built-in `.clone()`, `to_copy()`
instead of `copy()`; out-params are `mut`; random methods take `std.rand.Rng`;
`Euler.order` is a `str` (so `Euler` is not `Copy`); `ColorManagement` fixes the
working space to linear-sRGB and `Color.copy` is `Color.copyFrom`. Object-dependent
helpers (`expandByObject`, `setFromObject`, `fromBufferAttribute`) are present where
landed (`Vector3.project/unproject`, `Raycaster.camera/setFromCamera`) but some
remain deferred.

### `src/core` — 18/18 files

Ported with 14 test files / 107 blocks. Key deviations (all in `Object3D.blood`,
`EventDispatcher.blood`, `BufferGeometry.blood`, `Raycaster.blood`):

- `Object3D`: children are owned `Vec<Object3D>`; `parent_id: Option<u64>` instead of a
  parent reference; `id` defaults to `0` (no counter); `rotation`/`quaternion` sync is
  explicit (`setRotationFromEuler`-style helpers) rather than via `_onChange`
  callbacks; `raycast_fn: Option<fn(...)>` hook instead of virtual `raycast`.
- `EventDispatcher`: listeners are function pointers keyed by event type, no closures,
  `Event { kind }` payload only.
- `BufferAttribute` wraps `AttributeArray` (`F64/U32/U16/U8/I8/I16/I32`), `Vec` backed;
  `BufferGeometry` attributes are `std.Map<str, BufferAttribute>`; `userData`,
  `toJSON`/`fromJSON`, `is*` flags dropped.
- `RenderTarget` is plain data; textures are referenced by id/option since the texture
  layer is a separate value layer. `Clock`/`Timer` use `std.perf.now_ns()`.

### `src/objects`, `src/cameras`, `src/scenes`, `src/lights` — all top-level files ported

14/14, 6/6, 3/3, 12/12 (the two `lights/webgpu` lights are
`src/nodes/IESSpotLightNode.blood` and `ProjectorLightNode.blood`). Test files:
14 (103 blocks), 6 (36), 3 (14), 9 (31).

Deviations: every subtype embeds its base (`object: Object3D`, `light: Light`,
`material: Material`); `Mesh.material` is a single `Material` (no array);
`LightShadow.camera` is a `ShadowCamera` enum (Orthographic/Perspective);
`CubeCamera` keeps its six `PerspectiveCamera`s in `cameras: Vec<_>` instead of
`children`; `BatchedMesh` stores its instance matrices/colours in flat arrays rather
than DataTextures; `SkinnedMesh`/`Skeleton` own their bones/bone inverses.

### `src/geometries` — 22/22, `src/materials` — 18 top-level + 18 node materials

All geometry constructors keep three.js defaults; `parameters` are typed structs;
base `BufferGeometry` embedded as `geometry`. Materials embed
`material: three.materials.Material`; texture slots are owned
`Option<three.textures.Texture>` (deep-copied by `to_copy`, not aliased); `to_copy`
replaces `copy`; no `setValues` object-map helper. `Materials.js` barrel is skipped.
`src/materials/nodes/` has all 18 NodeMaterial classes (MeshStandard/Physical/Basic/
Lambert/Phong/Toon/Matcap/Normal/SSS, LineBasic/Dashed/2, Points, Sprite, Shadow,
Volume, NodeMaterial + `NodeMaterials.blood` registry); `three/src/materials/nodes/manager/*`
(2 files) is not ported. 20 test files / 68 blocks in `src/materials`.

### `src/textures` — 17/17 (5 test files)

`Texture` is an owned value with a `TextureSource` value (no shared source);
`dispose()` calls an optional `on_dispose` function pointer instead of dispatching to
listeners; subtypes embed `texture: Texture`. DOM-backed subtypes
(`CanvasTexture`, `VideoTexture`, `HTMLTexture`, `VideoFrameTexture`,
`FramebufferTexture`) are data placeholders holding dimensions/ids — no canvas, video
or external framebuffer.

### `src/animation` — 14/14 (8 test files, 83 blocks)

`AnimationMixer` owns its root, actions (`Vec<AnimationAction>`) and bindings
(`Vec<PropertyMixer>`); `PropertyBinding` resolves by name paths on owned values (no
arbitrary JS object graph, no closures; write-through for material/morph/skeleton
targets is partial); tracks are in `src/animation/tracks/`. `AnimationObjectGroup`
is a value registry.

### `src/audio` — 5/5, host-model stubs

No Web Audio API in Blood. `AudioContext.blood` defines `AudioContext` and `AudioNode`
value descriptors; `Audio`, `PositionalAudio`, `AudioListener`, `AudioAnalyser` keep
the full surface and state machine, with `Audio`/`AudioListener` embedding `Object3D`.
`AudioContext.getContext()` returns a fresh value (no process singleton). Playback,
decoding and DSP are the host's job.

### `src/helpers` — 13/13 (13 test files, 59 blocks)

Each helper embeds the `Line`/`LineSegments`/`Mesh` it builds (`object`), computes
geometry in Blood, and has no GL: where three.js renders through the renderer, the
port records state/flags. `LightProbeHelper`/`TextureHelper`/`RectAreaLightHelper`
etc. are pure value builders.

### `src/loaders` — 17 files vs 19 three.js (16 top-level + 3 `nodes/`)

All 16 top-level loaders plus `JsonValue.blood` (the JSON value model replacing
`JSON.parse`); `loaders/nodes/*` (`MaterialXLoader` etc.) not ported. 17 test files /
43 blocks.

Deviations: no `fetch`/`XHR`/`Image`/`AudioContext`/`DOMParser`. `FileLoader`,
`ImageLoader`, `TextureLoader`, `AudioLoader` take host callbacks (`fn(url) -> Option<…>`)
and delegate IO; `Loader.loadAsync` (Promise) is not ported; `LoadingManager` is an
owned value (no `DefaultLoadingManager` global); `Cache` is a value; loaders embed
`loader: Loader`; `ObjectLoader`/`MaterialLoader`/`BufferGeometryLoader` parse the
`JsonValue` tree (`ObjectLoader` produces a `ParsedNode` tree, not a live
`Object3D` graph; `MaterialLoader` now covers subtype fields; `BufferGeometryLoader`
handles interleaved/instanced attributes); `CompressedTextureLoader`,
`CubeTextureLoader`, `DataTextureLoader`, `ImageBitmapLoader` are config +
host-callback shells.

### `src/extras` — 26 files vs 27 three.js (27th is duplicate `lib/earcut.js`)

Ported: `Curve`, `CurvePath`, `Path`, `Shape`, `ShapePath`, `ShapeUtils`, `Earcut`,
`Interpolations`, all 10 `curves/*` (flattened into `src/extras/`), `Controls`,
`DataUtils`, `ImageUtils`, `TextureUtils`, `PMREMGenerator`, `CubeMapGenerator`,
`BackgroundBlurGenerator`. 26 test files, 110 blocks.

Placeholders (no WebGLRenderer): `extras/PMREMGenerator.blood`,
`extras/CubeMapGenerator.blood`, `extras/BackgroundBlurGenerator.blood` keep the full
public surface and the pure parameter math but represent GPU state as placeholders
(`renderer: Option<str>`, `CubeMaterial` descriptors, uniform values); draws are
no-ops/recorded. See also `src/renderers/common/extras/*` for the newer node-based
versions.

### `src/renderers` — top level (6 files) and `gl/` (1 file + C stub)

`WebGLRenderer.blood` ports the facade: context/canvas parameters (`WebGLCanvas`
owned stand-in), size/pixel ratio, viewport/scissor, clear colour, render-target
state, animation loop, reset/dispose; GL calls go through `three.gl.Gl`; `render()`
calls `WebGLRendererPipeline`. `WebGLRendererPipeline.blood` is the draw-pipeline
seam: it renders only objects registered via `registerMesh`/`registerGeometry`/
`registerMaterial` (registry-based — a live scene graph is not traversed yet);
render-target binding is partial, the shadow pass counts only, and
`renderBufferDirectFull` still has the audit-9 double-draw bug for indexed draws.
`WebGLRenderTarget`, `WebGLCubeRenderTarget`, `WebGLArrayRenderTarget`,
`WebGL3DRenderTarget` are data structs. 4 test files (including
`WebGLRendererPipeline_tests.blood`, `WebGLRendererTargetShadow_tests.blood`),
42 blocks.

`src/renderers/gl/Gl.blood` is the `extern service Gl` (173 WebGL2 ops as `gl_*`
imports); `gl_stub.c` is the auto-generated native link stub. Contract:
[renderer-webgl.md](renderer-webgl.md); browser glue:
[renderer-webgl-glue-notes.md](renderer-webgl-glue-notes.md). The audit noted 11
three.js `gl.*` names still missing (queries, transform feedback,
`getContextAttributes`, `makeXRCompatible`, `getSupportedExtensions`).

### `src/renderers/shaders` — 5 files covering 132 three.js files

`ShaderChunk.blood` (one `str` const per GLSL chunk, exact template text),
`ShaderLib.blood` (`ShaderDef { name, vertexShader, fragmentShader }` assembled from
chunks in JS order), `UniformsLib.blood`, `UniformsUtils.blood`, `DFGLUTData.blood`.
5 test files, 21 blocks. GLSL is plain text; `${...}` placeholders stay verbatim.

### `src/renderers/webgl` — 30/30 files (28 test files, 232 blocks)

Pure logic is ported file-by-file (`WebGLPrograms`, `WebGLProgram`, `WebGLState`,
`WebGLTextures`, `WebGLLights`, `WebGLShadowMap`, `WebGLBackground`,
`WebGLBindingStates`, `WebGLMaterials`, `WebGLMorphtargets`, `WebGLProperties`,
`WebGLRenderLists`, `WebGLRenderStates`, `WebGLShaderCache`, `WebGLUniforms`,
`WebGLUniformsGroups`, `WebGLExtensions`, `WebGLCapabilities`, `WebGLUtils`,
`WebGLClipping`, `WebGLEnvironments`, `WebGLGeometries`, `WebGLAttributes`,
`WebGLObjects`, `WebGLOutput`, `WebGLAnimation`, `WebGLBufferRenderer`,
`WebGLIndexedBufferRenderer`, `WebGLInfo`, …).

Deviations: every GL call is `Gl.xxx(move ctx, …)` with `needs { Gl }` /
`needs { TexGl }` effects; `properties` WeakMaps become `std.Map<u64, …>` keyed by
id; polymorphic textures become `TextureRef` + `TextureSource` (raw RGBA bytes,
nearest-neighbour `resizeImage` instead of canvas); render targets in
`WebGLShadowMap` are CPU `ShadowMapTarget` descriptors and `renderer.state` is a
`ShadowGlState` stub; `WebGLObjects`/`WebGLUniforms`/`WebGLLights`/`WebGLMorphtargets`/
`WebGLBackground`/`WebGLTextures` carry documented stubs where three.js reaches into
the full renderer or DOM. Audit-9 gaps still open: light uniforms not wired in
`setProgram`, `textures.setupRenderTarget` not called, target-view lookup, shadow
counts only, compile empty, texture-unit recorder never replayed, uniform-group
buffer upload, transmission pass RT, readback/copy bindings.

### `src/renderers/common` — 73 files vs 72 (incl. 9 `nodes`, 3 `extras`)

Pure subsystems ported and tested: `Info`, `Lighting`, `CanvasTarget`, `ChainMap`,
`DataMap`, `Attributes`, `Geometries`, `Pipelines` helpers, `RenderList(s)`,
`RenderContext(s)`, `BlendMode`, `BufferUtils`, `Uniform`/`UniformsGroup`,
`Storage*`/`SampledTexture`/`Sampler`, `TimestampQueryPool`, `Animation`,
`RenderPipeline`, `RendererPipeline`, `StandardDrawingPipeline`, `XRManager`,
`Textures`, `Buffer`, `UniformBuffer`, `XRRenderTarget`, `Background`, `BundleGroup`,
`ClippingContext`, `Color4`, `ComputePipeline`, `GPUTimer`,
`IndirectStorageBufferAttribute`, `ProgrammableStage`, `ReadbackBuffer`,
`RendererUtils`, `RenderObjects`, and the `nodes/*` wrappers (incl. `NodeManager`).
47 test files, 147 blocks (12,173 source lines).

Stubbed/partial: `Renderer.blood` ports the full state/configuration surface but
`render()`, `compileAsync()`, `compute()`, `_renderScene()`, `renderObject()`,
output/readback entry points are trait-style stubs that record arguments;
`Backend.blood` is the abstract hook surface with a `hooks` table; `Pipelines`,
`Bindings`, `BindGroup`, `Pipeline`, `RenderObject`, `RenderObjectPipeline`,
`DirectRenderPipeline`, `QuadMesh`, `PostProcessing`, `InspectorBase`,
`RenderBundle(s)`, `CubeRenderTarget` are surfaces/skeletons. `extras/PMREMGenerator`,
`CubeMapGenerator`, `BackgroundBlurGenerator` keep descriptors and pure math; the TSL
fragment graphs are not reconstructed (materials are `CubeMaterial` descriptors).
`RenderPipeline.js`, `StandardDrawingPipeline.js`, `XRManager.js` and
`nodes/NodeManager.js` are now present by filename but the first two are
pipeline-surface skeletons and `NodeManager` is only exercised once node graphs
build.

### `src/renderers/webgl-fallback` — 13 files vs 12

`WebGLBackend.blood` embeds `common.Backend` (`base`) and implements the backend
surface over `three.gl.Gl` (draw/framebuffer/copies landed per audit-7 C);
`WebGLBufferRenderer.blood`; `WebGLTypes.blood` is an extra shared type file;
`nodes/GLSLNodeBuilder.blood` ports the WGSL/GLSL code-generation tables and pure
templates; `utils/*` (9 files) port capabilities/extensions/state/attribute/texture
utils, several as stub/recorded GL state (`WebGLAttributeUtils`, `WebGLUtils`,
`WebGLTimestampQueryPool`, `WebGLState` parts). 6 test files, 45 blocks.

### `src/renderers/webgpu` — 39/39 files (8 test files, 86 blocks, 5,281 lines)

Fully ported: all 23 descriptor files, `WebGPUConstants`, `WebGPUCapabilities`, and
the pure tables/decision helpers in `WebGPUUtils`, `WebGPUTextureUtils`,
`WebGPUAttributeUtils`, `WebGPUBindingUtils`, `WebGPUPipelineUtils`,
`WebGPUTexturePassUtils` (`MIPMAP_SHADER_SOURCE`, `FACE_MAT`),
`WebGPUTimestampQueryPool`, `nodes/WGSLNodeFunction` (hand-written parser, no regexps),
`WGSLNodeParser`, `BasicNodeLibrary`, `StandardNodeLibrary`, `WebGPURenderer`
(parameters surface, `selectBackend`, webgl-fallback switch on init failure,
`StandardNodeLibrary`, `init`). `WGSLNodeBuilder` ports all tables and template
helpers; the stateful codegen builder is stubbed.

`WebGPUBackend.blood` (1,476 lines) implements the hook-driven lifecycle over the
`WebGPUDeviceOps` function-pointer table: `beginRender` (:909), `finishRender` (:950),
`draw` (:1105), `clear` (:1126), `beginCompute`/`compute`/`finishCompute`
(:1178-1235), `copyFramebufferToTexture` (:1270), `copyTextureToTextureRegion`,
`copyTextureToBuffer`, `initTexture` (:631), `initRenderTarget` (:663),
`updateTexture`/`destroyTextureById`/`updateSize`/`destroyCanvasTarget`. The
device-facing `webgpu/utils/*` methods are real too (attribute create/update,
bind-group layout/bind-group caches with refcounts, render/compute pipeline creation,
texture/sampler creation + mipmap pass utils, timestamp query pool, `submitCommand`).
`WebGPUBackend_tests.blood` has 28 test blocks, including a recording mock-device
encoder → pass → pipeline/bind groups → buffers → draw → end → finish trace. Details:
[renderer-webgpu.md](renderer-webgpu.md). Remaining gaps: real JS `wgpu_*` glue,
`WebGPURenderer` → `common.Renderer.render()` wiring (`common.Renderer.render()` is
still a stub), async pipeline creation, render bundles/occlusion resolve/timestamp
resolve inside `finishRender`, and `WGSLNodeBuilder` codegen.

### `src/renderers/webxr` — 3/3 files

State-only: `WebXRManager` keeps session/state/controller registry/camera rig;
`WebXRController` keeps target-ray/grip/hand groups and the pinch state machine;
`WebXRDepthSensing` keeps the occlusion mesh + external texture holder. XR/DOM
objects are opaque `u64` handles; `setSession` records the handle; renderer callbacks
and frame pose reads are the host's job. `update` takes plain `InputFrame` /
`InputSourceState` data.

### `src/nodes` — 226 files vs 225 (134 test files, 417 blocks, 23,033 lines)

Design and per-file list: [../src/nodes/NODES_CORE.md](../src/nodes/NODES_CORE.md).
One `Node` struct + `NodeKind` enum (48 variants) replaces the class hierarchy;
`NodeBuilder` is a single-pass GLSL-flavoured builder that now runs per-node `setup`
(`NodeBuilder.blood:11-14, 477-493`); `NodeValue` models raw JS values (no `Matrix2`
variant — `src/math/Matrix2.blood` exists); `id` defaults to 0 and the builder
assigns ids on entry (`Node.with_id` for stable identity). Extra Blood files vs
three.js: `CheckerNode`, `FogNode`, `ShapesNode`, `NodeTSL`, `TSLCompat`,
`TSLFunctions` (renamed/split helpers); missing vs three.js by basename (10):
`Nodes.js`, `TSL.js` (barrels), `functions/material/*` 6, `procedural/Checker.js`,
`shapes/Shapes.js` (`fog/Fog.js` is matched).

Node graph status: TSL expressions generate GLSL; `NodeBuilder.build_node` runs
per-node `setup`; `TextureNode.generate` exists (`TextureNode.blood:216`);
`NodeMaterial.build` exists (`NodeMaterial.blood:410`, vertex/fragment graph + GLSL
result); `LightsNode.setup`/`setup_light_node` exist (`LightsNode.blood:366,542`).
Still open: `build_node` does not invoke `LightsNode`'s `setup` override
(`LightsNode.blood:535`) — light graphs are not wired in; `ShadowNode`/
`ShadowFilterNode` placeholders; `MaterialX` CPU-only; `TSLCore` ~15%; closures
(`onUpdate`/`onReference`), `StackNode` callback builders, `nodeProxy`/`Fn` chaining
omitted. (The 388/393 pass figure is from audit-8 time, not re-run.)

### `src/examples/demo` — `SceneDemo.blood` (Blood-only)

213-line smoke test / demo (no three.js counterpart): builds a scene through the
ported public API — geometries, materials, meshes, groups, scene, perspective +
orthographic cameras, lights, matrix updates, camera projection of a `Vector3`,
`Mesh.raycast`, `Color` conversions and an `AnimationClip` sampled by an
`AnimationMixer` — and returns a `DemoSummary`; `main` prints it via
`std.sys.Stdio`. `SceneDemo_tests.blood`: 8 blocks.

### `src/examples/jsm` — 469 source files vs 489 across 36 subdirs + `Addons.js`

29 three.js paths are not present by basename: 20 `libs/` (vendored JS),
3 `loaders/` (`collada/ColladaComposer`, `lwo/IFFParser`, `lwo/LWO2Parser`), and
6 `tsl/` (`WebGLNodesHandler`, `display/{StereoPassNode,TAAUNode,TransitionNode}`,
`shadows/{TileShadowNode,TileShadowNodeHelper}`). `Addons.js` is matched by
`Addons.blood`; `misc`, `modifiers` and `generators` are complete by filename;
`MaterialX*` (8 files), `SVGLoader`, `TTFLoader`, `tsl/lighting` + `lighting/data`
and `usd/*` are matched. Blood has many helper files with no three.js counterpart at
that path (e.g. `exporters/ExportCommon`, `loaders/FBXTree`, `LoaderUtil`,
`XmlValue`, `XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`,
`postprocessing/PostShaders`, `shaders/ShaderEntry`, `CheckerNode`, `FogNode`,
`ShapesNode`, `NodeTSL`, `TSLCompat`, `TSLFunctions`, `WebGLTypes`, `JsonValue`,
`WebDemo`).

| Subdir | three.js | Blood (source) | Test files | Blocks | Notes |
|---|---:|---:|---:|---:|---|
| `animation` | 2 | 2 | 2 | 5 | full: CCDIKSolver (bone array + rootWorld), AnimationClipCreator (injected RNG) |
| `capabilities` | 2 | 2 | 1 | 3 | full: WebGL/WebGPU probes via caller function pointers |
| `controls` | 9 | 9 | 9 | 95 | all ported; DOM events become explicit `on_*` handlers taking pointer state; controls embed `object`; no `connect()` to DOM elements |
| `csm` | 5 | 5 | 4 | 20 | full CPU side; `CSMShadowNode` graph not built (value functions instead); `CSMShader` GLSL strings complete |
| `curves` | 5 | 5 | 5 | 26 | NURBS curves/surfaces/volumes/utils, CurveExtras |
| `effects` | 5 | 5 | 4 | 14 | full (needs host renderer for `render()`); Anaglyph/Stereo/ParallaxBarrier/Ascii/Outline |
| `environments` | 3 | 3 | 3 | 8 | Room/Debug/Color environments as data |
| `exporters` | 8 | 9 | 5 | 43 | GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter`, `DRACOExporter`, `EXRExporter` are gap stubs (external WASM/fflate/renderer readback unavailable); `ExportCommon.blood` helper |
| `generators` | 16 | 16 | 7 | 36 | partial: all files present (incl. `CityGenerator`); all `create*Material` TSL node materials dropped (plain materials); geometry + seeded RNG match |
| `geometries` | 9 | 9 | 8 | 27 | BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text (+`ParametricFunctions`) |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only: BitonicSort/PrefixSum/CountingSort are CPU reference + step metadata; `compute()` no-op; TSL compute kernels absent |
| `helpers` | 14 | 14 | 11 | 58 | all ported; GL draw helpers are value builders |
| `inspector` | 41 | 41 | 15 | 135 | partial: headless state machine + profiler data model, Extension/Inspector/RendererInspector/Storage, extensions (color-grading, tsl-graph), tabs, ui; DOM rendering via hooks/opaque ids; tabs are placeholder `Tab`s |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids): renderer/camera opaque u64 ids; matrix/transform math |
| `interactive` | 4 | 4 | 2 | 8 | partial: `HTMLMesh` surface only (no html2canvas/DOM/events); InteractiveGroup/SelectionBox/SelectionHelper logic ported |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub): VXGI, RayTracedRadiosity, LightProbeGrid*, LightMapper, Clustered/DynamicLighting are config/state + pure math (SH basis, charts, jitter, emitters); TSL node classes not ported |
| `lights` | 7 | 7 | 2 | 9 | partial: `SunShadowNode`/`SunLightNode` documented stubs; `SunLight`/`SunLightShadow` (CPU matrices), LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 36 | Line2, LineSegments2, LineGeometry, LineSegmentsGeometry, LineMaterial, Wireframe, WireframeGeometry2 + `webgpu/*` (3); value builders |
| `loaders` | 73 | 76 | 52 | 220 | partial — GLTF, FBX, Collada, OBJ, MTL, STL, PLY, DDS, KTX, EXR, HDR, RGBE, LDraw, LWO, 3MF, AMF, TDS, VRML, MD2, BVH, NRRD, PCD, PDB, TGA, VTK, XYZ, PVR, KSPLAT/SPLAT/SPZ, JXL, LUT3dl/Cube/Image, GCode, MDD, IES, KMZ, USDZ, Font, GaussianSplatPLY, HDRCube, SVG, TTF, DRACO, KTX2, TIFF, UltraHDR, VOX, 3DM, MaterialX* (8 files), USD* + helpers (`FBXTree`, `LoaderUtil`, `XmlValue`, `XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`, `usd/*`, `materialx/*`). IO via host callbacks; GLTF has no skinning-apply/morph/Draco; FBX binary-only, no skinning; EXR no PIZ/B44/DWA. Missing (3): `collada/ColladaComposer`, `lwo/IFFParser`, `lwo/LWO2Parser` |
| `materials` | 3 | 3 | 2 | 9 | full CPU side (WoodNodeMaterial TSL graph not built; MaterialX noise approximated) |
| `math` | 11 | 11 | 11 | 39 | ConvexHull, MeshSurfaceSampler, Octree, Lut, … |
| `misc` | 18 | 18 | 17 | 63 | partial: all files present (incl. `MD2CharacterComplex`, `Sculptor`, `SculptorMesh`, `SculptorTools`); `MD2Character.loadParts` not ported; GPUComputationRenderer/ProgressiveLightMapGPU surface-only; LoadingScreen state-only |
| `modifiers` | 5 | 5 | 4 | 22 | CurveModifier + CurveModifierGPU (spline texture + shader chunk), SimplifyModifier, EdgeSplitModifier, TessellateModifier |
| `objects` | 13 | 13 | 13 | 59 | Sky, SkyMesh, Water, Water2Mesh, WaterMesh, Reflector, ShadowMesh, GroundedSkybox, GaussianSplat, Impostor, Lensflare, LensflareMesh, MarchingCubes — value builders/placeholders where GL-dependent |
| `offscreen` | 3 | 3 | 1 | 3 | partial: worker/DOM/loader host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial: engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host; shapes/transforms/mesh add-remove logic ported; `addScene` not ported in Ammo/Jolt |
| `pipelines` | 2 | 2 | 1 | 3 | stub: `MeshletDrawingPipeline` = constants + bit-pack helpers; `VisibilityBufferDrawingPipeline` = `SUBPIXEL_SCALE`/`edgeFunction`/`toSubpixel`; no MeshletBatch, createMeshlets, draw/resolve passes |
| `postprocessing` | 24 | 25 | 1 | 30 | EffectComposer + 23 passes as pass state/data (`Pass` embedded; `ComposerPass` enum replaces `instanceof`); `PostShaders.blood` helper; no renderer execution |
| `renderers` | 4 | 4 | 2 | 9 | partial: SVGRenderer/CSS3DRenderer/CSS2DRenderer (no DOM), Projector; pure math |
| `shaders` | 35 | 36 | 35 | 41 | all shader definitions as `str`/uniform tables; `ShaderEntry.blood` helper |
| `textures` | 1 | 1 | 1 | 2 | full: `FlakesTexture` returns RGBA bytes + alias |
| `transpiler` | 8 | 8 | 2 | 24 | partial: AST, Linker, ShaderToyDecoder ported; `WGSLEncoder`/`TSLEncoder` surface only; `GLSLDecoder` tokenizer only (no preprocessor/parser/polyfills) |
| `tsl` | 73 | 67 | 67 | 309 | partial: `math` 3/3, `utils` 10/10, `lighting` 3/3 + `lighting/data` 5/5 complete; `display` 46/49 (present ones are mostly partial — tunables + RT setup + CPU/scalar helpers, missing TSL Loop/If pass graphs); `shadows` 0/2; `WebGLNodesHandler` missing. Missing display: StereoPassNode, TAAUNode, TransitionNode; missing shadows: TileShadowNode, TileShadowNodeHelper |
| `utils` | 23 | 23 | 11 | 66 | partial: BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils (retargetClip), SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils, UVsDebug layout ported; `WorkerPool` (state), `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `Reprojection`, `WebGL/WebGPUTextureUtils.decompress` are stubs/placeholders (no workers/GL) |
| `webxr` | 13 | 13 | 1 | 4 | partial/surface: constants, labels, state machines, vertex/index generation, raycast math, OculusHandPointerModel geometry+pinch; DOM buttons, `navigator.xr`, session/controller events, GLTF loading, mesh creation are host hooks |
| `libs` | 20 | 0 | 0 | 0 | not started (vendored third-party JS: basis, chevrotain, draco, fflate, ktx-parse, lil-gui, meshopt, mikktspace, motion-controllers, potpack, stats, tween, utif, zstddec, …) |

## Stub list (surface-only or placeholder files)

Files that expose the three.js names but do not perform the real work:

- **No GPU / renderer**
  - `src/extras/PMREMGenerator.blood`, `CubeMapGenerator.blood`,
    `BackgroundBlurGenerator.blood` — placeholders + pure math; draws are no-ops.
  - `src/renderers/common/extras/PMREMGenerator.blood`, `CubeMapGenerator.blood`,
    `BackgroundBlurGenerator.blood` — `CubeMaterial` descriptors; TSL fragment graphs
    not reconstructed; `render()` records a request.
  - `src/renderers/common/Renderer.blood` — state/config surface; `render`,
    `compileAsync`, `compute`, `_renderScene`, `renderObject`, readback are stubs.
  - `src/renderers/common/Backend.blood`, `InspectorBase.blood`,
    `DirectRenderPipeline.blood`, `QuadMesh.blood`, `PostProcessing.blood`,
    `CubeRenderTarget.blood`, `Pipelines.blood`, `Bindings.blood`,
    `RenderObject.blood` (parts), `RenderPipeline.blood`,
    `StandardDrawingPipeline.blood`, `RendererPipeline.blood` (surface),
    `Lighting.blood` (parts), `Info.blood` (parts), `Uniform.blood` (parts).
  - `src/renderers/WebGLRendererPipeline.blood` — real draw loop but
    registry-based (registered objects only), partial render-target binding, shadow
    count only, double-draw bug in `renderBufferDirectFull`.
  - `src/renderers/webgpu/WebGPUBackend.blood` — backend surface + `WebGPUDeviceOps`
    hooks **with the render/compute/copy/texture/render-target lifecycle
    implemented** (hook-driven, mock-device tested). Remaining stubs:
    `nodes/WGSLNodeBuilder.blood` stateful codegen builder; no real JS `wgpu_*`
    glue; `common.Renderer.render()` still a stub so no frame runs end to end.
    `webgpu/utils/*` device-facing methods are implemented (see
    [renderer-webgpu.md](renderer-webgpu.md)).
  - `src/renderers/webgl-fallback/WebGLBackend.blood` — surface + hooks over `Gl`
    (draw/framebuffer/copies landed; lifecycle/manager hooks still stub);
    `utils/WebGLAttributeUtils`, `WebGLUtils`, `WebGLTimestampQueryPool`,
    `WebGLState` parts stub/recorded.
  - `src/renderers/webgl/WebGLObjects.blood`, `WebGLShadowMap.blood` (CPU
    descriptors), `WebGLBackground.blood`, `WebGLTextures.blood` (DOM/canvas parts),
    `WebGLUniforms.blood`, `WebGLLights.blood`, `WebGLMorphtargets.blood` —
    documented stubs where three.js reaches into the full renderer/DOM.
  - `src/renderers/gl/gl_stub.c` — zeros; the real implementation is `web/gl_glue.js`
    (JS) or a native glue.
  - `src/nodes/*` — TSL expressions generate GLSL; `build_node` runs per-node `setup`,
    `TextureNode.generate` and `NodeMaterial.build` exist. Still stubbed/partial:
    light-graph wiring (`build_node` does not call `LightsNode`'s `setup`),
    `ShadowNode`/`ShadowFilterNode` placeholders, `TSLCore` ~15%, no `Matrix2`
    `NodeValue` variant, `WGSLNodeBuilder` codegen.
- **No device / host API**
  - `src/audio/*` — Web Audio host model (value descriptors; playback is the host's).
  - `src/renderers/webxr/*` — state only; XR objects are opaque handles.
  - `src/textures/CanvasTexture.blood`, `VideoTexture.blood`, `HTMLTexture.blood`,
    `VideoFrameTexture.blood`, `FramebufferTexture.blood` — dimension/id placeholders.
  - `src/loaders/ImageBitmapLoader.blood`, `ImageLoader.blood`, `TextureLoader.blood`,
    `AudioLoader.blood`, `FileLoader.blood` — host-callback shells (by design).
- **External modules not available**
  - `src/examples/jsm/exporters/KTX2Exporter.blood`, `DRACOExporter.blood`,
    `EXRExporter.blood` — constants/options only; `parse` returns `.None`.
  - `src/examples/jsm/utils/WorkerPool.blood`, `ShadowMapViewer.blood`,
    `ShadowMapViewerGPU.blood`, `unwrapUVs.blood`, `SceneOptimizer.blood`,
    `GutterFillGenerator.blood`, `ImpostorAtlas.blood`, `SeamStitchGenerator.blood`,
    `MeshletGeometryUtils.blood`, `Reprojection.blood`, `WebGLTextureUtils.blood`,
    `WebGPUTextureUtils.blood` — placeholders (some state-only).
  - `src/examples/jsm/pipelines/*` — constants/bit-pack helpers only.
  - `src/examples/jsm/transpiler/WGSLEncoder.blood`, `TSLEncoder.blood`,
    `GLSLDecoder.blood` — surface/tokenizer only.
  - `src/examples/jsm/interactive/HTMLMesh.blood` — surface only.
  - `src/examples/jsm/lighting/*` GPU entry points (VXGI, RayTracedRadiosity,
    LightProbeGrid*, LightMapper) and `lights/SunLightNode.blood`/`SunShadowNode.blood`
    — config/state + pure math, GPU work documented stubs.
  - `src/examples/jsm/gpgpu/*` — CPU reference implementations, no TSL compute.
  - `src/examples/jsm/tsl/display/*` — 46 of 49 present nodes are partial (mostly
    CPU/scalar helpers; no TSL Loop/If pass graphs); 3 display
    (`StereoPassNode`, `TAAUNode`, `TransitionNode`), 2 shadows (`TileShadowNode`,
    `TileShadowNodeHelper`) and `WebGLNodesHandler` are absent; `lighting` (3) and
    `lighting/data` (5) are present.
  - `src/examples/jsm/loaders/KTXLoader.blood`, `DDSLoader.blood`, `HDRLoader.blood`,
    `IESLoader.blood` are **not** stubs: their container parsers are ported and tested;
    only the GPU upload/transcode step is outside Blood (the parse result is data).
- **Helpers by design**
  - `src/examples/jsm/exporters/ExportCommon.blood`, `loaders/FBXTree.blood`,
    `LoaderUtil.blood`, `XmlValue.blood`, `XmlUse.blood`, `Zip.blood`, `Inflate.blood`,
    `ColladaParser.blood` (moved from `collada/`), `postprocessing/PostShaders.blood`,
    `shaders/ShaderEntry.blood`, `src/loaders/JsonValue.blood`, `src/nodes/CheckerNode.blood`,
    `FogNode.blood`, `ShapesNode.blood`, `NodeTSL.blood`, `TSLCompat.blood`,
    `TSLFunctions.blood`, `webgl-fallback/WebGLTypes.blood`, `src/web/WebDemo.blood` —
    internal support / renamed / Blood-only files with no three.js counterpart at
    that path.

## How to add a new ported file

1. **Pick the source.** Copy the three.js file into the matching path:
   `three/src/<dir>/<Name>.js` → `src/<dir>/<Name>.blood`;
   `three/examples/jsm/<sub>/<Name>.js` → `src/examples/jsm/<sub>/<Name>.blood`.
   Strip JSDoc when reading it:
   `perl -0pe 's{/\*.*?\*/}{}gs; s{^\s*//.*$}{}gm' <file> | grep -v '^\s*$'`.
2. **Namespace.** Same namespace as the directory (`three.math`, `three.core`,
   `three.objects`, `three.renderers.webgl`, `three.renderers.webgpu`,
   `three.nodes`, `three.examples.<sub>`, …). Tests live next to the file as
   `<Name>_tests.blood` in the same namespace. No `use` imports: write cross-namespace
   names in full (`three.math.Vector3`, `three.core.Object3D`, …).
3. **Header.** Start with
   `/// Port of three/src/<dir>/<Name>.js (three.js r189dev).` + one-line description.
   Record every deviation under `/// Port notes:` / `/// Deviations:` and any
   surface-only part explicitly (see the stub list above for the style).
4. **Translate the API** following [../CONVENTIONS.md](../CONVENTIONS.md):
   `T.new(...)` constructors (+ `default()` for the no-arg JS constructor, `zero()`/
   `one()`/`splat()` where useful), `mut` receiver for in-place methods, pure `fn`
   for value returns, no inheritance (embed the base struct and forward), no closures
   in fields (function pointers + `Event { kind }`), no `clone()`/`copy()` definitions
   (`to_copy` instead of `copy`, built-in `.clone()` for `Copy` types), out-params are
   `mut` at call sites, `f64` for all JS numbers, copy formulas literally (epsilon
   values, operation order, `Math.round` → `floor(x + 0.5)`), RNG passed as
   `mut rng: std.rand.Rng`, ids default to `0`, no `is*` flags, skip
   `toJSON`/`fromJSON`/`userData`.
5. **Replace platform APIs.** DOM elements, GPU objects and XR objects become opaque
   `u64`/`str` handles; IO goes through a host callback parameter (`host: fn(url) ->
   Option<…>`); GL calls go through `three.gl.Gl` (`needs { Gl }`); WebGPU device ops
   go through `WebGPUDeviceOps`; audio is a value descriptor. Document each substitution.
6. **Write tests.** At least a few `test "..." { ... }` blocks per file, ported from
   `three/test/unit/src/<path>.tests.js` where practical, covering the main methods and
   three.js defaults. Use `std.f64` helpers (`approx`-style comparisons with an epsilon).
7. **Verify in a scratch copy** so parallel agents never share a compiler store:
   ```sh
   export PATH="$HOME/.blood/bin:$PATH"
   scratch=/private/var/folders/xf/sm953qjj3p1310bl06sbfbvc0000gn/T/opencode/agents/<you>
   rm -rf "$scratch"; mkdir -p "$scratch"
   cp -R /Users/muhammadhassan/blood-three/. "$scratch/"
   cp your-new-files into "$scratch/src/<dir>/"
   cd "$scratch" && blood test src/<dir>/<Name>_tests.blood
   ```
   If a file that is **not yours** fails to compile in the shared tree, ignore it or
   remove it from your scratch copy only. Never edit another agent's file.
   Run `blood lint` too (the repo's `blood-lint.json` allows five noisy rules).
8. **Update the docs.** Add the file to the per-module counts in this file and the
   layer table in [../README.md](../README.md) (or leave it to the integrator if the
   change is small). If the file changes a contract (FFI, hooks), update
   `docs/renderer-webgl.md` / `docs/renderer-webgl-glue-notes.md` /
   `docs/renderer-webgpu.md` / `src/nodes/NODES_CORE.md`.

## Verification commands

```sh
# counts used in this document (prune the compiler's hidden .blood/ store dirs)
find src -path '*/.blood' -prune -o -type f -name '*.blood' -print | wc -l
find src -path '*/.blood' -prune -o -type f -name '*.blood' ! -name '*_tests.blood' -print | wc -l
find src -path '*/.blood' -prune -o -type f -name '*_tests.blood' -print | wc -l
find src -path '*/.blood' -prune -o -type f -name '*.blood' ! -name '*_tests.blood' -print0 | xargs -0 cat | wc -l
find src -path '*/.blood' -prune -o -type f -name '*_tests.blood' -print0 | xargs -0 cat | wc -l
grep -rhE '^\s*test "' src --include='*_tests.blood' --exclude-dir=.blood | wc -l

# coverage report (regenerates docs/COVERAGE.md table + MISSING list)
THREE_DIR=/path/to/three sh tools/coverage.sh

# per directory (recursive)
for d in src/math src/core ... src/renderers/webgl src/renderers/common src/nodes src/examples/jsm; do
  echo "$d src=$(find "$d" -path '*/.blood' -prune -o -type f -name '*.blood' ! -name '*_tests.blood' -print | wc -l)"
  echo "   tests=$(find "$d" -path '*/.blood' -prune -o -type f -name '*_tests.blood' -print | wc -l)"
  echo "   blocks=$(grep -rhE '^\s*test "' "$d" --include='*_tests.blood' --exclude-dir=.blood 2>/dev/null | wc -l)"
  echo "   lines=$(find "$d" -path '*/.blood' -prune -o -type f -name '*.blood' ! -name '*_tests.blood' -print0 | xargs -0 cat 2>/dev/null | wc -l)"
done

# three.js comparison (sparse clone with src + examples/jsm)
T=three
find "$T/src" -name '*.js' | wc -l; find "$T/src" -name '*.js' -print0 | xargs -0 cat | wc -l
find "$T/examples/jsm" -name '*.js' | wc -l; find "$T/examples/jsm" -name '*.js' -print0 | xargs -0 cat | wc -l
for d in $T/examples/jsm/*/; do echo "$(basename "$d") $(find "$d" -name '*.js' | wc -l)"; done

# file-set diff for examples/jsm
comm -13 <(find src/examples/jsm -path '*/.blood' -prune -o -name '*.blood' ! -name '*_tests.blood' -print | sed 's|src/examples/jsm/||; s|\.blood$||' | sort) \
         <(find "$T/examples/jsm" -name '*.js' | sed "s|$T/examples/jsm/||; s|\.js$||" | sort)

# checks
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test
blood lint
bench/run.sh
web/build.sh            # needs wasm-ld + wasm32 clang; @export entry exists (src/web/WebDemo.blood)
```

At the snapshot time the repo was still being modified (HEAD moved several times
during the docs refresh). The old "in-flight edits / whole-package `blood check`
not clean (AUDIT-11)" note is historical and has **not** been re-verified in the
AUDIT-21 docs refresh: re-run `blood check`, `blood test`, `blood lint` and
`web/build.sh` to confirm the current state. `blood-lint.json` still allows five
rules. The open renderer verification findings from AUDIT-9/18 (light uniforms in
`setProgram`, `renderBufferDirectFull` double-draw, registry-only pipeline, unbound
render targets, empty `compile`) and the node-graph wiring gaps are listed in
README "Known deviations" and above. Verify your own files in a scratch copy and
re-run the whole-package checks once the tree settles.
