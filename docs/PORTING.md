# Porting guide and per-module status

Companion to [../README.md](../README.md) and [../CONVENTIONS.md](../CONVENTIONS.md).
This file records, per module, how much of three.js **r189dev** is ported, how many
tests exist, the notable deviations, and which files are surface-only stubs.

All numbers below are a **snapshot** taken while parallel porting agents were still
landing files (2026-12-25). They drift upward; the commands at the bottom of this file
recompute them. Test counts are both `*_tests.blood` files and `test "..." { }` blocks.

## Summary

| Dir | three.js `.js` | Blood `.blood` | Test files | Test blocks | Blood source lines | Status |
|---|---:|---:|---:|---:|---:|---|
| `src/*.blood` (top level) | 8 | 8 | 2 | 13 | 1,176 | ported |
| `src/math` | 29 (24 top + 5 interpolants) | 22 | 21 | 223 | 6,575 | ported |
| `src/core` | 18 | 18 | 14 | 101 | 3,723 | ported |
| `src/objects` | 14 | 14 | 14 | 101 | 3,710 | ported |
| `src/cameras` | 6 | 6 | 6 | 34 | 776 | ported |
| `src/scenes` | 3 | 3 | 3 | 14 | 212 | ported |
| `src/lights` | 14 (12 top + 2 webgpu) | 12 | 9 | 31 | 945 | ported (webgpu lights in `src/nodes`) |
| `src/geometries` | 22 | 22 | 22 | 88 | 3,718 | ported |
| `src/materials` | 39 (19 top + 18 nodes + 2 manager) | 18 | 18 | 35 | 1,424 | top-level ported; NodeMaterials via `src/nodes` |
| `src/textures` | 17 | 17 | 5 | 24 | 1,249 | ported (DOM-backed types are placeholders) |
| `src/animation` | 14 (8 top + 6 tracks) | 14 | 14 | 78 | 3,814 | ported |
| `src/audio` | 5 | 5 | 5 | 24 | 921 | stubbed (host model) |
| `src/helpers` | 13 | 13 | 13 | 59 | 1,736 | ported (no GL) |
| `src/loaders` | 19 (16 top + 3 nodes) | 17 | 17 | 36 | 2,514 | ported top-level; `loaders/nodes` not ported |
| `src/extras` | 27 | 26 | 26 | 110 | 4,192 | partial (3 PMREM/Cube/Blur generators are placeholders) |
| `src/renderers` (top) | 5 | 6 | 2 | 28 | 2,911 | partial |
| `src/renderers/gl` | — | 1 + `gl_stub.c` | 1 | 2 | 264 | Blood-only FFI contract |
| `src/renderers/shaders` | 132 | 5 | 5 | 21 | 8,038 | ported (bundled) |
| `src/renderers/webgl` | 30 | 30 | 28 | 231 | 13,128 | partial (GL via `three.gl.Gl`) |
| `src/renderers/common` | 72 (incl. 9 nodes + 3 extras) | 68 (incl. 8 nodes + 3 extras) | 42 | 117 | 7,892 | partial |
| `src/renderers/webgl-fallback` | 12 | 13 | 6 | 32 | 4,068 | stubbed/partial (surface + hooks) |
| `src/renderers/webgpu` | 39 | 39 | 8 | 66 | 3,912 | partial (pure parts ported, backend surface/hooks) |
| `src/renderers/webxr` | 3 | 3 | 1 | 10 | 1,023 | stubbed/partial (state only) |
| `src/nodes` | 225 | 225 | 126 | 356 | 20,674 | partial/ported (see `NODES_CORE.md`) |
| `src/examples/jsm` (13 subdirs) | 489 across 37 subdirs | 187 | 134 | 549 | 51,767 | partial |

Repo totals at snapshot (05:25): **792** source files + **536** test files = **1,328**
`.blood` files, **~200,300 lines** (~150,350 source + ~49,980 tests), **2,383** test
blocks.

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

### `src/math` — 22 files vs 29 three.js

Ported: all top-level math files except `Matrix2.js` and `FrustumArray.js`; the five
`interpolants/*` files are merged into `Interpolant.blood` (Discrete, Linear, Cubic,
QuaternionLinear, Bezier). 21 test files, 223 blocks.

