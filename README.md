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
the `three/` sparse clone described in [CONVENTIONS.md](CONVENTIONS.md).

## Status

Snapshot taken while parallel porting agents were still landing files (counts drift
upward; re-run the commands below for current numbers):

- **792** source `.blood` files and **536** `*_tests.blood` files = **1,328** files
- **~200,300 lines** total (~150,350 source + ~49,980 tests)
- **2,383** `test "..." { }` blocks
- **187** addon files under `src/examples/jsm/` (181 matching three.js files + 6
  internal helper files) out of 489 files in three.js `examples/jsm/`
- 1 C file: `src/renderers/gl/gl_stub.c` (link stub for the `gl_*` FFI imports)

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
| `src/math/*` (+ `interpolants/*`) | `src/math/` | 29 | 22 | ported (5 interpolants merged into `Interpolant.blood`; `Matrix2.js`, `FrustumArray.js` not ported) |
| `src/core/*` | `src/core/` | 18 | 18 | ported |
| `src/objects/*` | `src/objects/` | 14 | 14 | ported |
| `src/cameras/*` | `src/cameras/` | 6 | 6 | ported |
| `src/scenes/*` | `src/scenes/` | 3 | 3 | ported |
| `src/lights/*` (incl. `lights/webgpu/*`) | `src/lights/` | 14 | 12 | ported (the two `lights/webgpu` lights live in `src/nodes/IESSpotLightNode.blood`, `ProjectorLightNode.blood`) |
| `src/geometries/*` | `src/geometries/` | 22 | 22 | ported |
| `src/materials/*` (top-level) | `src/materials/` | 19 | 18 | ported (the `Materials.js` barrel is skipped; `materials/nodes/*` NodeMaterials are not ported as such — the node system lives in `src/nodes/`) |
| `src/textures/*` | `src/textures/` | 17 | 17 | ported (DOM-backed textures are data placeholders, see deviations) |
| `src/animation/*` (+ `tracks/*`) | `src/animation/` | 14 | 14 | ported |
| `src/audio/*` | `src/audio/` | 5 | 5 | stubbed — Web Audio is not available; value descriptors + host model only |
| `src/helpers/*` | `src/helpers/` | 13 | 13 | ported (no GL/DOM: draw calls are recorded) |
| `src/loaders/*` | `src/loaders/` | 19 | 17 | ported (`loaders/nodes/*` not ported; IO via host callbacks, extra `JsonValue.blood`) |
| `src/extras/*` (core, curves, lib) | `src/extras/` | 27 | 26 | partial — all pure math ported; `PMREMGenerator`, `CubeMapGenerator`, `BackgroundBlurGenerator` are surface-only placeholders (no GPU) |
| `src/renderers/*.js` (WebGLRenderer, targets) | `src/renderers/` | 5 | 6 | partial — facade + render targets ported; `render()`/`compile()` delegate to `three.webgl.*` / `three.gl.Gl` |
| `src/renderers/shaders/*` | `src/renderers/shaders/` | 132 | 5 | ported — bundled: `ShaderChunk` (all chunks as `str` constants), `ShaderLib`, `UniformsLib`, `UniformsUtils`, `DFGLUTData` |
| `src/renderers/webgl/*` | `src/renderers/webgl/` | 30 | 30 | partial — pure logic ported; all GL calls go through the `three.gl.Gl` extern service; some pipeline seams are stubbed/recorded |
| `src/renderers/common/*` | `src/renderers/common/` | 72 | 67 | partial — state/bookkeeping + pure subsystems ported; `Renderer.render()`, pipelines, bindings and GPU submission are stubs/hooks |
| `src/renderers/webgl-fallback/*` | `src/renderers/webgl-fallback/` | 12 | 13 | stubbed/partial — backend surface + hook contract over `three.gl.Gl` (`WebGLTypes.blood` is extra) |
| `src/renderers/webgpu/*` | `src/renderers/webgpu/` | 39 | 39 | partial — constants, descriptors, format tables, WGSL parser/builder tables ported; `WebGPUBackend` is a surface + `WebGPUDeviceOps` function-pointer hook table |
| `src/renderers/webxr/*` | `src/renderers/webxr/` | 3 | 3 | stubbed/partial — session/controller state only; XR objects are opaque `u64` handles |
| (Blood-only) WebGL2 FFI contract | `src/renderers/gl/` | — | 1 + `gl_stub.c` | extern service `three.gl.Gl` (`gl_*` imports) |
| `src/nodes/*` (TSL, node materials) | `src/nodes/` | 225 | 225 | partial/ported — node core, TSL operators, WGSL/GLSL node builder tables; some TSL-only pieces omitted (see `src/nodes/NODES_CORE.md`) |
| `examples/jsm/*` | `src/examples/jsm/` | 489 (37 subdirs) | 187 (13 subdirs) | partial — see below |

