# Porting guide and per-module status

Companion to [../README.md](../README.md) and [../CONVENTIONS.md](../CONVENTIONS.md).
This file records, per module, how much of three.js **r189dev** is ported, how many
tests exist, the notable deviations, which files are surface-only stubs, and what the
independent audits found.

All numbers below are a **snapshot** taken **2026-12-26, HEAD `18a47c9`** (docs
refresh round 8; tree includes Phase A/B/C/D/E from `PORT_DEBT.md`, perf rounds 18–27
and waves w173–w260; code/test waves since round 7 are w256-testwgslctx (WGSL
context/varying tests, webgpu/nodes 99), w258-pmremfix (renderer-owned texture copies
carry `pmremVersion`, `Pmrem` 17/17), w259-vclipfix (vertex varying auto-flow dedupe)
and w260-verify6 (full sweep v6 at `18a47c9`: **clean, 0 failed / 0 refused**); the
latest verified full sweep is **sweep v6 at `18a47c9`** — **FINAL: sweep v6 clean
(0 failures, 0 refused)**, 906 distinct test files / 5,753 picked / 5,753 passed;
audits 46–61 are in `docs/audits/` (AUDIT-58 P2s fixed by w243/w247, AUDIT-59 fixed
by w248-a59fix, AUDIT-60 P1s fixed by w246-a60fix, AUDIT-61 = PASS core with
findings resolved by w256/w258/w259 and remaining minor P2 notes); re-run the
commands at the bottom of this file). Test counts are both `*_tests.blood` files and `test "..." { }` blocks;
per-area counts are recomputed from the tree at HEAD, not from sweep v6.

## Summary

| Dir | three.js `.js` | Blood source | Test files | Test blocks | Blood source lines | Status |
|---|---:|---:|---:|---:|---:|---|
| `src/*.blood` (top level) | 8 | 8 | 2 | 13 | 1,029 | ported |
| `src/math` (+ `interpolants`) | 29 (24 top + 5 interpolants) | 24 | 24 | 250 | 7,135 | ported (interpolants merged) |
| `src/core` | 18 | 18 | 14 | 124 | 4,552 | ported (Phase A f32 `BufferAttribute`/`InterleavedBuffer`) |
| `src/objects` | 14 | 14 | 14 | 103 | 4,118 | ported (Phase A f32 instance/sprite/line/batch attributes) |
| `src/cameras` | 6 | 6 | 6 | 36 | 847 | ported |
| `src/scenes` | 3 | 3 | 3 | 14 | 227 | ported |
| `src/lights` (+ `webgpu/`) | 14 (12 top + 2 webgpu) | 14 (12 + 2 webgpu) | 11 | 35 | 1,053 | ported (webgpu lights have node counterparts in `src/nodes`) |
| `src/geometries` | 22 | 22 | 23 | 96 | 3,506 | ported (16 generators write F32 storage since Phase A; `GeometryF32Contract_tests` 6 blocks) |
| `src/materials` (+ `nodes/`, `nodes/manager/`) | 39 (19 top + 20 nodes) | 39 (19 + 20) | 39 | 116 | 5,077 | ported (all NodeMaterials + `Materials.blood` barrel + `NodeMaterialInstance`/`NodeMaterialObserver`; materials 116/116 in sweep v6) |
| `src/textures` | 17 | 17 | 18 | 77 | 1,438 | ported (DOM-backed types are placeholders; `Texture.duplicate()` + 15 subtypes since w226, `TextureDuplicate_tests` 17 + `TextureDuplicateUpload_tests` 4) |
| `src/animation` (+ `tracks`) | 14 (8 top + 6 tracks) | 14 | 8 | 86 | 5,241 | ported |
| `src/audio` | 5 | 5 | 5 | 24 | 921 | stubbed (host model) |
| `src/helpers` | 13 | 13 | 14 | 72 | 1,736 | ported (no GL; F32 attributes since w199, `HelperF32Contract_tests` 7 blocks) |
| `src/loaders` (+ `nodes/`) | 19 (16 top + 3 nodes) | 20 (17 top incl. `JsonValue` + 3 nodes) | 18 | 52 | 4,340 | ported (top-level + `NodeLoader`/`NodeMaterialLoader`/`NodeObjectLoader`; loaders emit F32 float attributes since Phase A) |
| `src/extras` | 27 | 26 | 26 | 132 | 6,049 | partial (`PMREMGenerator` GPU pipeline + `fromSceneGpu` w111/w115 + `*With` renderer/pipeline variants w157; `BackgroundBlurGenerator` GPU path w115; `CubeMapGenerator` pure API + recorded render plan, real GPU draw via `fromTextureGpu` w132 and `fromTextureWith`/`renderWith`/`compile*With` w157; `lib/earcut.js` folded) |
| `src/renderers` (top) | 5 | 6 | 11 | 158 | 10,397 | partial (facade + targets + `WebGLRendererPipeline`; audit-33/35/36 fixes landed, PMREM/equirect/blur/dfgLUT/colour space w110–w117; w134/w140 quad-pass API; w136 testbugfix; w142 ppfix + `compile` targetScene lights `304a3d6`; audit-43 P0s fixed by w148/w153; audit-44 quad GLSL fixes w156; audit-45 `ConditionalNode` statements + Denoise accumulations + resolve 434→297 KB w167; w163 perf round 14; `ShaderValidity_tests` w150; perf rounds 20/23B/23C (w176/w197/w213); audit-47 duplicate-id fix since; **audit-57 P1s/P2 fixed by w230-a57fix** (`copyMaterialInto` restores scratch version; 2 new pipeline tests)) |
| `src/renderers/gl` | — | 2 + C backend (`gl_stub.c`, `gl_backend.c`, `gl_egl_*`) | 3 | 25 | 354 | Blood-only FFI contract (173 `gl_*` ops) + `GlEgl` native-backend service; `Gl_tests` 2, `GlEgl_tests` 6, `GlEglBackend_tests` 17 (real EGL) |
| `src/renderers/shaders` | 132 | 5 | 5 | 21 | 8,038 | ported (bundled) |
| `src/renderers/webgl` | 30 | 30 | 29 | 294 | 15,714 | partial (GL via `three.gl.Gl`; audit-9 + audit-33 + audit-36 fixes landed; w136 texture source fingerprint / `initTexture` / recursive struct uniforms; w163 perf round 14: texture upload ~9×, `WebGLUniforms.upload` 2.4× allocs −95%; w197 perf 23B + w213 perf 23C; audit-47 fixes; **w230-a57fix** (`WebGLLights.setup` truncates per-type state arrays before push; `WebGLUniforms` fixed-input array/mat2/matrix-array uploads; fullframe allocs 1196→961 / 4124→1797); **w238-geodispose** (`WebGLAttributes.removeByPrefix` + `invalidateGeometryMemo`, GL buffer leak fixed); w239/w240 tests; **w248-a59fix** (audit-59: `copyMaterialInto`/`copyMaterial` `c.version = m.version`, `setupView` sorts lights, `V1fArray` 1-element `F64Vec`, guarded `destroyGeometryById` memory decrement); w254-testa59 (+7 audit-59 regression blocks → 294); w258-pmremfix (renderer-owned texture copies carry `pmremVersion`; `Pmrem` 17/17); webgl **294/294** in sweep v6) |
| `src/renderers/common` | 72 (incl. 9 nodes + 3 extras) | 73 (incl. 9 nodes + 3 extras) | 52 | 183 | 13,058 | partial (`Renderer.init`/`render` → `pipelineRender`; animation loop + host rAF bridge; default project hook wired; end-to-end WebGPU frame via `WebGPUFrame`; w132 `getMaxAnisotropy`/`coordinateSystem`/`CubeRenderTarget` GPU conversion; w134 `QuadMesh.renderNodeMaterial`/`Bindings.update*`; w157 `QuadMesh.render` real + `renderCommon`, `CubeRenderTarget.bindRenderer`; `ClippingContext_tests` 13 blocks; perf rounds 21/23C on RenderList/RendererPipeline; 170 blocks executed) |
| `src/renderers/webgl-fallback` | 12 | 13 | 6 | 46 | 6,138 | partial (`WebGLBackend.draw` wired; backend + buffer renderer + GLSLNodeBuilder + utils) |
| `src/renderers/webgpu` | 39 | 42 (+3 Blood-only) | 39 | 272 | 14,955 | partial (pure parts + hook-driven backend lifecycle + stateful `WGSLNodeBuilder` codegen + mock device + end-to-end frame w109 + live `WGSLNodeGraph` traversal rounds 1–3 w112/w116/w120; w151 DFG_LUT stable id + distinct WGSL texture names; w147 `WebGPURenderer` API surface landed; w194 statement emission; w209 NodeKind boxing; w227 VarNode identity token; **w237-wgsluv** (`graphBuildTexture` consults `context.get_uv_node`, usage/key `.Context` arm, context-sensitive texture cache gate, top-level context id/usage); w241 WGSL matcap/context tests (+6); w246-a60fix (audit-60 P1s: context cache gate ancestors, matcap vertex-root varyings); w256-testwgslctx (+7 blocks: context/varying tests); w259-vclipfix (vertex varying auto-flow dedupe); JS `wgpu_*` glue host-side; **272** blocks, nodes **99**) |
| `src/renderers/webxr` | 3 | 3 | 1 | 10 | 1,023 | stubbed/partial (state only) |
| `src/nodes` | 225 | 226 | 159 | 555 | 26,744 | partial/ported (real shadow/light graphs, Denoise/TemporalReproject full, PMREMNode cubeTexture + DynamicLightsNode setLights w120, AssignNode split-assign + ColorSpaceNode gamut/transfer w132; w159 discarded-assign fixes in 17 nodes; w167 `ConditionalNode` statement branches; w169 9 TSL bug fixes (`curlNoise`, `Discard`, `TAAUtils`, POM, HHW, `VolumetricLightingModel`, `StackNode` statement `Operator`/`Math`); w194 assignment-as-expression eliminated + lighting-model stack semantics; w209 `Node` 768→360 B / `NodeKind` 488→80 B boxing; w227 unnamed `VarNode` token; **w231-matcapuv** (`NodeContext.get_uv_node`/`with_get_uv`, `MeshMatcapNodeMaterial.setup_variants` wraps `materialReference('matcap','texture')` in `ContextNode(get_uv_node=matcapUV)` like three.js, `TextureNode` uv fallback explicit uvNode > `context.get_uv_node` > `uv(channel)`, `TextureNode_tests` 9/9); **w243-a58fix** (audit-58 P2: `MaterialReferenceNode` explicit-material texture fallback, wrapper `get_node_type` setup type); perf rounds 6/19; see `NODES_CORE.md`; 555 blocks) |
| `src/examples/jsm` (35 subdirs + `Addons.blood`) | 489 across 36 subdirs + `Addons.js` | 478 (469 mirrored + 9 helper) | 378 | 2,048 | 166,661 | partial (see below; all 35 families 100% of tests passing in sweep v6; w176/w198/w200/w202/w210/w211/w226 F32 + duplicate tests since; w252 `CityGeneratorF32Contract_tests` 10 blocks; w249/w251 f32 fixes; perf rounds 13/15/17) |
| `src/examples/demo` (Blood-only) | — | 1 | 1 | 8 | 213 | smoke test |
| `src/web` (Blood-only) | — | 1 | 0 | 0 | 90 | wasm entry `WebDemo.blood` (`@export("three_webgl_demo")`) |

Repo totals at snapshot (HEAD `18a47c9`): **1,123** source files + **909** test files =
**2,032** `.blood` files, **440,994 lines** (**310,654** source + **130,340** tests),
**4,850** test blocks, 0 empty files. (At `7d97eed`: 2,032 files / 440,558 lines
(310,639 + 129,919) / 4,843 blocks; at `4e72a93`: 2,031 files / 438,718 lines
(310,456 + 128,262) / 4,817 blocks; at `545372a`: 437,513 lines / 4,803 blocks.
The +436 lines / +7 blocks since `7d97eed` are w256's WGSL context/varying tests
(webgpu/nodes 92 → **99**, +9 new blocks, 3 stale updated) plus w258's `Pmrem`
test expectation updates; the +2,276 lines / +33 blocks since `4e72a93` also
include `WGSLNodeGraph_tests` 34 → 40 blocks (w241), `NodeMaterials_tests` 21 → 22
and `MaterialReferenceNode_tests` 6 → 8 (w243), w254's audit-59 regression tests
(+7 blocks, webgl 290 → **294**), w246's audit-60 P1 fix (+100 source lines in
`NodeBuilder`/`WGSLNodeGraph`), and the new w252 `CityGeneratorF32Contract_tests.blood`
(10 blocks, 744 lines; generators 36 → 46 blocks, 7 → 8 files).) Reference: three.js `src` = 766 `.js` files / 191,157
lines; `examples/jsm` = 489 `.js` files / 234,868 lines. (The
`src/renderers/gl/Gl.blood`, `src/renderers/gl/GlEgl.blood`,
`src/examples/demo/SceneDemo.blood`, `src/web/WebDemo.blood` and the three Blood-only
WebGPU helpers `src/renderers/webgpu/WebGPUFrame.blood`, `WebGPUMockDevice.blood`,
`nodes/WGSLNodeGraph.blood` have no three.js counterpart; coverage counts
**1,119** Blood files in mirrored dirs. The C backend files `gl_backend.c`,
`gl_egl_*.c/.inc/.h` are not `.blood` sources.)

`src/renderers` recursive total: 174 source files, 146 test files, **1,009** blocks,
**69,677** lines (vs 293 `.js` / 72,808 lines in three.js `src/renderers`).

Coverage (`THREE_DIR=…/three sh tools/coverage.sh`; three.js set unchanged since the
`70c5de0` run, regenerated at `545372a`, set unchanged at `18a47c9`): `TOTAL 1255 three / 1119 blood / 1092 matched / 163 missing` — see
[COVERAGE.md](COVERAGE.md). Missing: `src/` **143** = 127 bundled shader files
(109 `ShaderChunk`, 18 `ShaderLib`) + 16 folded/renamed files (5
`math/interpolants`, 2 `nodes` barrels `Nodes.js`/`TSL.js`, 6
`nodes/functions/material/*`, `procedural/Checker.js` → `CheckerNode.blood`,
`shapes/Shapes.js` → `ShapesNode.blood`, `extras/lib/earcut.js` →
`Earcut.blood`); `examples/jsm/` **20** = only `libs/*`. Every non-bundled,
non-alias file is matched: `src/` 623/766 (100% excluding the above),
`examples/jsm/` **469/469 (100% excluding `libs/`)**.

## Phases A–E (`PORT_DEBT.md`) + perf rounds 18–27 — status at `545372a`

The full per-phase notes live in [PORT_DEBT.md](PORT_DEBT.md); the short version:

- **Phase A — f32 attribute storage: DONE** (w189 storage/readers, w192/w198 generators,
  w199 helpers + `InterleavedBuffer` + `unwrapUVs`, w200 loaders, w204 bench fix,
  w210/w211 AUDIT-54 remainder). `AttributeArray.F32(Vec<f32>)` is the default for
  core attributes (`BufferAttribute.from_f64`, `Float32BufferAttribute.new*`), all 16
  geometry generators, `src/helpers/*`, `InterleavedBuffer` (native f32 `Vec<f32>` +
  `new_f32`; `InstancedInterleavedBuffer`, `LineSegments2`), objects (`InstancedMesh`,
  `Sprite`, `Line`/`LineSegments`, `BatchedMesh`, `QuadMesh`, `Storage*BufferAttribute`),
  loaders (OBJ, PLY, STL, VTK, GLTF, Collada, LDraw, FBX, 3MF, …), addon geometries and
  `GaussianSplatUtils`; upload/hash paths (`WebGLAttributes`, `WebGLAttributeUtils`,
  `WebGPUFrame.attributeFloatBytes`) emit native f32 bytes with no per-element
  conversion. `F64` stays for explicit double attributes (PLY `double`, DRACO
  normalized-int types, USDComposer `skinIndex`, `computeMorphedAttributes`); non-float
  interleaved kinds widen to f32 storage (documented). `bgu_tag_compat` (w211) is
  strict like three.js: mixed F32/F64 `mergeAttributes`/`mergeGeometries`/
  `interleaveAttributes` return `None`; `BufferGeometryLoader` JSON typed-array kinds
  and `GLTFExporter` morph/instancing attribute kinds match three.js. Memory: 8 → 4 B
  per float element (BoxGeometry 1×1×1 288 B vs 576 B; SphereGeometry 32×16 69.8 KB vs
  139.6 KB); loaders_bench OBJ bytes/op 967,150 → 902,374 (−6.7 %). Float-valued bench
  checksums moved in the last digits from f32 rounding (see `bench/RESULTS.md` "Phase A
  f32 storage — bench checksum notes"); integer/count rows unchanged. Contract tests:
  `GeometryF32Contract_tests` (6), `HelperF32Contract_tests` (7),
  `AddonGeometryF32Contract_tests` (3).
- **Phase B — native headless GL backend: DONE** (`gl_backend.c` + generated
  `gl_egl_*.c/.inc/.h`, `tools/gen_gl_egl_backend.py`, `GlEgl.blood`). dlopen EGL
  surfaceless + GLES3/GL3.3 on Mesa llvmpipe, FBO render, `glReadPixels`, PPM output,
  recording-stub fallback when EGL is absent (`gl_rec_reset` always forces the stub).
  GLES3 fixes: DSA `glCreate*` → `glGen*`/`glDelete*`, GLES3 wrapper layer
  (`clearDepthf`, `getBufferSubData` via map, `clipControlEXT`, multisample FBO,
  `getQueryParameter`). Verified end-to-end on macOS + Homebrew Mesa 26.3.3 (llvmpipe
  GLES 3.2, LLVM 23.1.8): `GlEgl_tests` 6/6 + `GlEglBackend_tests` 17/17 real EGL.
  VPS runner `tools/render_vps.sh` + Ubuntu runbook [VPS.md](VPS.md). Real CPU frame
  measurements Rounds 23–27 (see Phase D/E below). Still untested: an actual Linux VPS
  run and the desktop GL 3.3 fallback path.
- **Phase C — NodeKind boxing + WGSL statement emission: DONE-ish** (w194, w209,
  w227). w209: `Node` 768 → 360 B, `NodeKind` 488 → 80 B (large variants boxed);
  WGSL standard graph bytes 116.7 → 63.2 MB, physical 147.8 → 69.1 MB, physical-all
  302.3 → 154.5 MB (allocs 134,348 → 124,275 / 149,781 → 139,661 / 341,923 → 284,530;
  basic bytes 377,248 → 313,272). w227: per-construction
  `std.sync.next_unique_id()` token in `NodeKind.Var` for unnamed `VarNode` identity
  (audit-56 P1; `var_ids` keyed by token, structural hash removed). w194 (audit-51):
  assignment-as-expression eliminated (98 inline assignments → statements; WGSL
  statement emission), lighting-model stack semantics, physical-all WGSL 169 KB →
  ~51 KB class; sheen/variance fixes in w209. Remaining ideas: `Mat3`/`Mat4` boxing
  inside `NodeValue`, update-type strings.
- **Phase D — numeric keys/enums on hot paths: DONE-ish** (Round 23B w197 +
  Round 23C w213 + Round 20 w176). `WebGLBindingStates` numeric state store,
  `attributeFingerprint` memo, cached uniform node indices, `propsViewInto` (w190);
  light-uniform payload cache + view setters, shadow-pass views/no clones,
  boundingSphere memo, texture replay without copies, `findObjectByIdView` (w197);
  setProgram stack/cold-path split, allocation-free matrix uniforms, renderObjects
  scratch reuse (w176); renderPipeline/renderScene in-place lists, scratch material,
  views (w213). `fullframe_bench` (stub, 1200 meshes) allocs/frame 42,029 → 1,196
  (off) / 96,366 → 4,124 (on); bytes/frame 30.3 → 1.25 MB / 107.9 → 2.06 MB.
  `render_bench`: `renderObjects` 100 items 133 → 55 µs; `projectObject+sort` 1000
  meshes 272 → 94 µs (faster than three.js 157.6 µs); checksums unchanged (100 / 1000
  / 600 / 100). Remaining ideas (low whole-frame payoff): draw descriptor cache,
  index key string, remaining render-orchestration bytes.
- **Phase E — threading + server rendering: DONE** (process-level frame sharding, not
  Blood threads). Round 24: `bench/render_orbit_bench.blood` (`bench/run.sh
  renderorbit`) + `tools/render_vps.sh` + [VPS.md](VPS.md); shards byte-identical to a
  sequential run. Round 25 (after 23B): 300 meshes 256x256 4.97 / 7.21 ms (off/on),
  640x360 6.27 / 9.37 ms (was 5.17/11.28, 6.27/14.04); stub front-end 0.55/0.80/0.66/
  1.01 ms = **11 % of the frame**, llvmpipe raster 89 %; `LP_NUM_THREADS` 1→8 =
  1.8–2.2x; RSS 238 MB. Round 26 raster levers: instancing **1.17–1.19x**, material
  model **1.5–2.9x** (Basic 1.0x / Lambert 1.3x / Standard 1.7x / Physical 2.0x off;
  1.0 / 2.1 / 2.9 / 2.7x on), shadows **~2x**, resolution **~2x** (256x256 → 1280x720),
  threads **2.35x** (1 → 8); merged static geometry was a net loss because of a
  per-unique-geometry copy in the front-end, fixed afterwards — merged front-end is
  now **0.044 ms** (was 2.0 ms), making merge competitive (~1.3x baseline off).
  Round 27 (`Texture.duplicate()`, w226): real-map re-measure, cpuframe checksums
  22809252 / 22633316 / 71072807 / 70669021, raster stays ~85–90 % of the frame.
  Blood threads were evaluated (Round 23) and are not worth it for the front-end;
  process-level frame sharding is the shipped form.
- **Phase F — compiler runtime flags: done** (`--lto=thin` ~10 % free on
  renderObjects / full frame; `--lto=full` 0.80–0.86x on projectObject/renderObjects
  but slow link; PGO not worth it with a bench-only profile).
- **Current WGSL checksums** (`bench_webgpu`, re-measured at `545372a`; full history
  table in `bench/RESULTS.md` Round 27 addendum): basic **2302142040**, standard
  **2190910860**, physical **1461277740**, physical-all **730560930**, cached frame
  **1020**. Allocs/bytes: basic 784 / 313,272; standard 124,275 / 63.2 MB; physical
  139,661 / 69.1 MB; physical-all 284,530 / 154.5 MB.
- **Tests** — verified **sweep v6** at `18a47c9` (w260, [VERIFICATION.md](VERIFICATION.md)):
  **FINAL: sweep v6 clean (0 failures, 0 refused)** — 1,051 row-files / 906 distinct
  test files, 5,753 picked / 5,059 executed / 5,753 passed / 0 failed / 0 refused /
  0 skipped (694 cached); all 23 EGL tests fresh pass on real Mesa EGL. Delta vs
  sweep v5 (`f034115`, 5,689 picked / 5,686 passed / 3 failed): +64 picked, +67
  passed, −3 failed; changed areas: materials 115→**116**, materials/nodes 77→**78**,
  renderers 989→**1,009** (webgl 290→**294**, webgpu 259→**272**, webgpu/nodes
  86→**99**), nodes 553→**555**, environments 7+1 failed→**8**, generators 36
  (2 failed)→**46**. The 3 sweep-v5 failures were fixed by w249-cityfix /
  w251-testroom; the 2 stale `Pmrem` tests by **w258-pmremfix** (`Pmrem` 17/17);
  w246-a60fix fixed the audit-60 P1s; w254-testa59 added the audit-59 regression
  tests (+7 blocks); w256-testwgslctx added the WGSL context/varying tests
  (webgpu/nodes 99); w259-vclipfix deduped vertex varying auto-flow. Tree now has
  909 test files / 4,850 blocks; per-area blocks: renderers recursive 1,009, nodes
  555, materials 116, materials/nodes 78, webgpu 272, webgpu/nodes 99, webgl 294,
  common 183, textures 77, tsl 480, postprocessing 105, generators 46.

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
  (`LightsNode.blood:535`), MaterialX CPU-only, `TSLCore` partial, no `Matrix2`
  `NodeValue` variant. (`ShadowNode`/`ShadowFilterNode` were real graphs by w95 —
  see AUDIT-35 below.)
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
  light uniform upload, shadow GPU pass restore, and clear/viewport paths; later
  re-verified with throw-away probes by AUDIT-35 (FramePath 4/4, Pipeline 27/27,
  AUDIT33 11/11) — see below.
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
  not ported); tsl now has 73 test files / 401 blocks. The 5 check failures were
  addressed by `fix-check-errors-4`; the `SSGINode.blood` syntax error was fixed
  before the w99 sweep (w95/w102 later rebuilt Godrays/Bloom/DOF/Lensflare/Denoise
  graphs).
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
- **AUDIT-28 / AUDIT-29 / AUDIT-30 / AUDIT-31**: ran during the earlier waves
  (their ledgers are in the session scratch dir; findings folded into the wave
  follow-ups, e.g. check-fixes, tests, TSL display passes).
- **AUDIT-32** (`31a5e94`): read-only audit of the ShaderMaterial / VSM / background /
  output frame path in `WebGLRendererPipeline.blood` and `webgl/*`; the one real fix in
  that commit (`textures` mirror in `syncFromPipeline`) was correct.
- **AUDIT-33** (WebGL renderer layer, `e8fca35`): found literal `${...}` shader
  placeholders, program cache key collapsing variants, constant attribute/VAO/RT cache
  keys, wrong/extra draw calls, raw texture ids bound instead of `WebGLTextures`
  upload, InstancedMesh never uploading `instanceMatrix`/divisors, light struct-array
  uniform ids, facade/pipeline `shadowMap.*` split, and colour-space output fidelity.
  **Fixed by w92 (`57aa3cc`)** — see the WebGL renderer status in
  [renderer-webgl.md](renderer-webgl.md) and the audit-35 verification below.
- **AUDIT-34** (nodes / TSL fidelity, read-only): found P0 gaps in `ProjectorLightNode`,
  `RectAreaLightNode`, `GodraysNode`, `BloomNode`, `DepthOfFieldNode`, `LensflareNode`,
  `DynamicLightsNode`, `PMREMNode`, and P1 gaps in `PointShadowNode`, `ClippingNode`,
  `RangeNode`, `MeshPhysical` anisotropy, `UVUtils.replaceDefaultUV`, `SpotLightNode`
  light-map branch, several TSL display pass loops, `DenoiseNode`, `RecurrentDenoiseNode`,
  `TemporalReprojectNode`, `GTAONode`, `SSGI`/`SSR` blur helpers, SMAA lookup textures,
  `OutlineNode`, `AnaglyphPassNode`, `OITPassNode`. **Addressed by w95 (`6d66c99`), w98
  (`1c8ea77`) and w102** (Denoise/TemporalReproject/ReprojectedBeauty graphs); audit-35
  independently spot-checked 11 units and found IESSpotLight/ProjectorLight/
  RectAreaLight/PointShadow/Hash/Range/UVUtils/anisotropy/LightsNode routing matching
  (minor gaps noted below), `update_light_shadow` fixed. Still open from audit-34/35:
  `DynamicLightsNode` batching (inverted `_builtinLights`, `dataNode.setLights` never
  called), `ClippingNode` (reads non-existent `NodeBuilder` fields → 3 test refusals),
  `PMREMNode` (`setup` wraps the PMREM handle in a 2D `texture()` instead of
  `cubeTexture()`, placeholder uv), `LightsNode` `.RectArea` hard-codes
  `float32_filterable = false`, `RecurrentDenoiseNode` neighbourhood stats / specular
  T/B skew, `TemporalReprojectNode` hit-point branch, `GTAONode` full `setup`, SMAA
  lookup textures, `OITPassNode` MRT, `StackNode`/closure builders.
- **AUDIT-35** (independent verification of w92 / w95 / w98 / VERIFICATION.md, HEAD
  `6c146cb`): measured `src/renderers` **703 picked / 702 passed / 1 failed**, `src/nodes`
  **511 picked / 507 passed / 1 failed / 3 refused**, `materials/nodes` 77/77,
  `core` 108/108; verified single draw path, per-geometry VAOs, key interpolation,
  InstancedMesh pipeline upload/divisors/draw, `shadowMap`/`premultipliedAlpha` sync.
  Open renderer findings (P0/P1): material sampler uniforms never reach
  `replayTextureUnits` (bind texture 0), `registerMesh` doesn't derive `MaterialParams`
  maps, `scene.environment` PMREM/intensity/kind, colour space A33-8, BatchedMesh
  multiDraw, morph texture stub, hard-coded precision/empty `ExtensionInfo`, no
  `registerInstancedMesh`. **Fixed by w105 (`a35fix`) + w110 (`rendergaps`)**: sampler
  uniforms resolve through `TextureRef`, `registerMeshStandard` /
  `registerMeshWithParams` derive maps+PBR, `scene.environment` / `material.envMap`
  go through PMREM (w111/w115), unlit colour space (A33-8), id-0 geometry registry,
  facade mirrors, `setAnimationLoopHost`, BatchedMesh `_gl_DrawID`, morph texture
  upload, precision/`ExtensionInfo`, `registerInstancedMesh*` helpers. See
  [VERIFICATION.md](VERIFICATION.md) "Post-sweep updates".
- **AUDIT-36** (renderer follow-ups, fixed by w113): `TemporalReprojectNode`
  confidence/specular/4-tap history, `Animation` host rAF bridge,
  `WebGPURenderer` API, `dfgLUT` binding, `_setClear` colour space, `gl_stub`
  uniform recording.
- **AUDIT-37** (independent verification of w111-pmrem / w115-pmrem2 / w112-webgpunodes /
  w113-a36fix): PMREM generation, equirect background, live WGSL traversal and the
  a36fix items verified; findings on PMREM uniform binding, WGSL traversal coverage
  and temporal reprojection were folded into w117/w120/w121/w122 (`a37fix`).
- **AUDIT-38** (w116-wgslgraph2 / w119-docs2 / w117-bgequirect verification): P1s —
  unfilterable texture paths referenced undeclared `tsl_coord_*` helpers
  (`wrapFunctions` never emitted), `SetNode` ignored which components are set, equirect→cube
  pass only filled the central 50%×50% of each face, WebGPU texture format ignored
  `colorSpace`; P2s — single-face/mip/layer upload, cube RT `depthBuffer = false`,
  equirect cache invalidation superset, docs staleness. **Fixed by w120 (WGSL round 3)
  and w122 (`a38fix`)**; the equirect full-face fix was itself corrected in w122/w123
  after AUDIT-39 P1-1.
- **AUDIT-39** (w118-loaders4 / w122-a38fix / w121-a37fix verification): P1s — w122
  equirect→cube "full-face" fix left 4 of 6 cube faces degenerate (identity
  projection); TIFF predictor 3 de-interleaved byte planes wrongly (byte-swapped
  floats); VTK XML `<AppendedData encoding="base64">` offsets applied to decoded bytes;
  P2s — UltraHDR gain-map resample, MaterialXLoader archive handle, LDrawLoader
  `getMaterial`, VRML TimeSensor extension, docs drift. **Fixed** (per-face 90°
  `CubeCamera` projection/view, TIFF/VTK/UltraHDR/MaterialX/LDraw fixes; renderer-webgl
  "equirect cube pass" tests).
- **AUDIT-40** (w123-perf7 / w125-perf8 / w124-tspasses verification): **P0** —
  OBJLoader face/line/point geometry used element indices as float offsets; **P1** —
  w125 regression `s 0`/`s off` no longer disabled smoothing, OBJ `l` lines emitted an
  extra leading vertex / dropped segments, `TemporalReprojectNode` pass-plan texture ids
  all 0 and `normalToPrevious` self-copy (vacuous tests); P2s — PLY property priority,
  TIFF truncated-strip pixel, Denoise plan gaps, weak tests, docs. **Fixed by w131
  (OBJ P0/s/l) and the TemporalReproject unique-id change (w124 follow-up)**; OBJ tests
  strengthened.
- **AUDIT-41** (hardcoded values / stubs / placeholder no-ops sweep, HEAD `61e46f7`):
  1,123 non-test files scanned, all 109 `ShaderChunk` constants byte-identical to
  three.js; 128 files with explicit stub notes, 71 empty-body `pub fn` (40 abstract
  `Backend` methods + 31 hooks), 10 `Supported()` flags in jsm/utils; **0 P0, 7 P1,
  20 P2**. P1s: (1) `ColorSpaceNode.color_space_equals_gamut` always true / transfer
  only sRGB; (2) `AssignNode.assign_needs_split_assign` hardcoded false and never
  called; (3) `Renderer.getMaxAnisotropy()` returned 1.0; (4) `Renderer.coordinateSystem()`
  returned 0; (5) `CubeMapGenerator.fromTexture`/`render`/`compile*` placeholder no-ops;
  (6) `CubeRenderTarget.fromEquirectangularTexture` returns false / `clear` records flags;
  (7) `QuadMesh.render(renderer)` no-op stub. **Items 1–4 fixed by w132 `a41fix`**
  (gamut via `three.math.equalsGamut`, `assign_target_needs_split_assign`, capabilities
  anisotropy, real coordinate system). **Items 5–7 remain as documented pure-API /
  recording surfaces**: `CubeMapGenerator` keeps the pure API and records the render
  plan while `fromTextureGpu` is the real GPU draw (used by PMREM/BackgroundBlur);
  `CubeRenderTarget.fromEquirectangularTextureGpu` is the real six-face conversion
  (id-only overload returns false; w153 leaves the cube texture mapping at the JS
  default `CubeReflectionMapping` regardless of the source equirect mapping);
  `QuadMesh.renderNodeMaterial` is real while
  `QuadMesh.render(renderer)` only records the renderer id.
- **AUDIT-42** (test-quality / vacuous-assertion audit, 893 test files / 4,276 blocks):
  suite is not mostly vacuous (67% ≥5 asserts); 6 zero-assert blocks, 187 one-assert
  blocks, 13 all-weak multi-assert blocks, 31 silent `?? return` vacuous-pass sites in
  GLTF/FBX tests; damage concentrated in node/TSL "builds a Node" type-string tests,
  no-assert dispose/dispatch tests, self-consistent loader fixtures. **Addressed by**
  the w129/w130/w133/w137/w138/w144 test-hardening waves (independent tests, not
  weakened) and w141 GLTF refusal.
- **AUDIT-43** (w134-quadpass+w140 / w139-vrmlfix / w136-testbugfix / w132-a41fix /
  w130/w137/w138 hardening verification, HEAD `f7e4476`): **P0-1** `buildNodeQuadShader`
  emits `nodeVarN` assignments but never declares `b.vars` (invalid GLSL on a real
  driver); **P0-2** Denoise passes that must be MRT are emitted as single-output
  `gl_FragColor` because the `OutputStruct` is wrapped in a `StackNode`; P1-1
  `renderNodeMaterialQuad` skips textures with id 0; P1-2 synthetic quad material ids
  share the pipeline material tables; P1-3 MRT attachments all use
  `target.texture_options.format`; P1-4 fixed in w140; P2s documented. **Fixed by
  w148 (`b.vars` declarations, Stack-wrapped `OutputStruct` → MRT), w153 (Temporal
  resolve/seed 2-output MRT + full-size accumulate copies, Denoise per-attachment
  formats, MSAA quad-target resolve), w156 (saturate/uv/loop order/gnd order/Denoise
  ids/`tr_uniform` bloat) and w167 (`ConditionalNode` statements, Denoise
  accumulations, resolve 434→297 KB).** Verified OK: w139 VRML tables, w136
  testbugfix, w132 a41fix items, w130/w137/w138 hardening.