Deviations: `@derive(Copy)` on math structs, built-in `.clone()`, `to_copy()` instead
of `copy()`; out-params are `mut`; random methods take `std.rand.Rng`;
`Euler.order` is a `str` (so `Euler` is not `Copy`); `ColorManagement` fixes the
working space to linear-sRGB and `Color.copy` is `Color.copyFrom`; `Matrix2` absence
is also noted in `NODES_CORE.md` (`NodeValue` has no Matrix2 variant);
object/camera-dependent helpers (`expandByObject`, `setFromObject`, `project`,
`unproject`, `fromBufferAttribute`) are deferred.

### `src/core` — 18/18 files

Ported with 14 test files / 101 blocks. Key deviations (all in `Object3D.blood`,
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
14 (101 blocks), 6 (34), 3 (14), 9 (31).

Deviations: every subtype embeds its base (`object: Object3D`, `light: Light`,
`material: Material`); `Mesh.material` is a single `Material` (no array);
`LightShadow.camera` is a `ShadowCamera` enum (Orthographic/Perspective);
`CubeCamera` keeps its six `PerspectiveCamera`s in `cameras: Vec<_>` instead of
`children`; `BatchedMesh` stores its instance matrices/colours in flat arrays rather
than DataTextures; `SkinnedMesh`/`Skeleton` own their bones/bone inverses.

### `src/geometries` — 22/22, `src/materials` — 18 top-level

All geometry constructors keep three.js defaults; `parameters` are typed structs;
base `BufferGeometry` embedded as `geometry`. Materials embed
`material: three.materials.Material`; texture slots are owned
`Option<three.textures.Texture>` (deep-copied by `to_copy`, not aliased); `to_copy`
replaces `copy`; no `setValues` object-map helper. `Materials.js` barrel is skipped;
`materials/nodes/*` (NodeMaterial) is covered by the node system in `src/nodes`.

### `src/textures` — 17/17 (5 test files)

`Texture` is an owned value with a `TextureSource` value (no shared source);
`dispose()` calls an optional `on_dispose` function pointer instead of dispatching to
listeners; subtypes embed `texture: Texture`. DOM-backed subtypes
(`CanvasTexture`, `VideoTexture`, `HTMLTexture`, `VideoFrameTexture`,
`FramebufferTexture`) are data placeholders holding dimensions/ids — no canvas, video
or external framebuffer.

### `src/animation` — 14/14 (8 test files, 78 blocks)

`AnimationMixer` owns its root, actions (`Vec<AnimationAction>`) and bindings
(`Vec<PropertyMixer>`); `PropertyBinding` resolves by name paths on owned values (no
arbitrary JS object graph, no closures); tracks are in `src/animation/tracks/`.
`AnimationObjectGroup` is a value registry.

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
`JSON.parse`); `loaders/nodes/*` (`MaterialXLoader` etc.) not ported. 17 test files.

Deviations: no `fetch`/`XHR`/`Image`/`AudioContext`/`DOMParser`. `FileLoader`,
`ImageLoader`, `TextureLoader`, `AudioLoader` take host callbacks (`fn(url) -> Option<…>`)
and delegate IO; `Loader.loadAsync` (Promise) is not ported; `LoadingManager` is an
owned value (no `DefaultLoadingManager` global); `Cache` is a value; loaders embed
`loader: Loader`; `ObjectLoader`/`MaterialLoader`/`BufferGeometryLoader` parse the
`JsonValue` tree; `CompressedTextureLoader`, `CubeTextureLoader`, `DataTextureLoader`,
`ImageBitmapLoader` are config + host-callback shells.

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

`WebGLRenderer.blood` (939 lines) ports the facade: context/canvas parameters
(`WebGLCanvas` owned stand-in), size/pixel ratio, viewport/scissor, clear colour,
render-target state, animation loop, reset/dispose; GL calls go through
`three.gl.Gl`; `render`, `compile`, `renderBufferDirect` delegate to `three.webgl.*`.
`WebGLRenderTarget`, `WebGLCubeRenderTarget`, `WebGLArrayRenderTarget`,
`WebGL3DRenderTarget` are data structs. 2 test files, 28 blocks.

`src/renderers/gl/Gl.blood` is the `extern service Gl` (all WebGL2 ops as `gl_*`
imports); `gl_stub.c` is the auto-generated native link stub. Contract:
[renderer-webgl.md](renderer-webgl.md).

