# Porting guide and per-module status

Companion to [../README.md](../README.md) and [../CONVENTIONS.md](../CONVENTIONS.md).
This file records, per module, how much of three.js **r189dev** is ported, how many
tests exist, the notable deviations, which files are surface-only stubs, and what the
independent audits found.

All numbers below are a **snapshot** taken **2026-12-25 08:50 WIB, HEAD `618651d`**
(the repo was still being modified by parallel agents while the docs were refreshed,
so a few files of drift are expected; re-run the commands at the bottom of this
file). Test counts are both `*_tests.blood` files and `test "..." { }` blocks.

## Summary

| Dir | three.js `.js` | Blood source | Test files | Test blocks | Blood source lines | Status |
|---|---:|---:|---:|---:|---:|---|
| `src/*.blood` (top level) | 8 | 8 | 2 | 13 | 1,029 | ported |
| `src/math` (+ `interpolants`) | 29 (24 top + 5 interpolants) | 24 | 24 | 249 | 7,135 | ported (interpolants merged) |
| `src/core` | 18 | 18 | 14 | 107 | 3,869 | ported |
| `src/objects` | 14 | 14 | 14 | 103 | 3,824 | ported |
| `src/cameras` | 6 | 6 | 6 | 36 | 847 | ported |
| `src/scenes` | 3 | 3 | 3 | 14 | 227 | ported |
| `src/lights` (+ `webgpu/`) | 14 (12 top + 2 webgpu) | 14 (12 + 2 webgpu) | 11 | 35 | 1,053 | ported (webgpu lights have node counterparts in `src/nodes`) |
| `src/geometries` | 22 | 22 | 22 | 89 | 3,439 | ported |
| `src/materials` (+ `nodes/`, `nodes/manager/`) | 39 (19 top + 20 nodes) | 39 (19 + 20) | 39 | 120 | 5,007 | ported (all NodeMaterials + `Materials.blood` barrel + `NodeMaterialInstance`/`NodeMaterialObserver`) |
| `src/textures` | 17 | 17 | 5 | 24 | 1,250 | ported (DOM-backed types are placeholders) |
| `src/animation` (+ `tracks`) | 14 (8 top + 6 tracks) | 14 | 8 | 86 | 5,197 | ported |
| `src/audio` | 5 | 5 | 5 | 24 | 921 | stubbed (host model) |
| `src/helpers` | 13 | 13 | 13 | 59 | 1,736 | ported (no GL) |
| `src/loaders` (+ `nodes/`) | 19 (16 top + 3 nodes) | 20 (17 top incl. `JsonValue` + 3 nodes) | 18 | 52 | 4,277 | ported (top-level + `NodeLoader`/`NodeMaterialLoader`/`NodeObjectLoader`) |
| `src/extras` | 27 | 26 | 26 | 110 | 4,203 | partial (3 PMREM/Cube/Blur generators are placeholders; `lib/earcut.js` folded) |
| `src/renderers` (top) | 5 | 6 | 5 | 51 | 5,526 | partial (facade + targets + `WebGLRendererPipeline`) |
| `src/renderers/gl` | — | 1 + `gl_stub.c` | 1 | 2 | 321 | Blood-only FFI contract (173 `gl_*` ops) |
| `src/renderers/shaders` | 132 | 5 | 5 | 21 | 8,038 | ported (bundled) |
| `src/renderers/webgl` | 30 | 30 | 28 | 232 | 13,631 | partial (GL via `three.gl.Gl`; audit-9 fixes landed) |
| `src/renderers/common` | 72 (incl. 9 nodes + 3 extras) | 73 (incl. 9 nodes + 3 extras) | 48 | 152 | 12,534 | partial (`Renderer.init`/`render` → `pipelineRender`; default project hook wired) |
| `src/renderers/webgl-fallback` | 12 | 13 | 6 | 46 | 6,113 | partial (`WebGLBackend.draw` wired; backend + buffer renderer + GLSLNodeBuilder + utils) |
| `src/renderers/webgpu` | 39 | 39 | 8 | 86 | 5,281 | partial (pure parts + hook-driven backend lifecycle implemented; WGSLNodeBuilder codegen + JS `wgpu_*` glue missing) |
| `src/renderers/webxr` | 3 | 3 | 1 | 10 | 1,023 | stubbed/partial (state only) |
| `src/nodes` | 225 | 226 | 134 | 420 | 23,895 | partial/ported (see `NODES_CORE.md`) |
| `src/examples/jsm` (35 subdirs + `Addons.blood`) | 489 across 36 subdirs + `Addons.js` | 478 (469 mirrored + 9 helper) | 333 | 1,608 | 150,946 | partial (see below) |
| `src/examples/demo` (Blood-only) | — | 1 | 1 | 8 | 213 | smoke test |
| `src/web` (Blood-only) | — | 1 | 0 | 0 | 90 | wasm entry `WebDemo.blood` (`@export("three_webgl_demo")`) |