- **AUDIT-44** (glslc validation of emitted quad/display shaders, via w150
  `ShaderValidity_tests` + negative controls): P0/P1 — `saturate` not valid GLSL
  (`clamp`), `uv` varying vs `vUv`, duplicated `b.vars` declarations, loop header
  emitted after body, gnd declarations out of order, invalid Denoise tap ids,
  `tr_uniform` creating 1,289 uniforms instead of 20 (stable ids), synthetic id
  alignment. **All fixed by w156 `quadglslfix`**; all display + standard shaders
  compile with glslc 0 errors.
- **AUDIT-45** (glslc pass over all display + standard shaders): shaders compile with
  0 errors; **P0** `ConditionalNode` statement branches (assign/var/stack/loop/nested
  if used as `If()` body) were emitted as `// return` comments; Denoise variance /
  filter / resolve accumulations were not real; P1 `TemporalReproject.resolve` shader
  434 KB (re-expanded neighbour expressions); P1 gnd validity test missing. **Fixed by
  w167 `condfix`** (statement branches emitted as real statements, real
  accumulations, named `trNeighbor`/`trNeighborC` vars → 297 KB, gnd validity test;
  ConditionalNode 5/5, Denoise 17/17, Temporal 17/17, ShaderValidity 9/9, QuadPass
  24/24).
- **AUDIT-46 … AUDIT-60** — reports are in [audits/](audits/) (AUDIT-46.md …
  AUDIT-60.md); AUDIT-58's 5 P2s were fixed by w243-a58fix/w247, AUDIT-59 by
  w248-a59fix, and AUDIT-60's 2 P1s by w246-a60fix. Their findings were fixed
  in the perf/Phase A/B/C waves above and the w173–w254 waves (audit-57's two P1s
  were fixed by w230-a57fix), in short:
  - **AUDIT-46** (verification of w166–w169 + w171 docs): P1 regression in w169
    TAAUtils `sampleCurrentDepth` (closest/farthest position texels never update) plus
    w167/w169 findings — fixed in the w179/w185 follow-up waves.
  - **AUDIT-47** (w160-perf12 + w170-perf18, fixed by w182-a47render): P1 unstable
    `WebGLRenderLists.sortDefault`, P1 `WebGLBindingStates` fast-path ignoring
    `currentKey == ""` after release, `mergeVertices` index type from sourceCount,
    GLTFExporter min/max `[f64; 16]`, GLTFLoader spot-missing drops remaining lights,
    `renderObjects` prefix-sum O(items×nodes), duplicate-id `indexObjectPaths`
    last-vs-first (P2).
  - **AUDIT-48** (Round 19/21): WGSL byte-identity verified; P2-5 two iridescence
    models in one shader collide on fixed preamble variable names (documented gap).
  - **AUDIT-49** (w175/w178/w179/w181): P1 TAAU `_jitterOffset`/`_cameraNearFar` node
    id 0 (per-use uniforms, frozen values) and P1 `swap_targets` not rebinding
    `_historyTextureNode` — fixed by w185 (stable `taau_uniform` ids, history rebind,
    `sync_resolve`).
  - **AUDIT-50** (Round 21 w180): all 3 P2s fixed by w188-a50fix (`key_cache`
    fingerprint poison + duplicate-id graphs emit both expressions again,
    `defaultGetRenderObject` first match, RESULTS tables corrected).
  - **AUDIT-51** (w182/w184/w185/w187/w188): smoothstep arg-order, TAAU uniforms,
    history rebind, resolve GLSL, iridescence statements, MeshNormalNodeMaterial
    verified; **P1** assignment-in-expression (98 inline assignments in physical-all
    WGSL) → fixed by **w194** (statement emission); P2s: `type_cache` guarded,
    `key_cache` fingerprint depth-1 residual collision and duplicate-id `Const`
    nodes emitting zero documented, OutlineNode `.x()` latent (valid only while
    `_depthTextureUniform` has no value), preamble seeding build-order dependent,
    `had_model` always true (dead else).
  - **AUDIT-52** (Phase A f32, w189/w192): PASS with P2 gaps folded into w199/w200/
    w210/w211.
  - **AUDIT-53 / AUDIT-54** (Phase A loader F32 w200, VPS runner w201, remainder
    w199/w202/w205): PASS; P2s → w210 (LineSegmentsGeometry template/mirror F32) and
    w211 (strict `bgu_tag_compat`, `BufferGeometryLoader` kinds, `unwrapUVs` kind
    preservation, GLTFExporter kinds); residuals documented in `PORT_DEBT.md`.
  - **AUDIT-55 / AUDIT-56** (w209-nodebox, `2d7df7a`): NodeKind boxing sizes
    (`Node` 360, `NodeKind` 80) and WGSL/GLSL parity PASS; **P1** unnamed `VarNode`
    identity via structural hash was unsound (4 collision classes) → fixed by
    **w227-varid** (per-construction unique token); P2 `MaterialReferenceNode` /
    `graphBuildFunctionCall` extra clones documented.
  - **AUDIT-57** (w213-perf23C, report committed at `b20afc8`): renderPipeline/
    renderScene in-place lists PASS (P2 scratch `version` drift on alphaTest);
    **P1** light payload `valueVersion` (pre-existing, exposed by the new fast path:
    `WebGLLights.setup` appends, so the fast path never fires with lights and light
    values go stale) and **P1-NEW** uniform upload view path corrupts array-of-scalar
    / vec2–4 / mat2 uniforms (`applySetterView` `.V1fArray`…`.V4fArray`/`.M2` read
    `v.nums` only, so `v.fixed` payloads upload zeros; `applySetter` `.M2`/`.M2Array`
    likewise). **Fixed by w230-a57fix**: `WebGLLights.setup` truncates every per-type
    state array before pushing (no growth / stale light uniforms; light-payload
    `valueVersion` fast path fires), `WebGLUniforms` uploads fixed-input array / mat2 /
    matrix-array payloads, `copyMaterialInto` restores the scratch material `version`
    (alphaTest drift); `fullframe_bench` allocs 1196→961 (off) / 4124→1797 (on), bytes
    1.03 / 1.16 MB, checksums unchanged; webgl 244, common 183 at w230.
  - **AUDIT-58** (report committed at `495df66`, on `5da8f0e`): **PASS, 5 P2 notes**
    (no P0/P1) — `Texture.to_copy` carries `pmremVersion` (three.js clone resets 0) and
    copies base `compareFunction`; `MaterialReferenceNode` ignores an explicit-material
    texture ref (only the `material_props` snapshot resolves); `NodeMaterial.setup_environment`
    always requests `'texture'` for envMap (stale comment); wrapper `get_node_type`
    returns `'texture'`/`'cubeTexture'` instead of `vec4`; matcapUV / gradientMap
    contexts missing from PORT_DEBT. **Fixed by w243-a58fix (`f6f67a9`) / w247**:
    `Texture.to_copy` resets `pmremVersion` to 0; `MaterialReferenceNode` resolves an
    explicit-material texture ref from the context material; `setup_environment` uses
    the `cubeTexture` path for a cube-flagged envMap; wrapper `get_node_type` returns
    the setup node type (`vec4`/`float`/`color`). Remaining: `ToonLightingModel`
    gradientMap `.context` unmodelled, explicit standard-material texture refs
    unrepresentable, `TextureNode` type always `vec4` (see [PORT_DEBT.md](PORT_DEBT.md)
    "Audit-58 P2 notes").
  - **AUDIT-59** (report committed at `d3bbde3`): P1-1 `copyMaterialInto` restored the
    scratch version and dropped the source `material.version` (needsUpdate never
    recompiled); P1-2 `WebGLLights.setupView` indexed lights unsorted while `setup`
    sorted them; P2-1 `V1fArray` 1-element `F64Vec` uploaded nothing; P2-2
    `destroyGeometryById` decremented memory for untracked/double dispose; P2-3
    shadow-only write-back wiped by truncate(0); P2-4 `spotLightMatrix` length quirk
    (mirrors three.js). **Fixed by w248-a59fix (`0dca39d`)**: `c.version = m.version`
    in `copyMaterialInto`/`copyMaterial`; `setupView` sorts like `setup`; `V1fArray`
    1-element `F64Vec` uploads; guarded memory decrement. Fullframe allocs 962/1798,
    checksums unchanged; webgl 293 incl. probes, common 183. Remaining notes:
    `setupView` `lights.clone()` alloc, `spotLightMatrix` quirk, shadow-only
    write-back, id-0 geometry.
  - **AUDIT-60** (report committed at `186e979`): PASS on w231/w236/w237 behaviour,
    2 P1 + 6 P2 (WGSL) — P1-1 context cache gate must cover cacheable ancestors of a
    context-sensitive Texture; P1-2 matcap fragment needs vertex-root varyings.
    **P1s fixed by w246-a60fix (`1cef156`)**: `graphBuildContextNode` bumps
    `no_cache_depth` when `get_uv_node` differs (both UVs emit); `VaryingNode`
    auto-flows to the vertex stage for plain-clip roots (matcap full graph assigns
    both varyings); `NodeBuilder.assign_ids` assigns ids to context `get_uv_node`.
    Checksums unchanged; webgpu/nodes 86/86, nodes 553/553 reported; w241 added 6
    WGSL matcap/context tests (webgpu/nodes 92 blocks).
- **Waves after the w99 sweep (w103–w118, landed)**:
  - **w103 `sweepfix`**: all 20 failures + 22 refusals from w99 resolved
    (postprocessing, webxr, textures, nodes MaterialX/Clipping/Conditional/Property/
    Var/TextureNode/LightingModels, WGSLNodeBuilder, FramePath, tsl display/shadows/
    handler).
  - **w104**: WebGPU binding-group sort, cube/image uploads, attribute/uniform-buffer/
    bind-group managers, shader diagnostics, `createProgramFromBuildCode`,
    `Renderer` animation loop (+17 tests; webgpu 177/178, common 156/156).
  - **w105 `a35fix` / w110 `rendergaps`**: audit-35 P0/P1 renderer fixes (see above).
  - **w106 `loaders3` + w118 round 4**: DRACOLoader initDecoder/worker pool/error
    paths + DRACOExporter prepare stage, VRML Billboard/Fog/Sensors/Sound/Script +
    VRML1.0 basics, 3DM TextDot/lights/textures, 3MF beam-lattice/implicit/textures,
    KTX2 Zstd hook, EXR PIZ hook, round 4 loader fidelity.
  - **w108 `perf6`**: nodes/TSL hot paths (borrow instead of `kind.clone`,
    `assign_ids` O(N), `build_node_owned`, `with_kind`) — `NodeBuilder.build`
    1.9–2×, `NodeMaterial.build` 1.85×, SSAO setup 2.43×; `bench/nodes_bench` +
    `bench/RESULTS.md` Round 6.
  - **w109**: `WebGPUMockDevice` + `WebGPUFrame` — end-to-end WebGPU frame over a
    recording `WebGPUDeviceOps` device (material graph → `buildCode` → programs →
    bind groups → pipeline → attributes → render pass → draw → submit).
  - **w111 / w115 / w117**: PMREM GPU generation (cube target, GGX convolution +
    integration mips, Gaussian blur, lazy env, `pmremVersion` regen), `fromSceneGpu`
    6-face CubeCamera capture, `BackgroundBlurGenerator` GPU path +
    `backgroundBlurriness` cache/regeneration, `material.envMap` PMREM, equirect
    `scene.background` → cube target.
  - **w112 / w116**: live TSL node-graph traversal into WGSL (`WGSLNodeGraph.blood`).
  - **w113**: audit-36 fixes.
  - **w114 `verify2`**: verified sweep v2 + renderers re-check at `cf82aa2`.
  - **w116 follow-ups** (with 83e64ce/cf82aa2): traversal coverage extensions
    (textures end to end, flow control/functions, data nodes, accessors/materials,
    caching, compute) and the `WebGPUFrame` view-escape fix that cleared the
    renderers refusals.
  - **w120 `wgslgraph3`** (with w121/w122 `a37fix`/`a38fix`): WGSL traversal round 3 —
    `BufferAttributeNode`, `UniformArrayNode`/`BufferNode`, `StorageBufferNode`,
    `StorageTextureNode`, `ParameterNode`, `ShadowNode`, `PMREMNode`, `EnvironmentNode`,
    `LightsNode` (Physical/Phong/Toon/Basic lighting models, anisotropy/clearcoat/
    iridescence/sheen), `OverrideContextNode`, `RangeNode`, builtins; split assign;
    `wrapFunctions` emission; `SetNode` components; sRGB storage formats; mip/face
    uploads; 16-bit mock (webgpu 220/220, WGSLNodeGraph 25/25, LightingModels 17/17).
  - **w123 `perf7` / w125 `perf8`**: loader parsing hot paths (Rounds 7–8 in
    `bench/RESULTS.md`), differential-probe verified by AUDIT-40.
  - **w124 `tspasses`**: TemporalReproject/Denoise `updateBefore` state machines return
    ordered quad-pass/copy plans with unique non-zero texture ids (AUDIT-40 P1 fixed).
  - **w129 / w130 / w133 / w137 / w138 / w144 test hardening**: independent WebGL
    renderer tests (w130, 17 tests, exposed 4 bugs), postprocessing render-path tests
    (w138, exposed EffectComposer aliasing), WGSL declarations/bindings/allocation/
    texture-type/standard-material/sRGB-array/writeTexture/material-descriptor tests
    (w137, exposed duplicate texture binding names + DFG_LUT 30× duplication), plus
    w129/w133/w144 hardening waves.
  - **w131 OBJ fixes**: AUDIT-40 P0 + w125 regressions (resolved element indices for
    faces/lines/points, `s 0`/`s off`, `l` line vertex/segment handling).
  - **w132 `a41fix`**: AUDIT-41 P1 items 1–4 (AssignNode split-assign, ColorSpaceNode
    gamut/transfer, Renderer anisotropy/coordinateSystem, CubeRenderTarget GPU
    equirect conversion, CubeMapGenerator GPU path).
  - **w134 `quadpass` + w140 `quadpass2`**: display-node quad-pass renderer API
    (`buildNodeQuadShader` → GLSL/MRT, `renderNodeMaterialQuad`, `copyTextureToTexture`
    GPU + CPU, `NodeFrame` display-node dispatch, TemporalReproject/Denoise
    `executePlan`, `QuadMesh.renderNodeMaterial`, `Bindings.update*`, gl_stub
    `copyTexSubImage2D`/`blitFramebuffer`/`texSubImage2D` upload hash); w140 camera
    snapshot into `executePlan`, CPU copy for DataTexture/Compressed + mipmaps, PBR
    quad build options (lights/variants), Denoise resize second filter.
  - **w135 `perf9`**: loader hot paths (Round 9 in `bench/RESULTS.md`).
  - **w136 `testbugfix`**: WebGLTextures source fingerprint re-upload, `initTexture`
    real id + targets, compile live `targetScene` lights order, WebGLUniforms recursive
    struct/struct-array upload; duplicate `src/renderers/WGSLNodeGraph.blood` removed.
  - **w139 `vrmlfix`**: VRML geometry/material tables (real Mesh wrappers), sRGB
    double-conversion fix, texture wrap defaults, PixelTexture rules, material type
    preservation (VRML 34/34).
  - **w141 GLTF refusal**: GLTFLoader refuses unsupported constructs instead of
    silently passing (AUDIT-42).
  - **w142 `ppfix`** (in `304a3d6`): EffectComposer setSize/setPixelRatio buffer
    aliasing, FullScreenQuad.render real draw, setRenderTarget auto view
    (Postprocessing 39/39); same commit fixes compile `targetScene` light push order
    (WebGLRenderer_tests 16/16).
  - **w143 `wgslfix`**: distinct WGSL names for distinct texture nodes sharing a
    texture name; single DFG_LUT binding (WGSLNodeGraph 31/31, WebGPUFrame_tsl DFG_LUT
    passes).
  - **w145 `sweep3`**: verified full sweep — 1,032 row-files / 891 distinct test
    files, 5,136 picked / 4,346 executed / 5,127 passed / 9 failed / 0 refused / 0
    skipped / 790 cached; 5 distinct failures, all fixed afterwards except w147.
  - **w146 `perf10`** (landed, Round 10 in `bench/RESULTS.md`): CPU frame path —
    nodes/TSL codegen, loaders, renderer draw path (`renderObjects` ~4×,
    `renderBufferDirectFull` 1.49 µs vs three.js 1.67 µs; `projectObject` 1000 still
    slower than three.js).
  - **w147 `webgpufix`** (landed): `WebGPURenderer` API surface — setAnimationLoop /
    host bridge / dispose delegate to common `Renderer` (the last sweep-v3 failure);
    `WGSLNodeGraph` O(n²) clone removal (test 75 s → 1.5 s), `WebGPUBackend`
    animation-loop expectation (frame 3), exact unsupported-node-kinds assertion.
  - **w148** (landed): AUDIT-43 P0/P1 fixes — `b.vars` declarations in
    `buildNodeQuadShader`, MRT for Stack-wrapped `OutputStruct` (Denoise), texture id 0
    binding, synthetic material id isolation, per-attachment MRT formats.
  - **Waves after docs refresh round 3 (w150–w169, landed)**:
    - **w150 `shadercheck`**: `src/renderers/ShaderValidity_tests.blood` (1,835 lines,
      9 tests + negative controls) — independent GLSL/WGSL validity validator; exposed
      the w156 bugs; fixed a `WGSLNodeGraph` use-after-move after w147.
    - **w151 `wgslreapply`**: DFG_LUT stable texture id + WGSL texture identity dedupe
      (single DFG_LUT binding), colliding texture names suffixed.
    - **w152 `cubetexfix`**: `CubeTexturePass.render` adds the real `_cubeMesh` and
      registers the drawable; `FullScreenQuad` uses a real mesh object.
    - **w153 `trresolve`**: `TemporalReproject` 2-output MRT resolve/seed + full-size
      accumulate copies, Denoise per-attachment formats, MSAA quad-target resolve.
    - **w154 `testhard7`** (21 files, 100 tests / 807 asserts) + **w155 `tslfix`**:
      `PixelationPassNode` addAssign ops collected into `StackNode`, `LoopNode`
      `endNode` + `set_body`, `traceLinear` march/refine loops attached, `SSAAPass`
      sampleTarget texture, `SharpenNode` factory signature.
    - **w156 `quadglslfix`** (audit-44): see above; QuadPass + ShaderValidity 32/32.
    - **w157 `stubfix`**: `QuadMesh.render` real + `renderCommon`;
      `CubeMapGenerator.fromTextureWith`/`renderWith`/`compile*With`;
      `PMREMGenerator.*With`; `CubeRenderTarget.bindRenderer`/`unbindRenderer`.
    - **w158 `perf11`** (Round 11): geometry/extras/materials/controls.
    - **w159 `tslscan`**: TSL discarded-assign fixes in 17 nodes +
      `ReprojectedBeauty.reproject` real graph.
    - **w160 `perf12`** (Round 12), **w161 `perf13`** (Round 13: exporters EXR
      167–297× etc.), **w162 `testhard8`** (50 test files; no real bugs exposed),
      **w163 `perf14`** (Round 14: texture upload ~9×, uniform upload 2.4×,
      `EffectComposer` ~13%), **w164 `testhard9`** (19 files, 42 new tests; exposed
      9 real bugs), **w165 `perf15`** (Round 15), **w166 `perf16`** (Round 16: WebGPU
      layer CPU perf, `bench/webgpu_bench.blood`: `WGSLNodeGraph` standard graph
      413→74.5 ms, physical 514→94 ms, bytes 3.69 GB→420 MB, basic 253→168 µs; builder
      moves, `graphCountUsage` rewrite, top-level key cache; checksums identical;
      webgpu 239/239),
      **w167 `condfix`** (audit-45: see above), **w168 `perf17`** (Round 17: GLTF
      accessor views, EXR branchless Huffman, USDZ Builder, mergeVertices bytes −52%,
      unwrapUVs numeric keys, PLY colors), **w169 `tslbugfix`** (9 TSL bugs:
      `curlNoise` sign + signed imul32, `Discard` no-else select, `TAAUtils` single-If
      per neighbour + valid tags, POM trunc step count, HHW `R4_STEPS[k]`,
      `VolumetricLightingModel` named targets + `offsetNode`, `StackNode` statement
      `Operator`/`Math` items; tests 70/70), **w170 `perf18`** (Round 18: EXR sparse
      LZ77 tables, USDZ node views, unwrapUVs/overlap cleanup, GLTF min/max +
      normalized path, PLY/loader cleanup).
    - **Waves after docs refresh round 4 (w173–w228, landed)** — sweep v4 (w173,
      `3c106ec`), w176-testsat (fixed the 3 distinct sweep-v4 `saturate` failures:
      nodes 539/539, materials/nodes 77/77), w176-perf20 (Round 20: setProgram
      stack/cold-path split, allocation-free matrix uniforms, renderObjects scratch
      reuse), w180-perf21 (Round 21: WGSL graph key builder + cached frame 54.9 →
      27.66 allocs/frame), w182-a47render (audit-47 duplicate ids), w184/w185/w187/
      w188 audit-51 fixes, w189/w192/w198/w199/w200/w202/w204/w210/w211 Phase A f32
      storage, w191-profile (Round 22), w194 audit-51 WGSL statement emission,
      w196-cpuframe (Round 23 real EGL/llvmpipe full frame), w197-perf23B (Round 23B
      front-end −48…−82 %), w201-vps (Round 24 orbit bench + `tools/render_vps.sh` +
      `docs/VPS.md`), w205-vpsfix, w209-nodebox (Phase C boxing), w213-perf23C
      (Round 23C), w214-rebench (Round 25), w215-rastertune (Round 26 raster levers),
      w222 (Round 26 material-sweep correction — black-map `Texture.clone()` root
      cause), w226-texclone (Round 27 `Texture.duplicate()` + real-map re-measure),
      w227-varid (audit-56 P1 unnamed `VarNode` token), w228-testmat (materials
      115/115).
    - **Waves after docs refresh round 5 (w229–w240, landed)** — w229 (texture
      duplicate tests), **w230-a57fix** (audit-57 P1/P2: `WebGLLights.setup`
      truncates per-type arrays, `WebGLUniforms` fixed-input array/mat2/matrix-array
      uploads, `copyMaterialInto` restores scratch version; fullframe allocs
      1196→961 / 4124→1797, bytes 1.03/1.16 MB, checksums unchanged; webgl 244,
      common 183), **w231-matcapuv** (GLSL `NodeContext.get_uv_node` / `with_get_uv`,
      `MeshMatcapNodeMaterial.setup_variants` ContextNode wrap, `TextureNode` uv
      fallback order), **w236 tests** (materials/nodes 77/77, `TextureNode` 9/9,
      webgpu/nodes 86/86), **w237-wgsluv** (WGSL `graphBuildTexture` consults
      `context.get_uv_node`, usage/key `.Context` arms, context-sensitive texture
      cache gate, top-level context id/usage; `WGSLNodeBuilder` 29/29, checksums
      unchanged), **w238-geodispose** (`WebGLAttributes.removeByPrefix` +
      `invalidateGeometryMemo`, GL buffer leak fixed), **w239/w240 tests** (webgl
      287/290+; lights setup/change/shrink, uniform arrays, light updates across
      frames, alphaTest scratch version, geometry dispose/memo); docs rounds
      w232/w233/w234 (counts, Phases A–E, NODES_CORE.md, checksum reconciliation);
      AUDIT-58 report at `495df66`; **w241-testwgslmatcap** (6 WGSL matcap/context
      tests, webgpu/nodes 92/92); **w243-a58fix** (audit-58 P2s, 2 test expectations
      updated by w247); **w245-verify5** (full sweep v5 at `f034115`); **w248-a59fix**
      (audit-59); **w249-cityfix** (city generator parts F32); **w251-testroom**
      (RoomEnvironment f32 expectations); **w252-testcity** (city generator F32
      contract tests, 10 blocks); **w254-testa59** (audit-59 regression tests +7
      blocks, webgl 294); **w256-testwgslctx** (WGSL context/varying tests +7
      blocks, webgpu/nodes 99); **w258-pmremfix** (renderer-owned texture copies
      carry `pmremVersion` — `copyTextureOwned`/`copyTextureRef`/
      `registerMaterialSlot`/`textureSlotRef`; PMREM/background-blur regen fixed;
      `Pmrem` 17/17); **w259-vclipfix** (WGSL vertex varying auto-flow dedupe;
      matcap vertex assigns each varying once; checksums unchanged; webgpu/nodes
      99/99); **w260-verify6** (full sweep v6 at `18a47c9`, **clean: 0 failed /
      0 refused**); AUDIT-61 report in `docs/audits/AUDIT-61.md` (PASS core,
      findings resolved by w256/w258/w259; remaining minor P2-3/4/5 notes).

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