### `src/renderers/shaders` — 5 files covering 132 three.js files

`ShaderChunk.blood` (one `str` const per GLSL chunk, exact template text),
`ShaderLib.blood` (`ShaderDef { name, vertexShader, fragmentShader }` assembled from
chunks in JS order), `UniformsLib.blood`, `UniformsUtils.blood`, `DFGLUTData.blood`.
5 test files, 21 blocks. GLSL is plain text; `${...}` placeholders stay verbatim.

### `src/renderers/webgl` — 30/30 files (28 test files, 231 blocks)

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
the full renderer or DOM. The per-draw pipeline seams are the main remaining work.

### `src/renderers/common` — 67 files vs 72 (incl. 8 `nodes`, 3 `extras`)

Pure subsystems ported and tested: `Info`, `Lighting`, `CanvasTarget`, `ChainMap`,
`DataMap`, `Attributes`, `Geometries`, `Pipelines` helpers, `RenderList(s)`,
`RenderContext(s)`, `BlendMode`, `BufferUtils`, `Uniform`/`UniformsGroup`,
`Storage*`/`SampledTexture`/`Sampler`, `TimestampQueryPool`, `Animation`, and the
`nodes/*` uniform/sampler wrappers. 42 test files, 107 blocks.

Stubbed/partial: `Renderer.blood` ports the full state/configuration surface but
`render()`, `compileAsync()`, `compute()`, `_renderScene()`, `renderObject()`,
output/readback entry points are trait-style stubs that record arguments (the
subsystems it coordinates are in flux); `Backend.blood` is the abstract hook surface
with a `hooks` table; `Pipelines`, `Bindings`, `BindGroup`, `Pipeline`,
`RenderObject`, `RenderObjectPipeline`, `DirectRenderPipeline`, `QuadMesh`,
`PostProcessing`, `InspectorBase`, `RenderBundle(s)`, `CubeRenderTarget` are
surfaces/skeletons. `extras/PMREMGenerator`, `CubeMapGenerator`,
`BackgroundBlurGenerator` keep descriptors and pure math; the TSL fragment graphs are
not reconstructed (materials are `CubeMaterial` descriptors). Missing vs three.js:
`RenderPipeline.js` (renamed successor of PostProcessing), `StandardDrawingPipeline.js`,
`XRManager.js`, and `nodes/NodeManager.js` — see `renderer-webgpu.md` for the list of
not-ported behaviour. The top-level `WebGLRendererPipeline.blood` is the newest file
landing the draw-pipeline seam.

### `src/renderers/webgl-fallback` — 13 files vs 12

`WebGLBackend.blood` embeds `common.Backend` (`base`) and implements the backend
surface over `three.gl.Gl`; `WebGLTypes.blood` is an extra shared type file.
`GLSLNodeBuilder.blood` ports the WGSL/GLSL code-generation tables and pure
templates; `utils/*` port capabilities/extensions/state/attribute/texture utils,
several as stub/recorded GL state. 12 test files, 38 blocks.

### `src/renderers/webgpu` — 39/39 files (14 test files, 71 blocks)

Fully ported: all 23 descriptor files, `WebGPUConstants`, `WebGPUCapabilities`, and
the pure tables/decision helpers in `WebGPUUtils`, `WebGPUTextureUtils`,
`WebGPUAttributeUtils`, `WebGPUBindingUtils`, `WebGPUPipelineUtils`,
`WebGPUTexturePassUtils` (`MIPMAP_SHADER_SOURCE`, `FACE_MAT`),
`WebGPUTimestampQueryPool`, `nodes/WGSLNodeFunction` (hand-written parser, no regexps),
`WGSLNodeParser`, `BasicNodeLibrary`, `StandardNodeLibrary`, `WebGPURenderer` (thin
struct). `WGSLNodeBuilder` ports all tables and template helpers; the stateful builder
is stubbed. `WebGPUBackend.blood` is the backend surface + `WebGPUDeviceOps`
function-pointer hook table; render/compute/copy/managers are stubbed and specified in
[renderer-webgpu.md](renderer-webgpu.md).

### `src/renderers/webxr` — 3/3 files

