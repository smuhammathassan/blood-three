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
under `three/examples/jsm`, revision `0fe7e6b`).

## Status

Snapshot (**2026-12-25, HEAD `6aa7657` + working tree changes** — docs refresh after
AUDIT-38; the verified sweep v2 was taken at `3610f98` and its renderers rows were
re-checked at `cf82aa2`. Re-run the commands below for current numbers):

- **1,122** source `.blood` files and **893** `*_tests.blood` files = **2,015** files
- **394,497 lines** total (**297,868** source + **96,629** tests), **4,265**
  `test "..." { }` blocks, 0 empty files
- **478** addon source files under `src/examples/jsm/` (35 of 36 three.js subdirs;
  only `libs/` is absent; 469 mirrored files + 9 helper/registry files incl.
  `Addons.blood` and its test; **375** test files / **1,803** blocks / **162,108**
  source lines) plus Blood-only files: `src/examples/demo/SceneDemo.blood`,
  `src/web/WebDemo.blood` (wasm entry), `src/renderers/gl/Gl.blood` + `gl_stub.c`,
  and the three WebGPU Blood-only helpers `src/renderers/webgpu/WebGPUFrame.blood`,
  `WebGPUMockDevice.blood`, `nodes/WGSLNodeGraph.blood`
- **Tests** — **verified sweep v2** ([docs/VERIFICATION.md](docs/VERIFICATION.md),
  `3610f98`): 1,029 row-files / **889 distinct test files**, **4,893 picked / 4,876
  passed / 9 failed / 8 refused** (679 cached verdicts; `picked = passed + failed +
  refused`; the tree now has **893** test files). All 9 failures and 8 refusals were
  transient w112-webgpunodes WIP regressions in the renderers subtree and are **fixed
  at `cf82aa2`**: renderers **772/772**, webgpu **201/201**, webgpu/nodes **55/55**,
  common **161/161**, webgl **232/232** — **0 failed / 0 refused**; the current tree
  has 210 webgpu and 64 webgpu/nodes test blocks. Every other area was already 0 failed / 0
  refused, and all 35 `examples/jsm` families are **100%** (e.g. loaders 309/309,
  tsl 402/402, nodes 513/513, materials/nodes 77/77, webxr 30/30). The w99 sweep is
  kept in VERIFICATION.md as historical record.
- **Coverage** (see [docs/COVERAGE.md](docs/COVERAGE.md); three.js checkout
  `0fe7e6b`, 1,255 `.js` files: 766 under `src/` + 489 under `examples/jsm/`):
  **1,092 matched, 163 missing** by basename (1,119 Blood files in the mirrored
  rows; **100% effective** coverage — the three new WebGPU helpers are Blood-only).
  - `src/`: **143 missing** = **127** intentionally bundled shader files
    (`ShaderChunk/*` 109, `ShaderLib/*` 18) + **16** folded/renamed files
    (5 `math/interpolants` → `Interpolant.blood`; `Nodes.js`/`TSL.js` barrels;
    6 `nodes/functions/material/*`; `procedural/Checker.js` → `CheckerNode.blood`;
    `shapes/Shapes.js` → `ShapesNode.blood`; `extras/lib/earcut.js` →
    `Earcut.blood`). Every other `src/` file has a same-named Blood source — the
    8 gaps from AUDIT-19/26 (`lights/webgpu` 2, `loaders/nodes` 3, `Materials.js`,
    `NodeMaterialInstance`, `NodeMaterialObserver`) have **landed**.
  - `examples/jsm/`: **20 missing** — only `libs/` (vendored third-party JS, not
    ported). **469/469 = 100%** of the non-lib addon files are matched, including
    `tsl` 73/73 (`display` 49/49, `shadows` 2/2, `WebGLNodesHandler`, `lighting` +
    `data`), the 14 loader files previously missing (`SVGLoader`, `TTFLoader`,
    `MaterialX*`, `ColladaComposer`, `IFFParser`, `LWO2Parser`) and `Addons.js`
    (via `Addons.blood`).