Ported with 14 test files / 124 blocks. Key deviations (all in `Object3D.blood`,
`EventDispatcher.blood`, `BufferGeometry.blood`, `Raycaster.blood`):

- `Object3D`: children are owned `Vec<Object3D>`; `parent_id: Option<u64>` instead of a
  parent reference; `id` defaults to `0` (no counter); `rotation`/`quaternion` sync is
  explicit (`setRotationFromEuler`-style helpers) rather than via `_onChange`
  callbacks; `raycast_fn: Option<fn(...)>` hook instead of virtual `raycast`.
- `EventDispatcher`: listeners are function pointers keyed by event type, no closures,
  `Event { kind }` payload only.
- `BufferAttribute` wraps `AttributeArray` (`F32/U32/U16/U8/I8/I16/I32`, plus `F64`
  for explicit double attributes), `Vec` backed; float geometry attributes are
  native `F32` since Phase A (`Float32BufferAttribute.new*` / `from_f64` round to
  f32; readers widen to f64); `InterleavedBuffer.array` is `Vec<f32>` (`new_f32`
  conversion-free); `BufferGeometry` attributes are `std.Map<str, BufferAttribute>`;
  `userData`, `toJSON`/`fromJSON`, `is*` flags dropped.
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

All geometry constructors keep three.js defaults; all 16 generators store
position/normal/uv as F32 (index arrays stay U16/U32; Phase A, contract-tested by
`GeometryF32Contract_tests`); `parameters` are typed structs;
base `BufferGeometry` embedded as `geometry`. Materials embed
`material: three.materials.Material`; texture slots are owned
`Option<three.textures.Texture>` (deep-copied by `to_copy`, not aliased); `to_copy`
replaces `copy`; no `setValues` object-map helper. `Materials.blood` is the
`Materials.js` barrel (registry of material classes). `src/materials/nodes/` has all
18 NodeMaterial classes (MeshStandard/Physical/Basic/Lambert/Phong/Toon/Matcap/
Normal/SSS, LineBasic/Dashed/2, Points, Sprite, Shadow, Volume, NodeMaterial +
`NodeMaterials.blood` registry), `NodeMaterialInstance.blood`, and
`manager/NodeMaterialObserver.blood`. 39 test files / 120 blocks in `src/materials`.

### `src/textures` — 17/17 (18 test files, 77 blocks)

`Texture` is an owned value with a `TextureSource` value (no shared source);
`dispose()` calls an optional `on_dispose` function pointer instead of dispatching to
listeners; subtypes embed `texture: Texture`. DOM-backed subtypes
(`CanvasTexture`, `VideoTexture`, `HTMLTexture`, `VideoFrameTexture`,
`FramebufferTexture`) are data placeholders holding dimensions/ids — no canvas, video
or external framebuffer.

**`Texture.duplicate(t)`** (w226) is the three.js `clone()` equivalent: `Type.default()`
+ `to_copy`, deep-copying properties/source and bumping `version` 0 → 1 (Canvas/HTML/
Framebuffer subtypes give version 2, as in three.js); `duplicate()` exists on all 15
subtypes. Blood reserves the `clone` method name, so the built-in `.clone()` stays a
structural field copy that preserves `version` — a `.clone()` of a fresh version-0
texture is never uploaded by the `version > 0` gate (`WebGLTextures.setTexture2D`), so
use `duplicate()` (or `needsUpdate()` after `.clone()`) for cloned maps. The four
real-EGL benches now use `duplicate()` (Round 27). `TextureDuplicate_tests` (17) +
`TextureDuplicateUpload_tests` (4).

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

### `src/helpers` — 13/13 (14 test files, 72 blocks)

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
`BackgroundBlurGenerator`. 26 test files, 119 blocks.

GPU generators: `extras/PMREMGenerator.blood` (w111/w115) now runs the real GPU
pipeline on top of the renderer pipeline / recording GL stub — `allocateTargetGpu`,
`getSourceTargetGpu`, `fromEquirectangularGpu`, `fromCubemapGpu`, `fromSceneGpu`
(6-face `CubeCamera` capture), `applyPmremGpu` (`PMREMGGXConvolution` +
`PMREMGGXIntegration` mips), `blurGpu` (`PMREMSphericalGaussianBlur`, two golden-angle
passes), `compileEquirectangularShaderGpu`/`compileCubemapShaderGpu`, `disposeGpu`,
embedded GLSL for all five PMREM shaders + `cube_vert`. `BackgroundBlurGenerator.blood`
(w115) has the GPU path (`fromTextureGpu`, `copySourceGpu`, `drawCubePassGpu`,
`ensureGpuMaterials`, `disposeGpu`) with the `BackgroundBlurEquirectangularToCubemap`,
`BackgroundBlurCubemapToCubemap` and `BackgroundBlur` shaders.
`CubeMapGenerator.blood` keeps the public surface and pure parameter math (draws are
recorded); w132 added `fromTextureGpu(g, renderer, pipeline, texture, cubeTarget, lod)`
which creates the cube/equirect material, binds `envMap`/`flipEnvMap`, registers the
source texture and renders all six faces through `drawFullscreenQuad` (used by
PMREMGenerator/BackgroundBlurGenerator). See also `src/renderers/common/extras/*` for the node-based versions
(`CubeMaterial` descriptors; TSL fragment graphs not reconstructed).

### `src/renderers` — top level (6 files) and `gl/` (2 files + C backend/stub)

`WebGLRenderer.blood` ports the facade: context/canvas parameters (`WebGLCanvas`
owned stand-in), size/pixel ratio, viewport/scissor, clear colour, render-target
state, animation loop, reset/dispose; GL calls go through `three.gl.Gl`; `render()`
calls `WebGLRendererPipeline`. `WebGLRendererPipeline.blood` (~5k lines) is the
draw pipeline: `projectObject` walks the **live scene graph** (`scene.object` +
children, visible/layers/matrices/frustum culling) and resolves geometry/material
through the `register*` registry keyed by `object.id` (Blood `Object3D` values carry
no geometry/material); it runs the **GPU shadow depth pass** (`renderShadowMap` →
`WebGLTextures.setupRenderTarget` depth targets, depth-material programs, real
`drawArrays`/`drawElements` into the shadow FBO, cube faces for point lights, VSM
blur draws), uploads **light/shadow uniforms** in `setProgram` (audit-9 fix), implements
`compile`/`compileAsync`, replays texture units, reuses the transmission render target
per camera, calls `Object3D.onBeforeRender`/`onAfterRender` hooks, handles Color or
texture backgrounds by drawing the `background`/`backgroundCube` ShaderLib mesh,
compiles custom `ShaderMaterial`/`RawShaderMaterial` programs
(`registerShaderMaterial` / `registerMeshShader`), resolves `scene.environment`
through `WebGLEnvironments.getPmrem`, and applies the audit-33 fixes landed in w92
(`57aa3cc`): interpolated attribute/VAO/RT cache keys with content fingerprints,
single draw path (`renderBufferDirectFull`), `WebGLTextures` upload/bind, InstancedMesh
`instanceMatrix`/divisors, `shadowMap`/`premultipliedAlpha` facade sync.
`WebGLRenderTarget`, `WebGLCubeRenderTarget`, `WebGLArrayRenderTarget`,
`WebGL3DRenderTarget` are data structs. 10 test files (including
`WebGLRendererPipeline_tests.blood`, `WebGLRendererTargetShadow_tests.blood`,
`WebGLRendererShadowGpu_tests.blood`, `WebGLRendererFramePath_tests.blood`,
`AUDIT33_tests.blood`, `WebGLRendererPmrem_tests.blood`,
`WebGLRendererQuadPass_tests.blood`, `WebGLRenderer_tests.blood`,
`ShaderValidity_tests.blood`), 11 test files / 153 blocks.

Remaining caveats (see [renderer-webgl.md](renderer-webgl.md)):
plain `registerMesh` still stores base material params only (`registerMeshStandard` /
`registerMeshWithParams` derive maps + PBR); cube/data environment sources need their
real `TextureRef` subtype; `registerMaterialSlot` flattens material maps to a base
`Texture`; BatchedMesh batching/indirect textures are caller-supplied
(`setBatchingTextures`); the instanced morph texture is not uploaded and morph entries
are keyed by `geometry.id`; `registerInstancedMesh*` lives on the pipeline (not the
facade); facade→pipeline push-back covers only `shadowMap`/`premultipliedAlpha`
(other mirrors are snapshots via `syncFromPipeline`); single material per object, no
custom sort comparators, no `Material.onBeforeRender`/`scene.onBeforeRender`,
rect-area LTC tables not in `UniformsLib`, program variants collapsed to full
re-selection; `BackgroundBlur` with DataTexture/VideoTexture sources and PMREM
backgrounds keeps documented limits; **audit-57 P1-NEW still open**: the uniform
view upload path (`applySetterView` `.V1fArray`…`.V4fArray`/`.M2`/`.M2Array`) reads
`v.nums` only, so `v.fixed` array/mat2 payloads upload zeros; the light-payload
`valueVersion` fast path never fires with lights. The recording stub remains the
default/fallback backend and what the tests force (`gl_rec_reset`); the **native
headless EGL/llvmpipe backend (`gl_backend.c`) is real** (Phase B, `GlEgl`), and
real CPU frames are exercised by the four real-EGL benches (Rounds 23–27).
**Display-node quad passes (w134/w140)**:
`buildNodeQuadShader`, `renderNodeMaterialQuad`, `copyTextureToTexture` (GPU blit/copy +
CPU DataTexture/CompressedTexture), `NodeFrame` display-node dispatch,
`TemporalReprojectNode.executePlan`/`DenoiseNode.executePlan`, camera snapshot, PBR quad
build options. **AUDIT-43 P0s fixed by w148** (generated quad shaders declare
`b.vars`; Stack-wrapped `OutputStruct` outputs become MRT) **and w153** (Temporal
resolve/seed 2-output MRT + full-size accumulate copies, Denoise per-attachment
formats, MSAA quad-target resolve). **Audit-44 fixed by w156**: `saturate`→`clamp`,
`uv`→`vUv` varying, `b.vars` dedupe, loop header before body, gnd declaration order,
valid Denoise tap ids, `tr_uniform` stable ids (1,289→20 uniforms), synthetic id
alignment; glslc-validated all display + standard shaders. **Audit-45 fixed by
w167**: `ConditionalNode` statement branches emitted as real statements, Denoise
variance/filter/resolve accumulations real, `TemporalReproject.resolve` 434 KB→297 KB
(named neighbour vars). w157 made `QuadMesh.render` real and added
`CubeRenderTarget.bindRenderer`. w163 perf round 14: texture upload ~9×,
`WebGLUniforms.upload` 2.4×. Perf rounds 20/23B/23C (w176/w197/w213): setProgram
stack/cold-path split, allocation-free matrix uniforms, numeric `WebGLBindingStates`
store, `attributeFingerprint` memo, cached uniform node indices, light-payload cache,
shadow-pass views/no clones, boundingSphere memo, `findObjectByIdView`, in-place
render lists; real-frame front-end 0.55–1.01 ms (11 % of the frame). Audits 46–57
fixed/documented (audit-57 P1-NEW open).