State-only: `WebXRManager` keeps session/state/controller registry/camera rig;
`WebXRController` keeps target-ray/grip/hand groups and the pinch state machine;
`WebXRDepthSensing` keeps the occlusion mesh + external texture holder. XR/DOM
objects are opaque `u64` handles; `setSession` records the handle; renderer callbacks
and frame pose reads are the host's job. `update` takes plain `InputFrame` /
`InputSourceState` data.

### `src/nodes` — 225 files vs 225 (126 test files, 356 blocks)

Design and per-file list: [../src/nodes/NODES_CORE.md](../src/nodes/NODES_CORE.md).
One `Node` struct + `NodeKind` enum replaces the class hierarchy; `NodeBuilder` is a
single-pass GLSL-flavoured builder; `NodeValue` models raw JS values (no Matrix2);
`id` defaults to 0 and the builder assigns ids on entry (`Node.with_id` for stable
identity). Omitted: closures (`onUpdate`/`onReference`), `StackNode` callback
builders, `nodeProxy`/`Fn` chaining. Missing vs three.js: `Nodes.js`, `TSL.js`
(barrels), `fog/Fog.js`, `procedural/Checker.js`, `shapes/Shapes.js`.

### `src/examples/jsm` — 187 files vs 489 across 37 subdirs

| Subdir | three.js | Blood (source) | Test files | Blocks | Notes |
|---|---:|---:|---:|---:|---|
| `controls` | 9 | 9 | 9 | 95 | all ported; DOM events become explicit `on_*` handlers taking pointer state; controls embed `object`; no `connect()` to DOM elements |
| `curves` | 5 | 5 | 5 | 26 | NURBS curves/surfaces/volumes/utils, CurveExtras |
| `environments` | 3 | 3 | 3 | 8 | Room/Debug/Color environments as data |
| `exporters` | 8 | 9 | 5 | 33 | GLTF/OBJ/PLY/STL/USDZ ported; `KTX2Exporter`, `DRACOExporter`, `EXRExporter` are gap stubs (external `ktx-parse` / `draco_encoder` WASM / fflate + renderer readback unavailable); `ExportCommon.blood` helper |
| `geometries` | 9 | 9 | 8 | 27 | BoxLine, Convex, Decal, Loft, Parametric, RoundedBox, Teapot, Text (+`ParametricFunctions`) |
| `helpers` | 14 | 14 | 11 | 58 | all ported; GL draw helpers are value builders |
| `lines` | 10 | 7 | 6 | 30 | Line2, LineSegments2, LineGeometry, LineSegmentsGeometry, LineMaterial, Wireframe, WireframeGeometry2; `webgpu/*` (3 files) not ported |
| `loaders` | 73 | 23 | 17 | 74 | DDS, FBX (+FBXTree), Font, GCode, GLTF, HDR, IES, KTX, LUT3dl, LUTCube, MDD, MTL, OBJ, PCD, PDB, PLY, STL, TGA, XYZ (+LoaderUtil, XmlValue); IO via host callbacks; FBX/GLTF are large pure parsers. Not ported: DRACO, KTX2, EXR, Collada, USDZ, SVG, TTF, TIFF, VRML, TDS, LWO, PVR, RGBE/UltraHDR, 3MF, AMF, 3DM, BVH, MD2, NRRD, VOX, VTK, KSPLAT/SPLAT/SPZ/PLY Gaussian splats, MaterialX, LDraw, LUTImage, JXL, KMZ, HDRCube, GaussianSplat extensions |
| `math` | 11 | 11 | 11 | 39 | ConvexHull, MeshSurfaceSampler, Octree, Lut, … |
| `objects` | 13 | 13 | 13 | 59 | Sky, SkyMesh, Water, Water2Mesh, WaterMesh, Reflector, ShadowMesh, GroundedSkybox, GaussianSplat, Impostor, Lensflare, LensflareMesh, MarchingCubes — all ported (GL-dependent ones are value builders/placeholders) |
| `postprocessing` | 24 | 25 | 0 | 0 | EffectComposer + 23 passes ported as pass state/data (`Pass` embedded; `ComposerPass` enum replaces `instanceof`); `PostShaders.blood` helper; no tests yet, no renderer execution |
| `shaders` | 35 | 36 | 35 | 41 | all shader definitions as `str`/uniform tables; `ShaderEntry.blood` helper |
| `utils` | 23 | 23 | 11 | 59 | BufferGeometryUtils, CameraUtils, ColorUtils, GeometryUtils, SkeletonUtils, SceneUtils, SortUtils, LDrawUtils, GaussianSplatUtils, GeometryCompressionUtils ported; `WorkerPool`, `ShadowMapViewer`, `ShadowMapViewerGPU`, `unwrapUVs`, `SceneOptimizer`, `GutterFillGenerator`, `ImpostorAtlas`, `SeamStitchGenerator`, `MeshletGeometryUtils`, `Reprojection`, `WebGLTextureUtils`, `WebGPUTextureUtils` are stubs/placeholders (no workers/GL) |

