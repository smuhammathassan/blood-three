# three.blood

A [Blood](https://github.com/anomalyco/blood) port of
[three.js](https://github.com/mrdoob/three.js) **r189dev** (`REVISION = "189dev"` in
`src/constants.blood`). Blood is a pre-alpha systems language; this project ports
three.js module by module, keeping three.js's class names, method names (camelCase),
field defaults and formulas. `f64` is used everywhere because three.js numbers are
IEEE-754 doubles; float attribute storage is `f32` (`Float32Array`) since Phase A,
matching three.js.

Every ported file mirrors one three.js file (`src/math/Vector3.blood` ports
`three/src/math/Vector3.js`); the doc comment at the top names the source file and
records port notes / deviations. The three.js checkout used as the source of truth is
the `three/` sparse clone described in [CONVENTIONS.md](CONVENTIONS.md)
(766 `.js` files / 191,157 lines under `three/src`, 489 `.js` files / 234,868 lines
under `three/examples/jsm`, revision `0fe7e6b`).

## Status

**FINAL: sweep v6 clean (0 failures, 0 refused) at HEAD `18a47c9`.**

Snapshot (**2026-12-26, HEAD `18a47c9`** — docs refresh round 8; waves w173–w260 have
landed: Phase A f32 storage done, native headless EGL/llvmpipe GL backend + real CPU
rendering measurements (Rounds 23–27), Phase C boxing (w209), `Texture.duplicate()`
(w226), w227 VarNode token, **w230-a57fix** (audit-57 P1/P2 fixed), **w231-matcapuv**
+ **w237-wgsluv** (matcap/context `get_uv_node` in GLSL and WGSL), **w238-geodispose**
(GL buffer leak fixed), w236/w239/w240/w241 tests, **w243-a58fix** (audit-58 P2s),
**w245-verify5** (full sweep v5 at `f034115`), **w246-a60fix** (audit-60 P1s fixed),
**w248-a59fix** (audit-59 P1/P2), **w249-cityfix** (city generator parts F32),
**w251-testroom** (RoomEnvironment f32 expectations), **w252-testcity** (city
generator F32 contract test file, +10 blocks), **w254-testa59** (audit-59 regression
tests +7 blocks; webgl 294), **w256-testwgslctx** (WGSL context/varying tests,
webgpu/nodes 99), **w258-pmremfix** (renderer-owned texture copies carry
`pmremVersion` — PMREM / background-blur regen fixed, `Pmrem` 17/17),
**w259-vclipfix** (WGSL vertex varying auto-flow dedupe; matcap vertex assigns each
varying once), **w260-verify6** (FINAL verified test sweep v6 at `18a47c9`).
AUDIT-46…61 reports present (58 P2s fixed; 59 fixed by w248; 60 P1s fixed by w246;
61 = PASS core, findings resolved by w256/w258/w259, remaining minor P2 notes).
Re-run the commands below for current numbers):

- **1,123** source `.blood` files and **909** `*_tests.blood` files = **2,032** files
- **440,994 lines** total (**310,654** source + **130,340** tests), **4,850**
  `test "..." { }` blocks, 0 empty files (at `7d97eed`: 2,032 files / 440,558 lines /
  4,843 blocks; at `4e72a93`: 2,031 files / 438,718 lines / 4,817 blocks; at
  `545372a`: 437,513 lines / 4,803 blocks)
- **478** addon source files under `src/examples/jsm/` (35 of 36 three.js subdirs;
  only `libs/` is absent; 469 mirrored files + 9 helper/registry files incl.
  `Addons.blood` and its test; **378** test files / **2,048** blocks / **166,661**
  source lines; incl. the new `generators/city/CityGeneratorF32Contract_tests` 10
  blocks) plus Blood-only files: `src/examples/demo/SceneDemo.blood`,
  `src/web/WebDemo.blood` (wasm entry), `src/renderers/gl/Gl.blood` + `GlEgl.blood`
  + `gl_stub.c` + the native EGL/llvmpipe backend (`gl_backend.c`, `gl_egl_*.c/.inc/.h`),
  and the three WebGPU Blood-only helpers `src/renderers/webgpu/WebGPUFrame.blood`,
  `WebGPUMockDevice.blood`, `nodes/WGSLNodeGraph.blood`
- **Tests** — **verified sweep v6** ([docs/VERIFICATION.md](docs/VERIFICATION.md),
  w260, HEAD `18a47c9`): 1,051 row-files / **906 distinct test files**,
  **5,753 picked / 5,059 executed / 5,753 passed / 0 failed / 0 refused / 0 skipped**
  (694 cached; `picked = passed + failed + refused + skipped`). All 23 EGL tests
  (`GlEgl_tests` 6 + `GlEglBackend_tests` 17) ran fresh on real Mesa EGL. Delta vs
  sweep v5 (`f034115`, 5,689 picked / 5,686 passed / 3 failed): +64 picked, +74
  executed, +67 passed, −3 failed; changed areas: materials 115→**116**,
  materials/nodes 77→**78**, renderers 989→**1,009** (webgl 290→**294**,
  webgpu 259→**272**, webgpu/nodes 86→**99**), nodes 553→**555**, environments
  7+1 failed→**8** passed (w251), generators 36 (2 failed)→**46** passed (w249 +
  w252). The 3 sweep-v5 failures were fixed by w249-cityfix / w251-testroom; the 2
  stale `Pmrem` tests were fixed by **w258-pmremfix** (`Pmrem` 17/17); the w246
  duplicate-vertex-varying defect (audit-61 P2-1) was fixed by **w259-vclipfix**;
  **w256-testwgslctx** added the WGSL context/varying tests (webgpu/nodes 99/99).
  Per-area blocks at `18a47c9`: renderers recursive **1,009** (webgl 294, common
  183, webgpu 272, webgpu/nodes 99), nodes **555**, materials **116**,
  materials/nodes **78**, tsl **480**, postprocessing **105**, generators **46**,
  jsm total **2,048**; tree has 909 test files / 4,850 blocks (block counts
  recomputed from the tree at `18a47c9`; +7 blocks / +436 lines since `7d97eed`
  (w256 WGSL context/varying tests, webgpu/nodes 92→99, plus w258's `Pmrem` test
  updates; +33 blocks / +2,276 lines since `4e72a93`).
  New test files since sweep v4 (11 files, 98 blocks):
  the F32 contract tests
  (`GeometryF32Contract_tests` 6, `HelperF32Contract_tests` 7,
  `AddonGeometryF32Contract_tests` 3), `TextureDuplicate_tests` (17),
  `TextureDuplicateUpload_tests` (4), `ClippingContext_tests` (13), `GlEgl_tests` (6)
  + `GlEglBackend_tests` (17) (real EGL), `WGSLAssignRegression_tests` (7),
  `WebGPUBackend_descriptors_tests` (8) and `CityGeneratorF32Contract_tests` (10,
  w252). Sweep v4 (`3c106ec`) and older w99/v2/v3 sweeps are kept in VERIFICATION.md
  as historical record.
- **Coverage** (see [docs/COVERAGE.md](docs/COVERAGE.md); three.js checkout
  `0fe7e6b`, 1,255 `.js` files: 766 under `src/` + 489 under `examples/jsm/`):
  **1,092 matched, 163 missing** by basename (1,119 Blood files in the mirrored
  rows; **100% effective** coverage — the Blood-only helpers are extra).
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
- C files: `src/renderers/gl/gl_stub.c` (link stub for the `gl_*` FFI imports) plus
  the native headless GL backend (`gl_backend.c`, `gl_egl_*.c/.inc/.h`, generated by
  `tools/gen_gl_egl_backend.py`; dlopen EGL surfaceless + Mesa llvmpipe, stub fallback)
- 1 JS glue + demo + build script under `web/` (`gl_glue.js` 730 lines, `demo.html`,
  `build.sh`), **18** benchmark files under `bench/` (`bench/run.sh` runs 17 by default —
  `math`, `geometry`, `geomutils`, `raycast`, `alloc`, `scene`, `animation`, `render`,
  `nodes`, `webgpu`, `loaders`, `exporters`, `rendercpu`, `fullframe`, `cpuframe`,
  `renderorbit`, `raster`; `post_bench` is run directly as
  `blood run --release bench_post.main`) plus `run.sh`, `package.blood`,
  `RESULTS.md` (see [bench/RESULTS.md](bench/RESULTS.md)); `tools/render_vps.sh` +
  `docs/VPS.md` for batch rendering on a Linux VPS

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
| `src/extras/*` (core, curves, lib) | `src/extras/` | 27 | 26 | partial — all pure math ported; `PMREMGenerator` implements the real GPU pipeline (cube target, equirect/cube copy, GGX convolution + integration mips, spherical-Gaussian blur, `fromSceneGpu` 6-face CubeCamera capture — w111/w115); `BackgroundBlurGenerator` has the GPU path (`fromTextureGpu`, `BackgroundBlur*` shaders — w115); `CubeMapGenerator` keeps the pure surface plus real GPU `*With` entry points (w157: `fromTextureWith`, `renderWith`, `compileCubemapShaderWith`/`compileEquirectangularShaderWith`), and `PMREMGenerator` has `*With` renderer/pipeline variants (w157: `fromEquirectangularWith`, `fromCubemapWith`, `fromSceneWith`, `applyPMREMWith`, `blurWith`, `compile*With`, `disposeWith`); `lib/earcut.js` folded into `Earcut.blood` |
| `src/renderers/*.js` (WebGLRenderer, targets, pipeline) | `src/renderers/` | 5 | 6 | partial — facade + render targets + `WebGLRendererPipeline`; `render()` → `renderPipeline` walks the live scene graph (drawables resolved via the `register*` registry), runs the GPU shadow depth pass (incl. VSM blur), uploads light/shadow uniforms, compiles programs (incl. custom `ShaderMaterial`), replays texture units, reuses transmission targets, draws Color/texture backgrounds, calls `Object3D` render hooks; **PMREM / equirect background / blur / dfgLUT / colour space landed** (w110/w111/w113/w115/w117); **display-node quad-pass API landed** (w134/w140: `renderNodeMaterialQuad`, `copyTextureToTexture` GPU + CPU paths, `NodeFrame` display-node dispatch, TemporalReproject/Denoise `executePlan`); w136 test-exposed fixes (texture source fingerprint re-upload, `initTexture`, compile lights, recursive struct uniforms); w142 `EffectComposer` buffer aliasing fix; `compile` targetScene lights fixed in `304a3d6`; audit-43 P0s fixed by w148 (`b.vars` declarations, Stack-wrapped Denoise MRT), w153 (TemporalReproject 2-output MRT resolve, Denoise per-attachment formats, MSAA quad-target resolve), w156 (audit-44: `saturate`→`clamp`, `uv`→`vUv` varying, `b.vars` dedupe, loop header-before-body, gnd decl order, valid Denoise tap ids, `tr_uniform` stable ids 1289→20 uniforms; glslc-validated) and w167 (audit-45: `ConditionalNode` statement branches emitted as real statements, Denoise variance/filter/resolve accumulations real, TemporalReproject resolve 434 KB→297 KB); w157 `QuadMesh.render` real, `CubeRenderTarget.bindRenderer`; w163 perf round 14 (texture upload ~9×, uniform upload 2.4×); remaining caveats in [docs/renderer-webgl.md](docs/renderer-webgl.md) |
| `src/renderers/shaders/*` | `src/renderers/shaders/` | 132 | 5 | ported — bundled: `ShaderChunk` (all chunks as `str` constants), `ShaderLib`, `UniformsLib`, `UniformsUtils`, `DFGLUTData` |
| `src/renderers/webgl/*` | `src/renderers/webgl/` | 30 | 30 | partial — pure logic ported; all GL calls go through the `three.gl.Gl` extern service; audit-9 gaps fixed (light uniforms, compile, texture units, uniform groups, transmission RT, copy binding), audit-33 fixes landed (interpolated attribute/VAO/RT keys, `WebGLTextures` upload/bind, InstancedMesh divisors, facade sync), w136 (texture source fingerprint re-upload, `initTexture`, recursive struct/struct-array uniforms); some seams stubbed/recorded (see deviations); **294/294** tests (sweep v6; w254-testa59 added 7 audit-59 regression blocks; 290 blocks at w239/w240), 244/244 at w226; w246-a60fix (audit-60 P1s), w248-a59fix (audit-59 P1/P2: `copyMaterialInto`/`copyMaterial` `c.version = m.version`, `setupView` sorts lights, `V1fArray` 1-element `F64Vec`, guarded `destroyGeometryById`), w258-pmremfix (renderer-owned texture copies carry `pmremVersion`; PMREM/background-blur regen fixed, `Pmrem` 17/17); w230-a57fix (audit-57 P1/P2: `WebGLLights.setup` truncates per-type state arrays, `WebGLUniforms` fixed-input array/mat2/matrix-array uploads, `copyMaterialInto` restores scratch version), w238-geodispose (`WebGLAttributes.removeByPrefix` + `invalidateGeometryMemo`, GL buffer leak fixed) |
| `src/renderers/common/*` | `src/renderers/common/` | 72 | 73 | partial — state/bookkeeping + pure subsystems ported; `Renderer.init()` + `Renderer.render()` → `pipelineRender()` (default `drawingPipelineProject` walks a registered scene root through `StandardDrawingPipeline`); `Animation` controller (`setAnimationLoop`/`runAnimationFrame`) landed in w104; **w109 end-to-end WebGPU frame with the recording mock device** (`WebGPUFrame.blood` + `WebGPUMockDevice.blood`); w132 a41fix (`getMaxAnisotropy` → `WebGLCapabilities`, `coordinateSystem` → `WebGLCoordinateSystem`/`WebGPUCoordinateSystem`, `CubeRenderTarget.fromEquirectangularTextureGpu` six-face conversion); `QuadMesh.renderNodeMaterial` → `renderNodeMaterialQuad`, `Bindings.update*` wired (w134); w157 `QuadMesh.render` is real (`renderNodeMaterialQuad` + `renderCommon` via `renderScene`), `CubeRenderTarget.bindRenderer` attaches a pipeline so the id-only `fromEquirectangularTexture` delegates to the real six-face GPU conversion; backend GPU submission still hook-driven (`WebGPUDeviceOps`); 183 blocks |
| `src/renderers/webgl-fallback/*` | `src/renderers/webgl-fallback/` | 12 | 13 | partial — `WebGLBackend.draw` wired and called by `common.Renderer` when a WebGL backend is attached, draw/framebuffer/copies over `three.gl.Gl`, `WebGLBufferRenderer`, `GLSLNodeBuilder` + `utils/*` (`WebGLTypes.blood` is extra); lifecycle/manager hooks still stub |
| `src/renderers/webgpu/*` | `src/renderers/webgpu/` | 39 | 42 | partial — constants, descriptors, format tables, WGSL parser ported; `WebGPUBackend` implements the hook-driven lifecycle (`beginRender`/`finishRender`/`draw`/`clear`/compute/copies/texture+render-target init), render bundles, query hooks, program creation from WGSL `buildCode`, uploads/managers/diagnostics (w104) over the `WebGPUDeviceOps` table; `WGSLNodeBuilder` stateful descriptor-driven codegen is ported; **w109 mock device + end-to-end frame** (`WebGPUFrame.blood`, `WebGPUMockDevice.blood`); **w112/w116/w120 live WGSL node-graph traversal round 3** (`nodes/WGSLNodeGraph.blood`: core/math/texture/flow/function/data/material nodes, Buffer/UniformArray/StorageBuffer/StorageTexture/Parameter/Shadow/PMREM/Environment/Lights/OverrideContext/Range/builtins, Physical/Phong/Toon/Basic lighting models, anisotropy/clearcoat/iridescence/sheen, split-assign, wrapFunctions emission, SetNode components, sRGB storage formats, mip/face uploads, caching, compute); w151-wgslreapply (DFG_LUT stable texture id + distinct WGSL texture names, single DFG_LUT binding); w147-webgpufix (`WebGPURenderer` API surface: setAnimationLoop / host bridge / dispose delegate to common `Renderer`); real JS `wgpu_*` glue stays host-side; w227-varid unnamed VarNode token (audit-56 P1); **w237-wgsluv** (`graphBuildTexture` consults `context.get_uv_node`, usage/key `.Context` arm includes `get_uv_node`, context-sensitive texture cache gate, top-level context id/usage; checksums unchanged); webgpu **259** blocks, webgpu/nodes **86** |
| `src/renderers/webxr/*` | `src/renderers/webxr/` | 3 | 3 | stubbed/partial — session/controller state only; XR objects are opaque `u64` handles |
| (Blood-only) WebGL2 FFI contract | `src/renderers/gl/` | — | 1 + `gl_stub.c` | extern service `three.gl.Gl` (173 `gl_*` imports) |
| `src/nodes/*` (TSL, node materials) | `src/nodes/` | 225 | 226 | partial/ported — node core, TSL operators, WGSL/GLSL node builder tables; `build_node` runs per-node `setup`, `TextureNode.generate`, `NodeMaterial.build`, `LightsNode.setup` graph invoked via `NodeMaterial.build`; real graphs for `ShadowNode`/`ShadowFilterNode`, IES/Projector/RectArea/PointShadow lights, Hash/Range, UVUtils, anisotropy, `PMREMNode.setup` (w95/w98), Denoise/TemporalReproject/ReprojectedBeauty (w102/w113); `ClippingNode` fixed (w103); `DynamicLightsNode` batching + `PMREMNode` cubeTexture sampling fixed (w120); `AssignNode` split-assign + `ColorSpaceNode` gamut/transfer (w132); perf round 6 (`NodeBuilder.build` 1.9–2×, `NodeMaterial.build` 1.85×, w108); w159 TSL discarded-assign fixes in 17 nodes + `ReprojectedBeauty.reproject`; w167 `ConditionalNode` statement branches emitted as real statements; w169 9 TSL bug fixes (`curlNoise` sign + signed imul32, `Discard` no-else select, `TAAUtils` single-If per neighbour + valid tags, POM trunc step count, HHW `R4_STEPS[k]`, `VolumetricLightingModel` named targets + `offsetNode`, `StackNode` statement `Operator`/`Math` items); open: MaterialX CPU-only, `TSLCore`/`StackNode` closure builders, `Matrix2` `NodeValue`, `StackNode` broader statement emission (see `src/nodes/NODES_CORE.md`); w209 Node 768→360 B / NodeKind 488→80 B boxing; w227-varid; **w231-matcapuv** (`NodeContext.get_uv_node`/`with_get_uv`, `MeshMatcapNodeMaterial.setup_variants` wraps `materialReference('matcap','texture')` in `ContextNode(get_uv_node=matcapUV)` like three.js, `TextureNode` uv fallback explicit uvNode > `context.get_uv_node` > `uv(channel)`); nodes **553** blocks |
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
| `curves` | 5 | 5 | 5 | 38 | ported (NURBS curves/surfaces/volumes/utils) |
| `effects` | 5 | 5 | 4 | 14 | full (needs host renderer for `render()`) |
| `environments` | 3 | 3 | 3 | 8 | ported (data) |
| `exporters` | 8 | 9 | 8 | 61 | partial — GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter` writes the full KTX2 container for DataTexture/Data3DTexture; `EXRExporter` encodes DataTexture with NONE/RLE/ZIPS/ZIP (PIZ + render-target readback not ported); `DRACOExporter` prepare stage (object/attribute/index extraction, settings, sRGB colours → `DRACOEncodeRecord`) landed in w106, `encode()` is the host hook boundary (no `draco_encoder` WASM in Blood); `ExportCommon.blood` helper; 61 blocks |
| `generators` | 16 | 16 | 7 | 36 | partial — all files present (incl. `CityGenerator`); `create*Material` TSL node materials dropped |
| `geometries` | 9 | 9 | 9 | 38 | ported (BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text) |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only — TSL compute kernels absent (BitonicSort/PrefixSum/CountingSort are CPU reference + metadata) |
| `helpers` | 14 | 14 | 14 | 74 | ported (GL draw helpers are value builders) |
| `inspector` | 41 | 41 | 15 | 135 | partial — headless state machine + profiler data model + extensions; DOM/UI via hooks |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids) |
| `interactive` | 4 | 4 | 2 | 8 | partial — `HTMLMesh` surface only; no DOM events |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub) — config/state + pure math (SH, charts, jitter, emitters, LightProbeGrid 198→223-line CPU implementation); LightMapper, VXGI, Clustered/DynamicLighting GPU entry points are stubs |
| `lights` | 7 | 7 | 2 | 9 | partial — `SunLightNode`/`SunShadowNode` build TSL node graphs; `SunLight`/`SunLightShadow`, LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 37 | ported incl. `webgpu/*` (Line2, LineSegments2, Wireframe); value builders |
| `loaders` | 73 | 79 | 57 | 353 | **73/73 covered** — fidelity per AUDIT-24: 20 real (SVG 85, TTF 85, ColladaComposer/Parser 80, MaterialXDocument 85, USDParser 90, USDCParser 80, IFFParser 70, LWO2 80, TDS 70, TIFF 90, VOX 85, KMZ 80, SPZ 80, UltraHDR 70, PVR 85, HDRCube 80, GLTF 70, FBX 75, OBJ 90, PLY 80, STL 90), 13 partial/stub (MaterialXLoader 65, CompileRegistry 25, NodeLibrary 30, SurfaceMappings 70, Hextile 65, Archive 60, USDLoader 55, USDComposer 45, LWO3Parser 20, VRML 30→ real tables, 3DM 45, DRACO 45, KTX2 50). Post-audit upgrades (w106 `loaders3` + w118 round 4 + w131 OBJ P0/s/l fixes + w139 VRML geometry/material tables + w141 GLTF refusal): `VRMLLoader` real tokenizer/parser/node builders incl. Billboard/Fog/Sensors/Sound/Script and VRML1.0 basics; `3MFLoader` real ZIP+XML loader incl. beam-lattice/implicit/textures; `KTX2Loader` container reader + raw path + Zstd host hook; `DRACOLoader` initDecoder/worker pool/error paths; `3DMLoader` TextDot/lights/textures; `EXRLoader` PIZ host hook. IO via host callbacks; remaining gaps are host-hook boundaries (DRACO decode, rhino3dm, Basis transcode, Zstd, EXR PIZ) plus MaterialX→TSL, LWO3 tree, USDComposer features, GLTF decoder extensions, FBX NURBS/morph dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping. VRML 34/34, loaders 353 blocks (346/346 at sweep v4) |
| `materials` | 3 | 3 | 3 | 14 | full CPU side (`WoodNodeMaterial` TSL graph built; MaterialX noise approximated) |
| `math` | 11 | 11 | 11 | 39 | ported (ConvexHull, MeshSurfaceSampler, Octree, Lut, …) |
| `misc` | 18 | 18 | 17 | 63 | partial — all files present (incl. Sculptor family, MD2CharacterComplex); GPUComputationRenderer/ProgressiveLightMapGPU surface-only |
| `modifiers` | 5 | 5 | 4 | 22 | ported — CurveModifier + CurveModifierGPU (real TSL graph), SimplifyModifier, EdgeSplitModifier, TessellateModifier |
| `objects` | 13 | 13 | 13 | 76 | ported (GL-dependent ones are value builders/placeholders) |
| `offscreen` | 3 | 3 | 1 | 3 | partial — worker/DOM host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial — engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host |
| `pipelines` | 2 | 2 | 1 | 3 | stub — constants + bit-pack/edge helpers only (no MeshletBatch, createMeshlets, draw/resolve passes) |
| `postprocessing` | 24 | 25 | 25 | 105 | ported as pass state/data (`Pass` embedded; `ComposerPass` enum; `PostShaders.blood` helper) with render-path tests via the GL stub (ShaderPass/RenderPass/ClearPass/MaskPass/EffectComposer ping-pong, w138); w142 `ppfix` fixed `EffectComposer.setSize` writeBuffer/readBuffer aliasing + `FullScreenQuad.render` real draw + `setRenderTarget` auto view; 39/39 |
| `renderers` | 4 | 4 | 2 | 9 | partial — SVGRenderer/CSS2DRenderer/CSS3DRenderer pure math, Projector; no DOM |
| `shaders` | 35 | 36 | 35 | 85 | ported (`ShaderEntry.blood` helper) |
| `textures` | 1 | 1 | 1 | 2 | full (`FlakesTexture` returns RGBA bytes) |
| `transpiler` | 8 | 8 | 2 | 24 | partial — AST, Linker, ShaderToyDecoder ported; WGSL/TSL encoders and GLSLDecoder are surface/tokenizer |
| `tsl` | 73 | 73 | 74 | 480 | **73/73 present** — `math` 3/3, `utils` 10/10, `lighting` 3/3 + `lighting/data` 5/5, `display` 49/49, `shadows` 2/2, `WebGLNodesHandler`. Pass graphs upgraded after AUDIT-25 and w95/w98/w102: SSGI, SSR, SSS, SMAA, TAAU, TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline, StereoPass, Transition, SSAO, FXAA have `setup()` node graphs; real graphs now built for Godrays, Bloom (5 separable blur mips), DepthOfField (blur64/blur16), Lensflare (ghost loop), Denoise (temporal/prepare/filter/resolve) and TemporalReproject/ReprojectedBeauty (w102, completed in w113: confidence/specular hit-point reprojection + 4-tap history). Documented gaps remain (RecurrentDenoise neighbourhood stats/specular skew; SMAA lookup textures `None`; Outline sprite variants; OITPassNode MRT; boxBlur/hashBlur/depthAware loop graphs; `utils/Reprojection` TSL node graph stays CPU math; `SpecularHelpers` placeholder T/B handles; w129/w130/w133/w137/w138/w144/w154/w162/w164 test hardening; w155/w159/w167/w169 fixes: `PixelationPassNode` addAssign ops collected into `StackNode`, `LoopNode` `endNode` + `set_body`, `traceLinear` march/refine loops attached, `SSAAPass` sampleTarget texture, `SharpenNode` factory signature, discarded-assign fixes in 17 nodes, `ReprojectedBeauty.reproject` real graph, `curlNoise`/`Discard`/`TAAUtils`/POM/HHW/`VolumetricLightingModel` bug fixes). 480 blocks (466/466 at sweep v4) |
| `utils` | 23 | 23 | 15 | 107 | partial — pure utils ported (BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils, SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils); `WorkerPool`, `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `WebGL/WebGPUTextureUtils` are stubs/placeholders; `Reprojection` has CPU state/math (TSL node graph omitted); 107 blocks |
| `webxr` | 13 | 13 | 14 | 30 | partial/surface — constants, labels, state machines, geometry, raycast math; no DOM/`navigator.xr`/controller GLTF; 30/30 (w103 fixed the w99 failures/refusals) |
| `libs` | 20 | 0 | 0 | 0 | not started (vendored third-party JS modules) |
| `Addons.js` (root) | 1 | 0 | 0 | 0 | matched by `Addons.blood` (registry of families/modules, + tests) |

Detailed per-family audit findings are in the session audit ledger (`AUDIT.md` in the
session scratch dir — the individual `AUDIT-32..45` report files were lost with the
temp dir and survive as summaries; summarized in [docs/PORTING.md](docs/PORTING.md),
through AUDIT-45 fixed; AUDIT-46 and later now have reports in `docs/audits/`).

### What is new since the first version

- **Latest landings (w173 → w228, since docs refresh round 4 — Phase A/B/C/D/E)**:
  see [docs/PORT_DEBT.md](docs/PORT_DEBT.md) for phase status and
  [bench/RESULTS.md](bench/RESULTS.md) Rounds 22–27 + Round 27 addendum.
  - **Phase A f32 attribute storage — DONE**: `AttributeArray.F32(Vec<f32>)` is the
    default for all 16 geometry generators, helpers, `InterleavedBuffer`,
    `unwrapUVs`/`BufferGeometryUtils`, loaders, addon geometries, `GaussianSplatUtils`
    and all upload/hash paths (native f32 bytes, no per-element conversion); float
    attributes 8 → 4 B/elem (BoxGeometry 288 B vs 576 B, SphereGeometry 32×16 69.8 KB
    vs 139.6 KB); strict `bgu_tag_compat` typed-array constructors (mixed F32/F64 →
    `None`/`null`); documented gaps: PLY `double` F64, DRACO normalized-int F64, USD
    `skinIndex` F64, `computeMorphedAttributes` F64.
  - **Phase B native headless GL backend — DONE**: `src/renderers/gl/` EGL
    surfaceless + Mesa llvmpipe backend (`gl_backend.c`, `gl_egl_*`, `GlEgl`), GLES3
    fixes, stub fallback when EGL is absent; verified end-to-end on macOS + Homebrew
    Mesa 26.3.3 (GLES 3.2, LLVM 23.1.8); `GlEgl_tests` 6/6 + `GlEglBackend_tests`
    17/17. Real CPU frames measured (Rounds 23–27).
  - **Phase C boxing — IN PROGRESS**: w209 `Node` 768 → 360 B, `NodeKind` 488 → 80 B
    (WGSL standard bytes 116.7 → 63.2 MB, physical 147.8 → 69.1 MB, physical-all
    302.3 → 154.5 MB); w227-varid per-construction token for unnamed `VarNode`
    identity (audit-56 P1; checksums standard 2190910860, physical 1461277740,
    physical-all 730560930, basic 2302142040 / cached frame 1020). Remaining ideas:
    `Mat3`/`Mat4` boxing in `NodeValue` (136 B), update-type strings (120 B).
  - **Phase D hot-path numeric keys/enums — DONE-ish**: perf rounds 12–23C;
    `fullframe_bench` allocs/frame 42 029 → 1 196 (off) / 96 366 → 4 124 (on), bytes
    30.3 → 1.25 MB / 107.9 → 2.06 MB; `renderObjects` 100 items 133 → 55 µs;
    `projectObject+sort` 1000 meshes 272 → 94 µs; real-EGL front-end now ~11 % of the
    frame, llvmpipe raster 89 %.
  - **Phase E server rendering / VPS — DONE (Linux VPS itself untested)**:
    `bench/render_orbit_bench.blood` (pure-function frames, byte-identical shards) +
    `tools/render_vps.sh` + `docs/VPS.md`; Round 26 raster levers: instancing
    1.17–1.19x, material model 1.5–2.9x, shadows ~2x, resolution ~2x, threads 2.35x;
    merged static geometry front-end fixed to 0.044 ms (was 2.0 ms); Round 27 real-map
    re-measure after `Texture.duplicate()`.
  - **Phase F compiler flags — done**: `--lto=thin` ~10 % free, `--lto=full`
    0.80–0.86x on projectObject/renderObjects but slow link, PGO not worth it.
  - **w226 `Texture.duplicate()`**: three.js `clone()` semantics (`new + copy`, bumps
    `version`) because Blood reserves `clone` as a method name; added to `Texture` and
    all 15 texture subtypes; the four real-EGL benches now sample real maps (Round 27
    cpuframe checksums 22809252 / 22633316 / 71072807 / 70669021).
  - **w227-varid**: audit-56 P1 unnamed `VarNode` identity (4 audit repros fixed + 4
    regression tests; nodes 552/552, materials/nodes 77/77, webgpu 259/259).
  - **w176 / w228**: stale `saturate`→`clamp` test expectations fixed (all sweep-v4
    failures closed); `vec3_n` ConvertNode, matcap `.MaterialReference`, lightMap
    `MaterialNode` resolved vs three.js (materials 115/115, materials/nodes 77/77).
  - **w230-a57fix (audit-57 P1/P2)**: `WebGLLights.setup` truncates every per-type
    state array before push (no growth / stale light uniforms; light-payload
    `valueVersion` fast path fires with lights); `WebGLUniforms` fixed-input
    array/mat2/matrix-array uploads; `copyMaterialInto` restores the scratch material
    version (alphaTest drift); `fullframe_bench` allocs off 1196→961 / on 4124→1797,
    bytes 1.03 / 1.16 MB, checksums unchanged; webgl 244, common 183 at w230.
  - **w231-matcapuv + w237-wgsluv + w236 tests**: `NodeContext.get_uv_node` /
    `with_get_uv`; `MeshMatcapNodeMaterial.setup_variants` wraps
    `materialReference('matcap','texture')` in `ContextNode(get_uv_node=matcapUV)`
    like three.js; `TextureNode` fallback order explicit `uvNode` >
    `context.get_uv_node` > `uv(channel)`; WGSL `graphBuildTexture` consults
    `context.get_uv_node`, `graphCountUsageChildren`/`graphKeyAppend` `.Context` arms
    include `get_uv_node`, context-sensitive texture cache gate, top-level context
    id/usage; WGSL checksums unchanged; materials/nodes 77/77, `TextureNode` 9/9,
    webgpu/nodes 86/86, `WGSLNodeBuilder` 29/29. Remaining: `replaceDefaultUV`
    legacy callback, `forceUVContext` not ported, gradientMap context (envMap cube
    path fixed by w243).
  - **w238-geodispose**: `WebGLAttributes.removeByPrefix` deletes all `<id>/`
    fingerprinted keys + `invalidateGeometryMemo`; GL buffer leak on geometry dispose
    fixed; geometry id 0 hashed-key limitation documented. **w239/w240 tests**: webgl
    287/290+ (lights setup/change/shrink, uniform arrays, light updates across
    frames, alphaTest scratch version, geometry dispose/memo).
  - **Audits 46–61**: reports committed under `docs/audits/` (`AUDIT-46.md` …
    `AUDIT-61.md`); AUDIT-46…57 findings fixed in the waves above (57 by w230);
    **AUDIT-58 = PASS with 5 P2 notes** — fixed by w243-a58fix/w247 (Texture
    `to_copy` pmremVersion, MaterialReference explicit-material textures, envMap
    cube path, wrapper `get_node_type`; remaining: gradientMap context, explicit
    standard-material texture refs, `TextureNode` type always vec4).
  - **Audit-59 / 60 / 61**: AUDIT-59 fixed by w248-a59fix (regression tests by
    w254); AUDIT-60 P1s fixed by w246-a60fix; **AUDIT-61 = PASS core** (source
    fixes correct) with findings resolved: 2 stale `Pmrem` tests fixed by
    w258-pmremfix, duplicate vertex varying emission (P2-1) fixed by w259-vclipfix,
    missing WGSL tests (P2-2) added by w256-testwgslctx; remaining minor P2 notes
    (P2-3 `no_cache_depth` disables cache lookup too, P2-4 unguarded
    `graphCollectVaryingNodes` recursion, P2-5 plain-clip detection only sees
    `graphBuildVarying`).
  - **New docs**: `docs/PORT_DEBT.md` (phase plan + status), `docs/VPS.md` (Ubuntu
    batch-render runbook), `bench/RESULTS.md` Rounds 22–27 + Round 27 addendum.
- **Earlier landings (w149 → w169, since docs refresh round 3)**:
  - **w150 `shadercheck`**: independent GLSL/WGSL validity validator
    (`src/renderers/ShaderValidity_tests.blood`, 1,835 lines, 9 tests + negative
    controls) that compiles/validates emitted shader text; exposed the `saturate`/
    `uv`/loop-order bugs fixed in w156. Also fixed a `WGSLNodeGraph` use-after-move
    after the w147 perf edit.
  - **w151 `wgslreapply`**: DFG_LUT stable texture id + WGSL texture identity dedupe
    (single DFG_LUT binding), colliding texture names suffixed (`WGSLNodeGraph`
    31/31, `WebGPUFrame_tsl` 10/10, `WGSLNodeBuilder` 29/29, `WebGPUBackend` 39/39).
  - **w152 `cubetexfix`**: `CubeTexturePass.render` builds the real `_cubeMesh` and
    registers the drawable; `FullScreenQuad` uses a real mesh object (Postprocessing
    105/105, 44/44).
  - **w153 `trresolve`**: `TemporalReproject` 2-output MRT resolve/seed + full-size
    accumulate copies, Denoise per-attachment target formats (`RGFormat` for
    `alpha`/`normal`/`depth`, `FloatType` for `depth`), MSAA quad-target resolve
    (`p.nodeQuadMultisampleResolves`), `CubeRenderTarget` equirect mapping left at the
    cube default.
  - **w154 / w162 / w164 test hardening**: w154 = 21 files / 100 tests / 807 asserts
    (TSL display type-only → emitted GLSL, `traceLinear`, nodes tone mapping/bicubic/
    hemisphere) exposing `PixelationPassNode` addAssign + `traceLinear` loop bugs;
    w162 = 50 test files (examples/jsm objects, NURBS, geometries, 24 webgpu descriptor
    round-trip tests, cameras/math `fromBufferAttribute`; no real bugs exposed);
    w164 = 19 files / 42 new tests verifying w159 fixes + `ReprojectedBeauty.reproject`,
    exposing 9 real bugs (curlNoise sign/imul, Discard both-branch, TAAUtils
    condition/id, POM truncation, HHW step constants, VolumetricLightingModel target
    identity/offsetNode) — fixed by w169.
  - **w155 `tslfix`**: `PixelationPassNode` addAssign ops collected into `StackNode`,
    `LoopNode` `endNode` + `set_body` (loop bound from node value, body reaches
    codegen), `traceLinear` march/refine loops attached, `SSAAPass` sampleTarget
    texture, `SharpenNode` factory signature.
  - **w156 `quadglslfix` (audit-44 P0/P1)**: `saturate`→`clamp`, `uv`→`vUv` varying,
    `b.vars` dedupe, loop header emitted before body, gnd declaration order, valid
    Denoise tap ids, `tr_uniform` stable ids (1,289→20 uniforms), synthetic id
    alignment; real quad-shader checker + negative control; glslc-validated all
    display + standard shaders (0 errors). QuadPass + ShaderValidity 32/32.
  - **w157 `stubfix`**: `QuadMesh.render` real (`renderNodeMaterialQuad` +
    `renderCommon` via `renderScene`); `CubeMapGenerator.fromTextureWith`/`renderWith`/
    `compile*With`, `PMREMGenerator.*With` renderer/pipeline variants;
    `CubeRenderTarget.bindRenderer`/`unbindRenderer` (id-only equirect overload
    delegates to the real six-face GPU conversion when a pipeline is bound).
  - **w158 perf round 11** (geometry/extras/materials: Wireframe 6.9×, Curve 1.6×,
    Tube 1.4×, Lathe 1.8×, Extrude 1.3×, Earcut/triangulate allocs −80%).
  - **w159 `tslscan`**: TSL discarded-assign fixes in 17 nodes +
    `ReprojectedBeauty.reproject` real graph.
  - **w160 / w170 perf rounds 12 / 18** (landed in `9cad651` — see the Rounds 12/18 notes above);
    **w166 perf round 16 landed** (WebGPU layer CPU perf, `bench/webgpu_bench.blood`:
    `WGSLNodeGraph` standard graph 413 ms → 74.5 ms, physical 514 ms → 94 ms, bytes
    3.69 GB → 420 MB, basic 253 µs → 168 µs; builder moves, `graphCountUsage`
    rewrite, top-level key cache; checksums identical; webgpu tests 239/239).
  - **w161 perf round 13** (exporters/utils: EXR 167–297×, PLY ascii 1.75× allocs
    −94%, GLTF JSON 2.1×, mergeGeometries 2.3×, OBJ sphere 1.6×, KTX2 1.65×).
  - **w163 perf round 14** (texture upload ~9×, `WebGLUniforms.upload` 2.4× allocs
    −95%, `EffectComposer` ~13%, lean `clone_rt`/`update_material`).
  - **w165 perf round 15** (EXR bytes −48%, mergeVertices bytes −35% allocs −20%,
    GLTFExporter 1.4×, getGeometryHash 1.2×, GLTFLoader views/PLY descriptors/
    unwrapUVs views).
  - **w167 `condfix` (audit-45 P0/P1)**: `ConditionalNode` statement branches emitted
    as real statements inside `if`/`else` (no `// return` comments); Denoise
    variance/filter/resolve accumulations real; `TemporalReproject.resolve` 434 KB →
    297 KB (named `trNeighbor`/`trNeighborC` vars); gnd validity test added
    (ConditionalNode 5/5, Denoise 17/17, Temporal 17/17, ShaderValidity 9/9, QuadPass
    24/24, glslc 0 errors).
  - **w168 perf round 17** (GLTFExporter view accessors + typed fast paths, EXR
    branchless Huffman + in-place output, USDZ Builder, mergeVertices bytes −52%,
    unwrapUVs numeric keys/no deep clone, GLTFLoader views, PLY colors; exporters
    55/55, utils 93/93, loaders 346/346).
  - **w169 `tslbugfix`**: 9 TSL bugs fixed — `curlNoise` sign + signed imul32,
    `Discard` no-else select, `TAAUtils` single-If per neighbour + valid tags, POM
    trunc step count, HHW `R4_STEPS[k]`, `VolumetricLightingModel` named targets +
    `offsetNode`, `StackNode` statement `Operator`/`Math` items (tests 70/70).
  - **Audits 44–46**: AUDIT-44 (glslc validation of emitted quad/display shaders: P0/P1
    `saturate`/`uv`/`b.vars`/loop-order/gnd/Denoise ids/`tr_uniform` bloat — **fixed by
    w156**); AUDIT-45 (glslc: all display + standard shaders compile with 0 errors;
    P0 `ConditionalNode` statement branches emitted as comments + Denoise accumulation
    stubs + resolve shader 434 KB — **fixed by w167**); AUDIT-46 (**in flight**; its
    scratch dir exists under `agents/audit46`, no findings landed).
- **Earlier landings (w129 → w148, since the w119 docs refresh / sweep v2 era)**:
  - **w131 OBJ P0/s/l fixes**: OBJLoader face/line/point geometry now uses resolved
    element indices (no float-offset corruption), `s 0`/`s off` disables smoothing,
    `l` lines no longer emit an extra leading vertex / drop segments (AUDIT-40).
  - **w132 `a41fix` (AUDIT-41 P1s)**: `AssignNode` split-assign (`assign_needs_split_assign`
    → real `assign_target_needs_split_assign`), `ColorSpaceNode` gamut
    (`color_space_equals_gamut` → `three.math.equalsGamut`, transfer table),
    `Renderer.getMaxAnisotropy` → `WebGLCapabilities`, `Renderer.coordinateSystem` →
    `WebGLCoordinateSystem`/`WebGPUCoordinateSystem`, `CubeRenderTarget`
    `fromEquirectangularTextureGpu` six-face conversion, `CubeMapGenerator` GPU path.
  - **w134 / w140 quad-pass API**: display-node quad-pass renderer API
    (`NodeQuadShader` node→GLSL with MRT, `renderNodeMaterialQuad`,
    `copyTextureToTexture` GPU blit/copy + CPU DataTexture/CompressedTexture path,
    `NodeFrame` display-node dispatch, TemporalReproject/Denoise `executePlan`,
    `QuadMesh.renderNodeMaterial`, `Bindings.update*`, gl_stub `copyTexSubImage2D`/
    `blitFramebuffer`/`texSubImage2D` upload hash); w140 adds the real camera snapshot
    into `executePlan`, PBR quad build options (lights/variants), Denoise resize second
    filter. QuadPass 11/11, Pmrem 17/17, AUDIT33 15/15, Pipeline 33/33, Temporal 15/15,
    Denoise 16/16.
  - **w135 perf round 9** (loader hot paths), **w146 perf round 10** (landed, Round 10
    in `bench/RESULTS.md`).
  - **w136 `testbugfix`**: 4 test-exposed bugs fixed — `WebGLTextures` source
    fingerprint re-upload, `WebGLRenderer.initTexture` real id + targets, compile live
    `targetScene` lights order, `WebGLUniforms` recursive struct/struct-array upload;
    duplicate `src/renderers/WGSLNodeGraph.blood` removed (WebGLTextures 19/19,
    WebGLRenderer 16/16, Pipeline 33/33, FramePath 5/5, Gaps 9/9, AUDIT33 15/15,
    Pmrem 17/17, webgl 239/239).
  - **w139 `vrmlfix`**: VRML geometry/material tables (`geometries`/`materials`/
    `meshNodes`/`meshes`, real Mesh wrappers), sRGB double-conversion fix, texture wrap
    defaults, PixelTexture rules, material type preservation (VRML 34/34).
  - **w141 GLTF refusal**: GLTFLoader refuses the unsupported construct instead of
    silently continuing (audit-42 vacuous-pass fix).
  - **w142 `ppfix`**: `EffectComposer` buffer aliasing (`setSize`/`setPixelRatio`
    resize writeBuffer/readBuffer aliases), `FullScreenQuad.render` real draw,
    `setRenderTarget` auto view; Postprocessing 39/39. Landed in `304a3d6` together
    with the compile `targetScene` light-push-order fix (WebGLRenderer_tests 16/16).
  - **w143 `wgslfix`**: distinct WGSL names for distinct texture nodes sharing a
    texture name, single `DFG_LUT` texture binding (WGSLNodeGraph 31/31;
    `WebGPUFrame_tsl` DFG_LUT test passes).
  - **w145 sweep v3**: verified full sweep — 1,032 row-files / 891 distinct test files,
    5,136 picked / 5,127 passed / 9 failed / 0 refused (5 distinct tests, all fixed
    afterwards; see VERIFICATION.md).
  - **w129 / w130 / w133 / w137 / w138 / w144 test hardening**: independent WebGL /
    WebGPU / postprocessing / WGSL-declaration / binding-allocation / texture-type /
    material-descriptor / ColorUtils tests (tests not weakened; each wave exposed and
    drove fixes above).
  - **w147 `webgpufix`** (landed): `WebGPURenderer` API surface — setAnimationLoop /
    host bridge / dispose delegate to common Renderer; `WGSLNodeGraph` O(n²) clone
    removal (test 75 s → 1.5 s), `WebGPUBackend` animation-loop expectation (frame 3),
    exact unsupported-node-kinds assertion. **w148** (AUDIT-43 P0s: undeclared
    `nodeVarN` in generated quad shaders, Stack-wrapped Denoise MRT outputs) and
    **w153/w156/w167** follow-ups landed after it (see the w149 → w169 list above).
  - **Audits 37–43** (ledger in the session scratch dir; reports for 32–45 were lost
    with the temp dir, summaries rebuilt in `AUDIT.md`): AUDIT-37 (PMREM/WGSL/a36fix
    verification), AUDIT-38 (WGSL round 2 — wrap functions, SetNode, sRGB formats,
    mip/face uploads; fixed by w120/w122), AUDIT-39 (equirect→cube full-face coverage,
    TIFF predictor 3, VTK appended offsets; fixed), AUDIT-40 (OBJ P0 + w125 regressions,
    TemporalReproject plan ids; fixed by w131), AUDIT-41 (hardcoded/stub sweep: 7 P1s,
    0 P0; items 1–4 fixed by w132, items 5–7 fixed by w157), AUDIT-42 (test-quality: 6
    zero-assert blocks, 187 one-assert blocks, 31 silent `?? return` vacuous passes;
    addressed by test hardening + w141), AUDIT-43 (w134/w140/w139/w136/w132/w130/w137/
    w138 verification: 2 P0s + P1s, fixed by w148/w153/w156/w167).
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
  mirrored + 9 helpers), 13 → 35 subdirs, 375 test files / 1,833 blocks. `tsl` is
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
- **`bench/`** — 13 benchmark files: `math_bench`, `geometry_bench`,
  `geometry_utils_bench`, `raycast_bench`, `alloc_bench`, `scene_bench`,
  `animation_bench`, `render_bench`, `nodes_bench`, `webgpu_bench`, `loaders_bench`,
  `exporters_bench`, `post_bench`, `fullframe_bench`, `render_cpu_bench`,
  `render_cpu_frame_bench`, `render_orbit_bench`, `raster_bench` (+ `package.blood`,
  `run.sh`, `RESULTS.md`). `run.sh` defaults to 17 targets incl. `webgpu`, `rendercpu`,
  `fullframe`, `cpuframe`, `renderorbit`, `raster` (`post_bench` is run directly:
  `blood run --release bench_post.main`). [bench/RESULTS.md](bench/RESULTS.md) has
  sections for **Rounds 1, 2, 4–27** (no Round-3 section; Rounds 12/18 landed in
  `9cad651`, Rounds 19–27 in the w181–w226 waves; Round 27 addendum = current WGSL
  checksums as of `545372a`, unchanged through `18a47c9`):
  - Round 1: raycast attribute borrows, geometry pre-sizing, read-only attribute
    views — raycast hit 34× faster, 615 → 0.03 allocs/op.
  - Round 2: scene graph / animation / renderer hot paths (allocation-free
    `Object3D.updateMatrixWorld`, `PropertyMixer`, `projectObject`/`renderObjects`).
  - Round 4: hash-map registries, version-gated borrowed attribute uploads,
    fixed-size uniform payloads — `projectObject` (1000 meshes) 10.8×,
    `renderObjects` 20.8×, `renderBufferDirectFull` 15.2× (median).
  - Round 5: math/geometry/raycast/animation typed-array fast paths + binding cache.
  - Round 6: nodes/TSL hot paths (`NodeBuilder.build` 1.9–2×, `NodeMaterial.build`
    1.85×, SSAO setup 2.43×).
  - Rounds 7–9: loader parsing / XML / JSON hot paths.
  - Round 10: CPU frame path — nodes/TSL codegen, loaders, renderer draw path
    (`renderBufferDirectFull` 1.49 µs median vs three.js Node 22 1.67 µs;
    `renderObjects` 100 items ~4× faster, allocs 3.2× fewer, bytes 7.4× fewer;
    `projectObject` 1000 meshes still slower: ~282 µs best vs three.js 157.6 µs).
  - Round 11: geometry/extras/materials/controls (`geometry_utils_bench`: Wireframe
    6.9×, Curve 1.6×, Tube 1.4×, Lathe 1.8×, Extrude 1.3×, Earcut/triangulate allocs
    −80%, `ShaderMaterial.to_copy` −25%).
  - Round 13: exporters/utils/loaders (`exporters_bench`: EXR 167–297×, PLY ascii
    1.75× allocs −94%, GLTF JSON 2.1×, mergeGeometries 2.3×, OBJ sphere 1.6×,
    KTX2 1.65×).
  - Round 14: postprocessing + texture/uniform upload (`post_bench`: texture upload
    ~9× faster, allocs 8.3× fewer; `WebGLUniforms.upload` ~2.4× faster, allocs 18.6×
    fewer, bytes 13× fewer; `EffectComposer.render_dt` ~13% faster).
  - Round 15: EXR i32 chains/bytes −48%, mergeVertices bytes −35% allocs −20%,
    GLTFExporter 1.4×, `getGeometryHash` 1.2×, GLTFLoader/PLY/unwrapUVs views.
  - Round 16: WebGPU layer CPU perf (`webgpu_bench`: `WGSLNodeGraph` traversal +
    `WGSLNodeBuilder.buildCode` standard graph 413 ms → 74.5 ms, physical 514 ms →
    94 ms, bytes 3.69 GB → 420 MB, basic 253 µs → 168 µs; `NodeBuilder` clone removal,
    `graphCountUsage` rewrite, top-level structural key cache; identical WGSL
    checksums).
  - Round 17: GLTFExporter accessor views + typed fast paths, EXR branchless Huffman
    + in-place output, USDZ Builder, mergeVertices bytes −52%, unwrapUVs numeric
    keys, GLTFLoader views, PLY colors.

  - Rounds 22–27 (Phase A/B/C/D/E): `fullframe_bench` CPU frame path (1200 meshes:
    42 029 → 1 196 allocs/frame no-shadow, 96 366 → 4 124 with shadows; bytes 30.3 →
    1.25 MB / 107.9 → 2.06 MB; no-shadow 5.66 → 2.42 ms, shadow 17.02 → 4.84 ms,
    2.3–3.5×); `render_bench` (`renderObjects` 100 items 133 → 55 µs,
    `projectObject+sort` 1000 meshes 272 → 94 µs); Phase C boxing (WGSL standard
    graph 23.6 ms / 124 k allocs / 63.2 MB, physical-all 44.6 ms / 285 k allocs /
    154.5 MB after w209+w227; was 203 k allocs / 202 MB pre-Phase A); real EGL CPU
    rendering (Mesa llvmpipe, 300 meshes: 640x360 **~5–7 ms/frame no-shadow / ~7–10 ms
    with a 512 shadow**, 256x256 ~3.9–6.0 ms; front-end 11 %, raster 89 %; RSS
    ~200–240 MB; LP_NUM_THREADS 1→8 1.8–2.2x); VPS batch path (`docs/VPS.md`);
    WGSL checksum history in the Round 27 addendum.

  **Perf summary vs three.js** (from `bench/RESULTS.md` and the comparison scripts;
  the machine is a shared 8 GB M1, so wall times are noisy — allocs/bytes are the
  deterministic columns): CPU geometry/math 1.7–34× faster; scene graph ~4.5–5×;
  loaders 2–10×; exporters up to ~300×; texture upload ~9×; uniform upload 2.4×;
  `renderBufferDirectFull` 1.07–1.49 µs vs three.js 1.67 µs; `projectObject+sort`
  1000 meshes 272 → 94 µs (now **faster than three.js 157.6 µs**); `renderObjects`
  100 items 133 → 55 µs (~4× faster, 3.2× fewer allocs, 7.4× fewer bytes). GPU work
  on the stub is identical (same shaders/GL calls); the **real CPU rendering** path
  (EGL/llvmpipe) is measured on the port only — three.js was not run on llvmpipe for
  comparison. **Memory**: Phase A F32 storage now matches three.js `Float32Array`
  (4 B/elem, was 8 B/elem f64); Phase C boxing cut WGSL graph memory ~3× (standard
  202 → 63 MB, physical-all 302 → 154.5 MB); remaining memory-opt ideas (`Mat3`/`Mat4`
  boxing, update-type strings, descriptor cache) are in `docs/PORT_DEBT.md`.
- **Docs**: refreshed (round 4 at HEAD `1d84531`; counts/checksums/phase status
  reconciled at `545372a`; round 6 recount + w230–w240 landings at HEAD `4e72a93`;
  round 7 recount + w241–w254 landings at HEAD `7d97eed`; round 8 recount +
  w255–w260 landings incl. sweep v6 clean at HEAD `18a47c9`)
  [README.md](README.md),
  [docs/PORTING.md](docs/PORTING.md), [docs/COVERAGE.md](docs/COVERAGE.md),
  [docs/VERIFICATION.md](docs/VERIFICATION.md), [docs/PORT_DEBT.md](docs/PORT_DEBT.md),
  [docs/VPS.md](docs/VPS.md),
  [docs/renderer-webgpu.md](docs/renderer-webgpu.md),
  [docs/renderer-webgl.md](docs/renderer-webgl.md),
  [docs/renderer-webgl-glue-notes.md](docs/renderer-webgl-glue-notes.md),
  `src/nodes/NODES_CORE.md`, and the audit reports `docs/audits/AUDIT-46.md` …
  `AUDIT-61.md` (AUDIT-32..45 were lost with the temp dir and survive as summaries
  in PORTING.md / the session ledger; AUDIT-58 = PASS, 5 P2 fixed by w243/w247;
  AUDIT-59 fixed by w248-a59fix; AUDIT-60 P1s fixed by w246-a60fix; AUDIT-61 = PASS
  core, findings resolved by w256/w258/w259, remaining minor P2 notes).

## Build and test

Requires Blood 0.0.22 (`blood --version`) and Clang 16+.

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test                      # run every test in the package
blood test src/math/Vector3_tests.blood   # one test file
blood check                     # type / ownership / effects check
blood lint                      # lint (rules in blood-lint.json)
bench/run.sh                    # release benchmarks (17 targets; post_bench separately; real-EGL benches need Mesa/EGL)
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
  command. The latest verified full sweep is **v6** ([docs/VERIFICATION.md](docs/VERIFICATION.md),
  w260, `18a47c9`): 1,051 row-files / 906 distinct test files, 5,753 picked / 5,059
  executed / 5,753 passed / 0 failed / 0 refused / 0 skipped (694 cached); all 23
  EGL tests ran fresh on real Mesa EGL. **FINAL: sweep v6 clean (0 failures, 0
  refused).** The tree at `18a47c9` has 909 test files / 4,850 blocks. Sweeps v2
  (`3610f98`), v3 (`07043cc`), v4 (`3c106ec`) and v5 (`f034115`, 3 failures — all
  fixed by w249/w251 and confirmed clean in v6) are kept as historical record.
  Audits 46–61 have reports in `docs/audits/` (46–55 fixed in the waves above, 56 P1
  fixed by w227-varid, 57 landed in `b20afc8` and fixed by w230-a57fix, 58 = PASS
  with 5 P2 fixed by w243/w247, 59 fixed by w248-a59fix, 60 P1s fixed by w246-a60fix,
  61 = PASS core with findings resolved by w256/w258/w259 and remaining minor P2
  notes);
  earlier audits 37–45 are summarized above.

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
  Hash/Range, UVUtils, anisotropy, `PMREMNode.setup` (cubeTexture sampling, w95/w98/w120),
  `DynamicLightsNode.setLights` (batchable lights → per-type data nodes via `setLights`,
  w95/w120), `ClippingNode`, `Denoise`/`TemporalReproject`/`ReprojectedBeauty`
  (w102/w113), `AssignNode` split-assign, `ColorSpaceNode` gamut/transfer (w132).
  Still missing: `MaterialX` is CPU-only; `TSLCore` is partial and
  `StackNode`/closure builders are omitted; the `NodeValue` enum has no `Matrix2`
  variant; `utils/Reprojection` keeps CPU math only (no TSL node graph); TAAU/
  TemporalReproject history UV come from that CPU `Reprojection` state.
  `WGSLNodeBuilder` stateful codegen is ported and `WGSLNodeGraph.blood` (w112/w116/w120
  round 3) traverses live TSL node graphs into WGSL (core/math/texture/flow/function/
  data/buffer/storage/lighting/shadow/PMREM/environment nodes, physical/phong/toon/basic
  lighting models, anisotropy/clearcoat/iridescence/sheen, wrapFunctions, SetNode
  components, sRGB storage formats, mip/face uploads, caching, compute); the descriptor
  path (`WGSLNodeInfo`/`WGSLUniform`/`WGSLFunctionNode`) remains for non-TSL materials.
- **Event dispatch is not expressible in Blood 0.0.22.** `EventDispatcher` stores
  listener ids only (`addEventListener`/`removeEventListener`/`hasEventListener`/
  `listenerCount` behave as in three.js). A `fn` pointer anywhere inside the struct
  makes `Node` non-Clone (`NodeKind` → `MaterialReference` → `Material` →
  `EventDispatcher` is recursive; Blood's structural Clone refuses a recursive type
  whose graph contains a closure), and a module-level mutable listener registry is
  not expressible either. `dispatchEvent` therefore cannot invoke registered
  listeners; hosts wire event-driven hooks through explicit callbacks.
- **No real GPU / DOM runtime in tests — recording stub + optional native headless
  GL.** Native `blood test` links `gl_stub.c` (returns zeros, records uniforms/draws);
  WebGPU frames run against `MockWebGPUDevice` (records descriptors/writes/submits);
  no `wgpu_*` glue, no DOM/WebXR/Audio. A **native headless EGL + Mesa llvmpipe
  backend** (`src/renderers/gl/gl_backend.c`, `GlEgl`) can render real frames on CPU
  when EGL is present (verified on macOS + Homebrew Mesa 26.3.3; falls back to the
  stub otherwise) — that is how the real CPU rendering numbers in Rounds 23–27 were
  measured. No real GPU driver has rendered a frame yet; the desktop GL 3.3 fallback
  and a Linux VPS run are untested. The wasm build (`web/build.sh`,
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
- **Typed arrays.** `BufferAttribute` wraps an `AttributeArray` enum
  (`F32(Vec<f32>)` — the default for geometry/loader/helper float attributes since
  Phase A, matching `Float32Array` — plus `F64(Vec<f64>)`, `U32`, `U16`, `U8`, `I8`,
  `I16`, `I32`) instead of JS TypedArrays; `is*` type flags, `toJSON`/`fromJSON` and
  `userData` are dropped. Documented F64 leftovers: PLY `double`, DRACO normalized-int,
  USD `skinIndex`, `computeMorphedAttributes`, non-float `InterleavedBuffer` kinds.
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

1. **Recent waves** — **w258-pmremfix** (stale `Pmrem` tests fixed, `Pmrem` 17/17),
   **w259-vclipfix** (vertex varying auto-flow dedupe) and **w256-testwgslctx**
   (WGSL context/varying tests) landed after w254; **w260-verify6** ran the full
   sweep v6 at `18a47c9` clean (0 failed / 0 refused). Reports AUDIT-46…61 are
   committed under `docs/audits/`; audits 44–57 are fixed, AUDIT-58's P2s fixed by
   w243/w247, AUDIT-59 fixed by w248-a59fix, AUDIT-60 P1s fixed by w246-a60fix,
   AUDIT-61 findings resolved (remaining minor P2-3/4/5 notes). Phase C (boxing) is
   in progress; Phases A/B/D/E/F are done (Phase E: Linux VPS untested).
   **Sweep v6 at `18a47c9` is the latest full sweep** — clean.
2. **Real-runtime validation** — the recording GL stub / `MockWebGPUDevice` are the
   default test backends; the native headless **EGL/llvmpipe CPU backend** is verified
   on macOS + Homebrew Mesa 26.3.3 (Rounds 23–27), but the **desktop GL 3.3 fallback**
   and a **Linux VPS run** are untested, and no real GPU driver has rendered a frame
   yet. Still needed: a real WebGL2 driver run and a host `WebGPUDeviceOps` (`wgpu_*`
   JS glue) implementation.
3. **Wasm build** — install `wasm-ld`/wasm32 clang and verify `web/build.sh` end to
   end with `web/demo.html` (the `@export` entry and all 173 `gl_*` glue ops exist).
4. **EventDispatcher callbacks** — `dispatchEvent` cannot invoke registered listeners
   in Blood 0.0.22 (listener ids are stored; a `fn` pointer in `EventDispatcher` makes
   `Node` non-Clone via the recursive `NodeKind` → `MaterialReference` → `Material`
   graph, and a module-level mutable registry is not expressible); hosts wire
   event-driven hooks through explicit callbacks.
5. **Remaining WebGL renderer gaps** (minor, see
   [docs/renderer-webgl.md](docs/renderer-webgl.md)): plain `registerMesh` only
   stores base material params; cube/data environment sources need their real
   `TextureRef` subtype; BatchedMesh batching textures are caller-supplied; instanced
   morph texture not uploaded; `registerInstancedMesh` only on the pipeline;
   facade→pipeline push-back limited to `shadowMap`/`premultipliedAlpha`; material
   arrays/groups, custom sort comparators, `Material.onBeforeRender`/
   `scene.onBeforeRender`, rect-area LTC tables, program variants; `BackgroundBlur`
   edge cases (DataTexture/VideoTexture conversion descriptors only).
6. **Remaining WebGPU gaps** (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)):
   host-side `wgpu_*` glue; live-traversal leftovers (`OverrideContext` closure maps,
   `SampleNode`/`LoopNode` JS body callbacks, performance on very large shared
   lighting graphs); descriptor-path materials (`use_tsl_graph == false`) do not walk
   `Node`s; async pipeline creation is synchronous; no cross-frame resource caching in
   the frame builder; simplified XR/transient-attachment/texture-usage decisions.
7. **Node graph / TSL gaps** — `TSLCore`/`StackNode` closure builders and `StackNode`
   broader statement emission (currently statement `Operator`/`Math` items and the
   linear statement list; w169), `Matrix2` `NodeValue`, `MaterialX` CPU-only,
   `utils/Reprojection` TSL node graph omitted, `RecurrentDenoiseNode` neighbourhood
   stats/specular skew, SMAA lookup textures, Outline sprite variants, `OITPassNode`
   MRT, `boxBlur`/`hashBlur`/`depthAware*` loop graphs; `TemporalReprojectNode` uses
   the CPU history graph (no TSL history node graph); `TAAU` previous-depth fallback
   gives `depthDelta = 0` (no disocclusion when previous depth is missing);
   `ReprojectedBeautyNode.update_history` keeps the simplified validity-flag path
   (not a full history update); `SpecularHelpers` placeholder T/B handles in
   `orthonormalBasis`; `ConditionalNode` statement branches fixed in w167.
8. **Common extras / descriptors** — `renderers/common/extras/*` keep `CubeMaterial`
   descriptors (TSL fragment graphs not reconstructed); `CubeMapGenerator` pure
   `fromTexture`/`render`/`compile*` record the plan while the `*With`/`*Gpu`
   variants (w157/w132) are the real GPU draws; `CubeRenderTarget` id-only
   `fromEquirectangularTexture` returns `false` unless a pipeline was attached with
   `bindRenderer` (w157).
9. **GPU-only addons / external modules** — `libs/` (20 vendored JS files,
   intentionally not ported); `pipelines` (MeshletBatch, createMeshlets,
   draw/resolve passes); `gpgpu` compute kernels (CPU reference only); `lighting`
   GPU entry points (VXGI, LightMapper, …); `transpiler` WGSL/TSL encoders +
   `GLSLDecoder`; `physics` engines via host hooks; `utils` GPU/worker stubs
   (`WorkerPool`, `unwrapUVs` (note: its numeric-key fast path landed in perf round
   17, the public surface is still placeholder-level), `SceneOptimizer`,
   `MeshletGeometryUtils`, `WebGL/WebGPUTextureUtils`, …); `misc`
   GPUComputationRenderer/ProgressiveLightMapGPU; `csm` CSMShadowNode graph;
   `generators` `create*Material` TSL materials.
10. **Host-hook codecs** — DRACO decode / `DRACOExporter.encode`, rhino3dm
    (`.3dm`), Basis/KTX2 transcode, Zstd, EXR PIZ; loader fidelity gaps
    (MaterialX→TSL, LWO3 tree builder, USDComposer features, GLTF decoder extensions,
    FBX NURBS/morph dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom
    mapping); `KTX2Exporter`/`EXRExporter` render-target readback variants.
11. **Performance & memory** — Rounds 1, 2, 4–27 are recorded in
    `bench/RESULTS.md` (Phase A/B/C/D/E status in `docs/PORT_DEBT.md`); remaining
    ideas: Phase C `Mat3`/`Mat4` boxing in `NodeValue` (136 B), update-type strings
    (120 B); Phase D draw descriptor cache, index key string, render-orchestration
    bytes (~1575 allocs / 3.5 MB in fullframe phase 4); Round 26 raster levers
    (instancing 1.17–1.19x, material model 1.5–2.9x, shadows ~2x, resolution ~2x,
    threads 2.35x) — llvmpipe raster is ~89 % of a real CPU frame; earlier per-round
    ideas (EXR Huffman zero-fill, GLTFExporter min-max Vec allocs, BufferGeometryUtils
    key slices, unwrapUVs edge clones, PLY temp Vecs, USDZ interpolation). Memory:
    Phase A f32 storage now matches three.js `Float32Array` (4 B/elem); Phase C
    boxing cut WGSL graph memory ~3×.
12. **Small docs/gaps** — `nodes` barrels (`Nodes.js`, `TSL.js`) and
    `nodes/functions/material/*` are folded/aliased by design; whole-package
    `blood check` / `blood test` is run per-area in scratch copies, not as one
    package; **sweep v6 at `18a47c9` is the latest full sweep and is clean (906
    distinct test files / 5,753 picked / 5,753 passed / 0 failed / 0 refused)**;
    tree now 909 test files / 4,850 blocks; audit reports AUDIT-32..45 were lost
    with the temp dir and exist as summaries (AUDIT-46..61 are in `docs/audits/`,
    60 P1s fixed by w246-a60fix, 61 findings resolved by w256/w258/w259); some
    per-area test counts in older docs reflect sweep-v3/v4/v5 block counts;
    `docs/VPS.md` §4 numbers were refreshed by w226 (Round 27).

## Known issues / open work

Concrete next steps, in rough priority order:

1. **Remaining audit notes** — audit-59 remaining notes (`setupView` `lights.clone()`
   alloc, `spotLightMatrix` quirk, shadow-only write-back, id-0 geometry); audit-60
   remaining P2s (`graphKeyAppend` `.Context` only child+`get_uv_node`,
   `getTransformedUV`/`flipY` for implicit-UV textures, `forceUVContext`); audit-61
   remaining minor P2s (P2-3 `no_cache_depth` also disables cache lookup, P2-4
   unguarded `graphCollectVaryingNodes` recursion, P2-5 plain-clip detection only
   sees `graphBuildVarying`); matcap/context leftovers (`forceUVContext`,
   `replaceDefaultUV` callback, gradientMap context; `getTransformedUV`/`flipY` for
   implicit-UV textures); Phase C remaining ideas (`Mat3`/`Mat4` boxing, update-type
   strings).
2. **Real driver / host glue** — `wgpu_*` JS implementation of `WebGPUDeviceOps`;
   real WebGL2 driver run of the frame path; desktop GL 3.3 fallback + Linux VPS run
   of the native EGL backend; wasm32 build toolchain.
3. **WebGPU traversal leftovers** — close the remaining `WGSLNodeGraph.unsupported`
   items and route descriptor-path materials through the live traversal.
4. **WebGL background/blur edge cases** — `BackgroundBlur` with
   DataTexture/VideoTexture sources and PMREM-texture backgrounds; background
   rotation/blurriness cache interplay.
5. **Node-graph fixes** — `Matrix2` `NodeValue`, `TSLCore`/closure builders,
   `StackNode` broader statement emission, `MaterialX` TSL graph, `utils/Reprojection`
   TSL node graph, `ReprojectedBeautyNode.update_history` full path, `TAAU` depthDelta
   previous-depth fallback, `SpecularHelpers` placeholder T/B.
6. **Shadow pass follow-ups** — multi-material arrays, `onBeforeShadow`/
   `onAfterShadow` hooks, rect-area LTC uniform tables. VSM blur draws and cube
   faces are wired.
7. **Renderer feature gaps** — material arrays/groups, custom sort comparators,
   `Material.onBeforeRender`/`scene.onBeforeRender` hooks, skin/batching GL
   textures (handles default to 0 until host registers them), program variants
   collapsed into full re-selection.
8. **TSL pass gaps** — `RecurrentDenoiseNode` neighbourhood stats/specular skew;
   SMAA lookup textures; `OITPassNode` MRT; `boxBlur`/`hashBlur`/`depthAware*` loop
   graphs; `TemporalReprojectNode` TSL history graph.
9. **Loader fidelity** — MaterialX→TSL node generation, LWO3 tree builder,
   USDComposer features, GLTF decoder extensions, FBX NURBS/morph dict, TDS
   multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping; host-hook
   codec boundaries stay (DRACO/rhino3dm/Basis/Zstd/EXR PIZ).
10. **Performance & memory** — remaining hot spots listed in `bench/RESULTS.md`;
    remaining memory-opt ideas are tracked in `docs/PORT_DEBT.md` (Phase A f32
    storage and Phase C boxing landed; `Mat3`/`Mat4` boxing, update-type strings,
    descriptor cache remain).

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
  and the Blood-only `gl/` FFI service (`Gl.blood` + `gl_stub.c`) + native headless
  EGL/llvmpipe backend (`GlEgl.blood`, `gl_backend.c`, `gl_egl_*.c/.inc/.h`).
- `src/nodes/` — TSL node system (see `src/nodes/NODES_CORE.md`).
- `src/examples/jsm/` — addons (35 subdirs: controls, loaders, exporters,
  postprocessing, tsl, inspector, …; plus root `Addons.blood`); `src/examples/demo/`
  — `SceneDemo` smoke test; `src/web/WebDemo.blood` — wasm entry.
- `web/` — `gl_glue.js`, `demo.html`, `build.sh` (Wasm host glue).
- `bench/` — release-mode micro-benchmarks (`workspace.blood` member `three_bench`),
  results in `bench/RESULTS.md`.
- `tools/coverage.sh` — regenerates `docs/COVERAGE.md` (`THREE_DIR=/path/to/three`);
  `tools/render_vps.sh` — VPS batch rendering (sharding + ffmpeg); `tools/gen_gl_egl_backend.py`
  — generates the EGL/llvmpipe wrapper layer.
- `CONVENTIONS.md`, `docs/` (`PORTING.md`, `COVERAGE.md`, `PORT_DEBT.md`, `VPS.md`, `audits/`, `renderer-webgl.md`,
  `renderer-webgl-glue-notes.md`, `renderer-webgpu.md`), `package.blood`,
  `workspace.blood`, `blood-lint.json`.
