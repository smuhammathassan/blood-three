# AUDIT-52 — PORT DEBT Phase A: f32 attribute storage (w189 7487447 + w192 d23bcb9)

Independent read-only audit. Scratch copy of `d23bcb9`; probes and tests run only in scratch
(`blood` CLI via `~/.blood/bin`, `alarm` wrapped); scratch deleted. No repo files touched.

## Verdict

Storage layer, generators, core geometry math, objects and renderer upload/hash paths are
**correct and bit-exact vs three.js r189dev** (verified with a node/three.module.js probe:
Box/Sphere/Plane/Lathe position+normal+uv, computeVertexNormals indexed & non-indexed,
applyMatrix4/applyNormalMatrix — every f64-widened value matched exactly).
All suites pass. Three issues found, none in the new F32 hot paths:

| # | Sev | Where | Summary |
|---|-----|-------|---------|
| 1 | P1 | `BufferGeometryUtils.blood:35-46,148,341,537` | F32 and F64 are treated as *different array types* by `mergeGeometries` / `mergeAttributes` / `interleaveAttributes`; three.js sees Float32Array==Float32Array. Mixed-kind inputs (F32 generator geometry + F64 loader geometry) now return `None`. |
| 2 | P1 (latent) | `examples/jsm/objects/GaussianSplat.blood:302-308` | `gs_attr_f64` matches only `.F64`; an F32 attribute (three.js's own storage kind) silently yields an empty `Vec` → zero splats, no error. Works today only because `createGaussianSplatGeometry` still emits F64. |
| 3 | P2 (latent) | `examples/jsm/loaders/ColladaLoader.blood:662-665,702-705` | `collada_apply_morph` returns early / empty target data if position is F32. Latent (ColladaLoader still emits F64). |
| 4 | P2 perf | `objects/Mesh.blood:251-262` | `Mesh.raycast` F32 fast path copies+widens the whole position array to `Vec<f64>` per raycast (8 B/vertex heap alloc). Correct, but O(n) alloc per pick; documented in PORT_DEBT. |

---

## 1. AttributeArray.F32 coverage (grep: `is .F64`, `match *.array`, `AttributeArray`)

- Exhaustive `match` sites: compiler enforces `.F32` arms; all 984 `.F64` hits outside tests
  are either (a) `AttributeArray` matches that have `.F32`, (b) `UniformValue`/`JsonValue`
  `.F64` (unrelated enums), or (c) deliberate `new_default(.F64(Vec.new()))` empty placeholders.
- `is .F64` guards (18 non-test sites) all reviewed:
  - `core/BufferAttribute.blood:232,297,363` — `F64 || F32` ✓.
  - `core/BufferGeometry.blood:271,545,613,732` — F32 sibling blocks follow ✓ (bbox 296,
    sphere 556, indexed 672, non-indexed 779, normalize 856).
  - `objects/Mesh.blood:252,261` — handled (see P2 #4) ✓.
  - `exporters/GLTFExporter.blood:1141` — guarded by `!done` after F32 block ✓.
  - `examples/jsm/utils/BufferGeometryUtils.blood:108,660,749,791` — F64 fast paths; F32
    falls through to the generic `get_f64/set_f64` loops which are correct (slower) ✓.
  - `examples/jsm/utils/unwrapUVs.blood:1430` — F64 fast path, generic fallback ✓ (output
    is always F64, see gaps).
  - `examples/jsm/objects/GaussianSplat.blood:304` — **P1 #2**. `examples/jsm/loaders/ColladaLoader.blood:662,702` — **P2 #3**.
  - `core/Uniform.blood:51,67`, `MaterialXDocument.blood:1037` — `UniformValue`, unrelated.
- `BufferAttribute`: `len/get_f64/set_f64/kind` handle F32 (`set_f64` stores `to_f32`,
  RNE like Float32Array; `get_f64` widens exactly; `kind` → `.Float` so normalizationScale
  stays None). `from_f64`/`Float32BufferAttribute.new/new_default/new_count` correct.
  `to_copy`/`clone` clone the enum → F32 stays F32; `copyAt`, `applyMatrix3`, `set*`,
  `getComponent/setComponent`, `toArray/fromArray` go through `get_f64/set_f64` ✓.
- `BufferGeometry`: bbox/sphere F32 fast paths = three.js loops over f32 values; morph
  attrs go through the same helper; `toNonIndexed` preserves kind (three.js uses
  `array.constructor`); `setFromPoints` new position F32; new normal/tangent F32;
  clone/`to_copy` preserve kind via `geom_attribute_clone`→`to_copy` ✓.
  `applyMatrix4/applyNormalMatrix/transformDirection` F32 arms compute in f64 and store
  `to_f32` per component = three.js JS-number→Float32Array ✓.
- Objects: `InstancedMesh` instanceMatrix/instanceColor F32 (getMatrixAt/setMatrixAt/
  setColorAt via set_f64 ✓; no `.F64`-only readers left), `Sprite`, `Line`/`LineSegments`
  lineDistance, `BatchedMesh.bm_zero_array` preserves source kind, `Mesh` ✓. `Points`/
  `SkinnedMesh` only F64 empty placeholders.
- Renderers: `WebGLAttributes` `attributeFingerprint` (F32 hashes `f32.to_bits`; F64 hashes
  `to_bits(to_f32(v))` → identical for equal f32 values; both mix itemSize/count/version/
  normalized/gpuType; `attributeArrayKind` F32=8≠F64=1 so memo invalidates on kind swap),
  `attributeArrayBytes` (native LE f32), `bytesPerElement`=4, `byteLength`, `GLType`=FLOAT,
  `createBuffer/updateBuffer` emit the same bytes/GL calls as F64 ✓. `WebGLAttributeUtils`
  GLType/bpe/subArrayBytes F32 ✓. `GLSLNodeBuilder.getTypeFromAttribute` F32→float ✓.
  `WebGPUFrame.attributeFloatBytes` F32 emits native bits ✓ (uses `v.len()`, equals
  count*itemSize). `RenderObject.attributeArrayKindName` ✓. `StorageBufferAttribute` /
  `StorageInstancedBufferAttribute` default float = F32 ✓. `QuadMesh` quad = F32 ✓.
  `WebGLGeometries`/`WebGLBindingStates` only use `AttributeArray.len/get_f64` ✓.
- Examples: `ExportCommon.attr_is_float` ✓ (attr_normalize default 1.0 for floats ✓);
  `GLTFExporter` component type FLOAT + F32 fast path writes `f32.to_bits` and computes
  min/max from the same f32 values as three.js ✓; `PLYExporter` `_ => "float"` ✓;
  `OBJ/STL` read via `getX` ✓; `SceneOptimizer.attributeToHash` F32 == F64(narrowed) ✓;
  `EdgeSplitModifier.es_grow_array`, `SimplifyModifier.simp_attr_alloc` keep F32 ✓.
  `BufferGeometryUtils` alloc/copy F32 ✓ but tag compatibility — see P1 #1.
- Raycast: `Mesh`/`InstancedMesh` F32 covered; `Line/LineSegments/Points/Sprite/BatchedMesh`
  use generic getters ✓. Skinning/morph (`WebGLMorphtargets`, `nodes/Skinning`) read via
  `getX/getY/getZ`/`get_f64`; nodes never match `AttributeArray` ✓.

### P1 #1 — `mergeGeometries`/`mergeAttributes`/`interleaveAttributes` reject F32+F64
Repro (scratch probe, passes = bug reproduced): two `BoxGeometry(1,1,1)` geometries, one
with its position/normal/uv replaced by `BufferAttribute.new(.F64(sameValues), …)` (what
GLTFLoader/PLYLoader/OBJLoader/ColladaLoader still produce, `GLTFLoader.blood:587`,
`PLYLoader.blood:613`):
```
three.examples.utils.mergeGeometries([a, b], false)  // Blood: .None
```
three.js: both `Float32Array` → returns merged geometry. `bgu_tag` maps F32→0, F64→7 and
`mergeAttributes` (`:148`), `mergeGeometriesOpt` (`:341`), `interleaveAttributes` (`:537`)
reject `tag != t`. Since generators are now F32 while all loaders remain F64, any
"load model + merge with a built-in geometry" flow breaks (also `interleaveAttributes`).
Fix: canonicalise tags 0 and 7 to one compatibility class (e.g. `bgu_tag_compat(t) =
if t==7 {0} else t`), allocate F32 (tag 0) when either side is F32, and let
`bgu_copy_views_into` / `bgu_copy_into` narrow F64→F32 on the F32 dst (generic loop
already does). Keep `mergeVertices` output F32.

### P1 #2 — `GaussianSplat` silently empty on F32 geometry
`gs_attr_f64` (`GaussianSplat.blood:302-308`) does `match a.array.clone() { .F64(v) => v,
_ => Vec.new() }`. three.js splat geometry is Float32Array; after Phase A any user-built
F32 geometry (or loader migrated to F32) gives `centers/covariances/colors` length 0 →
`count = 0`, no error. Fix: `.F32(v) => v.iter().map(to_f64)` (or read through
`getComponent`), keep `.F64` arm. (`createGaussianSplatGeometry:148-150` should also
switch to `from_f64` so its own output is F32 and this path is exercised.)

### P2 #3 — ColladaLoader morph targets
`collada_apply_morph` `:662-665` `match baseAttr.array { .F64(a) => …, _ => return }`,
`:702-705` `_ => Vec.new()`. Latent today (Collada builder emits F64). Fix: add `.F32`
arms / use `getComponent`.

### P2 #4 — Mesh.raycast F32 copy
`Mesh.blood:251-262` allocates `Vec<f64>` of `count*3` per `_computeIntersections` call
and widens f32→f64 (documented). Fine for correctness (probe/tests pass), but a picking
hot path now pays an 8 B/vertex allocation. Fix (later): index the `Vec<f32>` directly in
the triangle loop, or template the loop on element type.

---

## 2. Fidelity vs three.js r189dev

Reference: `/…/opencode/three/src` + `build/three.module.js` run in node v22.

- Generators (16 files, incl. Polyhedron subclasses): all three.js generators accumulate in
  plain JS arrays and call `new Float32BufferAttribute(array)` once → single rounding at the
  end, exactly Blood's `from_f64`. Verified **exact equality** (f64-widened f32) for
  Box(2,3,4,2,2,2), Sphere(1,4,2), Plane(2,2,1,1), Lathe([(0,-.5),(.5,0),(0,.5)],4):
  position, normal, uv. Polyhedron uses JS arrays too (`PolyhedronGeometry.js:43-63`), so
  no intermediate-rounding divergence.
- `computeVertexNormals`: r189 **does** round per accumulation write — indexed loop reads
  `nA.fromBufferAttribute(normalAttribute, vA)` (f32), adds `cb` (f64), `setXYZ` writes
  f32 (`BufferGeometry.js:1058-1091`); non-indexed rounds `cb` once. Blood's F32 fast paths
  (`BufferGeometry.blood:672-717`, `779-822`) reproduce this exactly; `normalizeNormals`
  reads f32, normalizes in f64, stores f32. Probe: indexed → all
  `(-0.57735025882720947, …, +0.57735025882720947)`; non-indexed → `(0.45984825491905212,
  0.66045230627059937, -0.59358429908752441)` — bit-exact. (The task hint "round only at
  end" applies to older three.js, not r189.)
- `applyMatrix4/applyNormalMatrix/transformDirection`: probe Box translated (10,20,30) then
  rotX(0.3) → pos0 `(10.5, 10.57103157043457, 35.195926666259766)`, nrm0 `(1,0,0)` — exact.
- `computeTangents`: tan1/tan2 f64 accumulators + `setXYZW` f32 store, same as three.js
  (`BufferGeometry.js:1540+`); new tangent is F32.
- Fingerprint/bytes: F32 == F64(narrowed) hash and bytes (test + code); LE bytes
  `0.1f32 = CD CC CC 3D` verified; 4 B/element confirmed (`size_of<f32>()*len`).
  Note fingerprint intentionally does not mix array kind (safe: equal bytes ⇒ equal GPU data).
- Bounds: bbox/sphere F32 fast paths = three.js (`Box3.setFromBufferAttribute`,
  `computeBoundingSphere` center from f32 box, radius from f32 points).

## 3. Tests (w192) and regressions

- New tests are non-vacuous. Mutation check: changed the F32 arm of `applyNormalMatrix`
  scale to `1.0` in scratch → `BufferAttribute_tests` failed with
  `2.0 != 0.26726123690605164` at `BufferAttribute_tests.blood:361`. Tests assert exact
  widened-f32 constants and explicitly assert f64 values differ (`!= 1/sqrt(3)`,
  `!= nx*scale`), check array kind, memory `size_of`, native bytes, fingerprint equality.
  `Geometries_tests` loops all `Geometries.names()` checking kind/length/index type.
  Extrude/Lathe expectations updated to exact f32 roundings (not loosened).
- Suites run in scratch (all `rc=0`, 0 failed): core 117, geometries 90, objects 103,
  helpers 61, materials 115, renderers/common 170, renderers/webgl 244, renderers/webgpu 242,
  renderers/webgl-fallback 46, nodes 550, examples exporters 56, utils 99, modifiers 22,
  loaders 347, objects 75.
- Benches vs parent `262a2dc` (built from `git archive` into a second scratch):
  `bench_render` checksums identical (100/1000/600/100). `bench_geometry`: identical except
  f32-rounded values where the checksum reads geometry values: `Sphere.computeVertexNormals`
  -999.728→-999.730, `Sphere.computeBoundingSphere` 255000.000→255000.010 (50000 iters ×
  radius diff). `bench_geometry_utils`: 6 of 21 checksums shift in the last printed digit
  (≤5e-3 on ~1e6, i.e. ~1e-9 relative: f32 geometry attributes in Extrude/Tube/Edges/
  mergeVertices). No F64-path checksum changed; all shifts are the expected f32 rounding.

## 4. Remaining gaps (not regressions)

- `src/helpers/*`: 27 `.F64(...)` attribute constructors (Arrow/Axes/Box/Box3/Camera/
  DirectionalLight/Grid/HemisphereLight/Plane/PolarGrid/Skeleton/SpotLight) still F64.
  The 6 exact-f64 assertions listed in PORT_DEBT (AxesHelper_tests:20, CameraHelper_tests:
  44/64/89, GridHelper_tests:27, PolarGridHelper_tests:29) confirmed to exist and would
  need f32-rounded expectations before converting.
- `InterleavedBuffer.array` is still `Vec<f64>` (`core/InterleavedBuffer.blood`), and
  `InterleavedBufferAttribute`/`unwrapUVs.uw_remapAttribute` output F64.
- All `src/loaders/*` (GLTF, PLY, OBJ, STL, Collada, FBX, BufferGeometryLoader, …) and
  `examples/jsm/geometries/*`, `examples/jsm/objects/*` (Sky, Water, MarchingCubes,
  Lensflare, GaussianSplat), `GaussianSplatUtils.createGaussianSplatGeometry` still emit
  F64 → main driver of P1 #1.
- Morph attributes are plain `BufferAttribute`s so they follow the parent kind (F32 for
  generators/`toNonIndexed`, F64 from loaders); no separate float storage issue.
  Uniforms/matrices/colors are `f64` by design (JS numbers), unchanged.

## Files / line refs used
`core/BufferAttribute.blood` (21,32-99,144-168,232-421), `core/BufferGeometry.blood`
(271-320,450-455,545-570,613-880,885-900,983-991,1116-1120), `objects/Mesh.blood:251-262`,
`objects/InstancedMesh.blood:55-115`, `objects/BatchedMesh.blood:153-158,420`,
`renderers/webgl/WebGLAttributes.blood:74-140,204-214,384-462`,
`renderers/webgl-fallback/utils/WebGLAttributeUtils.blood:58-150`,
`renderers/webgpu/WebGPUFrame.blood:663-673`, `renderers/common/RenderObject.blood:490-499`,
`examples/jsm/utils/BufferGeometryUtils.blood:35-115,148,341,537,656-700`,
`examples/jsm/utils/SceneOptimizer.blood:81-105`, `examples/jsm/exporters/GLTFExporter.blood:
685-690,1124-1158`, `examples/jsm/loaders/GLTFLoader.blood:559-587`,
`examples/jsm/objects/GaussianSplat.blood:302-337`, `examples/jsm/loaders/ColladaLoader.blood:
655-720`, `docs/PORT_DEBT.md:16-72`.