Not started (24 subdirs, 0 files): `animation`, `capabilities`, `csm`, `effects`,
`generators`, `gpgpu`, `inspector`, `interaction`, `interactive`, `libs`, `lighting`,
`lights`, `materials`, `misc`, `modifiers`, `offscreen`, `physics`, `pipelines`,
`renderers`, `textures`, `transpiler`, `tsl`, `webxr`, and `Addons.js`.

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
    `RenderObject.blood` (parts), `Lighting.blood` (parts), `Info.blood` (parts),
    `Uniform.blood` (parts).
  - `src/renderers/webgpu/WebGPUBackend.blood` — surface + `WebGPUDeviceOps` hooks;
    render/compute/copy/managers stubbed. `webgpu/utils/*` — device-facing methods
    documented, not implemented; `nodes/WGSLNodeBuilder.blood` stateful builder stubbed.
  - `src/renderers/webgl-fallback/WebGLBackend.blood` — surface + hooks; some
    `utils/*` stub/recorded (`WebGLAttributeUtils`, `WebGLUtils`,
    `WebGLTimestampQueryPool`, `WebGLState` parts).
  - `src/renderers/webgl/WebGLObjects.blood` (122 lines), `WebGLShadowMap.blood`
    (CPU descriptors), `WebGLBackground.blood`, `WebGLTextures.blood` (DOM/canvas
    parts), `WebGLUniforms.blood`, `WebGLLights.blood`, `WebGLMorphtargets.blood` —
    documented stubs where three.js reaches into the full renderer/DOM.
  - `src/renderers/gl/gl_stub.c` — zeros; the real implementation is the JS/native glue.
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
    `WebGLTextureUtils.blood`, `WebGPUTextureUtils.blood` — placeholders.
  - `src/examples/jsm/loaders/KTXLoader.blood`, `DDSLoader.blood`, `HDRLoader.blood`,
    `IESLoader.blood` are **not** stubs: their container parsers are ported and tested;
    only the GPU upload/transcode step is outside Blood (the parse result is data).
- **Helpers by design**
  - `src/examples/jsm/exporters/ExportCommon.blood`, `loaders/FBXTree.blood`,
    `LoaderUtil.blood`, `XmlValue.blood`, `postprocessing/PostShaders.blood`,
    `shaders/ShaderEntry.blood`, `loaders/JsonValue.blood` — internal support files
    with no three.js counterpart.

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
8. **Update the docs.** Add the file to the per-module counts in this file and the
   layer table in [../README.md](../README.md) (or leave it to the integrator if the
   change is small). If the file changes a contract (FFI, hooks), update
   `docs/renderer-webgl.md` / `docs/renderer-webgpu.md` / `src/nodes/NODES_CORE.md`.

## Verification commands

```sh
# counts used in this document
for d in src/math src/core ...; do
  find "$d" -maxdepth 1 -type f -name '*.blood' ! -name '*_tests.blood' | wc -l
  find "$d" -maxdepth 1 -type f -name '*_tests.blood' | wc -l
  grep -rhE '^\s*test "' "$d"/*_tests.blood 2>/dev/null | wc -l
done

# three.js comparison (sparse clone with src + examples/jsm)
T=three
find "$T/src/$d" -name '*.js' | wc -l
find "$T/examples/jsm/$sub" -name '*.js' | wc -l

# checks
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test
blood lint
```

At the snapshot time the shared tree did **not** pass a whole-package `blood check`:
70 definitions were refused, mostly in files that were still landing (ownership
errors in `Loader.blood`, `VolumetricLightingModel.blood`, `WebGLBackground.blood`,
`WebGLPrograms_tests.blood`, plus a syntax error in an in-flight
`KTX2Exporter.blood`). That is expected while agents are mid-flight — verify your own
files in a scratch copy and re-run the whole-package checks once the tree settles.