Landed in w110–w117 (fixed audit-35 P0/P1 + audit-36): material sampler uniforms
resolve `.I64(textureId)` through `TextureRef` (`sampler_tex`/`sampler_tex_at`);
`scene.environment` and `material.envMap` generate/sample a real PMREM cube (lazy,
`pmremVersion` regeneration); `backgroundBlurriness` blurs cube/equirect backgrounds
(`BackgroundBlurGenerator` GPU path, cache/regeneration); non-blurred equirect
`scene.background` converts to a cube render target (6 face draws, `CubemapFromEquirect`
/ `equirectUv`, cache by id/version/mapping/rotation, `environments.cubeMaps`);
`unlitUniformColorSpace` for background/fog/custom fog + `_setClear` colour space;
id-0 geometry registry via content fingerprint; facade mirrors; `setAnimationLoopHost`
rAF bridge; BatchedMesh `_gl_DrawID`; morph texture `TextureRef` upload; precision /
`ExtensionInfo`; `dfgLUT` binding; all 114 three.js `gl.*` names covered by `Gl`.

`src/renderers/gl/Gl.blood` is the `extern service Gl` (173 WebGL2 ops as `gl_*`
imports); `gl_stub.c` is the recording stub (unchanged logic, now included into
`gl_backend.c` with renamed entry points). **Phase B (native headless GL)**:
`package.blood` links `src/renderers/gl/gl_backend.c` (generated helpers
`gl_egl_types.h`, `gl_egl_api.inc`, `gl_egl_state.c`, `gl_egl_special.c`,
`gl_egl_wrappers.inc`, `gl_egl_helpers.c`, `gl_stub_rename.h`/`gl_stub_unrename.h`,
regenerated by `tools/gen_gl_egl_backend.py`) — dlopen EGL surfaceless + GLES3/GL3.3
on Mesa llvmpipe, FBO render, `glReadPixels`, PPM output, recording-stub fallback
when EGL is absent; `GlEgl.blood` exposes the `three_gl_*` helpers
(`backend_name`/`backend_reason`/`backend_force`/`read_pixels_rgba`/`write_ppm`).
`THREE_GL_STUB=1` / `THREE_GL_BACKEND=stub` force the stub; `gl_rec_reset()` always
switches to the stub so renderer tests keep asserting recorded events. Contract:
[renderer-webgl.md](renderer-webgl.md); browser glue:
[renderer-webgl-glue-notes.md](renderer-webgl-glue-notes.md). All 114 three.js
`gl.*` names used by the WebGL renderer are covered (the 11 previously missing query /
transform-feedback / `getContextAttributes` / `makeXRCompatible` /
`getSupportedExtensions` ops were added; `gl_stub.c` records uniforms/draws and w134
added `copyTexSubImage2D`/`blitFramebuffer`/`texSubImage2D`/`compressedTexSubImage2D`).
Real-EGL benches: `bench/render_cpu_bench.blood` (64 boxes, checksum 55224318),
`render_cpu_frame_bench.blood` (Round 23/25/27), `render_orbit_bench.blood`
(Round 24 sharding), `raster_bench.blood` (Round 26/27 levers); VPS runner
`tools/render_vps.sh` + [VPS.md](VPS.md).

### `src/renderers/shaders` — 5 files covering 132 three.js files

`ShaderChunk.blood` (one `str` const per GLSL chunk, exact template text),
`ShaderLib.blood` (`ShaderDef { name, vertexShader, fragmentShader }` assembled from
chunks in JS order), `UniformsLib.blood`, `UniformsUtils.blood`, `DFGLUTData.blood`.
5 test files, 21 blocks. GLSL is plain text; `${...}` placeholders stay verbatim.

### `src/renderers/webgl` — 30/30 files (29 test files, 294 blocks, 15,714 lines)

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
record write-back (`WebGLPrograms.programAt` clone bug fixed). **Audit-33 fixes (w92,
`57aa3cc`):** attribute/VAO/RT keys interpolated per id, `AttributeRef` content
fingerprints (`WebGLAttributes`, `WebGLBindingStates`), `WebGLTextures` upload/bind,
InstancedMesh `instanceMatrix`/divisors, `shadowMap`/`premultipliedAlpha` sync.
**w110/w113 fixes:** `sampler_tex`/`sampler_tex_at` resolve the stored `.I64` texture
ids through `TextureRef` (real handles bound), `unlitUniformColorSpace` for
background/fog, `Gl` covers all 114 three.js `gl.*` names (173 ops), `gl_stub.c`
records uniform values, `dfgLUT` bound as a 16×16 RG16F `.Data` texture.
**w136 fixes:** `WebGLTextures` re-uploads when the source fingerprint changes,
`WebGLRenderer.initTexture` uses the real texture id + targets, compile pushes
`targetScene` lights in the right order, `WebGLUniforms` uploads recursive struct /
struct-array members. **Perf rounds 14/20/23B/23C** (w163/w176/w197/w213): texture
upload ~9×, `WebGLUniforms.upload` 2.4×, numeric `WebGLBindingStates` state store,
`attributeFingerprint` memo, cached uniform node indices, light-payload cache +
view setters, shadow-pass views/no clones, boundingSphere memo, `findObjectByIdView`
wiring, in-place render lists. **Audit-47 fixes**: duplicate-id first-wins.
**w230-a57fix (audit-57 P1/P2)**: `WebGLLights.setup` truncates every per-type state
array (`directional*`, `spot*`, `rectArea`, `point*`, `hemi`) before pushing so the
length is exactly this frame's layout count (no growth / stale light uniforms; the
light-payload `valueVersion` fast path fires with lights); `WebGLUniforms` fixed-input
uploads for array / mat2 / matrix-array payloads (`applySetterView` reads `v.fixed`,
`applySetter` `.M2`/`.M2Array`); `copyMaterialInto` restores the scratch material
`version` (alphaTest drift); `fullframe_bench` allocs 1196→961 (off) / 4124→1797
(on), bytes 1.03 / 1.16 MB, checksums unchanged. **w238-geodispose**:
`WebGLAttributes.removeByPrefix(ctx, "<id>/")` deletes every fingerprinted key under
that geometry id and `WebGLGeometries` calls it + `invalidateGeometryMemo(id)` on
dispose (GL buffer leak fixed; geometry id 0 hashed-key limitation documented in
PORT_DEBT). **w239/w240 tests**: WebGLLights setup/change/shrink, uniform fixed-input
arrays, light updates across frames, alphaTest scratch version, geometry dispose /
memo invalidation, state/shadow-map suites — webgl **287/290+** reported (290 blocks
in tree; docs agent did not re-run). Still open: rect-area LTC uniform tables, some
DOM/canvas texture seams, background/blur edge cases; geometry id 0 hashed-key
limitation.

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
52 test files, 183 blocks (13,058 source lines); all green at sweep v4 + w157/w163/w223
(w104 added the
`Renderer` `Animation` controller `setAnimationLoop`/`getAnimationLoop`/
`runAnimationFrame`/`updateFrame`; w113 added the host rAF bridge and `WebGPURenderer`
API; w109 the mock-device frame).

Status: `Renderer.init()` is ported (initializes the backend, allocates the
subsystem ids, configures the pipeline, moves a WebGL backend into the pipeline);
`Renderer.render()`/`renderScene()` → `pipelineRender()`, `renderObject()` →
`pipelineRenderObject()`; the default `drawingPipelineProject` hook walks a
registered scene root through `StandardDrawingPipeline` when the hook is `.None`.
`WebGLBackend.draw` is wired and called by the common renderer when a WebGL
backend is attached. `Backend.blood` is the abstract hook surface with a `hooks`
table; `Pipelines`, `Bindings`, `BindGroup`, `Pipeline`, `RenderObject`,
`RenderObjectPipeline`, `DirectRenderPipeline`, `PostProcessing`,
`InspectorBase`, `RenderBundle(s)` are surfaces/skeletons. **w132 (`a41fix`)**:
`Renderer.getMaxAnisotropy()` → `WebGLCapabilities.getMaxAnisotropy`,
`Renderer.coordinateSystem()` → `WebGLCoordinateSystem`/`WebGPUCoordinateSystem`,
`CubeRenderTarget.fromEquirectangularTextureGpu` six-face conversion.
**w134**: `QuadMesh.renderNodeMaterial` → `WebGLPipeline.renderNodeMaterialQuad`,
`Bindings.updateForRender`/`updateForCompute`/`updateSharedForRender` record their
passes/counters; **w157** made `QuadMesh.render` real (`renderNodeMaterialQuad` +
`renderCommon` through `renderScene`), and `CubeRenderTarget.bindRenderer` attaches a
pipeline so the id-only `fromEquirectangularTexture` delegates to the real six-face
conversion (without a bound pipeline it returns `false`).
**w109 added the end-to-end WebGPU frame** with the recording mock device:
`WebGPUMockDevice.blood` (recording `WebGPUDeviceOps`) + `WebGPUFrame.blood`
(`Renderer.render` → `RendererPipeline._renderScene` → `WebGPUBackend.beginRender`/
`draw`/`finishRender`, material graph → WGSL → programs → bind groups → pipeline →
attributes → pass → draw → submit; `writes`/`submits`/`textureWrites` logs).
`extras/PMREMGenerator`, `CubeMapGenerator`, `BackgroundBlurGenerator` keep
descriptors and pure math (the real GPU PMREM/background-blur lives in
`src/extras/*` + `WebGLRendererPipeline`); the TSL fragment graphs are not
reconstructed (materials are `CubeMaterial` descriptors). Real `WebGPUDeviceOps` hooks
remain host-supplied (default `.None`).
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

### `src/renderers/webgpu` — 39/39 three.js files + 3 Blood-only (39 test files, 272 blocks, 14,955 lines)

Fully ported: all 23 descriptor files, `WebGPUConstants`, `WebGPUCapabilities`, and
the pure tables/decision helpers in `WebGPUUtils`, `WebGPUTextureUtils`,
`WebGPUAttributeUtils`, `WebGPUBindingUtils`, `WebGPUPipelineUtils`,
`WebGPUTexturePassUtils` (`MIPMAP_SHADER_SOURCE`, `FACE_MAT`),
`WebGPUTimestampQueryPool`, `nodes/WGSLNodeFunction` (hand-written parser, no regexps),
`WGSLNodeParser`, `BasicNodeLibrary`, `StandardNodeLibrary`, `WebGPURenderer`
(parameters surface, `selectBackend`, webgl-fallback switch on init failure,
`StandardNodeLibrary`, `init`).

`WGSLNodeBuilder.blood` (2,511 lines) ports all tables and template helpers **and** the
stateful WGSL codegen: descriptor-driven node-graph walk (`getPropertyName` /
`getDeclarationName`, `getUniformFromNode` + binding-group arrays, node-data caches,
`sortBindingGroups`, `flowShaderNode` / `buildFunctionCode` with `wgslCodeCache`,
`getOutputType`, `getSignature`, `format`, texture-dimension / gather records) and
`buildCode` stage assembly. The descriptor path (`WGSLNodeInfo` / `WGSLUniform` /
`WGSLFunctionNode`) remains for non-TSL materials.

**Live node-graph traversal (w112/w116, round 3 w120):** `nodes/WGSLNodeGraph.blood`
walks real `three.nodes.Node` graphs — assigns ids, runs the Blood `NodeBuilder`
setup/analyze bookkeeping (`node_setup` lowering), emits WGSL and fills `WGSLStageInput`
(`uniforms`, `attributes`, `varyings`, `vars`, `flow`, `result`, `resultType`,
`outputType`) for `WGSLNodeBuilder.buildCode`. Supported kinds: `Const`, `Expression`,
`Operator`, `Math` (WGSL method table + polyfills), `Split`, `Join`, `Convert`,
`Uniform`, `Material`/`MaterialReference`, `Attribute`, `Varying`, `Var`, `Assign`,
`Stack`, transparent wrappers, textures end to end (`TextureNode` sample/level/bias/
compare/gather/grad/load/offset/depth chains, `TextureSizeNode`, cube/3D/array flags,
texture-aware bind group layouts + `writeTexture` uploads), flow control/functions
(`Conditional`, `Loop`, `FunctionNode`/`FunctionCallNode`, `CodeNode`, `Bypass`,
`Context`, `MRT`), data nodes (`StructType`/`Struct`/`Member`, `Array`/`ArrayElement`,
`Index`, `Flip`/`Set`, `Bitcast`/`PackFloat`/`UnpackFloat`/`Bitcount`, `PropertyNode`,
`Object3DNode`), camera accessors, caching (`let node<id>` for repeated cacheable
subexpressions, module-scope `const` for read-only `VarNode`s), and compute roots
(`buildWGSLComputeGraph*` → `@compute`). **Round 3 (w120) added**: `BufferAttributeNode`,
`UniformArrayNode`/`BufferNode`, `StorageBufferNode`, `StorageTextureNode`,
`ParameterNode`, `ShadowNode`, `PMREMNode`, `EnvironmentNode`, `LightsNode`
(Physical/Phong/Toon/Basic lighting models, anisotropy/clearcoat/iridescence/sheen,
normal-map/bump graphs), `OverrideContextNode` (plain `Vec<Node>` flow, no target
callbacks), `RangeNode`, builtins; split assign; `wrapFunctions` emission;
`SetNode` components; sRGB storage formats; mip/face uploads; 16-bit mock
(webgpu 220/220, WGSLNodeGraph 25/25, LightingModels 17/17). **w143 (`wgslfix`)**:
distinct WGSL names for distinct texture nodes sharing a texture name, single
`DFG_LUT` binding (WGSLNodeGraph 31/31). **w194 (audit-51)**: assignment-as-expression
eliminated — WGSL statement emission (98 inline assignments in physical-all became
statements; physical-all WGSL 169 KB → ~51 KB class), lighting-model stack semantics,
sheen/variance fixes (w209). **w209 (Phase C boxing)**: `Node` 768 → 360 B,
`NodeKind` 488 → 80 B; WGSL standard graph bytes 116.7 → 63.2 MB, physical 147.8 →
69.1 MB, physical-all 302.3 → 154.5 MB (allocs 134,348 → 124,275 / 149,781 →
139,661 / 341,923 → 284,530; basic bytes 377,248 → 313,272). **w227-varid**:
per-construction `std.sync.next_unique_id()` token in `NodeKind.Var` for unnamed
`VarNode` identity (audit-56 P1; `var_ids` keyed by token, structural hash removed);
checksums standard 2190910860, physical 1461277740, physical-all 730560930, basic
2302142040 / cached frame 1020 unchanged. **Perf rounds 16/19/21** (w166/w180):
`WGSLNodeGraph` standard graph 413 → 74.5 ms (Round 16), 44.5 ms (Round 19), bytes
3.69 GB → 420 MB → 202 MB → 63.2 MB; physical-all OOM (>4 GB) → 0.35 s; cached frame
54.9 → 27.66 allocs/frame (Round 21). Current: basic 784 allocs / 313,272 B; standard
124,275 / 63.2 MB; physical 139,661 / 69.1 MB; physical-all 284,530 / 154.5 MB. `WebGPUFrame` builds a
`MeshStandardMaterial` TSL graph through the traversal
(`buildTSLStandardMaterialGraph`, `use_tsl_graph == true`). Remaining unsupported /
simplified kinds (`WGSLNodeGraph.unsupported`): `OverrideContextNode` target
callbacks (no closure map), `SampleNode`/`LoopNode` JS-style body callbacks (plain
body node emitted), very large shared lighting graphs can be slow (unnamed `toVar`
chains re-expanded), node hashes; the descriptor path (`use_tsl_graph == false`)
still does not walk `Node`s. **w147 (`webgpufix`, landed)**: `WebGPURenderer` API
surface — `setAnimationLoop`/`setAnimationLoopHost`/`dispose` delegate to the
embedded common `Renderer` (last sweep-v3 failure; animation-loop test now expects
frame 3). **w151 (`wgslreapply`)**: DFG_LUT stable texture id + distinct WGSL
texture names. **w157**: `CubeRenderTarget.bindRenderer`/`unbindRenderer` make the
id-only equirect overload delegate to the real six-face GPU conversion when a
pipeline is bound.

**Mock device + end-to-end frame (w109):** `WebGPUMockDevice.blood` records every
`WebGPUDeviceOps` call (descriptors, buffers, bind groups, pipelines, draws, submits);
`WebGPUFrame.blood` drives `Renderer.render()` → `WebGPUBackend` for Box +
MeshBasicMaterial + MeshStandardMaterial + 2 lights, plus a live TSL graph material
(`WebGPUFrame_tsl_tests.blood`).