### `src/examples/jsm` addons

| Subdir | three.js | Blood | Status |
|---|---:---|---:|---:|---|
| `controls` | 9 | 9 | ported |
| `curves` | 5 | 5 | ported |
| `environments` | 3 | 3 | ported |
| `exporters` | 8 | 9 | partial — `GLTFExporter`, `OBJExporter`, `PLYExporter`, `STLExporter`, `USDZExporter` ported; `KTX2Exporter`, `DRACOExporter`, `EXRExporter` are gap stubs (external WASM/renderer dependency; their parsers/constants are kept) |
| `geometries` | 9 | 9 | ported |
| `helpers` | 14 | 14 | ported |
| `lines` | 10 | 7 | partial (`webgpu/*` subdir not ported) |
| `loaders` | 73 (incl. subdirs) | 23 | partial — DDS, FBX, GLTF, HDR, IES, KTX, MDD, MTL, OBJ, PCD, PDB, PLY, STL, TGA, XYZ, LUT, Font, GCode ported; DRACO/KTX2/EXR/USDZ/Collada/SVG/TTF/TIFF/VRML etc. not ported |
| `math` | 11 | 11 | ported |
| `objects` | 13 | 13 | ported |
| `postprocessing` | 24 | 25 | ported as pass state/data (no tests yet); `PostShaders.blood` is an internal helper |
| `shaders` | 35 | 36 | ported (`ShaderEntry.blood` is an internal helper) |
| `utils` | 23 | 23 | partial — pure utils ported; `WorkerPool`, `ShadowMapViewer*`, `unwrapUVs`, `SceneOptimizer`, GPU texture utils are stubs/placeholders |
| other 24 subdirs (`tsl`, `inspector`, `libs`, `lighting`, `csm`, `gpgpu`, `effects`, `generators`, `webxr`, `misc`, …) | 310+ | 0 | not started |

## Build and test

Requires Blood 0.0.22 (`blood --version`) and Clang 16+.

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test                      # run every test in the package
blood test src/math/Vector3_tests.blood   # one test file
blood check                     # type / ownership / effects check
blood lint                      # lint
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
  renderer. A Wasm build must instead supply the `gl_*` imports from JS glue and add
  `ld_flags: ["--allow-undefined", "--export-memory"]` (see
  [docs/renderer-webgl.md](docs/renderer-webgl.md)).
- The WebGPU backend does **not** need FFI: it uses a `WebGPUDeviceOps` table of
  function-pointer hooks (see [docs/renderer-webgpu.md](docs/renderer-webgpu.md)).
- While parallel porting agents are still landing files the shared tree may not pass
  `blood check` as a whole; verify your own files in a scratch copy (see
  CONVENTIONS.md "Verification").

## Key conventions

- **[CONVENTIONS.md](CONVENTIONS.md)** — Blood facts (v0.0.22), API translation rules
  (`new(...)`, `mut` receivers, `to_copy()`/built-in `.clone()`, out-params, `f64`,
  no `use` imports, full namespace paths), numeric care, per-wave conventions.
- **[docs/renderer-webgl.md](docs/renderer-webgl.md)** — the `three.gl.Gl` extern
  service contract (type mapping, slices/strings across FFI, canvas/context handles,
  JS glue skeleton, testing without a driver).
- **[docs/renderer-webgpu.md](docs/renderer-webgpu.md)** — WebGPU backend split:
  ported pure Blood vs `WebGPUDeviceOps` hook table vs documented-but-not-ported
  managers.
- **[src/nodes/NODES_CORE.md](src/nodes/NODES_CORE.md)** — TSL node core design:
  one `Node` struct + `NodeKind` enum replacing the class hierarchy, `NodeBuilder`,
  `NodeValue`, id rules and known gaps.
- **[docs/PORTING.md](docs/PORTING.md)** — per-module detail: files vs three.js, test
  counts, deviations, stub list, and how to add a new ported file.

## Known deviations from three.js

All are documented in the individual file headers and CONVENTIONS.md; the global ones:

- **No inheritance.** three.js subclasses (`Mesh extends Object3D`, `DirectionalLight
  extends Light`, `PerspectiveCamera extends Camera`, material subtypes, loaders,
  passes, controls, …) become structs embedding the base value (`object: Object3D`,
  `material: Material`, `loader: Loader`, `pass: Pass`, …) and forward/wrap the base
  methods. No virtual dispatch: per-object hooks are function pointers
  (`Object3D.raycast_fn`, `EventDispatcher` listeners, `Backend.hooks`,
  `WebGPUDeviceOps`).
