# three.blood

A [Blood](https://github.com/anomalyco/blood) port of
[three.js](https://github.com/mrdoob/three.js) **r189dev** (`REVISION = "189dev"` in
`src/constants.blood`). Blood is a pre-alpha systems language; this project ports
three.js module by module, keeping three.js's class names, method names (camelCase),
field defaults and formulas. `f64` is used everywhere because three.js numbers are
IEEE-754 doubles.

Every ported file mirrors one three.js file (`src/math/Vector3.blood` ports
`three/src/math/Vector3.js`); the doc comment at the top names the source file and
records port notes / deviations. The three.js checkout used as the source of truth is
the `three/` sparse clone described in [CONVENTIONS.md](CONVENTIONS.md)
(766 `.js` files / 191,157 lines under `three/src`, 489 `.js` files / 234,868 lines
under `three/examples/jsm`).

## Status

Snapshot (2026-12-25, after the main parallel porting wave; some agents were still
landing files — re-run the commands below for current numbers):

- **1,042** source `.blood` files and **686** `*_tests.blood` files = **1,728** files
- **288,232 lines** total (**219,060** source + **69,172** tests)
- **3,264** `test "..." { }` blocks
- **411** addon files: **410** under `src/examples/jsm/` (36 of 37 subdirs; only
  `libs/` is absent) + `src/examples/demo/SceneDemo.blood` (Blood-only smoke demo);
  85 three.js `examples/jsm` paths are not present (20 `libs/`, 35 `tsl/`, 24
  `loaders/` incl. subdirs, 4 `misc/`, 1 `modifiers/`, `Addons.js`)
- 1 C file: `src/renderers/gl/gl_stub.c` (link stub for the `gl_*` FFI imports)
- 1 JS glue + demo + build script under `web/` (`gl_glue.js` 724 lines, `demo.html`,
  `build.sh`), 4 benchmarks + runner under `bench/`

```sh
find src -type f -name '*.blood' | wc -l                    # all .blood files
find src -type f -name '*.blood' ! -name '*_tests.blood' | wc -l
find src -type f -name '*_tests.blood' | wc -l
find src -type f -name '*.blood' -print0 | xargs -0 cat | wc -l
grep -rhE '^\s*test "' src --include='*_tests.blood' | wc -l
```

### Layer-by-layer

| three.js layer | Blood dir | three.js files | Blood source files | Status |
|---|---|---:|---:|---|
| `src/*.js` (constants, utils, entry bundles) | `src/*.blood` | 8 | 8 | ported (entry bundles are namespace maps; no re-exports in Blood) |
| `src/math/*` (+ `interpolants/*`) | `src/math/` | 29 | 24 | ported (all 24 top-level math files incl. `Matrix2`, `FrustumArray`; 5 interpolants merged into `Interpolant.blood`) |
| `src/core/*` | `src/core/` | 18 | 18 | ported |
| `src/objects/*` | `src/objects/` | 14 | 14 | ported |
| `src/cameras/*` | `src/cameras/` | 6 | 6 | ported |
| `src/scenes/*` | `src/scenes/` | 3 | 3 | ported |
| `src/lights/*` (incl. `lights/webgpu/*`) | `src/lights/` | 14 | 12 | ported (the two `lights/webgpu` lights live in `src/nodes/IESSpotLightNode.blood`, `ProjectorLightNode.blood`) |
| `src/geometries/*` | `src/geometries/` | 22 | 22 | ported |
| `src/materials/*` (top-level + `nodes/*`) | `src/materials/` | 39 (19 top + 20 nodes) | 36 (18 top + 18 nodes) | ported (top-level + NodeMaterial classes; `Materials.js` barrel and `nodes/manager/*` (2) skipped) |
| `src/textures/*` | `src/textures/` | 17 | 17 | ported (DOM-backed textures are data placeholders, see deviations) |
| `src/animation/*` (+ `tracks/*`) | `src/animation/` | 14 | 14 | ported |
| `src/audio/*` | `src/audio/` | 5 | 5 | stubbed — Web Audio is not available; value descriptors + host model only |
| `src/helpers/*` | `src/helpers/` | 13 | 13 | ported (no GL/DOM: draw calls are recorded) |
| `src/loaders/*` | `src/loaders/` | 19 | 17 | ported (`loaders/nodes/*` not ported; IO via host callbacks, extra `JsonValue.blood`) |
| `src/extras/*` (core, curves, lib) | `src/extras/` | 27 | 26 | partial — all pure math ported; `PMREMGenerator`, `CubeMapGenerator`, `BackgroundBlurGenerator` are surface-only placeholders (no GPU) |
| `src/renderers/*.js` (WebGLRenderer, targets, pipeline) | `src/renderers/` | 5 | 6 | partial — facade + render targets + `WebGLRendererPipeline` (draws only objects registered via `register*`); `render()`/`compile()` delegate to `three.webgl.*` / `three.gl.Gl` |
| `src/renderers/shaders/*` | `src/renderers/shaders/` | 132 | 5 | ported — bundled: `ShaderChunk` (all chunks as `str` constants), `ShaderLib`, `UniformsLib`, `UniformsUtils`, `DFGLUTData` |
| `src/renderers/webgl/*` | `src/renderers/webgl/` | 30 | 30 | partial — pure logic ported; all GL calls go through the `three.gl.Gl` extern service; some pipeline seams are stubbed/recorded (see deviations) |
| `src/renderers/common/*` | `src/renderers/common/` | 72 | 73 | partial — state/bookkeeping + pure subsystems ported (incl. `RenderPipeline`, `RendererPipeline`, `StandardDrawingPipeline`, `XRManager`, `Textures`, `Buffer`, `NodeManager`); `Renderer.render()`, pipelines, bindings and GPU submission are stubs/hooks |
| `src/renderers/webgl-fallback/*` | `src/renderers/webgl-fallback/` | 12 | 13 | partial — `WebGLBackend` draw/framebuffer/copies over `three.gl.Gl`, `WebGLBufferRenderer`, `GLSLNodeBuilder` + `utils/*` (`WebGLTypes.blood` is extra) |
| `src/renderers/webgpu/*` | `src/renderers/webgpu/` | 39 | 39 | partial — constants, descriptors, format tables, WGSL parser/builder tables ported; `WebGPUBackend` is a surface + `WebGPUDeviceOps` function-pointer hook table |
| `src/renderers/webxr/*` | `src/renderers/webxr/` | 3 | 3 | stubbed/partial — session/controller state only; XR objects are opaque `u64` handles |
| (Blood-only) WebGL2 FFI contract | `src/renderers/gl/` | — | 1 + `gl_stub.c` | extern service `three.gl.Gl` (173 `gl_*` imports) |
| `src/nodes/*` (TSL, node materials) | `src/nodes/` | 225 | 226 | partial/ported — node core, TSL operators, WGSL/GLSL node builder tables; TSL expressions emit GLSL, but node graphs/programs are not assembled (see `src/nodes/NODES_CORE.md`) |
| `examples/jsm/*` | `src/examples/jsm/` | 489 (37 subdirs) | 410 (36 subdirs) | partial — see below |
| (Blood-only) demo | `src/examples/demo/` | — | 1 + tests | `SceneDemo.blood` smoke test (geometries, materials, scene graph, lights, camera projection, `Mesh.raycast`, colour, `AnimationMixer`) |

### `src/examples/jsm` addons

| Subdir | three.js | Blood | Test files | Blocks | Status |
|---|---:|---:|---:|---:|---|
| `animation` | 2 | 2 | 2 | 5 | full (CCDIKSolver, AnimationClipCreator) |
| `capabilities` | 2 | 2 | 1 | 3 | full (hook-based WebGL/WebGPU probes) |
| `controls` | 9 | 9 | 9 | 95 | ported; DOM events become explicit `on_*` handlers; controls embed `object` |
| `csm` | 5 | 5 | 4 | 20 | full CPU side (CSMShadowNode node graph not built; `CSMShader` GLSL complete) |
| `curves` | 5 | 5 | 5 | 26 | ported (NURBS curves/surfaces/volumes/utils) |
| `effects` | 5 | 5 | 4 | 14 | full (needs host renderer for `render()`) |
| `environments` | 3 | 3 | 3 | 8 | ported (data) |
| `exporters` | 8 | 9 | 5 | 43 | partial — GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter`, `DRACOExporter`, `EXRExporter` are gap stubs; `ExportCommon.blood` helper |
| `generators` | 16 | 15 | 6 | 30 | partial — `CityGenerator` missing; `create*Material` TSL node materials dropped |
| `geometries` | 9 | 9 | 8 | 27 | ported (BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text) |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only — TSL compute kernels absent (BitonicSort/PrefixSum/CountingSort are CPU reference + metadata) |
| `helpers` | 14 | 14 | 11 | 58 | ported (GL draw helpers are value builders) |
| `inspector` | 41 | 41 | 15 | 135 | partial — headless state machine + profiler data model + extensions; DOM/UI via hooks |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids) |
| `interactive` | 4 | 4 | 2 | 8 | partial — `HTMLMesh` surface only; no DOM events |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub) — config/state + pure math (SH, charts, jitter, emitters); LightMapper, LightProbeGrid*, VXGI, Clustered/DynamicLighting GPU entry points are stubs |
| `lights` | 7 | 7 | 1 | 7 | partial — `SunShadowNode`/`SunLightNode` stubs; `SunLight`/`SunLightShadow`, LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 36 | ported incl. `webgpu/*` (Line2, LineSegments2, Wireframe); value builders |
| `loaders` | 73 | 56 | 39 | 153 | partial — GLTF, FBX, Collada, OBJ, MTL, STL, PLY, DDS, KTX, EXR, HDR, RGBE, LDraw, LWO, 3MF, AMF, TDS, VRML, MD2, BVH, NRRD, PCD, PDB, TGA, VTK, XYZ, PVR, KSPLAT/SPLAT/SPZ, JXL, LUT*, GCode, MDD, IES, KMZ, USDZ, Font, GaussianSplatPLY, LUTImage, HDRCube (+ helpers `FBXTree`, `LoaderUtil`, `XmlValue`, `XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`, `materialx/*`, `usd/*`); 24 three.js paths missing: DRACO, KTX2, SVG, TTF, TIFF, UltraHDR, VOX, VRML, 3DM, MaterialX (loader + subdir), `collada/*`, `lwo/IFFParser`+`LWO2Parser`, `usd/USDLoader`+`USDComposer`, `GLTFGaussianSplatLoaderExtension` |
| `materials` | 3 | 3 | 2 | 9 | full CPU side (WoodNodeMaterial TSL graph not built) |
| `math` | 11 | 11 | 11 | 39 | ported (ConvexHull, MeshSurfaceSampler, Octree, Lut, …) |
| `misc` | 18 | 14 | 13 | 36 | partial — `Sculptor`, `SculptorMesh`, `SculptorTools`, `MD2CharacterComplex` missing; GPUComputationRenderer/ProgressiveLightMapGPU surface-only |
| `modifiers` | 5 | 2 | 1 | 8 | partial — `CurveModifier` + `CurveModifierGPU`; `SimplifyModifier` (and EdgeSplit/Tessellate) missing |
| `objects` | 13 | 13 | 13 | 59 | ported (GL-dependent ones are value builders/placeholders) |
| `offscreen` | 3 | 3 | 1 | 3 | partial — worker/DOM host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial — engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host |
| `pipelines` | 2 | 2 | 1 | 3 | stub — constants + bit-pack/edge helpers only (no MeshletBatch, createMeshlets, draw/resolve passes) |
| `postprocessing` | 24 | 25 | 1 | 30 | ported as pass state/data (`Pass` embedded; `ComposerPass` enum; `PostShaders.blood` helper); no renderer execution |
| `renderers` | 4 | 4 | 2 | 9 | partial — SVGRenderer/CSS2DRenderer/CSS3DRenderer pure math, Projector; no DOM |
| `shaders` | 35 | 36 | 35 | 41 | ported (`ShaderEntry.blood` helper) |
| `textures` | 1 | 1 | 1 | 2 | full (`FlakesTexture` returns RGBA bytes) |
| `transpiler` | 8 | 8 | 1 | 9 | partial — AST, Linker, ShaderToyDecoder ported; WGSL/TSL encoders and GLSLDecoder are surface/tokenizer |
| `tsl` | 73 | 38 | 38 | 198 | partial — `math` 3/3 and `utils` 10/10 complete; `display` 25/49; `lighting` 0/8, `shadows` 0/2, `WebGLNodesHandler` missing |
| `utils` | 23 | 23 | 11 | 66 | partial — pure utils ported (BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils, SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils); `WorkerPool`, `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `Reprojection`, `WebGL/WebGPUTextureUtils` are stubs/placeholders |
| `webxr` | 13 | 13 | 1 | 4 | partial/surface — constants, labels, state machines, geometry, raycast math; no DOM/`navigator.xr`/controller GLTF |
| `libs` | 20 | 0 | 0 | 0 | not started (vendored third-party JS modules) |
| `Addons.js` (root) | 1 | 0 | 0 | 0 | not ported (barrel) |

Detailed per-family audit findings are in the session audit ledger
(`AUDIT.md` … `AUDIT-13.md`, referenced in [docs/PORTING.md](docs/PORTING.md)).

### What is new since the first version

- **All addon families** under `src/examples/jsm/`: 187 → 410 files, 13 → 36
  subdirs, 263 test files / 1,224 blocks (controls, loaders batch 1–3, exporters,
  postprocessing, shaders, objects, helpers, math, utils, lines/webgpu, csm, effects,
  generators, gpgpu, inspector (41/41), interaction, interactive, lighting, lights,
  materials, misc, modifiers, offscreen, physics, pipelines, renderers, textures,
  transpiler, tsl (38/73), webxr (13/13), animation, capabilities).
- **`src/math`** completed: `Matrix2.blood`, `FrustumArray.blood` added; `Vector3`
  `project`/`unproject`, `fromBufferAttribute` helpers, `Raycaster.camera` /
  `setFromCamera`, `Frustum.intersectsObject`, `Skeleton.pose`.
- **`src/materials/nodes/`** — all 18 `NodeMaterial` classes.
- **Renderer wiring**: `src/renderers/WebGLRendererPipeline.blood` (+ tests) —
  `WebGLRenderer.render()` now calls the pipeline; `src/renderers/common` grew to 73
  files (`RenderPipeline`, `RendererPipeline`, `StandardDrawingPipeline`,
  `XRManager`, `Textures`, `Buffer`, `UniformBuffer`, `XRRenderTarget`,
  `NodeManager`, `Background`, `BundleGroup`, `ClippingContext`, `Color4`,
  `ComputePipeline`, `GPUTimer`, `IndirectStorageBufferAttribute`,
  `ProgrammableStage`, `ReadbackBuffer`, `RendererUtils`, `RenderObjects`);
  `webgl-fallback` gained `WebGLBufferRenderer` and completed `WebGLBackend` draw/
  framebuffer/copies + `GLSLNodeBuilder`; `webgpu` gained `WebGPURenderer`.
- **`src/nodes`**: `CheckerNode`, `FogNode`, `ShapesNode`, `NodeTSL`/`TSLCompat`/
  `TSLFunctions` helpers (226 files).
- **Wasm glue**: `web/gl_glue.js` (all 173 `gl_*` imports over a real
  `WebGL2RenderingContext`, handle tables, memory helpers, `loadBloodThree()`),
  `web/demo.html`, `web/build.sh` (wasm32 cdylib build; needs `wasm-ld`), and
  [docs/renderer-webgl-glue-notes.md](docs/renderer-webgl-glue-notes.md).
- **`src/examples/demo/SceneDemo.blood`** (+ 8 test blocks) — end-to-end smoke test
  of the ported public API.
- **`bench/`** — `math_bench`, `geometry_bench`, `raycast_bench`, `alloc_bench` +
  `run.sh` (release-mode micro-benchmarks, own `three_bench` package via
  `workspace.blood`).
- **Docs**: [docs/renderer-webgpu.md](docs/renderer-webgpu.md) (WebGPU split, hook
  table, not-ported managers), `blood-lint.json` (allowed lint rules), refreshed
  [docs/PORTING.md](docs/PORTING.md), and the audit ledger `AUDIT*.md` in the session
  scratch dir.

## Build and test

Requires Blood 0.0.22 (`blood --version`) and Clang 16+.

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test                      # run every test in the package
blood test src/math/Vector3_tests.blood   # one test file
blood check                     # type / ownership / effects check
blood lint                      # lint (rules in blood-lint.json)
bench/run.sh                    # release benchmarks (math geometry raycast alloc)
web/build.sh                    # wasm build for web/demo.html (needs wasm-ld)
```

`package.blood` enables FFI for the WebGL2 contract:

```blood
ffi: .Some { value: Ffi {
    symbols: ["gl_*"]
    common: Link { c_sources: ["src/renderers/gl/gl_stub.c"] }
} }
```

- `src/renderers/gl/Gl.blood` declares `extern service Gl` whose ops lower to `gl_*`
  imports. Native `blood test` / `blood check` link against `gl_stub.c`, an
  auto-generated C file returning zeros, so no driver is needed to type-check the
  renderer. A Wasm build must instead supply the `gl_*` imports from JS glue
  (`web/gl_glue.js`) and add `ld_flags: ["--allow-undefined", "--export-memory"]`;
  `web/build.sh` rewrites the `ffi` block in a temp copy and runs
  `blood build --target wasm32-unknown-unknown --emit cdylib`. The build needs
  `wasm-ld` (LLVM lld) and at least one `@export` entry in `src/` (none has been
  added yet, so the demo loads a graceful "not built" state).
- The WebGPU backend does **not** need FFI: it uses a `WebGPUDeviceOps` table of
  function-pointer hooks (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)).
- While parallel porting agents were landing files the shared tree may not pass
  `blood check` as a whole; verify your own files in a scratch copy (see
  CONVENTIONS.md "Verification"). The last audit snapshot (`AUDIT-11.md`) lists
  known verification findings (node graph assembly, light uniforms in `setProgram`,
  `renderBufferDirectFull` double-draw).

## Key conventions

- **[CONVENTIONS.md](CONVENTIONS.md)** — Blood facts (v0.0.22), API translation rules
  (`new(...)`, `mut` receivers, `to_copy()`/built-in `.clone()`, out-params, `f64`,
  no `use` imports, full namespace paths), numeric care, per-wave conventions.
- **[docs/renderer-webgl.md](docs/renderer-webgl.md)** — the `three.gl.Gl` extern
  service contract (type mapping, slices/strings across FFI, canvas/context handles,
  JS glue skeleton, testing without a driver).
- **[docs/renderer-webgl-glue-notes.md](docs/renderer-webgl-glue-notes.md)** — what
  `web/gl_glue.js`, `web/demo.html`, `web/build.sh` implement and what was verified.
- **[docs/renderer-webgpu.md](docs/renderer-webgpu.md)** — WebGPU backend split:
  ported pure Blood vs `WebGPUDeviceOps` hook table vs documented-but-not-ported
  managers.
- **[src/nodes/NODES_CORE.md](src/nodes/NODES_CORE.md)** — TSL node core design:
  one `Node` struct + `NodeKind` enum replacing the class hierarchy, `NodeBuilder`,
  `NodeValue`, id rules and known gaps.
- **[docs/PORTING.md](docs/PORTING.md)** — per-module detail: files vs three.js, test
  counts, deviations, stub list, audit summary, and how to add a new ported file.

## Known deviations from three.js

All are documented in the individual file headers and CONVENTIONS.md; the global ones:

- **No inheritance.** three.js subclasses (`Mesh extends Object3D`, `DirectionalLight
  extends Light`, `PerspectiveCamera extends Camera`, material subtypes, loaders,
  passes, controls, …) become structs embedding the base value (`object: Object3D`,
  `material: Material`, `loader: Loader`, `pass: Pass`, …) and forward/wrap the base
  methods. No virtual dispatch: per-object hooks are function pointers
  (`Object3D.raycast_fn`, `EventDispatcher` listeners, `Backend.hooks`,
  `WebGPUDeviceOps`).
- **Owned values, no shared references — value semantics.** Textures, materials,
  geometries and scenes are owned values; assigning a texture to a material moves/
  clones it into the slot instead of aliasing. Changing a material or geometry after
  registering/attaching it does not update the copy held elsewhere; sharing is by
  explicit id (e.g. `RenderTarget` texture ids, `backend_id`/`info_id` fields).
  No `WeakMap` — per-object data lives in `std.Map<u64, T>` keyed by `id`; no
  finalizers (caches are walked explicitly on `dispose`). This limits fidelity where
  three.js relies on object identity: renderer caches (`properties`, `WebGLObjects`,
  `Attributes`, `Bindings`), `Object3D` parent traversal, and `Material`/`Object3D`
  mutation after upload.
- **No closures stored in fields.** Event listeners and callbacks are `fn(...)`
  function pointers taking a plain `Event { kind: str }`; host IO (fetch, image
  decode, audio decode) is passed as callbacks to `load`/`from_*` methods.
  TSL callback graphs (`onUpdate`/`onReference`, `StackNode.If/Else/Case/Loop`,
  `Fn` chaining, `nodeProxy`) are omitted.
- **No DOM / WebGL / WebGPU / Web Audio / WebXR runtime.** No `document`, `Image`,
  `HTMLCanvasElement`, `fetch`, `Promise`, `navigator.gpu`, `AudioContext`. GPU work
  goes through the `three.gl.Gl` extern service (WebGL2, 173 ops; glue in
  `web/gl_glue.js`, native link stub `gl_stub.c`) or the `WebGPUDeviceOps` hook table
  (no FFI); DOM elements, XR objects and GPU handles are opaque `u64` ids. Audio is
  a value/host model. Loaders take host callbacks instead of doing network IO.
- **Value scene graph.** `Object3D.parent` is `parent_id: Option<u64>` (no parent
  pointer); `id` defaults to `0` (no module-level mutable counter; the node builder
  assigns fresh ids on entry — use `Node.with_id` for stable identity); `uuid` is
  empty/generated explicitly. No module-level singletons (`DefaultLoadingManager`,
  `AudioContext.getContext()`, `Cache` are passed or owned per caller).
- **Registry-based `WebGLRendererPipeline`.** `WebGLRenderer.render()` calls the
  pipeline, but the pipeline's `projectObject` only draws objects registered through
  `registerMesh`/`registerGeometry`/`registerMaterial`; a live `Scene` graph passed
  to `render()` draws nothing yet. Render targets are not fully bound
  (`setupRenderTarget` wiring partial), the shadow pass counts only, `compile`/
  `compileAsync` are empty, `renderBufferDirectFull` issues both drawArrays and
  drawElements for indexed draws (audit bug, still open), light uniforms are not
  wired in `setProgram`, and single material per object / no `onBeforeRender` /
  Color-only background / no output effect passes.
- **Node graph gaps.** TSL expressions do generate GLSL end-to-end (`NodeKind` arms,
  `TSLGenerate_tests`), but programs are not assembled: `build_node` never calls
  `setup()`, `TextureNode` has no `generate`, there is no shader assembly /
  `NodeMaterial.build`, `LightsNode`/lighting models emit no graph, `ShadowNode`/
  `ShadowFilterNode` are placeholders, `MaterialX` is CPU-only, `TSLCore` is ~15%
  and `StackNode`/closure builders are omitted. TSL display/lighting addon nodes are
  CPU/scalar helpers, not node graphs; `tsl/lighting` (8) and `tsl/shadows` (2) are
  missing. `NodeValue` has no Matrix2 variant.
- **`copy()` is `to_copy()`; `clone()` is Blood's built-in** for `Copy` types
  (`@derive(Copy)` math structs). `Color.copy` is `Color.copyFrom`. `Euler` holds
  `order: str` and is not `Copy`.
- **Out-params are `mut`.** `getCenter(v, mut target)`, `toArray(v, mut arr, offset)`
  etc. require `mut` at the call site. Methods that `return this` are mutating `()`.
- **Randomness takes an RNG.** `random(mut v, mut rng: std.rand.Rng)` instead of
  global `Math.random`.
- **`ColorManagement` fixes the working colour space to linear-sRGB** (no pluggable
  registry / no sRGB transfer config); `Color` stores linear values.
- **Typed arrays.** `BufferAttribute` wraps an `AttributeArray` enum (`F64(Vec<f64>)`,
  `U32(Vec<u32>)`, `U16(Vec<u16>)`, `U8(Vec<u8>)`, `I8`, `I16`, `I32`) instead of
  JS TypedArrays; `is*` type flags, `toJSON`/`fromJSON` and `userData` are dropped.
- **Constants and barrels.** `constants.js` is flattened into `three.constants`
  (`FrontSide`, `TrianglesDrawMode`, …). `Three.js`, `Three.Core.js`, `Three.WebGPU.js`
  etc. become namespace-holder structs listing their module map (no re-export lists).
- **Time.** `Clock`/`Timer` use `std.perf.now_ns()` instead of `performance.now()`.
- **GLSL / WGSL sources** are plain Blood `str` constants; JS template placeholders
  are kept verbatim. WGSL function parsing is a hand-written parser (no regexps).
- **Renderer internals** (from the audits): `Gl` covers 173 ops but is missing 11
  three.js `gl.*` names (queries, transform feedback, `getContextAttributes`,
  `makeXRCompatible`, `getSupportedExtensions`); `properties` WeakMaps are
  `std.Map<u64, …>`; polymorphic textures are `TextureRef` + `TextureSource` (raw RGBA
  bytes); shadow map targets are CPU descriptors; `WebGLUniforms`/`WebGLLights`/
  `WebGLMorphtargets`/`WebGLBackground`/`WebGLTextures` carry documented stubs where
  three.js reaches into the full renderer or DOM.

## Roadmap / what's left

1. **Render pipeline seams** — make `WebGLRendererPipeline` traverse a real scene
   graph (not just registered objects), fix the `renderBufferDirectFull` double-draw,
   wire light/shadow uniforms in `setProgram`, call `textures.setupRenderTarget` /
   bind render targets, implement `compile`/`compileAsync` and the shadow-map pass,
   then the `three.renderers.common` `Renderer.render()` / `Pipelines` / `Bindings` /
   `RenderObject` bodies so a frame records end to end against `three.gl.Gl`.
2. **Node graph assembly** — make `build_node` call `setup()`, add
   `TextureNode.generate`, shader assembly + `NodeMaterial.build`, `LightsNode`/
   lighting-model graphs, real `ShadowNode`/`ShadowFilterNode`; then the TSL addon
   nodes (`tsl/lighting` 8, `tsl/display` remaining 24, `tsl/shadows` 2,
   `WebGLNodesHandler`).
3. **WebGPU backend lifecycle** — implement the documented pass/compute/copy/resource
   managers behind `WebGPUDeviceOps` hooks (`docs/renderer-webgpu.md` "Not ported"),
   and finish the WebGL fallback backend's hook bodies.
4. **Remaining addon gaps** — loaders: DRACO, KTX2, SVG, TTF, TIFF, UltraHDR, VOX,
   VRML, 3DM, MaterialX (loader + subdir), collada, `lwo` IFF/LWO2, `usd/USDLoader`;
   `modifiers` (Simplify/EdgeSplit/Tessellate), `misc` (Sculptor family,
   MD2CharacterComplex), `generators/CityGenerator`, `pipelines` (MeshletBatch,
   createMeshlets, draw/resolve passes), `gpgpu` compute kernels, `lighting` GPU
   entry points, `transpiler` encoders/decoder, `physics` engines via hooks, `libs/`.
5. **Wasm JS glue & entry** — `web/gl_glue.js` exists (173 ops) but the wasm build
   needs `wasm-ld` (LLVM lld) and an `@export` entry in `src/` (`web/build.sh` looks
   for `three_webgl_demo`/`three_demo`/`three_main`/`blood_main`/`main`); then the
   WebGPU glue (`wgpu_*` / `WebGPUDeviceOps`), and optionally a native renderer on
   Blood's `pkg/gpu`.
6. **GPU-dependent generators** — replace the placeholder `PMREMGenerator` /
   `CubeMapGenerator` / `BackgroundBlurGenerator` (both `extras` and
   `renderers/common/extras`) TSL fragment graphs and render passes once the node
   builder can emit them.
7. **Small gaps** — `materials/nodes/manager/*`, `nodes` barrels (`Nodes.js`,
   `TSL.js`), `materials/nodes/manager`, `materials/Materials.js`, postprocessing
   tests, `lights/webgpu` wrappers, `Gl` missing ops, whole-package `blood check`
   once agents settle.

## Source layout

- `src/constants.blood`, `src/utils.blood`, `src/Three*.blood` — top-level constants,
  shared helpers and entry-bundle namespace maps.
- `src/math/`, `src/core/`, `src/objects/`, `src/cameras/`, `src/scenes/`,
  `src/lights/`, `src/geometries/`, `src/materials/` (+ `nodes/`), `src/textures/`,
  `src/animation/`, `src/audio/`, `src/helpers/`, `src/loaders/`, `src/extras/` —
  one `.blood` file per three.js file, plus `*_tests.blood` siblings in the same
  namespace.
- `src/renderers/` — renderer facades (`WebGLRenderer`, `WebGLRendererPipeline`,
  targets), `shaders/`, `webgl/`, `common/`, `webgl-fallback/`, `webgpu/`, `webxr/`,
  and the Blood-only `gl/` FFI service (`Gl.blood` + `gl_stub.c`).
- `src/nodes/` — TSL node system (see `src/nodes/NODES_CORE.md`).
- `src/examples/jsm/` — addons (36 subdirs: controls, loaders, exporters,
  postprocessing, tsl, inspector, …); `src/examples/demo/` — `SceneDemo` smoke test.
- `web/` — `gl_glue.js`, `demo.html`, `build.sh` (Wasm host glue).
- `bench/` — release-mode micro-benchmarks (`workspace.blood` member `three_bench`).
- `CONVENTIONS.md`, `docs/` (`PORTING.md`, `renderer-webgl.md`,
  `renderer-webgl-glue-notes.md`, `renderer-webgpu.md`), `package.blood`,
  `blood-lint.json`.