`WebGPUBackend.blood` (~1,600 lines) implements the hook-driven lifecycle over the
`WebGPUDeviceOps` function-pointer table: `beginRender`, `finishRender`, `draw`,
`clear`, `beginCompute`/`compute`/`finishCompute`, `copyFramebufferToTexture`,
`copyTextureToTextureRegion`, `copyTextureToBuffer`, `initTexture`, `initRenderTarget`,
`updateTexture`/`destroyTextureById`/`updateSize`/`destroyCanvasTarget`, render bundles
/ array-camera layers, occlusion + timestamp query hooks, `createProgram` /
`createProgramFromStage` / `createProgramFromBuildCode`, `reportProgramDiagnostics`.
The device-facing `webgpu/utils/*` methods are real too (attribute create/update,
bind-group layout/bind-group caches with refcounts, render/compute pipeline creation,
texture/sampler creation + mipmap pass utils, timestamp query pool, `submitCommand`).
**w104 (`70c5de0`)** added binding-group sort, cube/image texture uploads,
attribute/uniform-buffer/bind-group managers, shader diagnostics,
`createProgramFromBuildCode`, and `common.Renderer`'s animation loop (+17 tests).
`WebGPUBackend_tests.blood` has 38 test blocks, including a recording mock-device
encoder → pass → pipeline/bind groups → buffers → draw → end → finish trace.
Sweep v3 (w145): webgpu 233 blocks, webgpu/nodes 76 blocks, common 167 blocks; the
three WGSL/WebGPU failures at that snapshot (DFG_LUT single binding, distinct texture
names, `WebGPURenderer` API surface) were fixed by w151 (DFG_LUT stable id +
distinct WGSL texture names) and w147 (`WebGPURenderer` API surface: setAnimationLoop
/ host bridge / dispose). Current blocks: webgpu 259 (259/259 at w227), webgpu/nodes
**86** (86/86 at w236/w237; the older "76" was stale), common 183. Sweep v4 (w173)
was clean for the WebGPU area. w167/w169 TSL fixes
(`ConditionalNode` statements, `StackNode` statement `Operator`/`Math` items,
`curlNoise`/`Discard`/`TAAUtils`/POM/HHW/`VolumetricLightingModel`) also affect the
graphs WGSLNodeGraph traverses; **w237-wgsluv** fixed the WGSL matcap context path:
`graphBuildTexture` consults `nodeBuilder.context.get_uv_node` (matcapUV sampling),
`graphCountUsageChildren` / `graphKeyAppend` `.Context` arms include `get_uv_node`,
the texture cache gate is context-sensitive (`Texture { uvNode: None }` with a set
`context.get_uv_node` never bound/cached across contexts), and the top-level
`buildWGSLNodeGraphWithContext` / `buildWGSLComputeGraphWithContext` thread the
context id/usage (WGSL probe emits `textureSample(matcap, ..., matcapUV formula)`;
checksums unchanged: basic 2302142040, standard 2190910860, physical 1461277740,
physical-all 730560930, frame 1020; `WGSLNodeBuilder` 29/29). Audits 46–61 landed
(see the audit summary; AUDIT-58 P2s fixed by w243/w247, AUDIT-59 fixed by
w248-a59fix, AUDIT-60 P1s fixed by w246-a60fix, AUDIT-61 = PASS core with findings
resolved by w256/w258/w259); w241 added 6 WGSL matcap/context tests, w246 fixed
the audit-60 P1s (context cache gate ancestors, matcap vertex-root varyings),
w256-testwgslctx added 9 context/varying tests + updated 3 stale ones, w259-vclipfix
deduped vertex varying auto-flow (webgpu/nodes **99/99**, webgpu **272/272** in
sweep v6).
Remaining WGSL traversal gaps: `forceUVContext` not ported; gradientMap context
unmodelled; AUDIT-60 P2s — `graphKeyAppend` `.Context` ignores context fields other
than child + `get_uv_node`, no `getTransformedUV`/`flipY` for implicit-UV textures;
two iridescence models in one shader
collide on fixed preamble variable names (audit-48 P2-5); duplicate-id `Const` nodes
emit zero (audit-50/51 P2 — `graphBuildNodeImpl` keyed by node id); `Mat3`/`Mat4`
boxing in `NodeValue` and update-type strings (Phase C remaining ideas); descriptor
cache for draws (Phase D remaining idea).
Details: [renderer-webgpu.md](renderer-webgpu.md). Remaining gaps: real JS `wgpu_*`
glue (host-side), the `WGSLNodeGraph.unsupported` traversal coverage list above,
descriptor-path materials not walking `Node`s, async pipeline creation returning
synchronously, no cross-frame resource caching in the frame builder, and simplified
XR external texture views / transient attachments / texture-usage decisions.

### `src/renderers/webxr` — 3/3 files

State-only: `WebXRManager` keeps session/state/controller registry/camera rig;
`WebXRController` keeps target-ray/grip/hand groups and the pinch state machine;
`WebXRDepthSensing` keeps the occlusion mesh + external texture holder. XR/DOM
objects are opaque `u64` handles; `setSession` records the handle; renderer callbacks
and frame pose reads are the host's job. `update` takes plain `InputFrame` /
`InputSourceState` data.

### `src/nodes` — 226 files vs 225 (159 test files, 555 blocks, 26,744 lines)

Design and per-file list: [../src/nodes/NODES_CORE.md](../src/nodes/NODES_CORE.md).
One `Node` struct + `NodeKind` enum (48 variants; large variants boxed since w209 —
`Node` 768 → 360 B, `NodeKind` 488 → 80 B) replaces the class hierarchy;
`NodeBuilder` is a single-pass GLSL-flavoured builder that runs per-node `setup`
(`NodeBuilder.blood:11-14, 477-493`); `NodeValue` models raw JS values (no `Matrix2`
variant — `src/math/Matrix2.blood` exists); `id` defaults to 0 and the builder
assigns ids on entry (`Node.with_id` for stable identity). Extra Blood files vs
three.js: `CheckerNode`, `FogNode`, `ShapesNode`, `NodeTSL`, `TSLCompat`,
`TSLFunctions` (renamed/split helpers); missing vs three.js by basename (10):
`Nodes.js`, `TSL.js` (barrels), `functions/material/*` 6, `procedural/Checker.js`,
`shapes/Shapes.js` (`fog/Fog.js` is matched; `Checker`/`Shapes` are ported under
their `*Node.blood` names).