- 1 C file: `src/renderers/gl/gl_stub.c` (link stub for the `gl_*` FFI imports)
- 1 JS glue + demo + build script under `web/` (`gl_glue.js` 730 lines, `demo.html`,
  `build.sh`), 7 benchmarks + runner under `bench/` (see `bench/RESULTS.md`)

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
| `src/lights/*` (incl. `lights/webgpu/*`) | `src/lights/` | 14 | 14 | ported (12 top + 2 `webgpu` lights; node-side counterparts in `src/nodes`) |
| `src/geometries/*` | `src/geometries/` | 22 | 22 | ported |
| `src/materials/*` (top-level + `nodes/*` + `manager/*`) | `src/materials/` | 39 (19 top + 20 nodes) | 39 (19 top + 20 nodes) | ported (all `NodeMaterial` classes + `Materials.blood` barrel + `NodeMaterialInstance`/`NodeMaterialObserver`) |
| `src/textures/*` | `src/textures/` | 17 | 17 | ported (DOM-backed textures are data placeholders, see deviations) |
| `src/animation/*` (+ `tracks/*`) | `src/animation/` | 14 | 14 | ported |
| `src/audio/*` | `src/audio/` | 5 | 5 | stubbed — Web Audio is not available; value descriptors + host model only |
| `src/helpers/*` | `src/helpers/` | 13 | 13 | ported (no GL/DOM: draw calls are recorded) |
| `src/loaders/*` (+ `loaders/nodes/*`) | `src/loaders/` | 19 | 20 | ported (16 top-level + `NodeLoader`/`NodeMaterialLoader`/`NodeObjectLoader` + extra `JsonValue.blood`; IO via host callbacks) |
| `src/extras/*` (core, curves, lib) | `src/extras/` | 27 | 26 | partial — all pure math ported; `PMREMGenerator` implements the real GPU pipeline (cube target, equirect/cube copy, GGX convolution + integration mips, spherical-Gaussian blur, `fromSceneGpu` 6-face CubeCamera capture — w111/w115); `BackgroundBlurGenerator` has the GPU path (`fromTextureGpu`, `BackgroundBlur*` shaders — w115); `CubeMapGenerator` keeps the surface; `lib/earcut.js` folded into `Earcut.blood` |
| `src/renderers/*.js` (WebGLRenderer, targets, pipeline) | `src/renderers/` | 5 | 6 | partial — facade + render targets + `WebGLRendererPipeline`; `render()` → `renderPipeline` walks the live scene graph (drawables resolved via the `register*` registry), runs the GPU shadow depth pass (incl. VSM blur), uploads light/shadow uniforms, compiles programs (incl. custom `ShaderMaterial`), replays texture units, reuses transmission targets, draws Color/texture backgrounds, calls `Object3D` render hooks; **PMREM / equirect background / blur / dfgLUT / colour space landed** (w110/w111/w113/w115/w117); audit-33 + audit-36 fixes landed; remaining caveats in [docs/renderer-webgl.md](docs/renderer-webgl.md) |
| `src/renderers/shaders/*` | `src/renderers/shaders/` | 132 | 5 | ported — bundled: `ShaderChunk` (all chunks as `str` constants), `ShaderLib`, `UniformsLib`, `UniformsUtils`, `DFGLUTData` |
| `src/renderers/webgl/*` | `src/renderers/webgl/` | 30 | 30 | partial — pure logic ported; all GL calls go through the `three.gl.Gl` extern service; audit-9 gaps fixed (light uniforms, compile, texture units, uniform groups, transmission RT, copy binding) and audit-33 fixes landed (interpolated attribute/VAO/RT keys, `WebGLTextures` upload/bind, InstancedMesh divisors, facade sync); some seams stubbed/recorded (see deviations) |
| `src/renderers/common/*` | `src/renderers/common/` | 72 | 73 | partial — state/bookkeeping + pure subsystems ported; `Renderer.init()` + `Renderer.render()` → `pipelineRender()` (default `drawingPipelineProject` walks a registered scene root through `StandardDrawingPipeline`); `Animation` controller (`setAnimationLoop`/`runAnimationFrame`) landed in w104; **w109 end-to-end WebGPU frame with the recording mock device** (`WebGPUFrame.blood` + `WebGPUMockDevice.blood`); backend GPU submission still hook-driven (`WebGPUDeviceOps`); 161/161 tests |
| `src/renderers/webgl-fallback/*` | `src/renderers/webgl-fallback/` | 12 | 13 | partial — `WebGLBackend.draw` wired and called by `common.Renderer` when a WebGL backend is attached, draw/framebuffer/copies over `three.gl.Gl`, `WebGLBufferRenderer`, `GLSLNodeBuilder` + `utils/*` (`WebGLTypes.blood` is extra); lifecycle/manager hooks still stub |
| `src/renderers/webgpu/*` | `src/renderers/webgpu/` | 39 | 42 | partial — constants, descriptors, format tables, WGSL parser ported; `WebGPUBackend` implements the hook-driven lifecycle (`beginRender`/`finishRender`/`draw`/`clear`/compute/copies/texture+render-target init), render bundles, query hooks, program creation from WGSL `buildCode`, uploads/managers/diagnostics (w104) over the `WebGPUDeviceOps` table; `WGSLNodeBuilder` stateful descriptor-driven codegen is ported (2,487 lines); **w109 mock device + end-to-end frame** (`WebGPUFrame.blood`, `WebGPUMockDevice.blood`); **w112/w116 live WGSL node-graph traversal** (`nodes/WGSLNodeGraph.blood`, 1,773 lines: core/math/texture/flow/function/data/material nodes, caching, compute); real JS `wgpu_*` glue stays host-side; webgpu 201/201, webgpu/nodes 55/55 |
| `src/renderers/webxr/*` | `src/renderers/webxr/` | 3 | 3 | stubbed/partial — session/controller state only; XR objects are opaque `u64` handles |
| (Blood-only) WebGL2 FFI contract | `src/renderers/gl/` | — | 1 + `gl_stub.c` | extern service `three.gl.Gl` (173 `gl_*` imports) |
| `src/nodes/*` (TSL, node materials) | `src/nodes/` | 225 | 226 | partial/ported — node core, TSL operators, WGSL/GLSL node builder tables; `build_node` runs per-node `setup`, `TextureNode.generate`, `NodeMaterial.build`, `LightsNode.setup` graph invoked via `NodeMaterial.build`; real graphs for `ShadowNode`/`ShadowFilterNode`, IES/Projector/RectArea/PointShadow lights, Hash/Range, UVUtils, anisotropy, `PMREMNode.setup` (w95/w98), Denoise/TemporalReproject/ReprojectedBeauty (w102/w113); `ClippingNode` fixed (w103); perf round 6 (`NodeBuilder.build` 1.9–2×, `NodeMaterial.build` 1.85×, w108); open: `DynamicLightsNode` batching, `PMREMNode` 2D/cube, `LightsNode` `float32_filterable`, MaterialX CPU-only, `TSLCore`/`StackNode` closure builders, `Matrix2` `NodeValue` (see `src/nodes/NODES_CORE.md`); nodes 513/513 |
| `examples/jsm/*` | `src/examples/jsm/` | 489 across 36 subdirs + `Addons.js` | 478 across 35 subdirs (469 mirrored + 9 helper) + `Addons.blood` | partial — see below |
| (Blood-only) demo | `src/examples/demo/` | — | 1 + tests | `SceneDemo.blood` smoke test (geometries, materials, scene graph, lights, camera projection, `Mesh.raycast`, colour, `AnimationMixer`) |
| (Blood-only) wasm entry | `src/web/` | — | 1 | `WebDemo.blood` — `@export("three_webgl_demo")` wasm entry taking `(ctx_handle, canvas_w, canvas_h)` |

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
| `exporters` | 8 | 9 | 8 | 55 | partial — GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter` writes the full KTX2 container for DataTexture/Data3DTexture; `EXRExporter` encodes DataTexture with NONE/RLE/ZIPS/ZIP (PIZ + render-target readback not ported); `DRACOExporter` prepare stage (object/attribute/index extraction, settings, sRGB colours → `DRACOEncodeRecord`) landed in w106, `encode()` is the host hook boundary (no `draco_encoder` WASM in Blood); `ExportCommon.blood` helper; 55/55 |
| `generators` | 16 | 16 | 7 | 36 | partial — all files present (incl. `CityGenerator`); `create*Material` TSL node materials dropped |
| `geometries` | 9 | 9 | 8 | 27 | ported (BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text) |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only — TSL compute kernels absent (BitonicSort/PrefixSum/CountingSort are CPU reference + metadata) |
| `helpers` | 14 | 14 | 14 | 74 | ported (GL draw helpers are value builders) |
| `inspector` | 41 | 41 | 15 | 135 | partial — headless state machine + profiler data model + extensions; DOM/UI via hooks |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids) |
| `interactive` | 4 | 4 | 2 | 8 | partial — `HTMLMesh` surface only; no DOM events |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub) — config/state + pure math (SH, charts, jitter, emitters, LightProbeGrid 198→223-line CPU implementation); LightMapper, VXGI, Clustered/DynamicLighting GPU entry points are stubs |
| `lights` | 7 | 7 | 2 | 9 | partial — `SunLightNode`/`SunShadowNode` build TSL node graphs; `SunLight`/`SunLightShadow`, LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 36 | ported incl. `webgpu/*` (Line2, LineSegments2, Wireframe); value builders |
| `loaders` | 73 | 79 | 57 | 319 | **73/73 covered** — fidelity per AUDIT-24: 20 real (SVG 85, TTF 85, ColladaComposer/Parser 80, MaterialXDocument 85, USDParser 90, USDCParser 80, IFFParser 70, LWO2 80, TDS 70, TIFF 90, VOX 85, KMZ 80, SPZ 80, UltraHDR 70, PVR 85, HDRCube 80, GLTF 70, FBX 75, OBJ 90, PLY 80, STL 90), 13 partial/stub (MaterialXLoader 65, CompileRegistry 25, NodeLibrary 30, SurfaceMappings 70, Hextile 65, Archive 60, USDLoader 55, USDComposer 45, LWO3Parser 20, VRML 30, 3DM 45, DRACO 45, KTX2 50). Post-audit upgrades (w106 `loaders3` + w118 round 4): `VRMLLoader` real tokenizer/parser/node builders incl. Billboard/Fog/Sensors/Sound/Script and VRML1.0 basics; `3MFLoader` real ZIP+XML loader incl. beam-lattice/implicit/textures; `KTX2Loader` container reader + raw path + Zstd host hook; `DRACOLoader` initDecoder/worker pool/error paths; `3DMLoader` TextDot/lights/textures; `EXRLoader` PIZ host hook. IO via host callbacks; remaining gaps are host-hook boundaries (DRACO decode, rhino3dm, Basis transcode, Zstd, EXR PIZ) plus MaterialX→TSL, LWO3 tree, USDComposer features, GLTF decoder extensions, FBX NURBS/morph dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping. 309/309 |
| `materials` | 3 | 3 | 3 | 14 | full CPU side (`WoodNodeMaterial` TSL graph built; MaterialX noise approximated) |
| `math` | 11 | 11 | 11 | 39 | ported (ConvexHull, MeshSurfaceSampler, Octree, Lut, …) |
| `misc` | 18 | 18 | 17 | 63 | partial — all files present (incl. Sculptor family, MD2CharacterComplex); GPUComputationRenderer/ProgressiveLightMapGPU surface-only |
| `modifiers` | 5 | 5 | 4 | 22 | ported — CurveModifier + CurveModifierGPU (real TSL graph), SimplifyModifier, EdgeSplitModifier, TessellateModifier |
| `objects` | 13 | 13 | 13 | 59 | ported (GL-dependent ones are value builders/placeholders) |
| `offscreen` | 3 | 3 | 1 | 3 | partial — worker/DOM host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial — engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host |
| `pipelines` | 2 | 2 | 1 | 3 | stub — constants + bit-pack/edge helpers only (no MeshletBatch, createMeshlets, draw/resolve passes) |
| `postprocessing` | 24 | 25 | 25 | 77 | ported as pass state/data (`Pass` embedded; `ComposerPass` enum; `PostShaders.blood` helper); no renderer execution; 77/77 (w103 fixed the 8 pass-default failures) |
| `renderers` | 4 | 4 | 2 | 9 | partial — SVGRenderer/CSS2DRenderer/CSS3DRenderer pure math, Projector; no DOM |
| `shaders` | 35 | 36 | 35 | 41 | ported (`ShaderEntry.blood` helper) |
| `textures` | 1 | 1 | 1 | 2 | full (`FlakesTexture` returns RGBA bytes) |
| `transpiler` | 8 | 8 | 2 | 24 | partial — AST, Linker, ShaderToyDecoder ported; WGSL/TSL encoders and GLSLDecoder are surface/tokenizer |
| `tsl` | 73 | 73 | 73 | 402 | **73/73 present** — `math` 3/3, `utils` 10/10, `lighting` 3/3 + `lighting/data` 5/5, `display` 49/49, `shadows` 2/2, `WebGLNodesHandler`. Pass graphs upgraded after AUDIT-25 and w95/w98/w102: SSGI, SSR, SSS, SMAA, TAAU, TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline, StereoPass, Transition, SSAO, FXAA have `setup()` node graphs; real graphs now built for Godrays, Bloom (5 separable blur mips), DepthOfField (blur64/blur16), Lensflare (ghost loop), Denoise (temporal/prepare/filter/resolve) and TemporalReproject/ReprojectedBeauty (w102, completed in w113: confidence/specular hit-point reprojection + 4-tap history). Documented gaps remain (RecurrentDenoise neighbourhood stats/specular skew; SMAA lookup textures `None`; Outline sprite variants; OITPassNode MRT; boxBlur/hashBlur/depthAware loop graphs; `utils/Reprojection` TSL node graph stays CPU math). 402/402 |
| `utils` | 23 | 23 | 15 | 88 | partial — pure utils ported (BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils, SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils); `WorkerPool`, `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `WebGL/WebGPUTextureUtils` are stubs/placeholders; `Reprojection` has CPU state/math (TSL node graph omitted) |
| `webxr` | 13 | 13 | 14 | 30 | partial/surface — constants, labels, state machines, geometry, raycast math; no DOM/`navigator.xr`/controller GLTF; 30/30 (w103 fixed the w99 failures/refusals) |
| `libs` | 20 | 0 | 0 | 0 | not started (vendored third-party JS modules) |
| `Addons.js` (root) | 1 | 0 | 0 | 0 | matched by `Addons.blood` (registry of families/modules, + tests) |

Detailed per-family audit findings are in the session audit ledger
(`AUDIT.md` … `AUDIT-35.md`, in the session scratch dir and summarized in
[docs/PORTING.md](docs/PORTING.md)).

### What is new since the first version

- **Latest landings (w104 → w118, since the w99 sweep)**:
  - **PMREM / environment / background (w111, w115, w117)**: `PMREMGenerator`
    generates for real on the GPU (cube render target, equirect/cube copy passes,
    `PMREMGGXConvolution` + `PMREMGGXIntegration` mip passes, `PMREMSphericalGaussianBlur`,
    lazy `getPmrem`, `pmremVersion` regeneration, PMREM cube sampling in
    `getProgram`/`setProgram`); `fromSceneGpu` runs a real 6-face `CubeCamera` capture;
    `BackgroundBlurGenerator` has the GPU path and `backgroundBlurriness` blurs cube /
    equirect backgrounds with cache/regeneration; `material.envMap` goes through PMREM;
    non-blurred equirect `scene.background` → cube render target (6 face draws,
    `CubemapFromEquirect`/`equirectUv`, cache by id/version/mapping/rotation,
    `environments.cubeMaps`).
  - **WGSL live node-graph traversal (w112, w116)**: `src/renderers/webgpu/nodes/
    WGSLNodeGraph.blood` walks real `three.nodes.Node` graphs through NodeBuilder
    setup/analyze and emits WGSL for core/math/texture/flow/function/data/material
    nodes, caching and compute roots; `WebGPUFrame` builds TSL material graphs through
    it (webgpu 201/201, webgpu/nodes 55/55).
  - **w109 WebGPU mock device + end-to-end frame**: `WebGPUMockDevice` (recording
    `WebGPUDeviceOps`) + `WebGPUFrame` drive `Renderer.render()` →
    `RendererPipeline._renderScene` → `WebGPUBackend.beginRender/draw/finishRender` with
    generated WGSL, bind groups, pipelines, buffers, textures and submit logging.
  - **w113 audit-36 fixes**: `TemporalReprojectNode` confidence/specular/4-tap history
    (now full), `Animation` host rAF bridge, `WebGPURenderer` API, `dfgLUT` binding,
    `_setClear` colour space, `gl_stub` uniform recording.
  - **w106 / w118 loaders**: DRACOLoader initDecoder/worker pool/error paths +
    DRACOExporter prepare stage, VRML Billboard/Fog/Sensors/Sound/Script + VRML1.0,
    3DM TextDot/lights/textures, 3MF beam-lattice/implicit/textures, KTX2 Zstd hook,
    EXR PIZ hook, round 4 loader fidelity (loaders 309/309).
  - **w108 perf round 6**: nodes/TSL hot paths (borrow instead of `kind.clone`,
    `assign_ids` O(N), `build_node_owned`, `with_kind`) — `NodeBuilder.build` 1.9–2×,
    `NodeMaterial.build` 1.85×, SSAO setup 2.43×; `bench/nodes_bench` + Round 6 in
    `bench/RESULTS.md`.
  - **w103 sweepfix**: all 20 failures + 22 refusals from w99 resolved; **w105/w110
    renderer fixes**: unlit colour space, id-0 geometry registry, facade mirrors,
    BatchedMesh `_gl_DrawID`, morph texture, precision/`ExtensionInfo`,
    `setAnimationLoopHost`.
- **All addon families** under `src/examples/jsm/`: 187 → 478 source files (469
  mirrored + 9 helpers), 13 → 35 subdirs, 374 test files / 1,760 blocks. `tsl` is
  complete by file (73/73) and its display pass graphs were rebuilt (incl. real
  Godrays/Bloom/DOF/Lensflare/Denoise/Reprojection graphs); `loaders` is 73/73 by
  file (fidelity per AUDIT-24, with VRML/3MF/KTX2 upgraded afterwards); exporters
  KTX2/EXR now encode DataTexture.
- **`src/math`** completed: `Matrix2.blood`, `FrustumArray.blood` added; `Vector3`
  `project`/`unproject`, `fromBufferAttribute` helpers, `Raycaster.camera` /
  `setFromCamera`, `Frustum.intersectsObject`, `Skeleton.pose`.
- **`src/materials`** completed: all 18 `NodeMaterial` classes, the `Materials.blood`
  barrel, `NodeMaterialInstance.blood`, `manager/NodeMaterialObserver.blood`.
- **`src/lights/webgpu/`** and **`src/loaders/nodes/`** landed (`IESSpotLight`,
  `ProjectorLight`, `NodeLoader`, `NodeMaterialLoader`, `NodeObjectLoader`).
- **Renderer wiring** (`src/renderers/`):
  - `WebGLRenderer.render()` → `renderPipeline`, which **walks the live scene
    graph** (resolving drawables through the `register*` registry), runs the **GPU
    shadow depth pass** (FBO setup via `WebGLTextures.setupRenderTarget`, depth
    material programs, real depth draws, cube faces for point lights, VSM blur
    draws), uploads **light and shadow uniforms** in `setProgram`, implements
    **`compile`/`compileAsync`**, **replays texture units**, reuses the
    **transmission render target** per camera, binds copies for
    `copyFramebufferToTexture`, compiles custom `ShaderMaterial`/`RawShaderMaterial`
    programs, draws background ShaderLib meshes, resolves `scene.environment`
    through `WebGLEnvironments.getPmrem`, and calls `Object3D.onBeforeRender` /
    `onAfterRender`. **w92 / audit-33 fixes (`57aa3cc`)**: interpolated
    attribute/VAO/RT keys with content fingerprints, single draw path, `WebGLTextures`
    upload/bind, InstancedMesh `instanceMatrix`/divisors, `shadowMap`/
    `premultipliedAlpha` sync (AUDIT33 11/11, FramePath 4/4, Pipeline 27/27).
    Remaining audit-35 findings are listed in "Known issues".
  - `src/renderers/common`: `Renderer.init()` + `Renderer.render()` →
    `pipelineRender()`; default `drawingPipelineProject` walks a registered scene
    root through `StandardDrawingPipeline`; `Animation` controller
    (`setAnimationLoop`/`runAnimationFrame`) landed in w104; `WebGLBackend.draw` is
    wired and called by the common renderer when a WebGL backend is attached;
    `WebGPUBackend` lifecycle, uploads/managers/diagnostics and
    `createProgramFromBuildCode` are implemented and mock-device tested.
  - `webgl` layer: audit-9 gaps fixed (light uniforms, compile/compileAsync,
    TextureUnits replay, UniformsGroups GPU upload, transmission target reuse,
    `copyFramebufferToTexture` binding); `WebGLPrograms.programAt` write-back fixed
    (vertex attributes are set up); audit-33 fixes landed (see above).
- **`src/nodes`**: `CheckerNode`, `FogNode`, `ShapesNode`, `NodeTSL`/`TSLCompat`/
  `TSLFunctions` helpers (226 files); real TSL node graphs for LDraw/Wood node
  materials, CurveModifierGPU, SunLightNode/SunShadowNode, SSAO/FXAA; **w95/w98**:
  real IES/Projector/RectArea attenuation, `ShadowNode`/`ShadowFilterNode`,
  `PointShadowNode` filter, `DynamicLightsNode.setupLightsNode`, `PMREMNode`,
  `ClippingNode`, `Hash`/`RangeNode`, `UVUtils` callback, `MeshPhysical` anisotropy,
  `LightsNode` routing, in-place `update_light_shadow`; **w102**: Denoise /
  TemporalReproject / ReprojectedBeauty graphs.
- **Wasm glue**: `web/gl_glue.js` (all 173 `gl_*` imports over a real
  `WebGL2RenderingContext`, handle tables, memory helpers, `loadBloodThree()`),
  `web/demo.html`, `web/build.sh` (wasm32 cdylib build; needs `wasm-ld` and a
  wasm32-capable clang — `BLOOD_CC`/`BLOOD_WASM_LD`), and
  [docs/renderer-webgl-glue-notes.md](docs/renderer-webgl-glue-notes.md).
- **Wasm entry**: `src/web/WebDemo.blood` exports `@export("three_webgl_demo")`
  taking `(ctx_handle, canvas_w, canvas_h)`; `package.blood` now declares
  `ffi.symbols: ["gl_*", "three_*", "blood_*"]` so the `@export` is admitted.
  The wasm build is still blocked only on `wasm-ld` / wasm32 clang.
- **WebGPU lifecycle**: `WebGPUBackend.blood` implements
  `beginRender`/`finishRender`/`draw`/`clear`/compute/copies and texture +
  render-target init over the `WebGPUDeviceOps` hooks; `webgpu/utils/*`
  device-facing methods are real; `WGSLNodeBuilder` stateful descriptor-driven
  codegen is ported; **w104 (`70c5de0`)** added binding-group sort, cube/image
  uploads, attribute/uniform-buffer/bind-group managers, shader diagnostics,
  `createProgramFromBuildCode`, and `Renderer` animation loop (+17 tests; then webgpu
  177/178, common 156/156 — now 201/201 and 161/161 after w109–w116); `WebGPURenderer`
  params/fallback landed
  (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)).
- **`src/examples/demo/SceneDemo.blood`** (+ 8 test blocks) — end-to-end smoke test
  of the ported public API.
- **`bench/`** — 7 suites: `math_bench`, `geometry_bench`, `raycast_bench`,
  `alloc_bench`, `scene_bench`, `animation_bench`, `render_bench` + `run.sh`.
  Four optimization rounds are recorded in [bench/RESULTS.md](bench/RESULTS.md):
  - Round 1: raycast attribute borrows, geometry pre-sizing, read-only attribute
    views — raycast hit 34× faster, 615 → 0.03 allocs/op.
  - Round 2: scene graph / animation / renderer hot paths (allocation-free
    `Object3D.updateMatrixWorld`, `PropertyMixer`, `projectObject`/`renderObjects`).
  - (`bench/RESULTS.md` has sections for Round 1 "Optimization round", Round 2
    and Round 4; there is no separate Round-3 section.)
  - Round 4: hash-map registries, version-gated borrowed attribute uploads,
    fixed-size uniform payloads — `projectObject` (1000 meshes) 10.8×,
    `renderObjects` 20.8×, `renderBufferDirectFull` 15.2× (median).
- **Docs**: refreshed [README.md](README.md), [docs/PORTING.md](docs/PORTING.md),
  [docs/COVERAGE.md](docs/COVERAGE.md), [docs/renderer-webgpu.md](docs/renderer-webgpu.md),
  [docs/renderer-webgl.md](docs/renderer-webgl.md),
  [docs/renderer-webgl-glue-notes.md](docs/renderer-webgl-glue-notes.md),
  `src/nodes/NODES_CORE.md`, and the audit ledger `AUDIT*.md` in the session
  scratch dir (through `AUDIT-36`; `AUDIT-37` pending).

## Build and test

Requires Blood 0.0.22 (`blood --version`) and Clang 16+.

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test                      # run every test in the package
blood test src/math/Vector3_tests.blood   # one test file
blood check                     # type / ownership / effects check
blood lint                      # lint (rules in blood-lint.json)
bench/run.sh                    # release benchmarks (all 7 suites)
web/build.sh                    # wasm build for web/demo.html (needs wasm-ld)
```

`package.blood` enables FFI for the WebGL2 contract:

```blood
ffi: .Some { value: Ffi {
    symbols: ["gl_*", "three_*", "blood_*"]
    common: Link { c_sources: ["src/renderers/gl/gl_stub.c"] }
} }
```

- `src/renderers/gl/Gl.blood` declares `extern service Gl` whose ops lower to `gl_*`
  imports. Native `blood test` / `blood check` link against `gl_stub.c`, an
  auto-generated C file returning zeros, so no driver is needed to type-check the
  renderer. A Wasm build must instead supply the `gl_*` imports from JS glue
  (`web/gl_glue.js`) and add `ld_flags: ["--allow-undefined", "--export-memory"]`;
  `web/build.sh` rewrites the `ffi` block in a temp copy and runs
  `blood build --target wasm32-unknown-unknown --emit cdylib`. The `@export`
  entry exists (`src/web/WebDemo.blood`, `three_webgl_demo`), so the build is
  blocked only on `wasm-ld` (LLVM lld) and a wasm32-capable clang (`which
  wasm-ld` fails; `/usr/bin/clang` has no wasm32 target; `web/build.sh` checks
  `BLOOD_WASM_LD`/`BLOOD_CC` and prints the LLVM hint). Until then the demo
  loads a graceful "not built" state.
- The WebGPU backend does **not** need FFI: it uses a `WebGPUDeviceOps` table of
  function-pointer hooks (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)).
- Tests are verified per-area in scratch copies (see CONVENTIONS.md
  "Verification"); a whole-package `blood test` / `blood check` is not run as one
  command. The verified sweep v2 ([docs/VERIFICATION.md](docs/VERIFICATION.md),
  `3610f98`) covered 889 distinct test files / 4,893 picked tests, and the
  renderers re-check at `cf82aa2` is 772/772 with 0 failed / 0 refused.
  The latest audits are `AUDIT-33` (WebGL renderer layer, fixed by w92),
  `AUDIT-34` (nodes/TSL fidelity, addressed by w95/w98/w102), `AUDIT-35`
  (independent verification of w92/w95/w98/VERIFICATION.md, renderer fixes in
  w105/w110), `AUDIT-36` (renderer follow-ups, fixed by w113) and `AUDIT-37`
  (pending); the ledger is in the session scratch dir.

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
  ported pure Blood vs `WebGPUDeviceOps` hook table vs hook-driven lifecycle and
  resource managers, plus the remaining gaps.
- **[src/nodes/NODES_CORE.md](src/nodes/NODES_CORE.md)** — TSL node core design:
  one `Node` struct + `NodeKind` enum replacing the class hierarchy, `NodeBuilder`,
  `NodeValue`, id rules and known gaps.
- **[docs/PORTING.md](docs/PORTING.md)** — per-module detail: files vs three.js, test
  counts, deviations, stub list, audit summary, honest remaining-gaps list, and how
  to add a new ported file.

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
  TSL callback graphs (`onUpdate`/`onReference`, `StackNode` callback builders,
  `Fn` chaining, `nodeProxy`) are omitted — stacks are built explicitly with
  `stack_node` / `stack_add_to_stack`, and UV overrides go through
  `NodeContext.get_uv_callback`.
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
- **`WebGLRendererPipeline` is scene-graph driven + registry-resolved.**
  `WebGLRenderer.render()` runs `renderPipeline`; `projectObject` walks the live
  scene graph (`scene.object` + `children`, visible/layers/matrices/frustum culling)
  and resolves geometry/material through the `register*` registry keyed by
  `object.id` because Blood `Object3D` values carry no geometry/material fields.
  An unregistered `"Mesh"`/`"Line"`/`"Points"`/`"Sprite"` object (or one whose id
  is the default `0`) is drawn with an empty geometry / base material. Background
  Color/texture/cube/blurred draws, PMREM environments (`scene.environment` and
  `material.envMap`), equirect background → cube conversion, custom
  `ShaderMaterial`/`RawShaderMaterial` program linking (`registerShaderMaterial`),
  VSM blur draws and `Object3D.onBeforeRender` / `onAfterRender` are wired.
  Single material per object (no material arrays / groups), no custom sort
  comparators, no `Material.onBeforeRender` / `scene.onBeforeRender` hooks;
  `registerMesh` still stores base params only (use `registerMeshStandard` /
  `registerMeshWithMaterialParams` for maps + PBR values); cube/data environment
  sources need their real `TextureRef` subtype; BatchedMesh batching textures are
  caller-supplied; instanced morph texture is not uploaded; `registerInstancedMesh`
  lives on the pipeline, not the facade; facade↔pipeline mirrors are snapshots
  (`syncFromPipeline`); `setAnimationLoopHost` is required for the rAF loop. See
  [docs/renderer-webgl.md](docs/renderer-webgl.md) and the pipeline header.
- **Node graph gaps.** TSL expressions generate GLSL end-to-end, `NodeBuilder.build_node`
  runs per-node `setup`, `TextureNode.generate` exists, `NodeMaterial.build` exists,
  and `LightsNode.setup` is invoked through `NodeMaterial.build`. Real graphs:
  `ShadowNode`/`ShadowFilterNode`, IES/Projector/RectArea/PointShadow lights,
  Hash/Range, UVUtils, anisotropy, `PMREMNode.setup` (w95/w98); `TemporalReproject` /
  `ReprojectedBeauty` / `Denoise` are full (w102/w113). Still missing:
  `DynamicLightsNode` batching is inverted and never feeds the data nodes;
  `PMREMNode.setup` uses a 2D `texture()` instead of `cubeTexture()` + placeholder
  uv; `LightsNode` `.RectArea` hard-codes `float32_filterable = false`; `build_node`
  does not call `LightsNode.setup`; `MaterialX` is CPU-only; `TSLCore` is partial
  and `StackNode`/closure builders are omitted; the `NodeValue` enum has no `Matrix2`
  variant; `utils/Reprojection` keeps CPU math only (no TSL node graph).
  `WGSLNodeBuilder` stateful codegen is ported and `WGSLNodeGraph.blood` (w112/w116)
  now traverses live TSL node graphs into WGSL (core/math/texture/flow/function/data
  nodes, caching, compute); the descriptor path (`WGSLNodeInfo`/`WGSLUniform`/
  `WGSLFunctionNode`) remains for non-TSL materials.
- **Event dispatch is not expressible in Blood 0.0.22.** `EventDispatcher` stores
  listener ids only (`addEventListener`/`removeEventListener`/`hasEventListener`/
  `listenerCount` behave as in three.js). A `fn` pointer anywhere inside the struct
  makes `Node` non-Clone (`NodeKind` → `MaterialReference` → `Material` →
  `EventDispatcher` is recursive; Blood's structural Clone refuses a recursive type
  whose graph contains a closure), and a module-level mutable listener registry is
  not expressible either. `dispatchEvent` therefore cannot invoke registered
  listeners; hosts wire event-driven hooks through explicit callbacks.
- **No real GPU / DOM runtime — recording stubs only.** Native `blood test` links
  `gl_stub.c` (returns zeros, records uniforms/draws) and WebGPU frames run against
  `MockWebGPUDevice` (records descriptors/writes/submits); no real GL driver, no
  `wgpu_*` glue, no DOM/WebXR/Audio. The wasm build (`web/build.sh`,
  `src/web/WebDemo.blood`, `web/gl_glue.js` covering all 173 ops) is blocked only by
  missing wasm32 clang / `wasm-ld`.
- **Host-hook boundaries for external decoders** — DRACO decode (and
  `DRACOExporter.encode`), rhino3dm (`.3dm` JSON decode), Basis/KTX2 transcode, Zstd
  supercompression, EXR PIZ decompression/compression are `fn` host hooks; the
  prepare/parse/container logic on both sides is ported. `libs/` (20 vendored JS
  modules) is intentionally not ported.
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
- **Renderer internals** (from the audits): `Gl` covers 173 ops, including all 114
  `gl.*` names used by three.js's WebGL renderer (w110); `properties` WeakMaps are
  `std.Map<u64, …>`; polymorphic textures are `TextureRef` + `TextureSource` (raw RGBA
  bytes); shadow map targets are CPU descriptors with a GPU depth pass on top;
  `WebGLUniforms`/`WebGLLights`/`WebGLMorphtargets`/`WebGLBackground`/`WebGLTextures`
  carry documented stubs where three.js reaches into the full renderer or DOM;
  material sampler uniforms stored as `.I64(textureId)` are resolved through
  `TextureRef` by `sampler_tex`/`sampler_tex_at` and uploaded/bound by
  `replayTextureUnits` (audit-35 P0-1 fixed); `WebGLAnimation` drives the loop
  through host `requestFrame`/`cancelFrame` callbacks installed with
  `WebGLRenderer.setAnimationLoopHost` (w110).

## Roadmap / what's left

1. **Real-runtime validation** — the recording GL stub and `MockWebGPUDevice` are the
   only backends exercised; run the frame paths against a real WebGL2 driver and a
   host `WebGPUDeviceOps` (`wgpu_*` JS glue) implementation.
2. **Wasm build** — install `wasm-ld`/wasm32 clang and verify `web/build.sh` end to
   end with `web/demo.html` (the `@export` entry and all 173 `gl_*` glue ops exist).
3. **Remaining WebGL renderer gaps** (minor, see
   [docs/renderer-webgl.md](docs/renderer-webgl.md)): plain `registerMesh` only
   stores base material params; cube/data environment sources need their real
   `TextureRef` subtype; BatchedMesh batching textures are caller-supplied; instanced
   morph texture not uploaded; `registerInstancedMesh` only on the pipeline;
   facade→pipeline push-back limited to `shadowMap`/`premultipliedAlpha`; material
   arrays/groups, custom sort comparators, `Material.onBeforeRender`/
   `scene.onBeforeRender`, rect-area LTC tables, program variants, `BackgroundBlur`
   edge cases (DataTexture/VideoTexture conversion descriptors only).
4. **Remaining WebGPU gaps** (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)):
   host-side `wgpu_*` glue; live-traversal coverage gaps recorded in
   `WGSLNodeGraph.unsupported` (`BufferAttributeNode`, storage buffers/uniform
   arrays, storage textures, `ShadowNode`/`LightsNode`/`EnvironmentNode`/`PMREMNode`,
   non-Lambert lighting models, normal-map/bump/anisotropy graphs, `OverrideContext`
   closures, node hashes); descriptor-path materials (`use_tsl_graph == false`) do not
   walk `Node`s; async pipeline creation is synchronous; no cross-frame resource
   caching in the frame builder; simplified XR/transient-attachment/texture-usage
   decisions.
5. **Node graph / TSL gaps** — `DynamicLightsNode` batching, `PMREMNode`
   `cubeTexture()` + real uv, `LightsNode` `.RectArea` `float32_filterable`,
   `LightsNode.setup` from `build_node`, `TSLCore`/`StackNode` closure builders,
   `Matrix2` `NodeValue`, `MaterialX` CPU-only, `utils/Reprojection` TSL node graph
   omitted, `RecurrentDenoiseNode` neighbourhood stats/specular skew, SMAA lookup
   textures, Outline sprite variants, `OITPassNode` MRT, `boxBlur`/`hashBlur`/
   `depthAware*` loop graphs.
6. **GPU-only addons / external modules** — `libs/` (20 vendored JS files,
   intentionally not ported); `pipelines` (MeshletBatch, createMeshlets,
   draw/resolve passes); `gpgpu` compute kernels (CPU reference only); `lighting`
   GPU entry points (VXGI, LightMapper, …); `transpiler` WGSL/TSL encoders +
   `GLSLDecoder`; `physics` engines via host hooks; `utils` GPU/worker stubs
   (`WorkerPool`, `unwrapUVs`, `SceneOptimizer`, `MeshletGeometryUtils`,
   `WebGL/WebGPUTextureUtils`, …); `misc` GPUComputationRenderer/
   ProgressiveLightMapGPU; `csm` CSMShadowNode graph; `generators` `create*Material`
   TSL materials.
7. **Host-hook boundaries** — DRACO decode / `DRACOExporter.encode`, rhino3dm
   (`.3dm`), Basis/KTX2 transcode, Zstd, EXR PIZ; loader fidelity gaps (MaterialX→TSL,
   LWO3 tree builder, USDComposer features, GLTF decoder extensions, FBX NURBS/morph
   dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping);
   `KTX2Exporter`/`EXRExporter` render-target readback variants.
8. **Performance** — Round 4 renderer hot spots and Round 6 nodes/TSL results are in
   `bench/RESULTS.md`.
9. **Small docs/gaps** — `nodes` barrels (`Nodes.js`, `TSL.js`) and
   `nodes/functions/material/*` are folded/aliased by design; whole-package
   `blood check` / `blood test` is run per-area in scratch copies, not as one
   package.

## Known issues / open work

Concrete next steps, in rough priority order:

1. **Audit-36 / AUDIT-37** — audit-36 fixes landed in w113 (TemporalReproject
   confidence/specular/4-tap history, `Animation` host rAF bridge, `WebGPURenderer`
   API, `dfgLUT`, `_setClear` colour space, `gl_stub` uniform recording);
   `AUDIT-37` is still pending in the ledger — fold its findings in when it lands.
2. **Real driver / host glue** — `wgpu_*` JS implementation of `WebGPUDeviceOps`;
   real WebGL2 driver run of the frame path (only the recording stub has been used);
   wasm32 build toolchain.
3. **WebGPU traversal coverage** — close the `WGSLNodeGraph.unsupported` list above
   and route descriptor-path materials through the live traversal.
4. **WebGL background/blur edge cases** — `BackgroundBlur` with
   DataTexture/VideoTexture sources and PMREM-texture backgrounds; background
   rotation/blurriness cache interplay.
5. **Node-graph fixes** — `DynamicLightsNode` batching, `PMREMNode` `cubeTexture()`
   + real uv, `LightsNode` `.RectArea` `float32_filterable`, `LightsNode.setup` from
   `build_node`, `Matrix2` `NodeValue`.
6. **Shadow pass follow-ups** — multi-material arrays, `onBeforeShadow`/
   `onAfterShadow` hooks, rect-area LTC uniform tables. VSM blur draws and cube
   faces are wired.
7. **Renderer feature gaps** — material arrays/groups, custom sort comparators,
   `Material.onBeforeRender`/`scene.onBeforeRender` hooks, skin/batching GL
   textures (handles default to 0 until host registers them), program variants
   collapsed into full re-selection.
8. **TSL pass gaps** — `utils/Reprojection` TSL node graph; `RecurrentDenoiseNode`
   neighbourhood stats/specular skew; SMAA lookup textures; `OITPassNode` MRT;
   `boxBlur`/`hashBlur`/`depthAware*` loop graphs.
9. **Loader fidelity** — MaterialX→TSL node generation, LWO3 tree builder,
   USDComposer features, GLTF decoder extensions, FBX NURBS/morph dict, TDS
   multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping; host-hook
   boundaries stay (DRACO/rhino3dm/Basis/Zstd/EXR PIZ).
10. **Performance** — remaining hot spots listed in `bench/RESULTS.md`.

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
- `src/examples/jsm/` — addons (35 subdirs: controls, loaders, exporters,
  postprocessing, tsl, inspector, …; plus root `Addons.blood`); `src/examples/demo/`
  — `SceneDemo` smoke test; `src/web/WebDemo.blood` — wasm entry.
- `web/` — `gl_glue.js`, `demo.html`, `build.sh` (Wasm host glue).
- `bench/` — release-mode micro-benchmarks (`workspace.blood` member `three_bench`),
  results in `bench/RESULTS.md`.
- `tools/coverage.sh` — regenerates `docs/COVERAGE.md` (`THREE_DIR=/path/to/three`).
- `CONVENTIONS.md`, `docs/` (`PORTING.md`, `COVERAGE.md`, `renderer-webgl.md`,
  `renderer-webgl-glue-notes.md`, `renderer-webgpu.md`), `package.blood`,
  `workspace.blood`, `blood-lint.json`.