Repo totals at snapshot: **1,119** source files + **780** test files = **1,899**
`.blood` files, **352,128 lines** (**271,173** source + **80,955** tests), **3,757**
test blocks, 0 empty files. Reference: three.js `src` = 766 `.js` files / 191,157
lines; `examples/jsm` = 489 `.js` files / 234,868 lines. (The
`src/renderers/gl/Gl.blood`, `src/examples/demo/SceneDemo.blood` and
`src/web/WebDemo.blood` files have no three.js counterpart; coverage counts
**1,116** Blood files in mirrored dirs.)

`src/renderers` recursive total: 170 source files, 102 test files, 600 blocks, 52,467
lines (vs 293 `.js` / 72,808 lines in three.js `src/renderers`).

Coverage (`THREE_DIR=…/three sh tools/coverage.sh`, 2026-12-25 08:50):
`TOTAL 1255 three / 1116 blood / 1092 matched / 163 missing` — see
[COVERAGE.md](COVERAGE.md). Missing: `src/` **143** = 127 bundled shader files
(109 `ShaderChunk`, 18 `ShaderLib`) + 16 folded/renamed files (5
`math/interpolants`, 2 `nodes` barrels `Nodes.js`/`TSL.js`, 6
`nodes/functions/material/*`, `procedural/Checker.js` → `CheckerNode.blood`,
`shapes/Shapes.js` → `ShapesNode.blood`, `extras/lib/earcut.js` →
`Earcut.blood`); `examples/jsm/` **20** = only `libs/*`. Every non-bundled,
non-alias file is matched: `src/` 623/766 (100% excluding the above),
`examples/jsm/` **469/469 (100% excluding `libs/`)**.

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
- **AUDIT-3 / 7 / 9** (renderers, historical): 161→170 renderer files.
  `WebGLRenderer.render()` is wired to `WebGLRendererPipeline`. Findings at the
  time: pipeline drew only registered objects, render targets not fully bound,
  shadow pass counts only, `compile`/`compileAsync` empty, `renderBufferDirectFull`
  issued both drawArrays and drawElements for indexed draws, light uniforms never
  wired in `setProgram`, texture units never replayed, transmission pass RT never
  allocated, readback/copy didn't bind target/texture; `Gl` covers 173 ops vs 11
  missing three.js `gl.*` names. **Since fixed:** live scene-graph traversal,
  double-draw, GPU shadow depth pass, light uniforms, `compile`/`compileAsync`,
  texture-unit replay, transmission target reuse, copy binding, render-target
  setup (commits `2fe9d27`, `c2a9b8e`, `3caec89`, `6d53de9`); `Gl` still misses
  the 11 ops. `webgpu` shell ~26%, `webgl-fallback` ~65% (draw path landed later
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
  at those audits and to 478 source files (469 mirrored + 9 helper) at this
  snapshot; see the table below.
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
- **AUDIT-22** (load/test status): `blood check --all-errors` refused at load
  (`SVGLoader_tests.blood` stale names, `MaterialXDocument.blood` unqualified
  `XmlElement`/`usda_parse_float`); after a 2-line unblock, 60 refused definitions
  in 23 files (19 `moved_read_param`, 6 `view_escapes`, SVGLoader 15,
  MaterialXDocument 9, WebGLRendererPipeline 5, USDLoader/MaterialXLoader 5 each,
  TSL display/math/utils 16 files 1–3 each). Zero tests executed at load.
- **AUDIT-23** (WebGL frame path traced with a recording GL stub, snapshot
  `fee9ab1`): simple mesh draws `drawElements(4,36)` once, programs compile/link,
  shadow FBO depth draw issued; found **G1** program record fetched as copy →
  `vertexAttribPointer` never called, **G2** `WebGLUniforms.map` not remapped
  after shadow-sampler sort, **G3** light uniforms uploaded as zeros, **G4** clear
  colour not pushed in `render()` (white after shadow pass), **G5** stale viewport
  after shadow restore, **G6** facade↔pipeline cache swap → even frames program 0.
  Follow-up commits fixed the program write-back, in-frame `setRenderTarget`,
  light uniform upload, shadow GPU pass restore, and clear/viewport paths; the
  recording-stub trace has **not** been re-run against the current tree.
- **AUDIT-24** (loaders final fidelity): 73/73 loader files covered; 20 real
  (SVG 85, TTF 85, ColladaComposer/Parser 80, MaterialXDocument 85, USDParser 90,
  USDCParser 80, IFFParser 70, LWO2 80, TDS 70, TIFF 90, VOX 85, KMZ 80, SPZ 80,
  UltraHDR 70, PVR 85, HDRCube 80, GLTF 70, FBX 75, OBJ 90, PLY 80, STL 90),
  13 partial/stub (MaterialXLoader 65, CompileRegistry 25, NodeLibrary 30,
  SurfaceMappings 70, Hextile 65, Archive 60, USDLoader 55, USDComposer 45,
  LWO3Parser 20, VRML 30, 3DM 45, DRACO 45, KTX2 50). Top gaps: MaterialX→TSL,
  VRML subset, USDComposer features, deflated ZIP, DRACO/KTX2 decode hooks, GLTF
  decoder extensions, 3DM, LWO3, FBX NURBS/morph dict, TDS multi-material, TTF
  CFF, SVG CSS/gradients, PLY custom mapping.
- **AUDIT-25** (tsl final): 73/73 tsl files present (line ratio 0.43); at that
  time 3 real pass nodes (SSAO, FXAA, Transition), 4 partial (TAAU, Bloom, DOF,
  StereoPass), 11 placeholder/state-only (SSGI, SSR, SSS, SMAA, TRAA,
  TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline,
  StereoComposite); 5 tsl files failed check. **Since upgraded** by the
  `fix-tsl-passes` work: SSGI/SSR/SSS/SMAA/TAAU/TemporalReproject/RecurrentDenoise/
  GTAO/MotionBlur/Outline/StereoPass/Transition now have `setup()` node graphs
  (with documented gaps, e.g. TAAU history UV = `uv()` because `Reprojection` is
  not ported); tsl now has 73 test files / 359 blocks. The 5 check failures were
  addressed by `fix-check-errors-4`; the current tree still has a syntax error in
  `SSGINode.blood` at snapshot time.
- **AUDIT-26** (final recount): src 757/766 = 98.8% (8 gaps in flight),
  examples/jsm 469/469 = 100% (excl. libs), total 1226/1235 = 99.3%; 1,111
  source / 755 test files, 343,002 lines, 3,646 test blocks; perf round 4 results
  (projectObject 1000 meshes 10.8×, renderObjects 20.8×, renderBufferDirectFull
  15.2×); 261/263 renderer tests pass at that point. **Since fixed:** the 8 src
  gaps landed (`lights/webgpu` 2, `loaders/nodes` 3, `Materials.js`,
  `NodeMaterialInstance`, `NodeMaterialObserver`), helpers stubs replaced
  (`LightProbeGridHelper`, `LightProbeHelperGPU`, `TextureHelperGPU`), GPU shadow
  pass restored on the refactored pipeline.
- **AUDIT-27** (check/test): `blood check --all-errors` stopped at 2 load errors
  (`markUniformsLightsNeedsUpdate` in `WebGLRendererPipeline_tests.blood`,
  `shadowTargetView` in `WebGLRendererShadowGpu_tests.blood`); tests refused at
  load. Both test helpers were fixed in follow-up commits.
- **AUDIT-28 / AUDIT-29** were still running at snapshot time; no ledger file was
  available yet.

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

### `src/objects`, `src/cameras`, `src/scenes`, `src/lights` — all files ported

14/14, 6/6, 3/3, 14/14 (12 top-level + `src/lights/webgpu/IESSpotLight.blood`,
`ProjectorLight.blood`, with tests; node-side counterparts live in
`src/nodes/IESSpotLightNode.blood` / `ProjectorLightNode.blood`). Test files:
14 (103 blocks), 6 (36), 3 (14), 11 (35 blocks).

Deviations: every subtype embeds its base (`object: Object3D`, `light: Light`,
`material: Material`); `Mesh.material` is a single `Material` (no array);
`LightShadow.camera` is a `ShadowCamera` enum (Orthographic/Perspective);
`CubeCamera` keeps its six `PerspectiveCamera`s in `cameras: Vec<_>` instead of
`children`; `BatchedMesh` stores its instance matrices/colours in flat arrays rather
than DataTextures; `SkinnedMesh`/`Skeleton` own their bones/bone inverses.

### `src/geometries` — 22/22, `src/materials` — 39/39

All geometry constructors keep three.js defaults; `parameters` are typed structs;
base `BufferGeometry` embedded as `geometry`. Materials embed
`material: three.materials.Material`; texture slots are owned
`Option<three.textures.Texture>` (deep-copied by `to_copy`, not aliased); `to_copy`
replaces `copy`; no `setValues` object-map helper. `Materials.blood` is the
`Materials.js` barrel (registry of material classes). `src/materials/nodes/` has all
18 NodeMaterial classes (MeshStandard/Physical/Basic/Lambert/Phong/Toon/Matcap/
Normal/SSS, LineBasic/Dashed/2, Points, Sprite, Shadow, Volume, NodeMaterial +
`NodeMaterials.blood` registry), `NodeMaterialInstance.blood`, and
`manager/NodeMaterialObserver.blood`. 39 test files / 120 blocks in `src/materials`.

### `src/textures` — 17/17 (5 test files)

`Texture` is an owned value with a `TextureSource` value (no shared source);
`dispose()` calls an optional `on_dispose` function pointer instead of dispatching to
listeners; subtypes embed `texture: Texture`. DOM-backed subtypes
(`CanvasTexture`, `VideoTexture`, `HTMLTexture`, `VideoFrameTexture`,
`FramebufferTexture`) are data placeholders holding dimensions/ids — no canvas, video
or external framebuffer.

### `src/animation` — 14/14 (8 test files, 86 blocks)

`AnimationMixer` owns its root, actions (`Vec<AnimationAction>`) and bindings
(`Vec<PropertyMixer>`); `PropertyBinding` resolves by name paths on owned values (no
arbitrary JS object graph, no closures; write-through for material/morph/skeleton
targets is partial — `MaterialTarget` helpers); tracks are in
`src/animation/tracks/`. `AnimationObjectGroup` is a value registry.
`ObjectLoader` parses embedded animations through `AnimationClip.parse`.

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

### `src/loaders` — 20 files vs 19 three.js (16 top-level + 3 `nodes/`)

All 16 top-level loaders plus `JsonValue.blood` (the JSON value model replacing
`JSON.parse`) and `loaders/nodes/` (`NodeLoader`, `NodeMaterialLoader`,
`NodeObjectLoader`). 18 test files / 52 blocks.

Deviations: no `fetch`/`XHR`/`Image`/`AudioContext`/`DOMParser`. `FileLoader`,
`ImageLoader`, `TextureLoader`, `AudioLoader` take host callbacks (`fn(url) -> Option<…>`)
and delegate IO; `Loader.loadAsync` (Promise) is not ported; `LoadingManager` is an
owned value (no `DefaultLoadingManager` global); `Cache` is a value; loaders embed
`loader: Loader`; `ObjectLoader`/`MaterialLoader`/`BufferGeometryLoader` parse the
`JsonValue` tree (`ObjectLoader` produces a `ParsedNode` tree, not a live
`Object3D` graph, and parses animations via `AnimationClip.parse`;
`MaterialLoader` covers subtype fields; `BufferGeometryLoader` handles
interleaved/instanced attributes); `CompressedTextureLoader`,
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
calls `WebGLRendererPipeline`. `WebGLRendererPipeline.blood` (~4k lines) is the
draw pipeline: `projectObject` walks the **live scene graph** (`scene.object` +
children, visible/layers/matrices/frustum culling) and resolves geometry/material
through the `register*` registry keyed by `object.id` (Blood `Object3D` values carry
no geometry/material); it runs the **GPU shadow depth pass** (`renderShadowMap` →
`WebGLTextures.setupRenderTarget` depth targets, depth-material programs, real
`drawArrays`/`drawElements` into the shadow FBO, cube faces for point lights, VSM
targets allocated only), uploads **light/shadow uniforms** in `setProgram` (audit-9
fix), implements `compile`/`compileAsync`, replays texture units, reuses the
transmission render target per camera, calls `onBeforeRender`/`onAfterRender` hooks,
and handles Color or texture backgrounds (the background ShaderLib mesh draw is a
`BackgroundDraw` descriptor). Remaining caveats: single material per object, no
custom sort comparators, no `Material.onBeforeRender`/`scene.*` hooks, VSM blur
draws not issued, rect-area LTC tables not in `UniformsLib`, no custom
`ShaderMaterial`/`RawShaderMaterial` program link in the frame path, and the
recording-stub trace from AUDIT-23 has not been re-run after the refactor.
`WebGLRenderTarget`, `WebGLCubeRenderTarget`, `WebGLArrayRenderTarget`,
`WebGL3DRenderTarget` are data structs. 5 test files (including
`WebGLRendererPipeline_tests.blood`, `WebGLRendererTargetShadow_tests.blood`,
`WebGLRendererShadowGpu_tests.blood`), 51 blocks.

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
`WebGLShadowMap` are CPU `ShadowMapTarget` descriptors with a GPU depth pass on top;
`WebGLObjects`/`WebGLUniforms`/`WebGLLights`/`WebGLMorphtargets`/`WebGLBackground`/
`WebGLTextures` carry documented stubs where three.js reaches into the full
renderer or DOM. Audit-9 gaps are **fixed** (commit `2fe9d27`): light uniforms
uploaded in `setProgram`, `compile`/`compileAsync` implemented, TextureUnits
recorder replayed, UniformsGroups GPU upload, transmission target reused per
camera, `copyFramebufferToTexture` binding, `setupRenderTarget` called, program
record write-back (`WebGLPrograms.programAt` clone bug fixed). Still open: the 11
three.js `gl.*` names missing from `Gl`, rect-area LTC uniform tables, and some
DOM/canvas texture seams.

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
48 test files, 152 blocks (12,534 source lines).

Status: `Renderer.init()` is ported (initializes the backend, allocates the
subsystem ids, configures the pipeline, moves a WebGL backend into the pipeline);
`Renderer.render()`/`renderScene()` → `pipelineRender()`, `renderObject()` →
`pipelineRenderObject()`; the default `drawingPipelineProject` hook walks a
registered scene root through `StandardDrawingPipeline` when the hook is `.None`.
`WebGLBackend.draw` is wired and called by the common renderer when a WebGL
backend is attached. `Backend.blood` is the abstract hook surface with a `hooks`
table; `Pipelines`, `Bindings`, `BindGroup`, `Pipeline`, `RenderObject`,
`RenderObjectPipeline`, `DirectRenderPipeline`, `QuadMesh`, `PostProcessing`,
`InspectorBase`, `RenderBundle(s)`, `CubeRenderTarget` are surfaces/skeletons.
No end-to-end WebGPU frame yet (`WebGPUDeviceOps` hooks are host-supplied, default
`.None`). `extras/PMREMGenerator`,
`CubeMapGenerator`, `BackgroundBlurGenerator` keep descriptors and pure math; the TSL
fragment graphs are not reconstructed (materials are `CubeMaterial` descriptors).
`RenderPipeline.js`, `StandardDrawingPipeline.js`, `XRManager.js` and
`nodes/NodeManager.js` are now present by filename but the first two are
pipeline-surface skeletons and `NodeManager` is only exercised once node graphs
build.

### `src/renderers/webgl-fallback` — 13 files vs 12

`WebGLBackend.blood` embeds `common.Backend` (`base`) and implements the backend
surface over `three.gl.Gl` (`WebGLBackend.draw` is wired and called by
`common.Renderer` when a WebGL backend is attached; draw/framebuffer/copies landed
per audit-7 C); `WebGLBufferRenderer.blood`; `WebGLTypes.blood` is an extra shared
type file; `nodes/GLSLNodeBuilder.blood` ports the WGSL/GLSL code-generation tables
and pure templates; `utils/*` (9 files) port capabilities/extensions/state/attribute/
texture utils, several as stub/recorded GL state (`WebGLAttributeUtils`,
`WebGLUtils`, `WebGLTimestampQueryPool`, `WebGLState` parts); lifecycle/manager
hooks remain stubs. 6 test files, 46 blocks.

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

### `src/nodes` — 226 files vs 225 (134 test files, 420 blocks, 23,895 lines)

Design and per-file list: [../src/nodes/NODES_CORE.md](../src/nodes/NODES_CORE.md).
One `Node` struct + `NodeKind` enum (48 variants) replaces the class hierarchy;
`NodeBuilder` is a single-pass GLSL-flavoured builder that runs per-node `setup`
(`NodeBuilder.blood:11-14, 477-493`); `NodeValue` models raw JS values (no `Matrix2`
variant — `src/math/Matrix2.blood` exists); `id` defaults to 0 and the builder
assigns ids on entry (`Node.with_id` for stable identity). Extra Blood files vs
three.js: `CheckerNode`, `FogNode`, `ShapesNode`, `NodeTSL`, `TSLCompat`,
`TSLFunctions` (renamed/split helpers); missing vs three.js by basename (10):
`Nodes.js`, `TSL.js` (barrels), `functions/material/*` 6, `procedural/Checker.js`,
`shapes/Shapes.js` (`fog/Fog.js` is matched; `Checker`/`Shapes` are ported under
their `*Node.blood` names).

Node graph status: TSL expressions generate GLSL; `NodeBuilder.build_node` runs
per-node `setup`; `TextureNode.generate` exists (`TextureNode.blood:216`);
`NodeMaterial.build` exists (`NodeMaterial.blood:410`, vertex/fragment graph + GLSL
result) and invokes `LightsNode.setup`'s graph (AUDIT-16). Still open: `build_node`
itself does not invoke `LightsNode`'s `setup` override (`LightsNode.blood:535`);
`ShadowNode`/`ShadowFilterNode` placeholders; `MaterialX` CPU-only; `TSLCore` ~15%;
closures (`onUpdate`/`onReference`), `StackNode` callback builders,
`nodeProxy`/`Fn` chaining omitted. Node tests: 420/420 passing at 08:34
(`ff1cc0d`, recorded_type fast path + direct `NodeKind` construction).

### `src/examples/demo` — `SceneDemo.blood` (Blood-only)

213-line smoke test / demo (no three.js counterpart): builds a scene through the
ported public API — geometries, materials, meshes, groups, scene, perspective +
orthographic cameras, lights, matrix updates, camera projection of a `Vector3`,
`Mesh.raycast`, `Color` conversions and an `AnimationClip` sampled by an
`AnimationMixer` — and returns a `DemoSummary`; `main` prints it via
`std.sys.Stdio`. `SceneDemo_tests.blood`: 8 blocks.

### `src/examples/jsm` — 478 source files (469 mirrored + 9 helper) vs 489 across 36 subdirs + `Addons.js`

The only three.js paths not present by basename are the **20 `libs/`** vendored JS
modules. All 14 loader files previously missing landed (`collada/ColladaComposer`,
`lwo/IFFParser`, `lwo/LWO2Parser`, `SVGLoader`, `TTFLoader`, `MaterialX*`,
`usd/*`), and `tsl` is complete by filename (`WebGLNodesHandler`, `display` 49/49,
`shadows` 2/2, `lighting` + `data`, `math`, `utils`). `Addons.js` is matched by
`Addons.blood`. Blood has helper files with no three.js counterpart at that path
(e.g. `exporters/ExportCommon`, `loaders/FBXTree`, `LoaderUtil`, `XmlValue`,
`XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`,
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
| `exporters` | 8 | 9 | 7 | 55 | GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter` writes the full KTX2 container (header/level index/BASICFORMAT DFD/KVD/level data) for DataTexture/Data3DTexture; `EXRExporter` encodes DataTexture (RGBA float/half) with NONE/RLE/ZIPS/ZIP (fixed-Huffman deflate + LZ77); `DRACOExporter` remains a gap stub (external draco_encoder WASM); render-target readback variants of KTX2/EXR need a renderer; PIZ not ported; `ExportCommon.blood` helper |
| `generators` | 16 | 16 | 7 | 36 | partial: all files present (incl. `CityGenerator`); all `create*Material` TSL node materials dropped (plain materials); geometry + seeded RNG match |
| `geometries` | 9 | 9 | 8 | 27 | BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text (+`ParametricFunctions`) |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only: BitonicSort/PrefixSum/CountingSort are CPU reference + step metadata; `compute()` no-op; TSL compute kernels absent |
| `helpers` | 14 | 14 | 14 | 74 | all ported; GL draw helpers are value builders |
| `inspector` | 41 | 41 | 15 | 135 | partial: headless state machine + profiler data model, Extension/Inspector/RendererInspector/Storage, extensions (color-grading, tsl-graph), tabs, ui; DOM rendering via hooks/opaque ids; tabs are placeholder `Tab`s |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids): renderer/camera opaque u64 ids; matrix/transform math |
| `interactive` | 4 | 4 | 2 | 8 | partial: `HTMLMesh` surface only (no html2canvas/DOM/events); InteractiveGroup/SelectionBox/SelectionHelper logic ported |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub): VXGI, RayTracedRadiosity, LightProbeGrid* (`LightProbeGrid` 223-line CPU implementation), LightMapper, Clustered/DynamicLighting are config/state + pure math (SH basis, charts, jitter, emitters); TSL node classes not ported |
| `lights` | 7 | 7 | 2 | 9 | partial: `SunLightNode`/`SunShadowNode` build TSL node graphs (commit `5df2a21`); `SunLight`/`SunLightShadow` (CPU matrices), LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 36 | Line2, LineSegments2, LineGeometry, LineSegmentsGeometry, LineMaterial, Wireframe, WireframeGeometry2 + `webgpu/*` (3); value builders |
| `loaders` | 73 | 79 | 56 | 271 | **73/73 covered** — fidelity per AUDIT-24: 20 real (SVG 85, TTF 85, ColladaComposer/Parser 80, MaterialXDocument 85, USDParser 90, USDCParser 80, IFFParser 70, LWO2 80, TDS 70, TIFF 90, VOX 85, KMZ 80, SPZ 80, UltraHDR 70, PVR 85, HDRCube 80, GLTF 70, FBX 75, OBJ 90, PLY 80, STL 90), 13 partial/stub (MaterialXLoader 65, CompileRegistry 25, NodeLibrary 30, SurfaceMappings 70, Hextile 65, Archive 60, USDLoader 55, USDComposer 45, LWO3Parser 20, VRML 30, 3DM 45, DRACO 45, KTX2 50); helpers `FBXTree`, `LoaderUtil`, `XmlValue`, `XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`, `usd/*`, `materialx/*`; IO via host callbacks; top gaps: MaterialX→TSL, VRML subset, USDComposer features, deflated ZIP, DRACO/KTX2 decode hooks, GLTF decoder extensions, 3DM, LWO3, FBX NURBS/morph dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping |
| `materials` | 3 | 3 | 3 | 14 | full CPU side (`WoodNodeMaterial` TSL graph built; MaterialX noise approximated) |
| `math` | 11 | 11 | 11 | 39 | ConvexHull, MeshSurfaceSampler, Octree, Lut, … |
| `misc` | 18 | 18 | 17 | 63 | partial: all files present (incl. `MD2CharacterComplex`, `Sculptor`, `SculptorMesh`, `SculptorTools`); `MD2Character.loadParts` not ported; GPUComputationRenderer/ProgressiveLightMapGPU surface-only; LoadingScreen state-only |
| `modifiers` | 5 | 5 | 4 | 22 | CurveModifier + CurveModifierGPU (spline texture + real TSL graph), SimplifyModifier, EdgeSplitModifier, TessellateModifier |
| `objects` | 13 | 13 | 13 | 59 | Sky, SkyMesh, Water, Water2Mesh, WaterMesh, Reflector, ShadowMesh, GroundedSkybox, GaussianSplat, Impostor, Lensflare, LensflareMesh, MarchingCubes — value builders/placeholders where GL-dependent |
| `offscreen` | 3 | 3 | 1 | 3 | partial: worker/DOM/loader host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial: engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host; shapes/transforms/mesh add-remove logic ported; `addScene` not ported in Ammo/Jolt |
| `pipelines` | 2 | 2 | 1 | 3 | stub: `MeshletDrawingPipeline` = constants + bit-pack helpers; `VisibilityBufferDrawingPipeline` = `SUBPIXEL_SCALE`/`edgeFunction`/`toSubpixel`; no MeshletBatch, createMeshlets, draw/resolve passes |
| `postprocessing` | 24 | 25 | 1 | 30 | EffectComposer + 23 passes as pass state/data (`Pass` embedded; `ComposerPass` enum replaces `instanceof`); `PostShaders.blood` helper; no renderer execution |
| `renderers` | 4 | 4 | 2 | 9 | partial: SVGRenderer/CSS3DRenderer/CSS2DRenderer (no DOM), Projector; pure math |
| `shaders` | 35 | 36 | 35 | 41 | all shader definitions as `str`/uniform tables; `ShaderEntry.blood` helper |
| `textures` | 1 | 1 | 1 | 2 | full: `FlakesTexture` returns RGBA bytes + alias |
| `transpiler` | 8 | 8 | 2 | 24 | partial: AST, Linker, ShaderToyDecoder ported; `WGSLEncoder`/`TSLEncoder` surface only; `GLSLDecoder` tokenizer only (no preprocessor/parser/polyfills) |
| `tsl` | 73 | 73 | 73 | 359 | **73/73 present** — `math` 3/3, `utils` 10/10, `lighting` 3/3 + `lighting/data` 5/5, `display` 49/49, `shadows` 2/2, `WebGLNodesHandler`. Pass graphs upgraded after AUDIT-25: SSGI, SSR, SSS, SMAA, TAAU, TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline, StereoPass, Transition, SSAO, FXAA now have `setup()` node graphs; documented gaps remain (TAAU history UV = `uv()` because the TSL `Reprojection` helper is not ported; Bloom/DOF blur mips simplified; `SSGINode.blood` has a syntax error at snapshot time) |
| `utils` | 23 | 23 | 14 | 84 | partial: BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils (retargetClip), SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils, UVsDebug layout ported; `WorkerPool` (state), `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `WebGL/WebGPUTextureUtils.decompress` are stubs/placeholders (no workers/GL); `Reprojection` has the CPU state/math (history UV, previous-depth reprojection, motion depth test, history reset/update) with its TSL node graph omitted |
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
  - `src/renderers/common/Renderer.blood` — `init()`/`render()`→`pipelineRender()`
    wired; `compute`, parts of `_renderScene`, output/readback remain
    trait-style/hook surfaces; default `WebGPUDeviceOps` hooks are `.None`.
  - `src/renderers/common/Backend.blood`, `InspectorBase.blood`,
    `DirectRenderPipeline.blood`, `QuadMesh.blood`, `PostProcessing.blood`,
    `CubeRenderTarget.blood`, `Pipelines.blood`, `Bindings.blood`,
    `RenderObject.blood` (parts), `RenderPipeline.blood`,
    `StandardDrawingPipeline.blood`, `RendererPipeline.blood` (surface),
    `Lighting.blood` (parts), `Info.blood` (parts), `Uniform.blood` (parts).
  - `src/renderers/WebGLRendererPipeline.blood` —
    real draw loop over the live scene graph + registry; GPU shadow depth pass,
    light uniforms, compile, texture-unit replay, transmission RT reuse wired.
    Remaining caveats: single material per object, no custom sort comparators,
    VSM blur draws not issued, no custom `ShaderMaterial` program link,
    background ShaderLib draw recorded as descriptor.
  - `src/renderers/webgpu/WebGPUBackend.blood` — backend surface + `WebGPUDeviceOps`
    hooks **with the render/compute/copy/texture/render-target lifecycle
    implemented** (hook-driven, mock-device tested). Remaining stubs:
    `nodes/WGSLNodeBuilder.blood` stateful codegen builder; no real JS `wgpu_*`
    glue; no end-to-end WebGPU frame.
    `webgpu/utils/*` device-facing methods are implemented (see
    [renderer-webgpu.md](renderer-webgpu.md)).
  - `src/renderers/webgl-fallback/WebGLBackend.blood` — surface + hooks over `Gl`
    (`draw` wired and called by `common.Renderer`; framebuffer/copies landed;
    lifecycle/manager hooks still stub); `utils/WebGLAttributeUtils`, `WebGLUtils`,
    `WebGLTimestampQueryPool`, `WebGLState` parts stub/recorded.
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
  - `src/examples/jsm/exporters/DRACOExporter.blood` — constants/options + colour helper only; `parseAsync` returns `.None` (needs the external `draco_encoder` WASM).
  - `KTX2Exporter.blood` / `EXRExporter.blood` now encode DataTexture input (see the exporters row); their renderer/render-target readback variants and EXR PIZ compression are not ported.
  - `src/examples/jsm/utils/WorkerPool.blood`, `ShadowMapViewer.blood`,
    `ShadowMapViewerGPU.blood`, `unwrapUVs.blood`, `SceneOptimizer.blood`,
    `GutterFillGenerator.blood`, `ImpostorAtlas.blood`, `SeamStitchGenerator.blood`,
    `MeshletGeometryUtils.blood`, `WebGLTextureUtils.blood`,
    `WebGPUTextureUtils.blood` — placeholders (some state-only).
  - `src/examples/jsm/pipelines/*` — constants/bit-pack helpers only.
  - `src/examples/jsm/transpiler/WGSLEncoder.blood`, `TSLEncoder.blood`,
    `GLSLDecoder.blood` — surface/tokenizer only.
  - `src/examples/jsm/interactive/HTMLMesh.blood` — surface only.
  - `src/examples/jsm/lighting/*` GPU entry points (VXGI, RayTracedRadiosity,
    LightProbeGrid*, LightMapper) and `lights/SunLightNode.blood`/`SunShadowNode.blood`
    — config/state + pure math, GPU work documented stubs.
  - `src/examples/jsm/gpgpu/*` — CPU reference implementations, no TSL compute.
  - `src/examples/jsm/tsl/display/*` — all 49 present; after the post-AUDIT-25
    upgrade the pass nodes (SSGI, SSR, SSS, SMAA, TAAU, TemporalReproject,
    RecurrentDenoise, GTAO, MotionBlur, Outline, StereoPass, Transition, SSAO,
    FXAA) build `setup()` node graphs; documented gaps remain (TAAU/TemporalReproject
    history UV = `uv()` because the TSL `Reprojection` helper is not ported;
    Bloom/DOF blur mips simplified; `SSGINode.blood` syntax error at snapshot).
    `shadows` (2), `WebGLNodesHandler`, `lighting` (3) and `lighting/data` (5)
    are present.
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

## Remaining gaps (honest list at snapshot 08:50)

Status by area, with the remaining partial ports called out:

- **File coverage** — `src/` 623/766 (100% excluding 127 bundled shader files and
  16 folded/alias files); `examples/jsm/` 469/469 = 100% excluding `libs/`;
  `libs/` (20 vendored JS modules) intentionally not ported.
- **Renderer frame path** — `WebGLRenderer.render()` runs the pipeline over the
  live scene graph, GPU shadow depth pass, light uniforms, compile, texture-unit
  replay, transmission target reuse are wired. Remaining: custom
  `ShaderMaterial`/`RawShaderMaterial` program linking (and the background
  `ShaderLib` mesh draw), VSM blur draws, material arrays/groups, custom sort
  comparators, `Material.onBeforeRender`/`scene.onBeforeRender` hooks, rect-area
  LTC uniform tables, morph/skin/batching GL textures (host registers handles),
  program variants collapsed to full re-selection. The AUDIT-23 recording-stub
  trace has not been re-run after the refactor.
- **New renderer (`common` / `webgpu` / `webgl-fallback`)** — `Renderer.init`/
  `render` → `pipelineRender`, default `drawingPipelineProject` wired,
  `WebGLBackend.draw` wired, `WebGPUBackend` lifecycle implemented. Remaining:
  real JS `wgpu_*` glue, WebGPU end-to-end frame, async pipeline creation, render
  bundles/occlusion/timestamp resolve, `WebGLBackend` lifecycle hooks,
  `WGSLNodeBuilder` stateful codegen.
- **Nodes / TSL** — 226 files, TSL expressions generate GLSL, `NodeMaterial.build`
  invokes `LightsNode.setup`; open: `build_node` does not call `LightsNode.setup`,
  `ShadowNode`/`ShadowFilterNode` placeholders, `TSLCore` ~15%, `StackNode`/closure
  builders, no `Matrix2` `NodeValue`, `WGSLNodeBuilder` codegen, `MaterialX` TSL
  CPU-only.
- **TSL addon passes** — 73/73 files; post-AUDIT-25 pass graphs exist for the
  display nodes; remaining: TSL `Reprojection` helper (TAAU/TemporalReproject
  history UV), Bloom/DOF mip-chain blur fidelity, `SSGINode.blood` syntax error.
- **Loaders** — 73/73 files; fidelity per AUDIT-24 (20 real, 13 partial/stub):
  MaterialX→TSL, VRML subset, USDComposer features, deflated ZIP, DRACO/KTX2
  decode hooks, GLTF decoder extensions, 3DM, LWO3, FBX NURBS/morph dict, TDS
  multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping.
- **Addon families** — `pipelines` stub (MeshletBatch/createMeshlets/draw+resolve
  passes), `gpgpu` CPU-only (no TSL compute kernels), `lighting` GPU entry points
  stub, `transpiler` WGSL/TSL encoders + GLSLDecoder tokenizer-only, `physics`
  host hooks only, `utils` GPU/worker stubs, `exporters` KTX2/DRACO/EXR gap stubs,
  `csm` CSMShadowNode TSL graph not built, `generators` `create*Material` TSL
  node materials dropped, `postprocessing` pass state only (no renderer
  execution), `webxr` surface only, `interactive/HTMLMesh` surface only,
  `misc` GPUComputationRenderer/ProgressiveLightMapGPU surface only.
- **GPU-dependent generators** — `PMREMGenerator`/`CubeMapGenerator`/
  `BackgroundBlurGenerator` (extras + common/extras) placeholders.
- **Wasm** — `WebDemo.blood` entry + `web/gl_glue.js` (173 ops) exist; build
  blocked on `wasm-ld`/wasm32 clang.
- **Whole-package load** — at snapshot `blood check --all-errors` stops in the
  load phase with 23 load errors (1 `syntax_error` in
  `tsl/display/SSGINode.blood`, 22 `duplicate_definition` for shared test helpers
  in `src/materials/nodes/*_tests.blood`).
- **Audits** — ledger through `AUDIT-27`; `AUDIT-28`/`AUDIT-29` were in flight.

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