Node graph status (after w95 `6d66c99`, w98 `1c8ea77`, w102): TSL expressions generate
GLSL; `NodeBuilder.build_node` runs per-node `setup`; `TextureNode.generate` exists
(`TextureNode.blood:216`); `NodeMaterial.build` exists (`NodeMaterial.blood:410`,
vertex/fragment graph + GLSL result) and invokes `LightsNode.setup`'s graph
(AUDIT-16). **Real graphs landed in w95/w98:** `IESSpotLightNode`, `ProjectorLightNode`,
`RectAreaLightNode` (attenuation / LTC lookups / half axes), `ShadowNode` +
`ShadowFilterNode` (Basic/PCF/VSM filters, `setup_shadow_filter_graph`,
`setup_shadow_graph`, VSM blur passes), `PointShadowNode` (Vogel 5-tap cube filter),
`Hash`/`RangeNode`, `UVUtils.replaceDefaultUV` callback, `MeshPhysical` anisotropy,
`DynamicLightsNode.setupLightsNode`, `PMREMNode.setup`, `LightsNode` routing for
IES/Projector/RectArea; `update_light_shadow` mutates the shadow in place.
**w103 fixed** `ClippingNode` (builder clipping fields added), the `MaterialX_tests`
stale assertion, `Conditional`/`Property`/`Var`/`TextureNode`/`LightingModels`
failures and the `ClippingNode` refusals; **w108 (perf round 6)** cut nodes/TSL hot
paths (borrow instead of `kind.clone`, `NodeBuilder.assign_ids` O(N), `build_node_owned`,
`with_kind`) — `NodeBuilder.build` 1.9–2×, `NodeMaterial.build` 1.85×, SSAO setup
2.43× (`bench/nodes_bench`, `bench/RESULTS.md` Round 6); **w113** completed
`TemporalReprojectNode` (confidence/specular/4-tap history).
**w120 fixed** `DynamicLightsNode` batching (`setLights` gives every per-type data
node its light ids), `PMREMNode.setup` (`cubeTexture()` sampling via
`CubeTextureNode`), `LightsNode` `.RectArea` `float32_filterable` from
`builder.is_available("float32Filterable")`; **w132 (`a41fix`)** fixed `AssignNode`
split-assign (`assign_target_needs_split_assign`) and `ColorSpaceNode`
gamut/transfer (`three.math.equalsGamut`). **Still open:** `build_node` does not call
`LightsNode`'s `setup` override directly; `MaterialX` CPU-only; `TSLCore` partial;
closures (`onUpdate`/`onReference`), `StackNode` callback builders, `nodeProxy`/`Fn`
chaining omitted; `Matrix2` `NodeValue` variant; `StackNode` broader statement
emission (w169 added statement `Operator`/`Math` items on top of the linear statement
list). **Since w159/w167/w169:** discarded-assign fixes in 17 TSL nodes;
`ConditionalNode` statement branches (assign/var/stack/loop/nested if) emitted as real
statements inside `if`/`else` (w167, audit-45 P0); 9 TSL bug fixes — `curlNoise` sign
+ signed imul32, `Discard` no-else select, `TAAUtils` single-If per neighbour + valid
tags, POM trunc step count, HHW `R4_STEPS[k]`, `VolumetricLightingModel` named
targets + `offsetNode` (w169). **Since w194/w209/w227:** assignment-as-expression
eliminated (statement emission, lighting-model stack semantics), `Node`/`NodeKind`
boxing, unnamed `VarNode` identity via per-construction unique token (w227, audit-56
P1), `evalIridescenceNamed` named-variable preamble (Round 19, all-features graph
OOM >4 GB → 0.35 s). **Since w231 (matcapUV context):** `NodeContext.get_uv_node` +
`with_get_uv` (`ContextNode.blood`); `MeshMatcapNodeMaterial.setup_variants` wraps
`materialReference('matcap','texture')` in a `ContextNode` with `get_uv_node =
matcapUV(positionViewDirection, normalView)` like three.js `MeshMatcapNodeMaterial.js:62`;
`TextureNode` uv fallback order is explicit `uvNode` > `builder.context.get_uv_node` >
`uv(channel)` (`TextureNode.blood:203-210`); the two matcap tests expect the
`ContextNode` wrapper (`materials/nodes` 77/77, `TextureNode_tests` 9/9 at w236).
Remaining: `UVUtils.replaceDefaultUV` legacy callback not ported as a callback,
`forceUVContext` not ported, gradientMap (`ToonLightingModel`) `.context(...)`
override not modelled (envMap `setup_environment` cube path fixed by w243).
Node tests: 555 blocks (552/552 at w227; `TextureNode_tests` 9/9 at w236;
`MaterialReferenceNode_tests` 6 → 8 blocks at w243).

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
| `curves` | 5 | 5 | 5 | 38 | NURBS curves/surfaces/volumes/utils, CurveExtras |
| `effects` | 5 | 5 | 4 | 14 | full (needs host renderer for `render()`); Anaglyph/Stereo/ParallaxBarrier/Ascii/Outline |
| `environments` | 3 | 3 | 3 | 8 | Room/Debug/Color environments as data |
| `exporters` | 8 | 9 | 8 | 61 | GLTF (skins/morphs/instancing/groups/KHR+EXT), OBJ, PLY, STL, USDZ (animations/blendShapes/map connections) ported; `KTX2Exporter` writes the full KTX2 container (header/level index/BASICFORMAT DFD/KVD/level data) for DataTexture/Data3DTexture; `EXRExporter` encodes DataTexture (RGBA float/half) with NONE/RLE/ZIPS/ZIP (fixed-Huffman deflate + LZ77); `DRACOExporter` prepare stage ported in w106 (object/attribute/index extraction, encoder settings, sRGB colours → `DRACOEncodeRecord`), `encode()` is the host hook (`setEncoder`; no `draco_encoder` WASM in Blood), `parse_async` = prepare + encode, `parseAsync` returns `.None`; render-target readback variants of KTX2/EXR need a renderer; PIZ not ported (host hook); `ExportCommon.blood` helper; perf rounds 13/15/17 (w161/w165/w168): EXR 167–297×, PLY ascii 1.75× allocs −94%, GLTF JSON 2.1×, EXR bytes −48% then branchless Huffman + in-place output, GLTFExporter view accessors + typed fast paths + 1.4×, USDZ Builder; GLTFExporter morph/instancing attribute kinds + `BufferGeometryLoader` typed-array kinds (w211); 61 blocks |
| `generators` | 16 | 16 | 8 | 46 | partial: all files present (incl. `CityGenerator`); all `create*Material` TSL node materials dropped (plain materials); geometry + seeded RNG match; city parts F32 (w249) + `CityGeneratorF32Contract_tests` 10 blocks (w252) |
| `geometries` | 9 | 9 | 9 | 38 | BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text (+`ParametricFunctions`); F32 attributes; `AddonGeometryF32Contract_tests` 3 |
| `gpgpu` | 3 | 3 | 3 | 12 | partial CPU-only: BitonicSort/PrefixSum/CountingSort are CPU reference + step metadata; `compute()` no-op; TSL compute kernels absent |
| `helpers` | 14 | 14 | 14 | 74 | all ported; GL draw helpers are value builders |
| `inspector` | 41 | 41 | 15 | 135 | partial: headless state machine + profiler data model, Extension/Inspector/RendererInspector/Storage, extensions (color-grading, tsl-graph), tabs, ui; DOM rendering via hooks/opaque ids; tabs are placeholder `Tab`s |
| `interaction` | 1 | 1 | 1 | 3 | full (host ids): renderer/camera opaque u64 ids; matrix/transform math |
| `interactive` | 4 | 4 | 2 | 8 | partial: `HTMLMesh` surface only (no html2canvas/DOM/events); InteractiveGroup/SelectionBox/SelectionHelper logic ported |
| `lighting` | 12 | 12 | 2 | 15 | partial (GPU parts stub): VXGI, RayTracedRadiosity, LightProbeGrid* (`LightProbeGrid` 223-line CPU implementation), LightMapper, Clustered/DynamicLighting are config/state + pure math (SH basis, charts, jitter, emitters); TSL node classes not ported |
| `lights` | 7 | 7 | 2 | 9 | partial: `SunLightNode`/`SunShadowNode` build TSL node graphs (commit `5df2a21`); `SunLight`/`SunLightShadow` (CPU matrices), LightProbeGenerator, RectAreaLight*Lib ported |
| `lines` | 10 | 10 | 7 | 37 | Line2, LineSegments2, LineGeometry, LineSegmentsGeometry, LineMaterial, Wireframe, WireframeGeometry2 + `webgpu/*` (3); value builders; F32 template/mirror/instance buffers (w199/w210) |
| `loaders` | 73 | 79 | 57 | 353 | **73/73 covered** — fidelity per AUDIT-24: 20 real (SVG 85, TTF 85, ColladaComposer/Parser 80, MaterialXDocument 85, USDParser 90, USDCParser 80, IFFParser 70, LWO2 80, TDS 70, TIFF 90, VOX 85, KMZ 80, SPZ 80, UltraHDR 70, PVR 85, HDRCube 80, GLTF 70, FBX 75, OBJ 90, PLY 80, STL 90), 13 partial/stub at audit time (MaterialXLoader 65, CompileRegistry 25, NodeLibrary 30, SurfaceMappings 70, Hextile 65, Archive 60, USDLoader 55, USDComposer 45, LWO3Parser 20, VRML 30, 3DM 45, DRACO 45, KTX2 50). **Post-audit upgrades (w106 `loaders3` + w118 round 4):** `VRMLLoader` real hand-written tokenizer + recursive-descent parser (arena AST, DEF/USE/ROUTE, full node builders incl. Directional/Point/Spot lights, Billboard/Fog/Sensors/Sound/Script, VRML1.0 basics; placeholder Texture for ImageTexture); `3MFLoader` real ZIP (stored + deflate, ZIP64) + XML loader (meshes/components/transforms/basematerials/colour + texture-coordinate groups + beam-lattice/implicit/textures; extensions not ported); `LWO3Parser` still block-ID classifier only (LWOLoader inlines the LWO2 subset; no LWO3 tree builder); `KTX2Loader` full container reader + raw (non-Basis) path + host `transcoder` hook, Zstd supercompression host hook; `DRACOLoader` initDecoder/worker pool/error paths (decode itself is the host `decoder` hook); `3DMLoader` TextDot/lights/textures (rhino3dm JSON decode is a host hook); `EXRLoader` PIZ decompression via host hook. Helpers `FBXTree`, `LoaderUtil`, `XmlValue`, `XmlUse`, `Zip`, `Inflate`, `ColladaParser`, `lwo/LWO3Parser`, `usd/*`, `materialx/*`; IO via host callbacks. Remaining: MaterialX→TSL, LWO3 tree, USDComposer features, GLTF decoder extensions, FBX NURBS/morph dict, TDS multi-material, TTF CFF, SVG CSS/gradients, PLY custom mapping; host hooks (DRACO, rhino3dm, Basis, Zstd, EXR PIZ). **w131** fixed OBJ faces/lines/points (resolved element indices), `s 0`/`s off`, `l` lines (AUDIT-40); **w139 (`vrmlfix`)** added VRML geometry/material tables (`geometries`/`materials`/`meshNodes`/`meshes`, real Mesh wrappers), sRGB double-conversion fix, texture wrap defaults, PixelTexture rules, material type preservation (VRML 34/34); **w141** GLTF refusal for unsupported constructs; **Phase A (w200/w211)**: loaders emit F32 float attributes (PLY `double` stays F64); 353 blocks (346/346 at sweep v4) |
| `materials` | 3 | 3 | 3 | 14 | full CPU side (`WoodNodeMaterial` TSL graph built; MaterialX noise approximated) |
| `math` | 11 | 11 | 11 | 39 | ConvexHull, MeshSurfaceSampler, Octree, Lut, … |
| `misc` | 18 | 18 | 17 | 63 | partial: all files present (incl. `MD2CharacterComplex`, `Sculptor`, `SculptorMesh`, `SculptorTools`); `MD2Character.loadParts` not ported; GPUComputationRenderer/ProgressiveLightMapGPU surface-only; LoadingScreen state-only |
| `modifiers` | 5 | 5 | 4 | 22 | CurveModifier + CurveModifierGPU (spline texture + real TSL graph), SimplifyModifier, EdgeSplitModifier, TessellateModifier |
| `objects` | 13 | 13 | 13 | 76 | Sky, SkyMesh, Water, Water2Mesh, WaterMesh, Reflector, ShadowMesh, GroundedSkybox, GaussianSplat, Impostor, Lensflare, LensflareMesh, MarchingCubes — value builders/placeholders where GL-dependent; w162 hardened these + NURBS tests; `GaussianSplatUtils.createGaussianSplatGeometry` F32 (Phase A) |
| `offscreen` | 3 | 3 | 1 | 3 | partial: worker/DOM/loader host hooks; scene layout + rotation math |
| `physics` | 3 | 3 | 3 | 10 | partial: engine-agnostic `AmmoHooks`/`RapierHooks`/`JoltHooks` supplied by host; shapes/transforms/mesh add-remove logic ported; `addScene` not ported in Ammo/Jolt |
| `pipelines` | 2 | 2 | 1 | 3 | stub: `MeshletDrawingPipeline` = constants + bit-pack helpers; `VisibilityBufferDrawingPipeline` = `SUBPIXEL_SCALE`/`edgeFunction`/`toSubpixel`; no MeshletBatch, createMeshlets, draw/resolve passes |
| `postprocessing` | 24 | 25 | 25 | 105 | EffectComposer + 23 passes as pass state/data (`Pass` embedded; `ComposerPass` enum replaces `instanceof`); `PostShaders.blood` helper; render-path tests via the GL stub (ShaderPass/RenderPass/ClearPass/MaskPass/EffectComposer ping-pong, w138); **w142 (`ppfix`)**: `EffectComposer.setSize`/`setPixelRatio` resize writeBuffer/readBuffer aliases, `FullScreenQuad.render` real draw, `setRenderTarget` auto view; **w152 (`cubetexfix`)**: `CubeTexturePass.render` builds the real `_cubeMesh` + registers the drawable, `FullScreenQuad` uses a real mesh object (105/105); **w163 perf round 14**: `FullScreenQuad.update_material` in-place sync (no per-pass clone), lean `clone_rt`, `EffectComposer.render_dt` ~13% faster, 35 fewer allocs/frame; 105 blocks |
| `renderers` | 4 | 4 | 2 | 9 | partial: SVGRenderer/CSS3DRenderer/CSS2DRenderer (no DOM), Projector; pure math |
| `shaders` | 35 | 36 | 35 | 85 | all shader definitions as `str`/uniform tables; `ShaderEntry.blood` helper |
| `textures` | 1 | 1 | 1 | 2 | full: `FlakesTexture` returns RGBA bytes + alias |
| `transpiler` | 8 | 8 | 2 | 24 | partial: AST, Linker, ShaderToyDecoder ported; `WGSLEncoder`/`TSLEncoder` surface only; `GLSLDecoder` tokenizer only (no preprocessor/parser/polyfills) |
| `tsl` | 73 | 73 | 74 | 480 | **73/73 present** — `math` 3/3, `utils` 10/10, `lighting` 3/3 + `lighting/data` 5/5, `display` 49/49, `shadows` 2/2, `WebGLNodesHandler`. Pass graphs upgraded after AUDIT-25 and w95/w98/w102: SSGI (syntax error fixed), SSR, SSS, SMAA, TAAU, TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline, StereoPass, Transition, SSAO, FXAA have `setup()` node graphs; **real graphs now built** for `GodraysNode` (6-plane clip + raymarch loop + shadow tests), `BloomNode` (high-pass + 5 separable blur mips + composite), `DepthOfFieldNode` (CoC/blur64/blur16/composite; CoC MRT `outputStruct` not modelled), `LensflareNode` (ghost loop), `DenoiseNode` (temporal/prepare/filter/resolve materials + `setup`, 1,697 lines, w102), `TemporalReprojectNode` / `ReprojectedBeautyNode` (w102; **w113 completed confidence/specular hit-point reprojection + 4-tap history**). Documented gaps remain: TAAU/TemporalReproject history UV via the `Reprojection` helper's CPU state (TSL node graph omitted in `utils/Reprojection.blood`); `RecurrentDenoiseNode` neighbourhood stats / specular T/B skew; SMAA area/search lookup textures are `None`; `OutlineNode` sprite variants; `OITPassNode` MRT; `boxBlur`/`hashBlur`/`depthAware*` loop graphs; TemporalReproject uses the CPU `Reprojection` history graph (no TSL history node graph); w124 ordered pass plans + w134/w140 quad-pass execution; **w153** TemporalReproject 2-output MRT resolve/seed + full-size accumulate copies, Denoise per-attachment target formats, MSAA quad resolve; **w155** `PixelationPassNode` addAssign ops collected into `StackNode`, `LoopNode` `endNode` + `set_body`, `traceLinear` march/refine loops, `SSAAPass` sampleTarget texture, `SharpenNode` factory signature; **w159** discarded-assign fixes in 17 TSL nodes + `ReprojectedBeauty.reproject` real graph; **w167** `ConditionalNode` statements, Denoise accumulations real, resolve 434→297 KB; **w169** `curlNoise` sign + signed imul32, `Discard` no-else select, `TAAUtils` single-If per neighbour + valid tags, POM trunc step count, HHW `R4_STEPS[k]`, `VolumetricLightingModel` named targets + `offsetNode`; `SpecularHelpers` keeps placeholder T/B handles; `ReprojectedBeautyNode.update_history` stays the simplified validity-flag path; `TAAU` previous-depth fallback gives `depthDelta = 0`; w154/w162/w164 test hardening. 480 blocks (466/466 at sweep v4) |
| `utils` | 23 | 23 | 15 | 107 | partial: BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils (retargetClip), SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils, UVsDebug layout ported; **Phase A (w199/w211)**: `interleaveAttributes`/`deinterleaveAttribute` build F32, `bgu_tag_compat` strict like three.js (mixed F32/F64 → `None`), `unwrapUVs` new attribute F32 and `uw_remapAttribute` preserves all source kinds + `usage`/`name`/`gpuType`, remaps `morphAttributes`; `WorkerPool` (state), `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `WebGL/WebGPUTextureUtils.decompress` are stubs/placeholders (no workers/GL; `unwrapUVs`/`SceneOptimizer` got numeric-key / fast-path internals in perf rounds 15/17 but keep the placeholder surface); `Reprojection` has the CPU state/math (history UV, previous-depth reprojection, motion depth test, history reset/update) with its TSL node graph omitted; perf rounds 13/15/17: mergeGeometries 2.3×, mergeVertices bytes −52%, `getGeometryHash` 1.2×; 107 blocks |
| `webxr` | 13 | 13 | 14 | 30 | partial/surface: constants, labels, state machines, vertex/index generation, raycast math, OculusHandPointerModel geometry+pinch; DOM buttons, `navigator.xr`, session/controller events, GLTF loading, mesh creation are host hooks; 30/30 (w103 fixed the w99 failures/refusals) |
| `libs` | 20 | 0 | 0 | 0 | not started (vendored third-party JS: basis, chevrotain, draco, fflate, ktx-parse, lil-gui, meshopt, mikktspace, motion-controllers, potpack, stats, tween, utif, zstddec, …) |

## Stub list (surface-only or placeholder files)

Files that expose the three.js names but do not perform the real work:

- **No GPU / renderer**
  - `src/extras/PMREMGenerator.blood` / `BackgroundBlurGenerator.blood` — **not
    stubs anymore**: real GPU paths (w111/w115) over the renderer pipeline / recording
    GL stub, plus `PMREMGenerator.*With` renderer/pipeline variants (w157);
    `src/extras/CubeMapGenerator.blood` keeps pure math + recorded draws, with
    `fromTextureGpu` (w132, used by PMREM/BackgroundBlur) and `fromTextureWith`/
    `renderWith`/`compileCubemapShaderWith`/`compileEquirectangularShaderWith` (w157)
    as the real GPU paths.
  - `src/renderers/common/extras/PMREMGenerator.blood`, `CubeMapGenerator.blood`,
    `BackgroundBlurGenerator.blood` — `CubeMaterial` descriptors; TSL fragment graphs
    not reconstructed; `render()` records a request.
  - `src/renderers/common/Renderer.blood` — `init()`/`render()`→`pipelineRender()`
    wired; `compute`, parts of `_renderScene`, output/readback remain
    trait-style/hook surfaces; default `WebGPUDeviceOps` hooks are `.None`.
  - `src/renderers/common/Backend.blood`, `InspectorBase.blood`,
    `DirectRenderPipeline.blood`, `QuadMesh.blood` (`renderNodeMaterial` →
    `renderNodeMaterialQuad` w134; w157 made `QuadMesh.render` real —
    `renderNodeMaterialQuad` + `renderCommon` through `renderScene`),
    `PostProcessing.blood`, `CubeRenderTarget.blood` (`fromEquirectangularTextureGpu`
    real six-face conversion; w157 `bindRenderer`/`unbindRenderer` make the id-only
    `fromEquirectangularTexture` delegate to it when a pipeline is bound, otherwise it
    returns false; `clear` records flags),
    `Pipelines.blood`, `Bindings.blood` (`updateFor*` record passes/counters, w134),
    `RenderObject.blood` (parts), `RenderPipeline.blood`,
    `StandardDrawingPipeline.blood`, `RendererPipeline.blood` (surface),
    `Lighting.blood` (parts), `Info.blood` (parts), `Uniform.blood` (parts).
  - `src/renderers/WebGLRendererPipeline.blood` —
    real draw loop over the live scene graph + registry; GPU shadow depth pass
    (incl. VSM blur draws), light uniforms, compile, texture-unit replay,
    transmission RT reuse, custom `ShaderMaterial` program link, background
    ShaderLib draws, `Object3D.onBeforeRender`/`onAfterRender` wired; audit-33,
    audit-35 and audit-36 fixes landed (w92/w105/w110/w113); PMREM / equirect
    background / background blur / dfgLUT / colour space landed (w110–w117).
    w134/w140 display-node quad-pass API; w136 texture source fingerprint /
    `initTexture` / recursive struct uniforms; `compile` targetScene lights fixed in
    `304a3d6`; AUDIT-43/44/45 fixed (w148/w153/w156/w167); w163 perf round 14.
    Remaining caveats: plain `registerMesh` base params only, cube/data env
    `TextureRef` subtype, BatchedMesh textures caller-supplied, instanced morph
    texture, `registerInstancedMesh*` on pipeline, facade push-back limited,
    single material per object, no custom sort comparators, BackgroundBlur edge
    cases.
  - `src/renderers/webgpu/WebGPUBackend.blood` — backend surface + `WebGPUDeviceOps`
    hooks **with the render/compute/copy/texture/render-target lifecycle, uploads,
    managers, shader diagnostics and `createProgramFromBuildCode` implemented**
    (hook-driven, mock-device tested). `WebGPUMockDevice.blood` + `WebGPUFrame.blood`
    (w109) run an end-to-end frame; `nodes/WGSLNodeGraph.blood` (w112/w116/w120)
    traverses live TSL graphs (round 3: buffers/storage/uniform arrays/shadow/PMREM/
    environment/lights/lighting models); w143 fixes distinct texture names and the
    single DFG_LUT binding; w151 DFG_LUT stable id + distinct texture names;
    `WebGPURenderer` API surface landed in w147.
    Remaining: real JS `wgpu_*` glue is host-side; traversal leftovers
    (`OverrideContextNode` target-callback map, `SampleNode`/`LoopNode` JS body
    callbacks, performance on very large shared graphs, node hashes); descriptor path
    does not walk `Node`s; async pipeline creation synchronous; no cross-frame resource
    caching.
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
  - `src/renderers/gl/gl_stub.c` — recording stub (returns zeros for queries, records
    uniforms/draws/copies); it is the default/fallback backend and what the tests
    force. **The real native implementation is `gl_backend.c`** (EGL surfaceless +
    GLES3/GL3.3 on Mesa llvmpipe, stub fallback; `GlEgl.blood` helpers); the browser
    implementation is `web/gl_glue.js` (JS, wasm still blocked).
  - `src/nodes/*` — TSL expressions generate GLSL; `build_node` runs per-node `setup`,
    `TextureNode.generate` and `NodeMaterial.build` exist; `ShadowNode`/
    `ShadowFilterNode`, IES/Projector/RectArea/PointShadow/Hash/Range/UVUtils/
    anisotropy, `PMREMNode.setup` (`cubeTexture()`, w120), `DynamicLightsNode.setLights`
    (w120), `ClippingNode` (w103), `AssignNode` split-assign and `ColorSpaceNode`
    gamut/transfer (w132) and Denoise/TemporalReproject (w102/w113) are real graphs.
    Still partial: `build_node` does not call `LightsNode`'s `setup` directly,
    `TSLCore` partial, no `Matrix2` `NodeValue` variant, `StackNode`/closure builders,
    `MaterialX` CPU-only, `utils/Reprojection` TSL node graph omitted.
- **No device / host API**
  - `src/audio/*` — Web Audio host model (value descriptors; playback is the host's).
  - `src/renderers/webxr/*` — state only; XR objects are opaque handles.
  - `src/textures/CanvasTexture.blood`, `VideoTexture.blood`, `HTMLTexture.blood`,
    `VideoFrameTexture.blood`, `FramebufferTexture.blood` — dimension/id placeholders.
  - `src/loaders/ImageBitmapLoader.blood`, `ImageLoader.blood`, `TextureLoader.blood`,
    `AudioLoader.blood`, `FileLoader.blood` — host-callback shells (by design).
- **External modules not available**
  - `src/examples/jsm/exporters/DRACOExporter.blood` — prepare stage ported (w106); `encode()` needs a host `setEncoder` hook (external `draco_encoder` WASM); `parseAsync` returns `.None`.
  - Host-hook decoder boundaries (prepare/parse/container logic ported, codec is a `fn` hook): `DRACOLoader` (`decoder`), `3DMLoader` (rhino3dm JSON decode), `KTX2Loader` (Basis transcode, Zstd), `EXRLoader` (PIZ), `SPZLoader`/`KTX2Loader` (Zstd).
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
    LightProbeGrid*, LightMapper) — config/state + pure math, GPU work documented
    stubs; `lights/SunLightNode.blood` / `SunShadowNode.blood` build real TSL node
    graphs (commit `5df2a21`).
  - `src/examples/jsm/gpgpu/*` — CPU reference implementations, no TSL compute.
  - `src/examples/jsm/tsl/display/*` — all 49 present; pass nodes (SSGI, SSR, SSS,
    SMAA, TAAU, TemporalReproject, RecurrentDenoise, GTAO, MotionBlur, Outline,
    StereoPass, Transition, SSAO, FXAA) build `setup()` node graphs; `GodraysNode`,
    `BloomNode`, `DepthOfFieldNode`, `LensflareNode`, `DenoiseNode`,
    `TemporalReprojectNode`/`ReprojectedBeautyNode` build their real graphs
    (w95/w102/w113; w153 2-output MRT resolve, w159 `reproject`, w167 real
    accumulations; w155 `PixelationPassNode`/`LoopNode`/`traceLinear`/`SSAAPass`/
    `SharpenNode`; w169 `curlNoise`/`Discard`/`TAAUtils`/POM/HHW/
    `VolumetricLightingModel`). Documented gaps remain: TAAU history UV via
    `Reprojection` CPU state (TSL node graph omitted) and previous-depth fallback
    `depthDelta = 0`; `ReprojectedBeautyNode.update_history` simplified validity-flag
    path; `SpecularHelpers` placeholder T/B; `RecurrentDenoiseNode` neighbourhood
    stats/specular skew; SMAA lookup textures `None`; `OutlineNode` sprite variants;
    `OITPassNode` MRT; `boxBlur`/`hashBlur`/`depthAware*` loop graphs.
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

## Remaining gaps (honest list at snapshot HEAD `18a47c9`)

Status by area, with the remaining partial ports called out:

- **File coverage** — `src/` 623/766 (100% excluding 127 bundled shader files and
  16 folded/alias files); `examples/jsm/` 469/469 = 100% excluding `libs/`;
  `libs/` (20 vendored JS modules) intentionally not ported. Effective coverage 100%.
- **Test status** — verified **sweep v6** (`docs/VERIFICATION.md`, w260, `18a47c9`):
  **FINAL: sweep v6 clean (0 failures, 0 refused)** — 1,051 row-files / 906 distinct
  test files, **5,753 picked / 5,059 executed / 5,753 passed / 0 failed / 0 refused /
  0 skipped** (694 cached); all 23 EGL tests (`GlEgl` 6 + `GlEglBackend` 17) fresh
  pass on real Mesa EGL. The 3 sweep-v5 failures were fixed by w249-cityfix /
  w251-testroom; the 2 stale `Pmrem` tests by w258-pmremfix; w256-testwgslctx and
  w259-vclipfix landed the WGSL context/varying tests and varying dedupe. Current
  tree: 909 test files / 4,850 blocks (440,994 lines). Per-area blocks: renderers
  recursive 1,009 (webgl 294, common 183, webgpu 272, webgpu/nodes 99), nodes 555,
  materials 116, materials/nodes 78, tsl 480, postprocessing 105, generators 46.
  Eleven new test files (98 blocks) landed after sweep v4:
  `GeometryF32Contract_tests` (6), `HelperF32Contract_tests` (7),
  `AddonGeometryF32Contract_tests` (3), `TextureDuplicate_tests` (17),
  `TextureDuplicateUpload_tests` (4), `ClippingContext_tests` (13), `GlEgl_tests` (6),
  `GlEglBackend_tests` (17), `WGSLAssignRegression_tests` (7),
  `WebGPUBackend_descriptors_tests` (8), `CityGeneratorF32Contract_tests` (10, w252).
- **Audit-43/44/45** — fixed (see the audit summary above): quad-pass GLSL validity
  (w148/w153/w156), `ConditionalNode` statement branches + Denoise accumulations +
  resolve size (w167). Details in [renderer-webgl.md](renderer-webgl.md).
- **Audits 46–61** — reports in [audits/](audits/) for 46–61 (AUDIT-58 = PASS, 5 P2
  fixed by w243/w247; AUDIT-59 fixed by w248-a59fix; AUDIT-60 = PASS on w231/w236/w237
  with 2 P1 + 6 P2, P1s fixed by w246-a60fix; AUDIT-61 = PASS core, findings resolved
  by w256/w258/w259, remaining minor P2-3/4/5 notes). Fixes and open items summarized in the
  audit section above. Open at this snapshot: audit-48 P2-5 two iridescence models
  naming; audit-51 P2 duplicate-id `Const` nodes emit zero; audit-56 P2 extra
  Material/FunctionCall clones; **audit-58 remaining** (see [PORT_DEBT.md](PORT_DEBT.md)
  "Audit-58 P2 notes"): `Texture.to_copy` still copies base `compareFunction`
  (harmless), explicit standard-material texture refs unrepresentable, `TextureNode`
  type always `vec4`, `ToonLightingModel` gradientMap `.context` unmodelled;
  **audit-59 remaining**: `setupView` `lights.clone()` alloc, `spotLightMatrix` quirk,
  shadow-only write-back, id-0 geometry; **audit-60 P2s**: `graphKeyAppend` `.Context`
  ignores context fields other than child + `get_uv_node`, no `getTransformedUV`/`flipY`
  for implicit-UV textures, `forceUVContext`/gradientMap context. Audit-57 P1s/P2
  are fixed by w230-a57fix.
- **Matcap/context path gaps** — matcapUV `get_uv_node` is closed in GLSL (w231) and
  WGSL (w237); still missing: `UVUtils.replaceDefaultUV` legacy callback, three.js
  `forceUVContext`, gradientMap `.context(...)` override; `getTransformedUV`/`flipY`
  for implicit-UV textures (audit-60 P2); geometry `id == 0` hashed-key limitation for
  `WebGLAttributes.removeByPrefix("0/")` (w238) and `destroyGeometryById(0)`.
- **EventDispatcher callbacks** — `dispatchEvent` cannot invoke registered listeners
  in Blood 0.0.22: listener ids are stored and `addEventListener`/`removeEventListener`/
  `hasEventListener`/`listenerCount` behave as in three.js, but a `fn` pointer in
  `EventDispatcher` makes `Node` non-Clone (recursive `NodeKind` → `MaterialReference`
  → `Material` → `EventDispatcher`) and a module-level mutable registry is not
  expressible; hosts wire event-driven hooks through explicit callbacks.
- **No real GPU (WebGPU) / real GL** — the recording stub remains the default and
  fallback GL backend (what `blood test` forces via `gl_rec_reset`), and WebGPU
  frames still run against `MockWebGPUDevice` (no `wgpu_*` glue, no real WebGPU
  device). **But the WebGL side is no longer stub-only**: Phase B's native headless
  EGL/llvmpipe backend (`gl_backend.c`, `GlEgl.blood`) renders real frames on macOS
  + Homebrew Mesa 26.3.3 (Rounds 23–27), verified by `GlEgl_tests` 6/6 +
  `GlEglBackend_tests` 17/17. Still untested: an actual Linux VPS run, desktop GL
  3.3 fallback, wasm build (blocked on wasm32 clang / `wasm-ld`; `WebDemo.blood`
  entry + `web/gl_glue.js` covering all 173 ops exist).
- **Renderer frame path (WebGL)** — `WebGLRenderer.render()` runs the pipeline over
  the live scene graph, GPU shadow depth pass (incl. VSM blur), light uniforms,
  compile (incl. `targetScene` lights), texture-unit replay, transmission target
  reuse, custom `ShaderMaterial` program link, background Color/texture/cube/blurred
  draws, equirect `scene.background` → cube conversion, PMREM for
  `scene.environment` and `material.envMap` (incl. `fromSceneGpu` 6-face capture),
  `backgroundBlurriness`, `dfgLUT`, unlit colour space, id-0 geometry registry,
  facade mirrors, `setAnimationLoopHost`, `Object3D` render hooks; w134/w140
  display-node quad-pass API; w148/w153/w156/w167 quad-shader validity; w157
  `QuadMesh.render` real; w163 perf round 14 (texture upload ~9×, uniform upload
  2.4×); perf rounds 20/23B/23C (w176/w197/w213); Phase A F32 attributes (native f32
  upload bytes); real EGL rendering Rounds 23–27. Remaining (minor, see
  [renderer-webgl.md](renderer-webgl.md)): plain `registerMesh` stores base params only; cube/data environment `TextureRef`
  subtype; BatchedMesh batching textures caller-supplied; instanced morph texture;
  `registerInstancedMesh*` on pipeline only; facade→pipeline push-back limited;
  material arrays/groups, custom sort comparators, `Material.onBeforeRender`/
  `scene.onBeforeRender`, rect-area LTC uniform tables, skin/batching GL textures
  (host registers handles), program variants collapsed; `BackgroundBlur` edge cases
  (DataTexture/VideoTexture sources, PMREM backgrounds); `Texture.duplicate()` needed
  for cloned maps (built-in `.clone()` keeps `version == 0`).
- **New renderer (`common` / `webgpu` / `webgl-fallback`)** — `Renderer.init`/
  `render` → `pipelineRender`, animation loop + host rAF bridge, default
  `drawingPipelineProject` wired, `WebGLBackend.draw` wired, `WebGPUBackend`
  lifecycle + uploads/managers/diagnostics + `WGSLNodeBuilder` stateful codegen +
  `WebGPUMockDevice`/`WebGPUFrame` end-to-end frame (w109) + `WGSLNodeGraph` live
  TSL traversal rounds 1–3 (w112/w116/w120) + w151 DFG_LUT stable id / distinct
  texture names + w147 `WebGPURenderer` API surface (setAnimationLoop / host bridge /
  dispose) + `CubeRenderTarget.bindRenderer` (w157) + w194 WGSL statement emission +
  w209 boxing + w227 VarNode token; perf rounds 16/19/21. Remaining: real JS `wgpu_*`
  glue (host-side), traversal leftovers (`OverrideContextNode` target-callback map,
  `SampleNode`/`LoopNode` JS body callbacks, very large shared lighting graphs, node
  hashes), two iridescence models naming (audit-48 P2-5), duplicate-id `Const`
  nodes emit zero, descriptor-path materials not walking `Node`s, async pipeline
  creation synchronous, no cross-frame resource caching in the frame builder,
  `WebGLBackend` lifecycle hooks, simplified XR textures/transient
  attachments/texture-usage decisions, `Mat3`/`Mat4` boxing in `NodeValue`.
- **Nodes / TSL** — 226 files (555 blocks), TSL expressions generate GLSL,
  `NodeMaterial.build` invokes `LightsNode.setup`; real shadow/light graphs
  (`ShadowNode`, `ShadowFilterNode`, `IESSpotLightNode`, `ProjectorLightNode`,
  `RectAreaLightNode`, `PointShadowNode`, `Hash`/`RangeNode`, `PMREMNode.setup` with
  `cubeTexture()`, `ClippingNode`, `DynamicLightsNode.setLights`),
  Denoise/TemporalReproject/ReprojectedBeauty full (w124 ordered plans, w134/w140
  execution, w153 2-output MRT resolve, w159 `ReprojectedBeauty.reproject`, w167 real
  Denoise accumulations), `AssignNode` split-assign + `ColorSpaceNode` gamut/transfer
  (w132), w159 discarded-assign fixes in 17 nodes, w167 `ConditionalNode` statement
  branches, w169 9 TSL bug fixes, w194 statement emission (assignment-as-expression
  eliminated), w209 boxing (`Node` 360 B, `NodeKind` 80 B), w227 unnamed `VarNode`
  token. Open: `build_node` does not call `LightsNode.setup` directly, `TSLCore`
  partial, `StackNode`/closure builders, no `Matrix2` `NodeValue`, `MaterialX` TSL
  CPU-only, two iridescence models in one shader collide on preamble names.
- **TSL addon passes** — 73/73 files (480 blocks); pass graphs exist for the display
  nodes; `Godrays`/`Bloom`/`DOF`/`Lensflare`/`Denoise`/`TemporalReproject`/
  `ReprojectedBeauty` build real graphs; remaining: `Reprojection` TSL node graph
  omitted (CPU state only, so TAAU/TemporalReproject history UV come from CPU
  `Reprojection`), `TAAU` previous-depth fallback gives `depthDelta = 0` (no
  disocclusion when previous depth is missing), `ReprojectedBeautyNode.update_history`
  keeps the simplified validity-flag path, `SpecularHelpers` placeholder T/B handles,
  `RecurrentDenoiseNode` neighbourhood stats/specular skew, SMAA lookup textures
  `None`, `OutlineNode` sprite variants, `OITPassNode` MRT, `boxBlur`/`hashBlur`/
  `depthAware*` loop graphs.
  **Display host passes (w124, executed by w134/w140, hardened by w148/w153/w156/
  w167)** — `TemporalReprojectNode.updateBefore` and
  `DenoiseNode.updateBeforeWithCamera` return ordered plans with unique non-zero
  texture ids; `NodeFrame` dispatch, `renderNodeMaterialQuad`, `copyTextureToTexture`
  and `executePlan` run during `renderPipeline`; w153 registers Denoise attachment
  formats (`RGFormat` for `alpha`/`normal`/`depth`, `FloatType` for `depth`),
  Temporal 2-output MRT resolve/seed + full-size accumulate copies and MSAA
  quad-target resolve; w156 fixed `saturate`/`uv`/loop order/gnd order/Denoise tap
  ids/`tr_uniform` (1,289→20 uniforms); w167 fixed statement branches, Denoise
  accumulations and resolve size (434→297 KB). Remaining limits: camera snapshot
  near/far stay at defaults, temporal reprojection uses the CPU `Reprojection` state
  (no TSL history graph); the recording stub remains the default test backend (real
  EGL exists for the WebGL pipeline benches).
- **Loaders / exporters** — 73/73 loader files, 353 blocks (346/346 at sweep v4);
  w106/w118 upgrades (VRML/3MF/KTX2/DRACO/3DM/EXR); w131 OBJ P0/s/l fixes; w139 VRML
  tables; w141 GLTF refusal; w161/w165/w168 perf rounds 13/15/17 on
  exporters/utils/loaders (EXR, PLY, GLTF, OBJ, KTX2, mergeVertices, unwrapUVs,
  USDZ); Phase A F32 attributes (w200/w211, PLY `double` stays F64). Host-hook codec
  boundaries stay: DRACO decode, rhino3dm, Basis transcode, Zstd, EXR PIZ. Still
  partial: MaterialX→TSL, LWO3 tree builder (block classifier only), USDComposer
  features, GLTF decoder extensions, FBX NURBS/morph dict, TDS multi-material, TTF
  CFF, SVG CSS/gradients, PLY custom mapping; KTX2/EXR exporter render-target
  readback.
- **Addon families** — `pipelines` stub (MeshletBatch/createMeshlets/draw+resolve
  passes), `gpgpu` CPU-only (no TSL compute kernels), `lighting` GPU entry points
  stub, `transpiler` WGSL/TSL encoders + GLSLDecoder tokenizer-only, `physics`
  host hooks only, `utils` GPU/worker stubs, `csm` CSMShadowNode TSL graph not
  built, `generators` `create*Material` TSL node materials dropped,
  `postprocessing` pass state + render-path tests via GL stub (w142 ppfix, w152
  real `_cubeMesh`/`FullScreenQuad` mesh; no real renderer execution), `webxr`
  surface only, `interactive/HTMLMesh` surface only, `misc`
  GPUComputationRenderer/ProgressiveLightMapGPU surface only. All families are green
  on tests.
- **GPU-dependent generators** — `extras/PMREMGenerator` and
  `extras/BackgroundBlurGenerator` are real (w111/w115) and gained `*With` variants
  (w157); `extras/CubeMapGenerator` keeps the pure API + recorded plan with
  `fromTextureGpu` (w132) and `fromTextureWith`/`renderWith`/`compile*With` (w157) as
  the real GPU paths; `renderers/common/extras/*` keep descriptors/pure math.
- **Wasm** — `WebDemo.blood` entry + `web/gl_glue.js` (173 ops) exist; build blocked
  on `wasm-ld`/wasm32 clang.
- **Performance** — Rounds 1–27 are recorded in `bench/RESULTS.md` (Phase A
  checksum notes after Round 24; Round 25 re-measure; Round 26 raster levers + w222
  correction; Round 27 `Texture.duplicate()` real-map re-measure; Round 27 addendum
  WGSL checksum history). Summary: CPU geometry/math 1.7–34×, scene graph ~4.5–5×,
  loaders 2–10×, exporters up to ~300×, texture upload ~9×, uniform upload 2.4×,
  `renderBufferDirectFull` 1.49 µs vs three.js 1.67 µs, `projectObject+sort` 1000
  meshes 94 µs (faster than three.js 157.6 µs); `fullframe_bench` allocs/frame
  42,029 → 1,196 (off) / 96,366 → 4,124 (on); WGSL standard graph 413 ms → 18.8 ms
  / 63.2 MB, physical-all 284,530 allocs / 154.5 MB (was OOM >4 GB). Real CPU
  rendering (Mesa 26.3.3 llvmpipe, 8-core Apple Silicon): 300 meshes 640x360
  ~5–7 ms off / ~7–10 ms on (Round 25 6.27 / 9.37; Round 27 single run 5.01 / 7.23),
  front-end 11 % / raster 89 %; threads 2.35x; instancing 1.17–1.19x; material
  1.5–2.9x; shadows ~2x; resolution ~2x; merged front-end 0.044 ms. **Phase A
  removed the f64 attribute memory caveat** (4 B/elem); **Phase C removed the boxed
  NodeKind debt** (Node 360 B). Remaining ideas: `Mat3`/`Mat4` boxing, update-type
  strings, draw descriptor cache, index key string, Linux VPS run, desktop GL 3.3
  fallback, per-round lists in `bench/RESULTS.md`.
- **Audits** — reports `AUDIT-46.md` … `AUDIT-61.md` in [audits/](audits/)
  (AUDIT-58 = PASS, 5 P2 fixed by w243/w247; AUDIT-59 fixed by w248-a59fix;
  AUDIT-60 P1s fixed by w246-a60fix; AUDIT-61 = PASS core, findings resolved by
  w256/w258/w259, remaining minor P2-3/4/5 notes). AUDIT-32..45 survive only as
  summaries in this file (the
  session temp dir was lost): AUDIT-33 fixed by w92, AUDIT-34 by w95/w98/w102/w103,
  AUDIT-35 renderer P0/P1 by w105/w110, AUDIT-36 by w113, AUDIT-37 by w121/w122,
  AUDIT-38 by w120/w122, AUDIT-39 by the equirect/TIFF/VTK fixes, AUDIT-40 by w131 +
  the TemporalReproject id change, AUDIT-41 P1s 1–4 by w132 and 5–7 by w157,
  AUDIT-42 by test hardening + w141, AUDIT-43 P0/P1 by w148/w153/w156/w167,
  AUDIT-44 by w156, AUDIT-45 by w167; AUDIT-46–57 by the w173–w240 waves (audit-57
  P1/P2 fixed by w230-a57fix); AUDIT-58 P2s fixed by w243/w247 (remaining: gradientMap
  context, explicit standard-material texture refs, `TextureNode` type always vec4);
  AUDIT-59 fixed by w248-a59fix (remaining notes: `setupView` `lights.clone()` alloc,
  `spotLightMatrix` quirk, shadow-only write-back, id-0 geometry); AUDIT-60 = PASS on
  w231/w236/w237 with 2 P1 + 6 P2, P1s fixed by w246-a60fix; AUDIT-61 = PASS core
  with findings resolved by w256/w258/w259 (remaining minor P2s: P2-3
  `no_cache_depth` also disables cache lookup, P2-4 unguarded
  `graphCollectVaryingNodes` recursion, P2-5 plain-clip detection only sees
  `graphBuildVarying`).
- **Docs / test weak spots** — latest full sweep is sweep v6 (`18a47c9`, clean);
  sweep-v3/v4/v5 block counts in older tables are historical;
  some independent tests are type/string-level (TSL display pass checks were
  upgraded in w154, quad shaders by `ShaderValidity_tests` in w150/w156); audit
  reports AUDIT-32..45 exist only as summaries; `src/nodes/NODES_CORE.md` is refreshed
  for w159–w169 and w194/w209/w227 (NodeKind boxing, VarNode token, WGSL statement
  emission); `bench/RESULTS.md`
  Round 26 tables were measured with the black-map bug and are superseded by Round 27
  (except w222's corrected material-sweep numbers, which Round 27 reproduces).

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
   `mut` at call sites, `f64` for all JS numbers (float attribute storage is `F32`
   since Phase A — `Float32BufferAttribute.new*` / `from_f64`; never define
   `clone()`/`copy()` on a type, use `to_copy`/`duplicate()`), copy formulas literally (epsilon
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

At this snapshot (HEAD `18a47c9`, after w260) waves w173–w260 have landed
(Phase A f32 storage, Phase B native EGL/llvmpipe backend, Phase C boxing + w227
VarNode token, Phase D/E perf rounds 18–27, `Texture.duplicate()`, w230 audit-57
fixes, w231/w237 matcap context, w238 geometry-dispose leak fix, w239/w240/w241
tests, w243 audit-58 P2s, w245 sweep v5, w246 audit-60 fixes, w248 audit-59 fixes,
w249 city generator F32, w251 RoomEnvironment f32 expectations, w252 city F32
contract tests, w254 audit-59 regression tests, w256 WGSL context/varying tests,
w258 PMREM copy fix, w259 varying dedupe, w260 sweep v6), the verified **sweep v6**
at `18a47c9` covers the per-area suite clean (numbers in
[VERIFICATION.md](VERIFICATION.md)): **0 failed / 0 refused / 0 skipped**. A
whole-package `blood test` / `blood check` is still not run as one command — verify
your own files in a scratch copy. `blood-lint.json` still allows five rules.
Renderer verification findings from AUDIT-9/18/33/35/36/37/38/39/40/43/44/45/46–57
are fixed, AUDIT-41 P1s 1–7 are fixed (5–7 by w157), AUDIT-57's two P1s + P2 are
fixed by w230-a57fix, AUDIT-58's P2s are fixed by w243/w247, AUDIT-59 by
w248-a59fix, AUDIT-60's P1s are fixed by w246-a60fix, and AUDIT-61's findings are
resolved by w256/w258/w259 (remaining minor P2-3/4/5 notes); the remaining minor
gaps are listed in
[renderer-webgl.md](renderer-webgl.md), [renderer-webgpu.md](renderer-webgpu.md)
and above.