- **Owned values, no shared references.** Textures, materials, geometries and scenes
  are owned values; assigning a texture to a material moves/clones it into the slot
  instead of aliasing. No `WeakMap` — per-object data lives in `std.Map<u64, T>`
  keyed by `id`.
- **No closures stored in fields.** Event listeners and callbacks are `fn(...)`
  function pointers taking a plain `Event { kind: str }`; host IO (fetch, image
  decode, audio decode) is passed as callbacks to `load`/`from_*` methods.
- **No DOM / WebGL / WebGPU / Web Audio / WebXR runtime.** No `document`, `Image`,
  `HTMLCanvasElement`, `fetch`, `Promise`, `navigator.gpu`, `AudioContext`. GPU work
  goes through the `three.gl.Gl` extern service (WebGL2) or the `WebGPUDeviceOps`
  hook table; DOM elements, XR objects and GPU handles are opaque `u64` ids. Audio is
  a value/host model. Loaders take host callbacks instead of doing network IO.
- **Value scene graph.** `Object3D.parent` is `parent_id: Option<u64>` (no parent
  pointer); `id` defaults to `0` (no module-level mutable counter; the node builder
  assigns fresh ids on entry — use `Node.with_id` for stable identity); `uuid` is
  empty/generated explicitly. No module-level singletons (`DefaultLoadingManager`,
  `AudioContext.getContext()`, `Cache` are passed or owned per caller).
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

## Roadmap / what's left

1. **Render pipeline seams** — finish `three.webgl.*` ↔ `WebGLRenderer` draw path
   (`render`, `compile`, `renderBufferDirect`, binding states, program cache) and the
   `three.renderers.common` `Renderer.render()` / `Pipelines` / `Bindings` /
   `RenderObject` bodies so a frame can be recorded end to end against `three.gl.Gl`.
2. **WebGPU backend lifecycle** — implement the documented pass/compute/copy/resource
   managers behind `WebGPUDeviceOps` hooks (`docs/renderer-webgpu.md` "Not ported"),
   and the WebGL fallback backend's hook bodies.
3. **Remaining addon loaders/exporters** — DRACOLoader, KTX2Loader, EXRLoader,
   ColladaLoader, USDZLoader, SVGLoader, TTFLoader, VRMLLoader, TDSLoader, … and the
   `examples/jsm` subdirs not started (`tsl`, `inspector`, `lighting`, `csm`, `gpgpu`,
   `effects`, `generators`, `webxr`, `libs`, …).
4. **Wasm JS glue** — the host glue implementing `gl_*` (WebGL2) and `wgpu_*` /
   `WebGPUDeviceOps` (WebGPU), element-handle tables, and the Wasm `package.blood`
   link flags; plus a native renderer on Blood's `pkg/gpu` as an alternative backend.
5. **GPU-dependent generators** — replace the placeholder `PMREMGenerator` /
   `CubeMapGenerator` / `BackgroundBlurGenerator` (both `extras` and
   `renderers/common/extras`) TSL fragment graphs and render passes once the node
   builder can emit them.
6. **Small gaps** — `Matrix2`, `FrustumArray`, `nodes/fog/Fog.js`,
   `nodes/procedural/Checker.js`, `shapes/Shapes.js`, NodeMaterials registration,
   postprocessing tests, `lights/webgpu` wrappers.

## Source layout

- `src/constants.blood`, `src/utils.blood`, `src/Three*.blood` — top-level constants,
  shared helpers and entry-bundle namespace maps.
- `src/math/`, `src/core/`, `src/objects/`, `src/cameras/`, `src/scenes/`,
  `src/lights/`, `src/geometries/`, `src/materials/`, `src/textures/`,
  `src/animation/`, `src/audio/`, `src/helpers/`, `src/loaders/`, `src/extras/` —
  one `.blood` file per three.js file, plus `*_tests.blood` siblings in the same
  namespace.
- `src/renderers/` — renderer facades, `shaders/`, `webgl/`, `common/`,
  `webgl-fallback/`, `webgpu/`, `webxr/`, and the Blood-only `gl/` FFI service.
- `src/nodes/` — TSL node system (see `src/nodes/NODES_CORE.md`).
- `src/examples/jsm/` — addons (controls, loaders, exporters, postprocessing, …).
- `CONVENTIONS.md`, `docs/`, `package.blood`.
