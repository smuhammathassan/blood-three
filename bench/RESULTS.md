# Blood port — benchmark suite results

Micro-benchmarks for the `three` Blood port (three.js r188/r189dev port, Blood 0.0.22).
Each file prints one line per benchmark: median and best ns/op over 5 timed samples
(plus a warm-up run), the iteration count, and a checksum so dead-code elimination or
wrong work is visible. `alloc_bench` additionally reports `std.perf.heap_allocs()` and
`std.perf.heap_bytes()` per op.

## How to run

```sh
bench/run.sh                # all four suites, release mode
bench/run.sh math raycast   # selected: math | geometry | raycast | alloc
```

`bench/run.sh` runs `blood run --release <namespace>.main` from the repo root.
(`blood run FILE.blood` is single-file *script* mode and cannot see the `three`
package, so the entry-symbol form is the one that works.) The bench files live in
their own workspace package, `bench/package.blood` (`three_bench`), declared in the
root `workspace.blood` next to the `three` package.

| file | namespace / entry | what it measures |
|---|---|---|
| `bench/math_bench.blood` | `bench_math.main` | Vector3 add/dot/cross/normalize/applyMatrix4/applyQuaternion, Matrix4 multiply/compose/decompose/invert/makeRotationFromEuler, Quaternion slerp (trig + near branch)/multiply/setFromRotationMatrix, Color setHex/getHex/sRGB conversions/setHSL/getHSL/lerpHSL/setStyle |
| `bench/geometry_bench.blood` | `bench_geometry.main` | BoxGeometry / SphereGeometry builders, computeVertexNormals, computeBoundingBox, computeBoundingSphere, mergeVertices |
| `bench/raycast_bench.blood` | `bench_raycast.main` | `Mesh.raycast` on BoxGeometry (hit / bounding-sphere miss / bounding-box near miss / 16-ray grid) and SphereGeometry, `Raycaster.intersectObject` |
| `bench/alloc_bench.blood` | `bench_alloc.main` | allocation-sensitive loops: math loops (expect 0 allocs), Vec growth, geometry builders, computeVertexNormals / computeBoundingSphere, raycast, `getAttribute` |

## Machine and measurement conditions

- Apple M1 (8 cores, arm64), 8 GB RAM, macOS 26.4.1 (Darwin 25.4.0), Blood 0.0.22 (#609f4152), `--release` build.
- **The machine was shared with other agents' compiles/tests during the whole session**
  (load average 22–150 on 8 cores). Wall-clock ns/op is inflated and noisy — medians
  swing 2–5× between samples. Use `best` for comparisons and the allocs/bytes columns
  (deterministic) as the hard numbers. The "final run" tables below are one
  `bench/run.sh` pass at load ≈ 28; the before/after section uses paired runs taken
  back-to-back under the same (higher) load.
- Trig / `pow` heavy rows (`Quaternion.slerp`, `Color.*` sRGB conversions,
  `makeRotationFromEuler`) are dominated by `std.f64.acos/sin/pow` cost in this
  environment (probe with `--opt 3`: `sqrt` ≈ 3 ns, `acos` ≈ 75 ns, `sin` ≈ 140 ns,
  `pow` ≈ 180 ns); the port code around them is a handful of flops.

## math_bench — final run

| benchmark | median ns/op | best ns/op | iters | checksum |
|---|---:|---:|---:|---:|
| Vector3.add | 6.409 | 3.307 | 20 000 000 | 38250036.0 |
| Vector3.dot | 7.974 | 2.740 | 20 000 000 | 38250000.0 |
| Vector3.cross | 19.629 | 10.159 | 20 000 000 | 0.0 |
| Vector3.normalize | 8.035 | 3.719 | 10 000 000 | 35723278.038 |
| Vector3.applyMatrix4 | 82.693 | 70.674 | 20 000 000 | 333001650.766 |
| Vector3.applyQuaternion | 84.663 | 76.023 | 20 000 000 | 106163274.287 |
| Matrix4.multiply | 108.621 | 90.516 | 5 000 000 | 2341839.469 |
| Matrix4.compose | 14.860 | 7.860 | 10 000 000 | 63421643.359 |
| Matrix4.decompose | 44.659 | 25.368 | 2 000 000 | 1378535.893 |
| Matrix4.invert | 284.727 | 240.006 | 5 000 000 | 18335476.307 |
| Matrix4.makeRotationFromEuler | 170.614 | 124.489 | 5 000 000 | 8846700.966 |
| Quaternion.slerp | 584.863 | 423.122 | 2 000 000 | 5622223.881 |
| Quaternion.slerp (near, lerp+normalize) | 1391.734 | 1137.006 | 2 000 000 | 1332732.157 |
| Quaternion.multiply | 4.931 | 3.635 | 20 000 000 | 70128155.917 |
| Quaternion.setFromRotationMatrix | 15.908 | 10.206 | 10 000 000 | 6774270.363 |
| Color.setHex (sRGB) | 939.093 | 796.633 | 5 000 000 | 856842.596 |
| Color.getHex (sRGB) | 649.527 | 626.262 | 5 000 000 | 208339768500000.0 |
| Color.convertSRGBToLinear+LinearToSRGB | 1401.958 | 1029.747 | 5 000 000 | 25088330.677 |
| Color.setHSL | 59.630 | 46.908 | 2 000 000 | 4080199.25 |
| Color.getHSL | 16.563 | 11.856 | 5 000 000 | 15088008.337 |
| Color.lerpHSL | 213.740 | 157.489 | 1 000 000 | 4079697.447 |
| Color.setStyle (#rrggbb) | 609.766 | 557.337 | 1 000 000 | 168834.309 |

Reading the rows: `Vector3.add` / `dot` / `normalize`, `Matrix4.compose`,
`Quaternion.multiply` are a few ns (what an uncontended iteration costs);
`applyMatrix4` / `applyQuaternion` / `Matrix4.multiply` / `invert` are pure flop loops
that are inflated ~3–5× by CPU contention here; the `Color.*` and `slerp` rows are
dominated by `std.f64.pow` / `acos` / `sin` as noted above.

## geometry_bench — final run (after optimization round)

| benchmark | median ns/op | best ns/op | iters | checksum |
|---|---:|---:|---:|---:|
| BoxGeometry.new(1,1,1,1,1,1) | 3 941 | 2 476 | 200 000 | 24990000.0 |
| BoxGeometry.new(2,2,2,8,8,8) | 52 655 | 51 806 | 20 000 | 49674000.0 |
| SphereGeometry.default() (32x16) | 170 339 | 135 990 | 20 000 | 57222000.0 |
| SphereGeometry.new(64x32) | 821 165 | 674 728 | 5 000 | 54697500.0 |
| BoxGeometry(8^3).computeVertexNormals | 658 797 | 555 571 | 5 000 | 25500.0 |
| SphereGeometry(32x16).computeVertexNormals | 949 756 | 613 938 | 2 000 | -999.728 |
| SphereGeometry(32x16).computeBoundingBox | 89 394 | 73 942 | 50 000 | 255000.0 |
| SphereGeometry(32x16).computeBoundingSphere | 111 433 | 99 364 | 50 000 | 255000.0 |
| mergeVertices(Box 4^3 non-indexed) | 404 283 | 374 137 | 2 000 | 1535100.0 |

## raycast_bench — final run (after optimization round)

| benchmark | median ns/op | best ns/op | iters | checksum |
|---|---:|---:|---:|---:|
| Mesh.raycast box(4^3) hit | 115 799 | 76 892 | 2 000 | 102000.0 |
| Mesh.raycast box(4^3) miss (bounding sphere) | 86.7 | 35.7 | 200 000 | 1020000.0 |
| Mesh.raycast box(4^3) near miss (bounding box) | 34.6 | 28.9 | 50 000 | 255000.0 |
| Mesh.raycast box(4^3) 16-ray grid (per 16 rays) | 1 619 715 | 1 158 692 | 2 000 | 897600.0 |
| Mesh.raycast sphere(32x16) hit | 417 541 | 88 606 | 500 | 12827.911 |
| Raycaster.intersectObject (no hook) | 180.5 | 66.2 | 200 000 | 1020000.0 |

## alloc_bench — final run (after optimization round)

| benchmark | median ns/op | allocs/op | bytes/op | iters |
|---|---:|---:|---:|---:|
| Vector3 add/cross/normalize/applyMatrix4/applyQuaternion | 296 | 0 | 0 | 500 000 |
| Matrix4 compose/multiply/decompose/invert + slerp | 2 041 | 0 | 0 | 200 000 |
| Color setHex/getHex/getHSL/lerpHSL | 4 515 | 0 | 0 | 200 000 |
| Vec<f64>.push (growing) | 0.57 | 0 | 20.97 | 100 000 |
| BoxGeometry.new(4^3) build+getAttribute | 62 734 | 13.0 | 24 560 | 2 000 |
| SphereGeometry.default() build+getAttribute | 348 145 | 12.0 | 86 856 | 2 000 |
| SphereGeometry(32x16).computeVertexNormals | 1 078 339 | 2.02 | 27 091 | 500 |
| SphereGeometry(32x16).computeBoundingSphere | 169 232 | 0.005 | 36.7 | 2 000 |
| Mesh.raycast box(4^3) hit | 172 299 | 0.028 | 50.2 | 500 |
| BufferGeometry.getAttribute(position) (1280 verts) | 3 498 | 1.001 | 13 476 | 20 000 |

## Optimization round: before → after

All checksums were identical before and after (math, geometry, raycast, alloc).

### What was changed (formulas untouched)

1. **`src/objects/Mesh.blood` — raycast attribute copies (the big one).**
   `getVertexAttribute` fetched the attribute with `Map.get`, which *clones* the whole
   `BufferAttribute` (including its `Vec`), and `_computeIntersections` fetched
   `uv`/`normal`/`uv1` the same way, plus cloned the `index` and `groups`. So every
   raycast copied the index array, uv/normal arrays and — 3× per triangle — the whole
   position array: **~615 allocations and 2.4 MB per raycast** on a 4×4×4 box.
   Now: `getVertexAttribute` reads through `Map.get_view` (borrow), morph attributes are
   borrowed views too, and `_computeIntersections` borrows `geometry.index`, `groups`,
   and the position attribute **once per raycast**, passing the position view into
   `mesh_checkGeometryIntersection` (with the morph-target path kept for meshes that
   have position morphs). The uv/normal reads in `mesh_checkGeometryIntersection` still
   go through `getVertexAttribute` (now copy-free).
2. **`src/core/BufferGeometry.blood` — read-only attribute views + fewer copies.**
   `computeBoundingBox` / `computeBoundingSphere` borrow `position` via `get_view`
   instead of deep-copying it. `computeVertexNormals` borrows `position` and `index`
   once, owns the normal attribute for the whole computation (one copy instead of five
   `geom_attr` + `setAttribute` round trips), normalizes it in place (same math as
   `normalizeNormals`), and writes it back once. `toNonIndexed` /
   `geom_convert_buffer_attribute` read the source attribute through a view instead of
   copying the source array.
3. **`src/core/BufferAttribute.blood` — `AttributeArray.set_f64` hot path.**
   The `value.to_i64()` truncation is only computed in the integer variants now; the
   `F64` branch stores the value directly (still `match move` so the payload is written
   back, as the compiler requires).
4. **`src/geometries/BoxGeometry.blood` / `SphereGeometry.blood` — pre-sized buffers.**
   `vertices`/`normals`/`uvs`/`indices` (and Sphere's `grid`) are created with
   `Vec.with_capacity` using the exact vertex/index counts, so the builders no longer
   grow-and-copy their Vecs several times per geometry.

### geometry_bench — before → after (ns/op)

| benchmark | before best | after best | before median | after median |
|---|---:|---:|---:|---:|
| BoxGeometry.new(1,1,1,1,1,1) | 13 758 | 10 096 | 20 588 | 11 113 |
| BoxGeometry.new(2,2,2,8,8,8) | 195 849 | 64 715 | 260 154 | 97 245 |
| SphereGeometry.default() (32x16) | 431 382 | 250 322 | 437 325 | 425 601 |
| SphereGeometry.new(64x32) | 965 925 | 1 150 019 | 1 537 233 | 1 239 768 |
| BoxGeometry(8^3).computeVertexNormals | 921 539 | 715 814 | 1 100 220 | 1 231 314 |
| SphereGeometry(32x16).computeVertexNormals | 1 025 888 | 913 607 | 1 540 671 | 1 268 567 |
| SphereGeometry(32x16).computeBoundingBox | 95 785 | 79 014 | 140 107 | 85 520 |
| SphereGeometry(32x16).computeBoundingSphere | 152 028 | 48 690 | 182 187 | 125 283 |
| mergeVertices(Box 4^3 non-indexed) | 473 239 | 356 355 | 560 988 | 652 353 |

(Noisy under load; `SphereGeometry.new(64x32)` and the median of `mergeVertices` are
within noise. The allocation counts below are the reliable measure.)

### raycast_bench — before → after (ns/op)

| benchmark | before best | after best | speed-up (best) |
|---|---:|---:|---:|
| Mesh.raycast box(4^3) hit | 1 147 274 | 33 529 | 34× |
| Mesh.raycast box(4^3) 16-ray grid (per 16 rays) | 13 142 963 | 1 516 977 | 8.7× |
| Mesh.raycast sphere(32x16) hit | 7 806 949 | 318 097 | 24× |
| Mesh.raycast box(4^3) miss (bounding sphere) | 23.4 | 21.6 | unchanged (early out) |
| Mesh.raycast box(4^3) near miss (bounding box) | 22.4 | 21.5 | unchanged |
| Raycaster.intersectObject (no hook) | 13.5 | 9.6 | unchanged (walk/sort only) |

### alloc_bench — allocations and bytes per op, before → after

| benchmark | allocs/op before → after | bytes/op before → after | median ns/op before → after |
|---|---|---|---|
| Vector3 add/cross/normalize/applyMatrix4/applyQuaternion | 0 → 0 | 0 → 0 | 177 → 482 (noise) |
| Matrix4 compose/multiply/decompose/invert + slerp | 0 → 0 | 0 → 0 | 1 197 → 1 982 (noise) |
| Color setHex/getHex/getHSL/lerpHSL | 0 → 0 | 0 → 0 | 2 832 → 4 075 (noise) |
| Vec<f64>.push (growing) | 0 → 0 | 21.0 → 21.0 | 1.07 → 0.59 |
| BoxGeometry.new(4^3) build+getAttribute | **42 → 13** | **49 848 → 24 560** | 43 830 → 31 448 |
| SphereGeometry.default() build+getAttribute | **57 → 12** | **202 432 → 86 856** | 477 818 → 351 035 |
| SphereGeometry(32x16).computeVertexNormals | **6.11 → 2.02** | **73 506 → 27 091** | 1 188 889 → 1 103 439 |
| SphereGeometry(32x16).computeBoundingSphere | **1.03 → 0.005** | **13 566 → 37** | 172 248 → 131 489 |
| Mesh.raycast box(4^3) hit | **615 → 0.028** | **2 502 061 → 50** | 1 400 867 → 224 984 |
| BufferGeometry.getAttribute(position) (1280 verts) | 1.003 → 1.001 | 13 481 → 13 476 | 4 627 → 4 839 |

Remaining allocations after the round are the geometry's own attribute/index buffers
(and the one copy that the public `getAttribute` / `getIndex` API is specified to
return), not avoidable work inside the algorithms. Math loops are and were
allocation-free.

## Tests (scratch copy with the optimized files)

```
blood test src/core src/objects src/geometries src/examples/jsm/utils/BufferGeometryUtils_tests.blood
  ok listed=0 picked=313 executed=313 passed=313 failed=0 skipped=0 refused=0
blood test src/math
  ok listed=0 picked=249 executed=249 passed=249 failed=0 skipped=0 refused=0
```

## Round 2 — scene graph, animation, renderer pipeline

New suites (same harness/format as round 1, now also printing `allocs/op` and
`bytes/op` via `std.perf.heap_allocs/heap_bytes`):

| file | namespace / entry | what it measures |
|---|---|---|
| `bench/scene_bench.blood` | `bench_scene.main` | `Object3D.updateMatrixWorld` (clean / forced / root-dirty over a 129-node tree), `updateMatrix`, `traverse`, `traverseVisible`, `getWorldPosition`, `lookAt` |
| `bench/animation_bench.blood` | `bench_animation.main` | `AnimationMixer.update` with 1 vector track / 1 quaternion track / a 10-track rig, `Interpolant.evaluate` (linear, quaternionLinear), `PropertyMixer.accumulate+apply` |
| `bench/render_bench.blood` | `bench_render.main` | `projectObject` over a 100-mesh scene (sortObjects), `renderObjects` for a 100-item list, `renderBufferDirectFull` for one draw (GL stubbed, `provide { three.gl.Gl, three.webgl.TexGl.Live }`; `bench/package.blood` now declares `allow_ffi: true` on the `three` dep) |

`bench/run.sh` accepts `scene`, `animation`, `render` (and runs them by default).
The machine was heavily loaded (other agents) during these runs; medians swing 2–4×,
so `best` and the deterministic allocs/bytes columns are the numbers to compare.

### (1) Object3D — `src/core/Object3D.blood`

No changes were needed: the scene-graph walk is already allocation-free (0 allocs/op
for `updateMatrixWorld`, `updateMatrix`, `traverse`, `getWorldPosition`, `lookAt`;
the ~0.001 allocs/op reported for the 129-node tree rows is the bench's own
tree-building amortised over 50 000 iterations). Cost is ~30–40 ns per node at low
load, i.e. `Matrix4.compose` + `Matrix4.multiplyMatrices` per node — nothing else is
copied (children are walked by borrow; `parentWorld`/`invert` only runs for a node
with `parent_id` calling `updateWorldMatrix(true, …)` directly).

| benchmark (129-node tree) | before best ns/op | after best ns/op | allocs/op | checksum |
|---|---:|---:|---:|---:|
| updateMatrixWorld (clean, force=false) | 4 833 | 20 683* | 0.000 | 0.000 |
| updateMatrixWorld (force=true) | 4 195 | 26 410* | 0.001 | 21.432 |
| updateMatrixWorld (root dirty -> subtree) | 5 222 | 15 757* | 0.001 | 21.432 |
| updateMatrix (compose) | < 1 | < 1 | 0.000 | 9.542 |
| traverse | 922 | 2 539* | 0.001 | 255000.000 |
| traverseVisible | 1 096 | 1 666* | 0.001 | 255000.000 |
| getWorldPosition (leaf) | 96 | 69 | 0.000 | 24.390 |
| lookAt (root) | 633 | 450 | 0.000 | 2.850 |

*identical code before/after — the difference is machine load (the after-run was
taken while load was much higher). Checksums identical.

### (2) Animation — `src/animation/PropertyMixer.blood`, `AnimationMixer.blood`, `src/math/Interpolant.blood`

What was changed (formulas untouched):

1. **`PropertyMixer.apply` / `saveOriginalState`**: the blended value was copied out
   with `pm.buffer.slice(...)` (one `Vec` allocation per binding per frame). Now a
   stack `[f64; 16]` buffer is used for `valueSize <= 16` (all standard bindings;
   larger sizes still slice). `mixSlerp` / `mixSlerpAdditive` used two `Vec<f64>`
   temporaries per call for `slerpFlat`; they are now `[f64; 4]` stack arrays.
2. **`AnimationMixer.updateAction`**: per track it cloned `rootKey`, the track name
   and `interpolant.resultBuffer` (three allocations per track per frame) and did a
   string-keyed `findBinding` scan. Now `findBindingForTrack(mixer, actionIndex, j)`
   compares the stored `rootKey` / track name without cloning, and
   `setValueFromResult` reads the interpolant's `resultBuffer` directly (no clone).
3. **`Interpolant.evaluate`**: fast path for the common case where `t` is still in
   the cached interval `[pp[i1-1], pp[i1])` — jumps straight to `interpolate(i1, …)`
   (same interval, same `intervalChangedCubic` call for Cubic as the scan path).

| benchmark | before median / best ns/op | after median / best ns/op | allocs/op before → after | bytes/op before → after | checksum |
|---|---:|---:|---:|---:|---:|
| AnimationMixer.update (1 vector track) | 1 418 / 1 274 | 240 / 125 | **2.000 → 0.000** | **64.1 → 0.06** | 0.072 |
| AnimationMixer.update (1 quaternion track) | 3 853 / 2 999 | 1 759 / 1 059 | **2.000 → 0.000** | **128.1 → 0.06** | 3.149 |
| AnimationMixer.update (10-track rig) | 27 735 / 18 276 | 9 088 / 6 020 | **20.002 → 0.002** | **704.8 → 0.8** | 6.048 |
| Interpolant.evaluate (linear, 3 comps) | 141.9 / 113.7 | 99.4 / 60.0 | 0 → 0 | 0 → 0 | 174.164 |
| Interpolant.evaluate (quaternionLinear) | 944.6 / 397.1 | 826.0 / 550.3 | 0 → 0 | 0 → 0 | 4.177 |
| PropertyMixer.accumulate+apply (vector) | 145.3 / 111.7 | 122.8 / 81.9 | **1.000 → 0.000** | **32.0 → 0.0** | 18.000 |

(After-column medians/bests are the best paired run; the final re-run under higher
load gave 1 227/945, 2 080/1 796, 9 692/8 023, 137.9/112.1, 1 148/955, 122.8/81.9 —
all checksums identical. `quaternionLinear` is dominated by the three `sin` + `acos`
calls inside `Quaternion.slerpFlat`.)

### (3) Renderer pipeline — `src/renderers/WebGLRendererPipeline.blood`, `webgl/WebGLObjects.blood`, `webgl/WebGLPrograms.blood`

The port's value semantics made every draw deep-copy the registry and the scene. Removed:

1. **`projectObject`**: no longer copies the material (`copyMaterial`), the geometry
   (`copyGeometry`), its bounding sphere (`copySphereOpt`), a second geometry copy in
   `updateObjectGeometry` (`copyGeometry` + `ObjectView.new(..., geo.clone())`) or the
   child (`object.children[i].clone()`, a whole-subtree clone per child — O(N²)).
   Material flags are read through `p.materialsById.get_view(i)`; the geometry's
   bounding sphere is read through `p.geometriesById.get_view(i)` (copy + compute
   only if it is missing); `updateObjectGeometryById` runs `objects.update` once per
   geometry per frame (new `WebGLPipeline.geometryUploadFrame: Map<u64,u64>`, since
   `objects.update` is idempotent per geometry per frame and the `ObjectView` carries
   no instance/skeleton data) and otherwise skips it; children are recursed by value
   (borrow, no clone). New `objectIntersectsFrustumRegistered` mirrors
   `objectIntersectsFrustum` without copying the geometry.
2. **`renderObjects` / `renderObject`**: material flags via `get_view`; object lookup
   uses `findObjectShallowById` → `shallowCopyObject3D` (own transform/flags/hooks
   only — no children copy, vs. `findObjectById` → `copyObject3D` → `to_copy` which
   deep-copied the node's whole subtree); no `copyScene(scene)` (was called up to
   3× per draw and deep-copied the entire scene graph) — the scene is passed through
   by value; no `geometry.clone()`/`material.clone()`/`object.clone()` into
   `setProgram` (now borrows). `renderBufferDirectFull` takes `scene: Scene` instead
   of `Option<Scene>` (its only caller is `renderObject`).
3. **`renderBufferDirectFull`**: `programAt(...)` (cloned the whole `WebGLProgram`
   record) → `WebGLPrograms.programDrawInfoAt` (program id + attribute map only);
   `program.attributes.clone()` removed; `material.clone()` into `state.setMaterial`
   removed; `propsOf(...)` (cloned the material props *including* a deep copy of the
   whole uniform map) → direct field read for `wireframe`.
4. **`setProgram` / `getProgram`**: `propsOf` (cloneProps = copy every uniform) →
   new `propsMeta` / `clonePropsMeta` (all scalar flags, empty uniform map) for the
   read/modify/write-back path; the uniform map is copied at most once
   (`propsUniformsOf`) when uniforms are actually refreshed and is moved into the
   props record instead of being cloned twice more; `programAt(...).getUniforms()`
   (cloned the whole program record) → `programHandleAt` + `programUniformsAt`
   (runs `onFirstUse` in place on the stored program, returns the same uniform-set
   clone `getUniforms` returned). `getProgram` no longer clones its props twice
   (`cloneProps(props)` + `cloneProps(finalProps)`).
5. `WebGLObjects.updateGeometry` added: same frame bookkeeping as `update` for a
   borrowed geometry (used by the registry path above).

| benchmark (100 meshes, stubbed GL) | before median / best ns/op | after median / best ns/op | allocs/op before → after | bytes/op before → after | checksum |
|---|---:|---:|---:|---:|---:|
| projectObject (sortObjects) | 1 577 793 / 916 448 | 30 151 / 21 910 | **2 813.5 → 11.6** | **849 072 → 44 956** | 100 |
| renderObjects (100 items) | 101 086 135 / 90 775 440 | 7 289 823 / 6 194 395 | **21 165.5 → 9 904.8** | **51 322 739 → 3 444 799** | 600 |
| renderBufferDirectFull (1 draw) | 563 784 / 279 911 | 6 595 / 4 293 | **163.7 → 23.8** | **373 872 → 9 313** | 100 |

Speed-ups (best): projectObject **42×**, renderObjects **14.7×**, renderBufferDirectFull
**65×**. (The before-run's projectObject checksum was 2 000 because the harness let the
render list grow across iterations; the after harness clears the list before each
`projectObject` call, checksum 100 = the 100 projected meshes. `renderObjects` still
does one `geometry.clone()` + one `material.clone()` per item in `renderObject` plus
`setProgram`'s `upsertProps`; those are the remaining ~100 allocs/item.)

### Tests (scratch copy with all Round 2 files)

```
blood test src/core src/animation src/objects src/renderers/webgl \
           src/renderers/WebGLRenderer_tests.blood \
           src/renderers/WebGLRendererPipeline_tests.blood src/math
  ok listed=0 picked=800 executed=798 passed=800 failed=0 skipped=0 refused=0 cached=2
```

## Round 4 — remaining renderer hot spots (hash lookups, borrowed attributes, fixed uniform payloads)

Bench: `bench/render_bench.blood` (now also a 1000-mesh `projectObject` case).
Before column = HEAD sources (Round 2 state) with the new bench file, same machine.
The machine was loaded during the final after-run; the quiet paired run is shown
for time and the deterministic allocs/bytes for allocations. Checksums identical
before/after (100 / 1000 / 600 / 100).

### What was changed (formulas untouched)

1. **`WebGLPipeline` id → index hash maps** (`src/renderers/WebGLRendererPipeline.blood`):
   `objectIndex` / `materialIndex` / `geometryIndex` / `materialParamsIndex` /
   `materialPropsIndex` / `lightInputIndex` / `renderTargetViewIndex` were linear scans
   of the registry vectors per object per frame (O(N²) for N meshes). The vectors stay
   in the same order (index values unchanged); `std.Map<u64, u64>` index maps are
   maintained by every `upsert*` / `registerRenderTargetView` and the lookups read them.
2. **Version-gated attribute uploads without clones**
   (`webgl/WebGLAttributes.blood`, `webgl/WebGLGeometries.blood`, `webgl/WebGLObjects.blood`):
   `WebGLAttributes.updateBorrowed` checks the cached `BufferData.version` against
   `attribute.version` first and only clones + serializes when the attribute actually
   changed (the previous path cloned every attribute, including its whole array, then
   threw the clone away when the version matched). `WebGLGeometries.update` iterates
   `attributes.keys_view()` + `get_view` (no `entries()` copy, no `attr.clone()`).
   `WebGLObjects` keeps numeric `geometryFrames` / `objectFrames` / `skeletonFrames`
   maps on the hot path (no `"g$id"` string allocations per call; `updateMap` kept for
   compatibility and cleared by `dispose`). `updateObjectGeometryById` calls
   `objects.updateGeometry` with a borrowed geometry view instead of cloning the
   geometry, and `renderBufferDirectFull` uses `WebGLBindingStates.setupBorrowed`
   (hasIndex + indexVersion) + `updateBorrowed` for the index / wireframe buffer.
3. **No per-draw geometry/material clones**
   (`WebGLRendererPipeline.blood`): `renderObjects` reads materials through
   `materialsById.get_view`, resolves geometry once via `geometriesById.get_view`, and
   calls `renderObjectsDraw` → `renderObjectDraw` (object found once per item instead
   of twice). `renderObject` borrows the geometry view. `renderBufferDirectFull` reads
   `geometry.index` / `position` count through views (`get_view`) instead of copying
   the index / position attributes. `setProgram` reads the `PipelineObject` registry
   entry through `get_view` (was `pipelineObjectOf` → full PipelineObject copy with
   geometry + material per draw), passes the geometry borrow to `getProgram` (was
   `geometry.clone()`), removes the redundant `cloneProps` in the version-change and
   refresh-material branches, and `getProgram` upserts the property bag once
   (`applyCommonMaterialProps`) instead of three clones of the uniform map.
4. **Fixed-size uniform payloads** (`webgl/WebGLUniforms.blood`): `UniformInput` gains
   a stack `fixed: [f64; 16]` + `has_fixed`, with `vec2_fixed` / `vec3_fixed` /
   `mat3_fixed` / `mat4_fixed` constructors. `mat4Input` / `mat3Input` / `vec3Input`
   and the sprite `center` use them (no `Vec<f64>` per uniform set); the `V3f` / `V4f`
   / `M3` / `M4` setters read the fixed payload directly and compare against the
   cached value, calling `to_f32_fixed` (single `Vec<f32>` for the GL call) on change.
5. **Binding program cache**: `WebGLPipeline.bindingPrograms` caches the
   `BindingProgram` (program id + attribute locations) per program index; built once
   from `programDrawInfoAt` instead of cloning the attribute map per draw.

### render_bench — before → after (ns/op; quiet paired run)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| projectObject (100 meshes) | 22 788 / 19 164 | 7 604 / 6 847 | 11.59 → 11.59 | 44 956 → 45 032 |
| projectObject (1000 meshes) | 2 215 767 / 1 104 260 | 205 263 / 189 208 | 1 016.4 → 1 016.6 | 1 229 138 → 1 231 946 |
| renderObjects (100 items) | 9 884 048 / 8 496 750 | 475 954 / 452 919 | **9 904.8 → 4 493.5** | **3 444 799 → 1 736 944** |
| renderBufferDirectFull (1 draw) | 25 527 / 2 900 | 1 679 / 1 670 | **23.81 → 7.61** | 9 313 → 7 927 |

Speed-ups (median): projectObject 100 meshes **3.0×**, 1000 meshes **10.8×** (best 5.8×;
the old linear registry scans are O(N²)), renderObjects **20.8×**, renderBufferDirectFull
**15.2×**. (Final loaded re-run: projectObject 1000 median 3.75 ms / best 815 µs,
renderObjects median 7.31 ms / best 5.17 ms, renderBufferDirect median 3.74 µs /
best 2.52 µs — all allocs/bytes and checksums identical.)

### Remaining hot spots

- `renderObjects` still costs ~45 allocs/item: ~4 from `shallowCopyObject3D`
  (uuid/name/type/rotation.order string clones) and ~37 from `setProgram`'s
  `refreshMaterial` path when the item's material differs from the previous draw
  (bench list cycles 8 materials): `propsUniformsOf` copies the uniform map,
  `materialParamsForBase` builds a `MaterialParams`, `WebGLUniforms.upload` clones
  each `Uniform` value (`values.lookup` + `UniformInput.from_uniform`), plus
  `propsMeta` cloning `cacheKey` / `outputColorSpace` on every `setProgram`.
  Sorting by material id in real scenes makes that path once per material.
- `renderBufferDirectFull`'s remaining 7.6 allocs are mostly `propsMeta` (2 string
  clones) × 2 + `upsertProps` per draw and `programDrawInfoAt` on first program use;
  a dirty-checked in-place props update would remove most of them.
- `projectObject` (1000 meshes) still does ~1 alloc/mesh (render list item push path)
  and the per-attribute `attributeKey(geometryId, name)` strings in
  `WebGLGeometries.update` (4 attributes × 4 geometries = ~8 allocs/frame at 100
  meshes, 11.6 allocs/frame); a numeric attribute-cache key would remove them.
- `WebGLBindingStates.needsUpdateInfo` still builds `keys_view()` per draw and
  `saveCacheInfo` copies the program attribute map on state changes.

### Tests (scratch copy with Round 4 files)

```
blood test src/renderers/webgl src/renderers/WebGLRenderer_tests.blood \
           src/renderers/WebGLRendererPipeline_tests.blood \
           src/renderers/WebGLRendererTargetShadow_tests.blood
  listed=0 picked=263 executed=262 passed=261 failed=1 skipped=0 refused=1
```
The single failure ("in-frame render binds the transmission target through the live
pipeline", WebGLRendererPipeline_tests.blood:451) and the one refusal
(`setProgramAt` in WebGLRendererShadowGpu_tests / pipeline tests) reproduce identically
with the HEAD sources (other agents' in-flight renderer changes), and
WebGLRendererShadowGpu_tests.blood currently references an undefined `shadowTargetView`
in the shared tree; neither is caused by this round.

## Round 5 — math/geometry/raycast/animation hot loops (typed-array fast paths, binding cache)

Machine was quiet during this round (load ≈ 4–5, not shared with heavy compiles), so the
absolute ns/op values are much lower than in Rounds 1–4 (e.g. `Vector3.add` ≈ 1.0 ns,
`Mesh.raycast box hit` ≈ 10 µs at the Round 5 baseline instead of ~77 µs). Both the
before and after columns below are from the same quiet period; untouched suites
(math, scene) were re-run and differ only by load noise (math rows are within ±3 %,
`Quaternion.slerp (near)` row is bench noise — see note below).

### What was changed (formulas untouched, all checksums identical)

1. **`src/core/BufferGeometry.blood` — typed-array fast paths for bounds + normals.**
   - `geom_box_from_attribute` (used by `computeBoundingBox` and `computeBoundingSphere`):
     when the position attribute is a non-normalized `.F64` array with `itemSize >= 3`,
     the loop reads the backing `Vec<f64>` directly (one variant dispatch per call instead
     of three `getX/getY/getZ` dispatches + normalized checks + `index*itemSize` per vertex).
   - `computeBoundingSphere` radius loop: same direct-array loop (`dx*dx + dy*dy + dz*dz`
     with the same operand order as `distanceToSquared`).
   - `computeVertexNormals`: new `geom_accum_normals_indexed` / `geom_accum_normals_nonindexed`
     / `geom_normalize_normals_owned` helpers write the owned normal `Vec<f64>` directly
     (same cross-product operand order and same A/B/C write order as the generic loop, so
     degenerate shared-vertex triangles behave identically). The generic `getX/setXYZ`
     loops remain as the fallback for non-F64 or normalized attributes.
2. **`src/core/BufferAttribute.blood` — `applyMatrix4`, `applyNormalMatrix`,
   `transformDirection`** got the same `.F64`/`itemSize == 3`/non-normalized fast path
   (one variant dispatch per attribute instead of per component; used by
   `BufferGeometry.applyMatrix4/translate/rotate/scale/center`).
3. **`src/objects/Mesh.blood` — raycast fast path.**
   - `_computeIntersections`: for plain float positions with no morph targets, the
     triangle loop reads `pv[a*3 …]` directly, and for `U16` / `U32` index arrays
     (`mesh_scan_indexed_u16` / `mesh_scan_indexed_u32`) reads the index `Vec` directly
     instead of `index.getX(i)` per corner. Other index types / non-F64 positions /
     morph targets fall through to the original loop.
   - The ray/triangle test (`ray.intersectTriangle`) now runs inline in the fast loop;
     the hit-record build (barycoord, uv, uv1, normal, face normal, group material) moved
     to `mesh_fill_hit` / `mesh_emit_hit`, which only run for triangles that actually hit
     and pass near/far. `Mesh.raycast` no longer initialises a throw-away identity matrix
     before copying `matrixWorld`.
4. **`src/animation/AnimationAction.blood` / `AnimationMixer.blood` — per-track binding
   index cache.** `AnimationAction.bindingCache: Vec<u64>` memoises
   `findBindingForTrack`'s `(rootKey, track path)` string scan result (`std.u64.MAX` =
   unresolved). Every path that reorders/shrinks `mixer.bindings` goes through
   `swapBindings` / `truncateBindings`, which call `invalidateBindingCaches` so cached
   indices can never go stale (pushing a new binding at the end leaves indices valid).
5. **`src/examples/jsm/utils/BufferGeometryUtils.blood` — `mergeVertices`.**
   Quantisation loop reads a plain float attribute array directly; `bgu_remap_attribute`
   copies `.F64 → .F64` directly (both keep the generic fallbacks).

### geometry_bench — before → after (ns/op, quiet machine)

| benchmark | before median / best | after median / best | speed-up (best) |
|---|---:|---:|---:|
| SphereGeometry(32x16).computeVertexNormals | 85 494 / 84 180 | 17 643 / 17 441 | **4.8×** |
| BoxGeometry(8^3).computeVertexNormals | 71 171 / 68 007 | 14 405 / 14 014 | **4.9×** |
| SphereGeometry(32x16).computeBoundingBox | 8 303 / 7 936 | 1 238 / 1 223 | **6.5×** |
| SphereGeometry(32x16).computeBoundingSphere | 11 658 / 11 382 | 2 113 / 2 075 | **5.5×** |
| mergeVertices(Box 4^3 non-indexed) | 37 840 / 36 320 | 23 955 / 23 793 | **1.5×** |
| BoxGeometry.new(1,1,1,1,1,1) | 668 / 660 | 637 / 611 | unchanged (noise) |
| BoxGeometry.new(2,2,2,8,8,8) | 6 048 / 5 942 | 5 940 / 5 852 | unchanged (noise) |
| SphereGeometry.default() (32x16) | 14 463 / 13 732 | 13 719 / 13 363 | unchanged (noise) |
| SphereGeometry.new(64x32) | 82 343 / 64 222 | 52 594 / 51 290 | unchanged code (noise) |

### raycast_bench — before → after (ns/op, quiet machine)

| benchmark | before median / best | after median / best | speed-up (best) |
|---|---:|---:|---:|
| Mesh.raycast box(4^3) hit | 10 668 / 10 306 | 4 030 / 3 911 | **2.6×** |
| Mesh.raycast box(4^3) 16-ray grid (per 16 rays) | 155 448 / 151 108 | 51 699 / 49 610 | **3.0×** |
| Mesh.raycast sphere(32x16) hit | 49 976 / 49 599 | 13 767 / 13 684 | **3.6×** |
| Mesh.raycast box(4^3) miss (bounding sphere) | 17.1 / 16.7 | 15.7 / 15.7 | unchanged (early out) |
| Mesh.raycast box(4^3) near miss (bounding box) | 16.8 / 16.8 | 15.8 / 15.7 | unchanged |
| Raycaster.intersectObject (no hook) | 7.6 / 5.7 | 4.8 / 4.6 | unchanged (walk/sort only, noise) |

### animation_bench — before → after (ns/op, quiet machine)

| benchmark | before median / best | after median / best | allocs/op | note |
|---|---:|---:|---:|---|
| AnimationMixer.update (10-track rig) | 1 008 / 952 | 549 / 515 | 0.002 → 0.002 | **~1.85×** (untouched rows drifted ~0.84× with load, so ~1.5× from the cache) |
| AnimationMixer.update (1 vector track) | 66.9 / 64.9 | 53.0 / 50.6 | 0.000 → 0.000 | cache skips the binding scan |
| AnimationMixer.update (1 quaternion track) | 196.3 / 195.5 | 157.0 / 152.9 | 0.000 → 0.000 | dominated by `slerpFlat` trig |
| Interpolant.evaluate (linear) | 10.5 / 10.3 | 9.2 / 8.7 | 0 → 0 | not modified (load drift) |
| Interpolant.evaluate (quaternionLinear) | 86.6 / 85.5 | 68.7 / 67.8 | 0 → 0 | not modified (load drift) |
| PropertyMixer.accumulate+apply (vector) | 25.8 / 25.5 | 21.6 / 21.5 | 0 → 0 | not modified (load drift) |

### alloc_bench — before → after (deterministic columns unchanged)

| benchmark | allocs/op | bytes/op | median ns/op before → after |
|---|---:|---:|---|
| SphereGeometry(32x16).computeVertexNormals | 2.02 → 2.02 | 27 091 → 27 091 | 89 120 → 17 720 |
| SphereGeometry(32x16).computeBoundingSphere | 0.005 → 0.005 | 36.7 → 36.7 | 13 994 → 2 252 |
| Mesh.raycast box(4^3) hit | 0.028 → 0.028 | 50.2 → 50.2 | 11 131 → 4 060 |
| (all other rows) | unchanged | unchanged | lower only by machine load |

### math / scene (no code changes this round)

`src/math/*` (Vector3, Matrix4, Matrix3, Quaternion, Box3, Frustum, Sphere) and
`src/core/Object3D.blood` were inspected; the hot methods were already allocation-free
leaf code. Two experiments were tried and reverted because they gave no measurable gain:
passing the parent world matrix as a slice in `Object3D.updateWorldMatrixFromParent`
(2 192 → 2 192 ns for the 129-node tree) and inlining `Matrix4.compose` into
`Object3D.updateMatrix` (~4 %, within noise). `Quaternion.slerp (near, lerp+normalize)`
is actually exercising the **far** (acos+3·sin) branch: the bench's `setFromAxisAngle`
quaternions use an unnormalised axis, so `dot ≈ 0.98 < 0.9995`. `acos`/`sin` are ~6–9 ns
here, and the 2× difference vs `Quaternion.slerp` is simply two `slerp` calls per
iteration (both benches take the same branch).

### Tests

```
blood test src/math src/core src/objects src/animation src/geometries \
           src/examples/jsm/utils/BufferGeometryUtils_tests.blood
  ok listed=0 picked=648 executed=7 passed=648 failed=0 skipped=0 refused=0 cached=641
```

(All 648 cases passed; a broader `src/examples/jsm/utils` run picks up two pre-existing
`refused` definitions in `ShadowMapViewerGPU.blood` unrelated to this round.)

### Remaining ideas

- `Object3D.updateMatrixWorld` still costs ~16 ns/node; `updateMatrix` → `Matrix4.compose`
  is a non-inlined call chain per node. A compiler-side always-inline hint (or a
  `Matrix4.composeElements` helper) would be needed to flatten it.
- `Mesh.raycast`: `getVertexAttribute` (uv / normal / uv1) still does a string-keyed map
  lookup per corner on each hit triangle; hits are rare so this only matters for dense
  hit sets (e.g. many overlapping meshes).
- `BufferGeometry.applyMatrix4` still clones the position/normal/tangent attributes out
  of the `attributes` map and writes them back (`std.Map` has no mutable borrow); a
  `get_mut`-style map API would remove one full array copy per call.
- `Quaternion.slerp` far branch recomputes `sin(theta)` twice via the two `sin(...)/sin`
  divisions; could share one reciprocal (`s = sin(s0*theta) * invSin`), but that changes
  rounding slightly, so it was left alone.

## Round 6 — nodes / TSL / material-node hot paths

New suite: `bench/nodes_bench.blood` (`bench_nodes.main`, wired into `bench/run.sh` as
`nodes`). It measures building a 1000-op TSL graph (`x = x.mul(1.0001).add(0.001)`),
`Node.collect` + `type_name` over that graph, `NodeBuilder.build` for a ConstNode and
balanced 15-op / 63-op graphs, `MeshStandardNodeMaterial.setup_variants`,
`NodeMaterial.build` (MeshStandard with metalness/roughness/emissive nodes),
`BloomNode.setup`, `SSAONode.setup` and `SSAONode.setup` + `build_node` of the AO graph.
Same harness as `scene_bench` (median/best ns/op, allocs/op, bytes/op, checksum).

Before column = current shared sources unmodified; after = optimized files, paired runs
on the same machine. Checksums identical before/after for every row.

### What was changed (semantics preserved)

1. **`src/nodes/Node.blood`** — every dispatch (`type_name`, `is_cacheable`,
   `get_hash`, `custom_cache_key`, `children`, `get_array_count`, `get_member_type`,
   `get_element_type`, `get_padded_type`, `get_input_type`, `get_node_type_for_output`,
   `recorded_type`, `generate_node_type`, `generate`, `node_setup`) matched
   `n.kind.clone()`, deep-copying the whole `NodeKind` payload (including child subtrees)
   just to read it. They now match `n.kind` by borrow and clone only the fields they
   hand to owned constructors. `Node.collect` no longer clones each visited node and
   appends `children()` with `Vec.append_move` instead of cloning every child again.
   New `Node.with_kind_id(n, id, kind)` rebuilds base fields with a supplied kind.
2. **`src/nodes/NodeBuilder.blood`** — `assign_ids` rebuilt every node with three
   full-subtree clones (`node.clone()`, `n.kind.clone()`, `n.clone()` per node → O(N²)
   for a chain). It now rebuilds only the kind arm's fields and uses `with_kind_id`.
   `build` / `build_node` route through a new internal `build_node_owned` so a built
   root is not cloned again; setup overrides with `id == 0` still get `assign_ids` as
   before. `build_node_owned` reads/writes `NodeData` once for already-initialized
   nodes (was two get + two set = four `NodeData` clones) and keeps the exact
   usage/setup/stage ordering for first-time nodes. `is_deterministic` matches by borrow.
3. **`src/nodes/TSLCompat.blood` / `src/nodes/TSLCore.blood`** — `tsl_binop`,
   `tsl_cmpop`, `tsl_math1/1_scalar/2/3`, `tsl_swizzle`, `tsl_convert` build the node
   with `Node.with_kind` instead of `Node.new("")` + kind overwrite; `tsl_infer_type`
   borrows `n.kind`; `parse_swizzle` fast-paths xyzw-only swizzles (no rgba/stpq
   letters) instead of running eight `replace` passes.
4. **Per-node dispatch (`StackNode`, `PropertyNode`, `AssignNode`, `VarNode`,
   `BypassNode`, `MaterialNode`, `IsolateNode`, `ArrayElementNode`, `MathNode`)** —
   `match *.kind.clone()` → borrow. `stack_add_to_stack` / `stack_set_output` rebuild
   the stack with one `nodes` clone instead of cloning the whole node twice;
   `assign_generate` / `bypass_generate` run over borrowed children;
   `math_promoted_component_type` matches the node kind/value without a second clone.
5. **`src/materials/nodes/NodeMaterial.blood` / `MeshStandardNodeMaterial.blood`** —
   `setup_normal`, `setup_environment`, `setup_light_map`, `setup_diffuse_color_node`,
   `setup_opacity_node`, `setup_position`, `setup_vertex`, `aoNode` in `build`, and
   `setup_variants` match their `Option<Node>` slots by borrow instead of cloning them.

### nodes_bench — before → after (paired run, ns/op)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| build 1000-op TSL graph | 95 294 519 / 93 409 519 | 94 899 029 / 94 596 998 | 500 500 → 500 500 | 792 792 000 → 792 792 000 |
| collect + type_name 1000-op graph | 901 120 738 / 812 093 433 | 832 418 700 / 750 349 983 | **3 502 510 → 1 002 010** | **5 552 598 736 → 1 591 806 736** |
| NodeBuilder.build ConstNode | 1 814 / 1 805 | 1 332 / 1 325 | 5 → 5 | 9 976 → 9 976 |
| NodeBuilder.build 15-op graph | 139 433 / 138 949 | 73 607 / 73 174 | **567 → 273** | **976 128 → 510 432** |
| NodeBuilder.build 63-op balanced graph | 839 603 / 833 843 | 420 983 / 420 467 | **3 601 → 1 675** | **6 087 760 → 3 036 976** |
| MeshStandardNodeMaterial.setup_variants | 5 516 / 5 499 | 5 567 / 5 541 | 33 → 33 | 20 840 → 20 840 |
| NodeMaterial.build (MeshStandard, PBR) | 424 460 / 423 115 | 229 518 / 228 560 | **2 160 → 997** | **1 705 639 → 822 911** |
| BloomNode.setup | 476 814 / 475 136 | 370 443 / 369 611 | **2 631 → 2 041** | **3 081 744 → 2 296 896** |
| SSAONode.setup | 810 708 / 809 028 | 430 023 / 428 378 | **4 481 → 2 406** | **5 151 576 → 2 749 336** |
| SSAONode.setup + build AO graph | 3 310 685 / 3 270 870 | 1 367 194 / 1 346 320 | **16 281 → 6 411** | **19 040 408 → 7 481 616** |

Speed-ups (best): `NodeBuilder.build` 15-op **1.9×**, 63-op **2.0×**;
`NodeMaterial.build` **1.85×**; `BloomNode.setup` **1.29×**; `SSAONode.setup` **1.89×**;
`SSAO setup + build` **2.43×**; `collect + type_name` allocations **3.5× fewer**
(1.0M vs 3.5M allocs, 3.5× fewer bytes). `setup_variants` is graph-construction bound
(no avoidable clones found) and is unchanged. `build 1000-op TSL graph` is dominated by
the value-semantics deep copy of the left operand in every `tsl_binop` (`a.clone()`
clones the whole chain, O(N²) nodes/bytes) — identical before/after; removing it needs
shared-reference nodes, which Blood's value model does not provide.

### Tests (fresh scratch copy of current shared repo + optimized files)

```
blood test src/nodes
  listed=0 picked=512 executed=512 passed=511 failed=1 skipped=0 refused=0
  (only failure: PhysicalLightingModel "transmission start fills the backdrop"
   timed out at 30 s; the same test times out on the unmodified shared sources —
   known slow graph test, not a regression)
blood test src/materials/nodes src/examples/jsm/tsl/display
  listed=0 picked=375 executed=375 passed=375 failed=0 skipped=0 refused=0
```

### Remaining ideas

- `tsl_binop`/`tsl_math*` clone each operand (`Node` is a value tree); graph building is
  O(N²) in chain length and dominates `build 1000-op TSL graph`. A shared/arena node
  representation would be the only way to fix it.
- `Node.collect`/`children()` still clone subtrees once per visited node.
- `NodeBuilder.add_flow_code` / `add_line_flow_code` concatenate immutable strings
  (`flow_code = "${flow_code}${code}"`) — quadratic for very large flow blocks.
- `NodeData` get/set still clones the full struct (including `properties` map and
  optional child nodes) once per `get_data_from_node` / `set_data_from_node`.
- `Node.generate` constructs standalone `OperatorNode`/`MathNode`/... structs by cloning
  the node's fields (`aNode`, `bNode`, ...) before calling their `generate`; changing
  those entry points to borrow would remove one full child-subtree clone per node build.

## Round 7 — loader parsing hot paths

New suite: `bench/loaders_bench.blood` (entry `bench_loaders.main`, wired into
`bench/run.sh` as target `loaders`). Realistic synthetic inputs, built once per bench
function before the timed loop: OBJ (400 v/vt/vn + 900 triangulated faces), PLY
(400 v + 380 f, ascii and binary_little_endian), STL (300 facets, ascii and binary),
VTK (legacy ascii and XML ascii, 400 points + 380 polys + normals), TIFF (64x64
uncompressed RGB), GLTF (inline triangle JSON with embedded base64 buffer),
Collada (small scene with effect/material/geometry/scene) and LDraw
(`parse_ldraw_text`, 400 faces + 200 subobjects).

### What was changed (semantics preserved, all checksums identical)

1. **`OBJLoader.blood`** — the parser's mutation helpers (`obj_push_vertex`,
   `obj_add_normal`, `obj_add_face_normal`, `obj_add_color`, `obj_add_uv`,
   `obj_add_default_uv`, `obj_add_uv_line`, point/line type setters) called
   `obj_cur_object(state)` (deep clone of the whole `ObjObject`, including the growing
   geometry `Vec`s) and wrote it back with `obj_set_object` on every call → O(N²)
   copies. They now mutate `state.objects[idx]` in place. The parse loop scans lines
   as views over the source (no `split_char` line copies), tokenises `v`/`vn`/`vt`
   with a zero-allocation cursor (`ObjScan`), parses face tokens `v/vt/vn` directly to
   indices (`obj_parse_face_idx`) and triangulates the fan streaming (no
   `Vec<ObjFaceVertex>`/`Vec<str>` per face).
2. **`PLYLoader.blood`** — replaced the per-element `PlyValues { nums: Map<str,f64>,
   lists: Map<str,Vec<f64>> }` pipeline (map insert + key alloc + lookup per property)
   with a per-element-type layout (`PlyElemLayout`: property indices, precomputed type
   codes/sizes, resolved custom-property indices) and reusable scalar/list buffers;
   `ply_apply_element` writes straight into `PlyBuffer`. ASCII body is tokenised by a
   view scanner (`ply_next_tok`) instead of `split_ws` over the whole body; binary reads
   dispatch on a `u8` type code instead of string comparisons. `parse_text` scans lines
   as views and slices the body instead of `split_lines` + quadratic string append.
3. **`STLLoader.blood`** — `parse_ascii` scans facet `normal`/`vertex` values directly
   into the geometry buffers (`stl_scan_last_vec3`, `stl_scan_vertices_into`) instead of
   allocating two `Vec<[f64;3]>` per facet; ASCII `parse` decodes bytes with
   `std.text.from_utf8_slice` (no byte copy).
4. **`VTKLoader.blood`** — legacy ASCII: lines scanned as views (no `data.split("\n")`
   Vec), floats parsed straight into triples (`vtk_parse_floats_triples`,
   `vtk_parse_color_triples`), polygon/strip connectivity parsed into a reusable index
   buffer (`vtk_connectivity_into`, no per-line `Vec`/string clones). XML ASCII:
   `vtk_xml_append_text` scans numbers as views with hoisted type checks; XML decode
   uses `from_utf8_slice`.
5. **`TIFFLoader.blood`** — output buffer sized with `resize_u8` + alpha loop instead of
   per-byte modulo pushes; `tiff_slice` uses `Vec.zeroed_u8` + `copy_from_slice`;
   `tiff_write_block` gains a fast path for contiguous 8-bit RGB/RGBA (photometric 2,
   bits 8, samples 3/4) copying pixels directly; the generic path remains for all other
   layouts/compressions.
6. **`LDrawLoader.blood`** — `parse_ldraw_text` uses a view cursor (`LDrawCursor`) over
   lines sliced from the source for line types 0–5 instead of cloning each line into
   `LineParser` and every token through `substring(line.clone())` + `Builder`
   (`LineParser` public API kept; `getToken` no longer clones the whole line).
   `generate_face_normals` reads vertices in place (no per-face `Vec` clone); face
   vertex/normal and segment `Vec`s are pre-sized.
7. **`ColladaLoader.blood` / `ColladaParser.blood`** — `ColladaLoader.parse` parses the
   XML DOM once and calls new `parse_collada_root(root)` (was `parse_xml` twice); drops
   redundant `doc.clone()` arguments (parameters are read borrows).
8. **`GLTFLoader.blood` / `src/loaders/JsonValue.blood`** — added borrowed accessors
   `JsonValue.get_view` / `at_view`; `gl_arr_len`, `gl_at`, `gl_has_ext`, `gl_ext` use
   them instead of cloning whole subtrees per lookup.

### loaders_bench — before → after (paired run, ns/op)

Before = unmodified shared loaders; after = optimized files. The machine was shared
and load rose during the after pass (late rows GLTF/Collada were measured under heavier
contention — a quieter run of the same after binary measured GLTF best 47 935 ns/op and
Collada best 123 840 ns/op). Alloc/bytes columns are deterministic and are the hard
numbers; checksums matched on every row.

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| OBJLoader.parse (400v/900f ascii) | 92 763 508 / 89 063 554 | 546 416 / 493 857 | **59 103 → 996** | **1 199 912 366 → 1 243 630** |
| PLYLoader.parse (ascii 400v/380f) | 428 380 / 412 512 | 202 277 / 180 267 | **4 923 → 502** | **1 126 596 → 180 932** |
| PLYLoader.parse (binary 400v/380f) | 363 994 / 348 606 | 101 217 / 100 305 | **4 788 → 517** | **836 170 → 166 098** |
| STLLoader.parse (ascii 300 facets) | 304 552 / 298 667 | 274 358 / 259 592 | **633 → 32** | **319 645 → 222 059** |
| STLLoader.parse (binary 300 facets) | 8 827 / 8 784 | 13 665 / 11 859* | 8 → 8 | 67 465 → 67 465 |
| VTKLoader.parse (legacy ascii 400v/380p) | 184 771 / 181 220 | 157 518 / 131 965 | **2 657 → 171** | **435 147 → 168 195** |
| VTKLoader.parse (XML ascii 400v/380p) | 167 656 / 155 795 | 214 431 / 163 775* | **694 → 645** | **878 085 → 525 805** |
| TIFFLoader.parse (64x64 RGB uncompressed) | 82 009 / 81 687 | 34 596 / 30 895 | **14 → 4** | **45 298 → 28 818** |
| GLTFLoader.parse_text (inline triangle) | 69 518 / 65 299 | 97 038 / 85 548* | **719 → 536** | **365 056 → 327 304** |
| ColladaLoader.parse (sample scene) | 217 301 / 162 210 | 283 515 / 247 917* | **2 058 → 1 779** | **523 803 → 472 219** |
| LDraw parse_ldraw_text (400 faces) | 1 016 195 / 925 792 | 324 103 / 307 980 | **20 250 → 1 824** | **1 752 712 → 438 360** |

\* noisy row under rising contention; allocs/bytes are the reliable delta. On a quieter
earlier pass the same after binary measured (best): OBJ 383 926, PLY ascii 119 902,
PLY binary 65 060, STL ascii 189 222, STL binary 5 872, VTK ascii 67 277, VTK XML 85 180,
TIFF 14 098, GLTF 47 935, Collada 123 840, LDraw 194 121 ns/op.

Speed-ups (best, paired where clean): OBJ **~180×** (plus **120× fewer allocs** and
**~965× fewer bytes** — the quadratic `ObjObject` clone is gone); PLY ascii **2.3×** /
binary **3.5×**; STL ascii allocs **20× fewer**; VTK legacy ascii **1.4×** / **15× fewer
allocs**; VTK XML **~1.4×**, bytes 1.7× fewer; TIFF **2.6×**, allocs 3.5× fewer;
LDraw **3.0×**, allocs **11× fewer**, bytes 4× fewer.

### Tests (scratch copy of current shared repo + optimized files)

```
blood test src/examples/jsm/loaders/Parsers_tests.blood      9/9 passed
blood test src/examples/jsm/loaders/TIFFLoader_tests.blood   13/13 passed
blood test src/examples/jsm/loaders/VTKLoader_tests.blood    7/7 passed
blood test src/examples/jsm/loaders/GLTFLoader_tests.blood   18/18 passed
blood test src/examples/jsm/loaders/ColladaLoader_tests.blood 8/8 passed
blood test src/examples/jsm/loaders/LDrawLoader_tests.blood  9/9 passed
blood test src/examples/jsm/loaders/BasicLoaders_tests.blood 7/7 passed
blood test src/examples/jsm/loaders/SmallLoaders_tests.blood 5/5 passed
blood test src/examples/jsm/loaders/LoaderUtil_tests.blood   1/1 passed
blood test src/examples/jsm/loaders/XmlValue_tests.blood     4/4 passed
blood test src/loaders/JsonValue_tests.blood                 4/4 passed
total: 85 executed, 85 passed, 0 failed
```

### Remaining ideas

- **OBJ**: remaining ~996 allocs/op are mostly final `Mesh`/`Material`/`BufferGeometry`
  construction in `three.core` plus `obj_start_object`/`obj_finalize`/`obj_start_material`
  cloning the whole `ObjObject`; `l`/`p` line paths still use `split_ws`.
- **PLY**: `ply_get_desc` still allocates `ply_names3/4` `Vec<str>` per lookup (once per
  element type); attribute output builds an `f64` intermediate then converts to the
  typed array.
- **Collada**: `XmlElement.children_named`/`first_named`/`child_elements` clone whole
  subtrees, and `ColladaParser` clones DOM elements per field; the scene builder clones
  `ColladaSceneNode` trees several times (`collect_bones`, `assign_skeletons`,
  `collect_registry`).
- **LDraw**: `LineParser.new` still clones the line (public API); `parse_ldraw_text`
  copies the whole text before checking for CRLF; ~1.8k allocs/op are face/segment
  `Vec` allocations and filename builders.
- **GLTF**: the JSON tree is still cloned twice (parser state + `GLTFResult.json`) and
  `gl_arr_at` clones whole arrays before `gl_at` clones individual elements again.
- **VTK XML**: DOM building (`parse_xml`) and `vtk_xml_values` copying parsed arrays into
  fresh `Vec<f64>` remain the main costs.
- **STL ascii**: facet text is still scanned twice (normal, then vertices); a single
  pass would avoid the second keyword search per facet.
- **TIFF**: only uncompressed RGB was benchmarked; LZW/PackBits/CCITT/YCbCr paths were
  not profiled this round.

## Round 8 — loader/XML/JSON hot paths (w125-perf8)

Baseline = shared repo at start of round (first `blood run --release bench_loaders.main`);
after = scratch copy with the changes below (final run; machine load varied, so allocs/bytes
are the deterministic numbers and checksums matched on every row).

### Changes
1. **`OBJLoader.blood`** — removed whole-`ObjObject` clones from `obj_finalize`,
   `obj_start_object`, `obj_start_material`, `obj_current_material` and the `s` line
   (mutates `state.objects[idx]` in place); `l`/`p` lines use the token scanner
   (`obj_add_line_scan`, `obj_add_point_scan`) instead of `split_ws`/`split_char`;
   no text copy when the input has no CRLF or line continuation; final geometry
   buffers move their arrays into `BufferAttribute` instead of cloning them.
2. **`XmlValue.blood`** — added borrowed/index helpers `attr_view`, `has_attr`
   (view-based), `first_named_index`, `named_count`, `named_child_index`;
   `text_content` fast-path for a single text child.
3. **`ColladaParser.blood`** — hot-path parsers (asset, source, vertices, primitive,
   geometry, effect_param, effect, material, node, visual_scene, `parse_collada_root`)
   iterate child indices and pattern-match `xml.children[i] is .Element(child)` instead
   of cloning subtrees via `child_elements`/`children_named`/`first_named`;
   `collada_attr` uses `attr_view`.
4. **`ColladaLoader.blood`** — removed redundant `.clone()` arguments (`doc`, `prim`,
   `g.sources`, `g.vertices`, `prim.inputs`, `ig.materials`, …); `collada_find_*` use
   `get_view` + `to_owned` instead of contains + `get_cloned`; scene build no longer
   clones the `ColladaDocument` into `ColladaScene` or the scene tree for
   `collect_bones`/`assign_skeletons`/`collect_registry` (recurses in place/borrowed).
5. **`GLTFLoader.blood`** — JSON moved into `GLTFParser.json` (no parser-state clone);
   `GLTFResult.json` moves out of the parser at the end (no second JSON clone).
6. **`PLYLoader.blood`** — `ply_get_desc` uses `ply_find_prop3/4` (no `ply_names3/4`
   `Vec<str>` allocations); `parse_text` passes the body view without copying;
   `parse` decodes ASCII with `std.text.from_utf8_slice`.
7. **`VTKLoader.blood`** — XML `parse_xml_vtk` uses child-index loops + `attr_view`
   (no `children_named`/`first_named` subtree clones, no `appended_offsets.clone()`);
   `vtk_xml_values` truncates and moves the parsed `Vec<f64>` instead of copying it
   (float arrays), final geometry buffers moved.
8. **`LDrawLoader.blood`** — `parse_ldraw_text` only builds a CRLF-normalized copy when
   `\r\n` is present (no whole-text copy otherwise; `ldraw_parse_lines` takes a view);
   subobject filename built in one pass with the `s/`→`parts/`, `48/`→`p/` prefix.

### loaders_bench — before → after (paired runs, ns/op)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| OBJLoader.parse (400v/900f ascii) | 630 126 / 609 916 | 420 907 / 396 948 | 996 → 983 | **1 243 630 → 659 302** |
| PLYLoader.parse (ascii 400v/380f) | 188 240 / 185 327 | 155 634 / 139 932 | **502 → 477** | **180 932 → 162 044** |
| PLYLoader.parse (binary 400v/380f) | 94 994 / 94 206 | 105 587 / 86 332* | **517 → 493** | **166 098 → 163 602** |
| STLLoader.parse (ascii 300 facets) | 244 501 / 241 821 | 216 961 / 207 822 | 32 → 32 | 222 059 → 222 059 |
| STLLoader.parse (binary 300 facets) | 10 094 / 9 360 | 7 537 / 7 371 | 8 → 8 | 67 465 → 67 465 |
| VTKLoader.parse (legacy ascii 400v/380p) | 107 500 / 94 171 | 69 751 / 69 425 | 171 → 171 | 168 195 → 168 195 |
| VTKLoader.parse (XML ascii 400v/380p) | 168 124 / 148 586 | 77 378 / 76 444 | **645 → 517** | **525 805 → 266 284** |
| TIFFLoader.parse (64x64 RGB uncompressed) | 27 846 / 24 356 | 15 732 / 15 561 | 4 → 4 | 28 818 → 28 818 |
| GLTFLoader.parse_text (inline triangle) | 71 813 / 64 725 | 36 080 / 35 792 | **536 → 370** | **327 304 → 296 568** |
| ColladaLoader.parse (sample scene) | 144 517 / 130 758 | 32 362 / 32 146 | **1 779 → 385** | **472 219 → 132 235** |
| LDraw parse_ldraw_text (400 faces) | 287 299 / 247 583 | 221 086 / 214 544 | **1 824 → 1 621** | **438 360 → 333 466** |

\* noisy row. STL (both), TIFF and VTK legacy were not changed this round; their timings
moved with machine load (measured on a quieter machine than the round-8 baseline).

Speed-ups (deterministic/alloc evidence where timing was noisy): Collada **4.1×** time,
**4.6× fewer allocs**, **3.6× fewer bytes**; VTK XML **2.0×** time, bytes **2.0× fewer**;
GLTF **1.8×** time, allocs 1.45× fewer, bytes 1.10× fewer; OBJ **1.5×** time and bytes
**1.9× fewer** (whole-object clones and final buffer copies gone); PLY allocs 5% fewer;
LDraw bytes 1.3× fewer, allocs 11% fewer.

### Tests (scratch copy of current shared repo + optimized files)

```
blood test src/examples/jsm/loaders/Parsers_tests.blood      9/9 passed
blood test src/examples/jsm/loaders/TIFFLoader_tests.blood   13/13 passed
blood test src/examples/jsm/loaders/VTKLoader_tests.blood    7/7 passed
blood test src/examples/jsm/loaders/GLTFLoader_tests.blood   18/18 passed
blood test src/examples/jsm/loaders/ColladaLoader_tests.blood 8/8 passed
blood test src/examples/jsm/loaders/LDrawLoader_tests.blood  9/9 passed
blood test src/examples/jsm/loaders/BasicLoaders_tests.blood 7/7 passed
blood test src/examples/jsm/loaders/SmallLoaders_tests.blood 5/5 passed
blood test src/examples/jsm/loaders/LoaderUtil_tests.blood   1/1 passed
blood test src/examples/jsm/loaders/XmlValue_tests.blood     4/4 passed
blood test src/loaders/JsonValue_tests.blood                 4/4 passed
total: 85 executed, 85 passed, 0 failed
```

### Remaining ideas
- **Collada**: cold parsers (`camera`, `light`, `skin`, `morph`, `controller`, `animation`,
  `clip`) still use `child_elements`/`children_named`; `collada_parse_animation_channel`
  and `collada_build_animation` clone maps/arrays (`doc` is now borrowed); `XmlElement`
  itself still allocates a `Vec` per element/attr and clones text/attr strings.
- **GLTF**: `gl_arr_at` still clones whole arrays before `gl_at` clones elements; `gl_at`
  callers in `gl_load_mesh`/`gl_load_nodes` re-query the same arrays; `p.bin` is cloned
  into parser state and result.
- **PLY**: attribute output still goes through an `f64` intermediate before conversion to
  the typed `BufferAttribute` array; binary/ascii element parse keeps `PlyValues` maps.
- **LDraw**: `LineParser.new` still clones the line (public API); ~1.6k allocs/op are the
  per-face `vertices`/`normals` `Vec`s and per-line color/filename strings.
- **STL ascii**: facets still scanned twice (normal then vertices); a single token pass
  could fuse them. `parse_float` (`std.num.parse_f64`) is the shared hot spot for
  STL/OBJ/PLY/VTK/LDraw.
- **VTK XML**: DOM construction (`parse_xml` with text nodes for every DataArray) is the
  remaining cost; streaming DataArray text directly from the XML bytes would skip it.

## Round 9 — loader hot paths (w135-perf9)

Baseline = fresh scratch copy of the shared repo at start (`blood run --release
bench_loaders.main`); after = same scratch with the changes below. Machine load varied,
so allocs/bytes are the deterministic numbers; every checksum matched.

### Changes
1. **`JsonValue.blood`** — `get_f64`/`get_bool`/`get_str`/`get_u64` read through
   `get_view` (no value clone before the accessor); added `arr_len`, `at_view` use and
   `obj_keys` (object keys only, no value clones).
2. **`GLTFLoader.blood`** — added borrowed view helpers (`gl_view_at`, `gl_view_key`,
   `gl_at_v`, `gl_opt_u64_v`, `gl_has_ext_v`, `gl_ext_v`, `gl_f64_view`); accessors,
   bufferViews, materials, textures/images/samplers, meshes/primitives, nodes, scenes,
   children, extensionsUsed and primitive attributes now read through views instead of
   `gl_arr_at`/`gl_at` cloning whole arrays/elements (`gl_load_accessor`,
   `gl_accessor_values`, `gl_buffer_view_bytes`, `gl_load_material`, `gl_load_mesh`,
   `gl_load_nodes`, `gl_load_scene`, `gl_build_primitive_geometry`); `gl_f64_array`
   reads array elements via `at_view`; `GLTFParser.bin` removed — `gl_load_buffers`
   takes the BIN view directly and the result owns the original `bin` (no double/triple
   `bin` clones).
3. **`PLYLoader.blood`** — colors of type `uchar`/`uint8` are written directly into a
   `Vec<u8>` (no `f64` intermediate / conversion pass); float attributes are moved into
   the `F64` BufferAttribute (`ply_attr_from_f64_owned`) instead of copied; the index
   array is moved into `setIndexArray`; custom-mapping loops are skipped when the map is
   empty.
4. **`STLLoader.blood`** — ASCII facets are scanned in a single token pass
   (`normal` + `vertex` together, `stl_parse_vec3_at`) instead of searching the facet
   twice; out-of-order normals still patch the facet's vertices to its last normal.
5. **`LDrawLoader.blood`** — `ldraw_parse_lines` pre-sizes `faces`/`subobjects`/
   `lineSegments`/`conditionalSegments` from a cheap first-non-space-byte line count
   (avoids Vec growth reallocations/copies).
6. **`ColladaParser.blood`** — cold parsers (`camera`, `light`, `image`, `skin`,
   `morph`, `controller`) iterate child indices / match `.Element(child)` instead of
   cloning subtrees via `first_named`/`children_named`/`child_elements`.
7. **`XmlValue.blood`** — ignorable whitespace-only text nodes are no longer pushed as
   `XmlNode::Text` (no allocation per indentation/newline gap; text values are trimmed
   by callers).

### loaders_bench — before → after

| benchmark | before median / best (ns/op) | after median / best (ns/op) | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| OBJLoader.parse (400v/900f ascii) | 458 618 / 445 677 | 480 371 / 417 931* | 995.1 → 995.1 | 967 150 → 967 150 |
| PLYLoader.parse (ascii 400v/380f) | 145 506 / 141 349 | 124 326 / 123 454 | **477.4 → 472.4** | **162 044 → 113 100** |
| PLYLoader.parse (binary 400v/380f) | 87 288 / 84 476 | 67 707 / 66 510 | **493.0 → 488.0** | **163 602 → 114 658** |
| STLLoader.parse (ascii 300 facets) | 216 184 / 210 682 | 140 275 / 134 290 | 31.9 → 31.9 | 222 059 → 222 059 |
| STLLoader.parse (binary 300 facets) | 7 881 / 7 758 | 6 178 / 5 964 | 8.0 → 8.0 | 67 465 → 67 465 |
| VTKLoader.parse (legacy ascii 400v/380p) | 73 409 / 72 529 | 57 571 / 57 263 | 170.6 → 170.6 | 168 195 → 168 195 |
| VTKLoader.parse (XML ascii 400v/380p) | 81 586 / 79 815 | 63 504 / 63 259 | **517.3 → 500.3** | **266 284 → 263 652** |
| TIFFLoader.parse (64x64 RGB uncompressed) | 16 152 / 15 321 | 13 681 / 13 213 | 4.0 → 4.0 | 28 818 → 28 818 |
| GLTFLoader.parse_text (inline triangle) | 39 133 / 37 281 | 24 939 / 24 625 | **370.0 → 244.0** | **296 568 → 273 496** |
| ColladaLoader.parse (sample scene) | 37 209 / 33 948 | 32 201 / 30 463* | **385.0 → 337.0** | **132 235 → 119 435** |
| LDraw parse_ldraw_text (400 faces) | 221 963 / 216 499 | 238 601 / 220 498* | **1 620.8 → 1 607.8** | **333 466 → 210 546** |

\* noisy rows (machine load varied between runs). Deterministic evidence: PLY ascii
bytes **-30%**, PLY binary bytes **-30%** (uchar colors direct + float arrays moved);
STL ascii time **~1.5× faster** (single facet pass; allocs/bytes unchanged); GLTF
allocs **1.52× fewer**, bytes -7.8%, time ~1.5× faster; Collada allocs -12.5%, bytes
-9.7%, time ~1.2× faster (whitespace text nodes gone; also helped VTK XML bytes);
LDraw bytes **-37%** from pre-sized result vectors (allocs -13/op); VTK XML allocs
-17/op, bytes -1%.

### Tests (scratch copy)

```
blood test src/examples/jsm/loaders/Parsers_tests.blood      16/16 passed
blood test src/examples/jsm/loaders/TIFFLoader_tests.blood   15/15 passed
blood test src/examples/jsm/loaders/VTKLoader_tests.blood     7/7 passed
blood test src/examples/jsm/loaders/GLTFLoader_tests.blood   17/18 passed, 1 refused*
blood test src/examples/jsm/loaders/ColladaLoader_tests.blood 8/8 passed
blood test src/examples/jsm/loaders/LDrawLoader_tests.blood   9/9 passed
blood test src/examples/jsm/loaders/BasicLoaders_tests.blood  7/7 passed
blood test src/examples/jsm/loaders/SmallLoaders_tests.blood  5/5 passed
blood test src/examples/jsm/loaders/LoaderUtil_tests.blood    1/1 passed
blood test src/examples/jsm/loaders/XmlValue_tests.blood      4/4 passed
blood test src/loaders/JsonValue_tests.blood                  4/4 passed
total: 94 picked, 93 passed, 0 failed, 1 refused
```

\* `GLTFLoader EXT_mesh_gpu_instancing builds InstancedMesh with instanceMatrix` is
refused by the compiler (`unverified BIR proof (index bounds)`) on the **unmodified
baseline copy too** (reproduced by restoring the original `GLTFLoader.blood` +
`JsonValue.blood`), so it is a pre-existing compiler-proof refusal, not a regression.

### Remaining ideas
- **PLY**: `ply_get_desc` still clones descriptor strings/maps into `descriptors`
  (once per element) and `PlyBuffer` still stores positions/normals/uvs as `f64` because
  `AttributeArray` has no `F32` variant; integer attributes (`int`/`ushort`) could still
  be written directly into their typed arrays.
- **LDraw**: per-face `vertices`/`normals` `Vec`s and per-line color/filename strings
  remain the ~1.6k allocs/op; `LineParser.new` still clones its line (public API);
  `LDrawFace.normals` is allocated (zeros) but unused by `build_geometry`.
- **STL ascii**: `parse_float` (`std.num.parse_f64`) is the shared hot spot; `solid`/
  `endsolid` are still found by substring scan.
- **GLTF**: `gl_load_accessor` still calls `gl_accessor_values` which re-resolves the
  accessor view, and `gl_load_buffers` clones the single buffer def; material extension
  objects (`gl_ext_v`) still clone extension maps per extension.
- **Collada/XmlValue**: `xml_decode_entities` still builds a new Builder copy when there
  is no `&`; remaining cold parsers (`animation_channel`, `animation_into`, clip) and
  scene-builder tree clones (`ColladaSceneNode` copies) are untouched.
- **VTK XML**: DOM construction is still the main cost; streaming DataArray text from
  XML bytes would skip it.

## Round 10 — CPU frame path: nodes/TSL codegen, loaders, renderer draw path (w146-perf10)

Baseline = scratch copy of the shared repo at start of round; after = same scratch with the
changes below (checksums identical on every bench row). Loader timings were taken on a quiet
machine (first loaders run) for both columns; nodes/render baseline and after were measured
across the round (machine load varied, so allocs/bytes are the deterministic numbers).

### Changes

**Nodes / TSL / material nodes**
1. **`NodeBuilder.blood`** — `build` / `build_node` no longer clone the node before
   `build_node_owned` (it borrows `n`); `set_data_from_node` moves `data` into the map
   (was `data.clone()`); new `take_data_from_node` (map `remove` → mutate → `insert`)
   used by `increase_usage`, `build_node_owned`, `get_var_from_node`,
   `get_varying_from_node`, `get_uniform_from_node`, `get_struct_type_from_node`,
   `get_code_from_node` (no whole-`NodeData`/properties-map clone per get+set);
   `has_read_usage` / `has_write_usage` read through `node_data.get_view`;
   `add_line_flow_code` builds the appended chunk in one interpolation (no intermediate
   `c` copies).
2. **`Node.blood`** — `Node.generate` and `node_setup` dispatch `Operator`, `Math`,
   `Conditional`, `Expression`, `ArrayElement`, `Member`, `Join`, `Split`, `Flip`, `Set`,
   `Convert` and `Range` to new borrowed-field entry points instead of building standalone
   `OperatorNode` / `MathNode` / … structs by cloning `n` and every child.
3. **`OperatorNode.blood` / `MathNode.blood`** — added `generate_fields`,
   `generate_node_type_fields`, `generate_node_type_fields`, `get_input_type_fields`,
   `setup_fields`; `math_promoted_component_type_fields` / `…_type2` + `promoted_step`
   replace the `Vec<Node>` + `aNode.clone()`/`bNode.clone()` promotion helper;
   `OperatorNode.generate_fields` builds operands from borrowed children (no
   `aNode.clone()` / `bNode.clone()` / `o.rest[i].clone()` per node).
4. **`JoinNode`, `SplitNode`, `ConvertNode`, `MemberNode`, `ArrayElementNode`,
   `ExpressionNode`, `FlipNode`, `SetNode`, `ConditionalNode`, `RangeNode`** — borrowed
   `*_fields` variants for generate / generateNodeType / setup (no child clones);
   `ConditionalNode.setup_fields` is idempotent and `generate_fields` reads
   `property_name` / `properties` via `get_view`; `RangeNode.get_const_node` fast-paths a
   `Const` root (no `collect()`), `setup_fields` computes the bound type before the
   vec4 locals shadow the bounds.
5. **`Node.generate` .Operator/.Math/.Conditional/... arms** now pass match bindings
   directly (see 2). `Node.collect` / `children()` are unchanged: a `Vec<Node>` of value
   nodes inherently copies each subtree (remaining idea).

**Loaders**
6. **`GLTFLoader.blood`** — `gl_accessor_values` reads `buffers[i]` directly instead of
   cloning the whole buffer byte vector per accessor (main + sparse).
7. **`LDrawLoader.blood`** — dropped the unused `LDrawFace.normals` zero-filled `Vec`
   allocation per face (2 allocs/face saved; field remains, default empty).
8. **`XmlValue.blood`** — `xml_decode_entities` takes `view str` and returns
   `s.to_owned()` when there is no `&` (no `std.text.Builder` copy).
9. **Tried and reverted**: a custom decimal fast path in `LoaderUtil.parse_float` was
   measured slower than `std.num.parse_f64` (16.8 ns vs 8.8 ns) and was removed.

**Renderer CPU path (`WebGLRendererPipeline.blood`, `webgl/WebGLPrograms.blood`,
`webgl/WebGLBindingStates.blood`)** — hot-path functions only (quad/display-node regions
untouched; edits re-applied on the current shared file):
10. `setProgram`: `p.textures` reset in place (no `WebGLTextures` clone per draw);
    `mpBase = materialParamsForBase(material)` replaced by a `materialParamsById.get_view`
    lookup (fallback to the base construction when unregistered); `p_uniforms` is moved out
    of the program's `uniformCache` (`takeUniformsAt`) and put back before returning
    (`putUniformsAt`) instead of `programUniformsAt` cloning `WebGLUniforms` per draw;
    refreshMaterial moves the stored uniform map out of the property bag
    (`propsTakeUniforms`) instead of `copyUniformMap` and stores it back through
    `upsertProps`; common case (no envMap and no scene.environment) refreshes uniforms from
    the `materialParamsById` view (no `MaterialParams` clone; env-map case still clones).
11. `renderBufferDirectFull`: reuses `p.scratchBinding` (a `BindingObject` moved out with
    `std.mem.take`, cleared and put back) instead of `BindingObject.new` per draw; skips
    `instancedAttributes.keys_view()` when the map is empty; computes the index cache key
    once per draw instead of twice.
12. `WebGLBindingStates.blood`: `@derive(std.Default)` on `BindingObject`; `WebGLPrograms`
    gained `takeUniformsAt` / `putUniformsAt`.
13. `bench/render_bench.blood`: added the `three.webgl.TexGl` capability to the bench
    functions (required by the current pipeline signatures); cases unchanged
    (projectObject 100 / 1000, renderObjects 100, renderBufferDirectFull).

### nodes_bench — before → after (ns/op; allocs/op, bytes/op deterministic)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| build 1000-op TSL graph | 83 791 198 / 73 420 877 | 75 941 708 / 74 097 902 | 500 500 → 500 500 | 792 792 000 → 792 792 000 |
| collect + type_name 1000-op graph | 237 596 813 / 211 471 658 | 221 806 371 / 198 898 325 | 1 002 010 → 1 002 010 | 1 591 806 736 → 1 591 806 736 |
| NodeBuilder.build ConstNode | 1 064 / 1 019 | 731 / 712 | 5 → 5 | 9 976 → 9 976 |
| NodeBuilder.build 15-op graph | 64 224 / 57 075 | 24 492 / 24 261 | **280 → 129** | **510 960 → 271 776** |
| NodeBuilder.build 63-op balanced graph | 386 639 / 382 766 | 120 819 / 119 153 | **1 712 → 617** | **3 041 328 → 1 306 848** |
| MeshStandardNodeMaterial.setup_variants | 5 415 / 5 052 | 4 227 / 4 146 | 33 → 33 | 20 840 → 20 840 |
| NodeMaterial.build (MeshStandard, PBR) | 198 319 / 187 842 | 97 186 / 95 597 | **999 → 522** | **823 039 → 448 759** |
| BloomNode.setup | 325 924 / 305 676 | 322 045 / 308 208 | 2 041 → 2 041 | 2 585 760 → 2 585 760 |
| SSAONode.setup | 343 351 / 333 818 | 357 953 / 338 591 | 2 406 → 2 406 | 2 891 320 → 2 891 320 |
| SSAONode.setup + build AO graph | 1 111 148 / 1 068 990 | 599 938 / 568 777 | **6 450 → 3 843** | **7 746 184 → 4 639 752** |

Speed-ups (best): `NodeBuilder.build` 15-op **2.35×** (allocs 2.2× fewer), 63-op **3.21×**
(allocs 2.8× fewer, bytes 2.3× fewer); `NodeMaterial.build` **1.96×** (allocs 1.9× fewer);
`SSAO setup + build` **1.88×** (allocs 1.68× fewer); `NodeBuilder.build ConstNode`
**1.43×**. `build 1000-op TSL graph` and `collect + type_name` are unchanged
(inherent value-tree operand copies / `Vec<Node>` return type — see remaining ideas).

### render_bench — before → after (stubbed GL, 100 meshes)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| projectObject (100 meshes, sortObjects) | 22 731 / 20 525 | 20 231 / 18 839 | 11.67 → 11.67 | 45 265 → 45 265 |
| projectObject (1000 meshes, sortObjects) | 356 548 / 317 635 | 340 804 / 281 950 | 1 017.4 → 1 017.4 | 1 252 200 → 1 252 200 |
| renderObjects (list of 100 items) | 729 427 / 685 552 | **171 371 / 171 344** | **4 494 → 1 394** | **1 738 003 → 234 803** |
| renderBufferDirectFull (1 draw) | 2 642 / 2 558 | **1 494 / 1 482** | 7.68 → 7.61 | 8 032 → 8 002 |

`renderObjects` (100 items) **~4.0×** faster (median; measured on a quiet machine at the
end of the round), allocs **3.2× fewer**, bytes **7.4× fewer** — the per-item
`MaterialParams` + uniform-map clones in the refreshMaterial path are gone (uniform map is
moved, not copied). `renderBufferDirectFull` **1.77×** faster and now below the three.js
Node 22 number (three.js 1.67 µs vs Blood ~1.48–2.0 µs across runs). `projectObject` 1000
meshes is ~282 µs best vs three.js 157.6 µs (~1.8×); it is dominated by ~5 id→index hash
lookups + `flagsOf` struct build per mesh and was not restructured further this round.

### loaders_bench — before → after (quiet-machine runs, ns/op)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| OBJLoader.parse (400v/900f ascii) | 341 130 / 334 949 | 377 395 / 346 578 | 995.1 → 995.1 | 967 150 → 967 150 |
| PLYLoader.parse (ascii 400v/380f) | 98 980 / 98 612 | 102 303 / 99 428 | 472.4 → 472.4 | 113 100 → 113 100 |
| PLYLoader.parse (binary 400v/380f) | 62 151 / 60 087 | 63 735 / 62 628 | 488.0 → 488.0 | 114 658 → 114 658 |
| STLLoader.parse (ascii 300 facets) | 129 315 / 125 893 | 126 970 / 125 460 | 31.9 → 31.9 | 222 059 → 222 059 |
| STLLoader.parse (binary 300 facets) | 5 816 / 5 771 | 5 831 / 5 773 | 8.0 → 8.0 | 67 465 → 67 465 |
| VTKLoader.parse (legacy ascii 400v/380p) | 54 181 / 53 981 | 56 207 / 53 810 | 170.6 → 170.6 | 168 195 → 168 195 |
| VTKLoader.parse (XML ascii 400v/380p) | 58 740 / 58 169 | 60 378 / 57 414 | **500.3 → 476.3** | **263 652 → 246 819** |
| TIFFLoader.parse (64x64 RGB uncompressed) | 12 131 / 12 063 | 12 009 / 11 948 | 4.0 → 4.0 | 28 818 → 28 818 |
| GLTFLoader.parse_text (inline triangle) | 21 861 / 21 625 | 22 518 / 21 913 | **244.0 → 242.0** | **273 496 → 273 368** |
| ColladaLoader.parse (sample scene) | 25 589 / 24 496 | **22 484 / 22 094** | **337.0 → 269.0** | **119 435 → 114 539** |
| LDraw parse_ldraw_text (400 faces) | 177 811 / 170 650 | **156 890 / 149 920** | **1 607.8 → 1 207.8** | **210 546 → 173 746** |

Collada **1.14×** faster / allocs **-20%** (XmlValue Builder copy removed); LDraw **1.13×**
faster / allocs **-25%** / bytes **-17%** (per-face `normals` Vec removed); VTK XML allocs
-24/op, bytes -6%; GLTF allocs -2/op (buffer byte-vector clones removed). Other rows
unchanged within noise.

### Tests (scratch copy)

```
blood test src/nodes                                  525/525 passed (509 executed + 16 cached)
blood test src/materials/nodes                         77/77 passed
blood test src/examples/jsm/tsl/display              306/306 passed
blood test src/nodes/NodeBuilder_tests.blood           18/18 passed
blood test src/nodes/NodeTSL_tests.blood                5/5 passed
blood test src/nodes/TSLCompat_tests.blood             13/13 passed
blood test src/nodes/TSLGenerate_tests.blood            8/8 passed
blood test src/nodes/TSLCore_tests.blood                2/2 passed
blood test src/nodes/TSLBase_tests.blood                1/1 passed
blood test src/nodes/RangeNode_tests.blood              5/5 passed
blood test src/examples/jsm/loaders/Parsers_tests.blood 16/16 passed
blood test src/examples/jsm/loaders/TIFFLoader_tests.blood 15/15 passed
blood test src/examples/jsm/loaders/VTKLoader_tests.blood 7/7 passed
blood test src/examples/jsm/loaders/GLTFLoader_tests.blood 18/18 passed
blood test src/examples/jsm/loaders/ColladaLoader_tests.blood 8/8 passed
blood test src/examples/jsm/loaders/LDrawLoader_tests.blood 9/9 passed
blood test src/examples/jsm/loaders/BasicLoaders_tests.blood 7/7 passed
blood test src/examples/jsm/loaders/SmallLoaders_tests.blood 5/5 passed
blood test src/examples/jsm/loaders/LoaderUtil_tests.blood 1/1 passed
blood test src/examples/jsm/loaders/XmlValue_tests.blood 4/4 passed
blood test src/loaders/JsonValue_tests.blood 4/4 passed
blood test src/renderers/WebGLRendererPipeline_tests.blood 33/33 passed
blood test src/renderers/WebGLRendererFramePath_tests.blood 5/5 passed
blood test src/renderers/WebGLRendererGaps_tests.blood 9/9 passed
blood test src/renderers/AUDIT33_tests.blood 15/15 passed
blood test src/renderers/WebGLRendererPmrem_tests.blood 17/17 passed
blood test src/renderers/WebGLRendererQuadPass_tests.blood 17/17 passed
blood test src/renderers/WebGLRenderer_tests.blood 16/16 passed
```

One regression was caught and fixed during the round: taking `MaterialParams` out of the
registry during `refreshMaterial` broke PMREM regeneration (re-entrant draws read the
registry); the final code only borrows the view when no env-map update is needed.

### Remaining ideas
- **Nodes**: `tsl_binop`/`tsl_math*` still clone both operands (value-tree graph building
  is O(N²) in chain length: `build 1000-op TSL graph` 500k allocs / 792 MB); making the
  chaining methods consume (`move`) would fix it but changes the public TSL API
  (use-after-move errors at every reused-operand call site). `Node.collect`/`children()`
  return owned `Vec<Node>` so each subtree is copied once per edge (O(N²) for chains);
  a borrowed traversal helper would be needed. `Node.generate` still constructs structs
  for the remaining arms (`Loop`, `Bitcast`, `PackFloat`, `UnpackFloat`, `Bitcount`,
  `Packed4x8Integer`, `Texture`, `PassTexture`, `PassMultipleTexture`, `BufferAttribute`,
  `TextureSize`, `Code`, `FunctionCall`). `NodeBuilder.flow_code` is still an immutable
  string concatenation (quadratic for very large flow blocks; a chunked builder would need
  all direct `flow_code` readers updated). `MathNode.generate` still builds a `params`
  `Vec<str>` + `std.text.join` per call.
- **Renderer**: `projectObject` (282 µs best for 1000 meshes vs three.js 157.6 µs) — read
  the `PipelineObject` fields through one `get_view` instead of building a ~48-field
  `ObjectFlags` per mesh and re-looking-up material/geometry indices; 1 alloc/mesh remains.
  `renderObjects` still calls `copyMaterial` per item (needed to escape the
  `materialsById.get_view` borrow before `mut p`; a by-id draw entry or split registry
  would remove it) and does a linear `findObjectShallowById` tree search per item
  (O(N²) for wide scenes; `renderObject`/`renderObjects` could use an id→path cache).
  `getProgram` still clones `MaterialParams` and builds fresh `*Info` structs + cache-key
  string when the program changes. `WebGLObjects.updateGeometry` per-frame map and
  `Uniforms.upload` were not touched this round.
- **Loaders**: `std.num.parse_f64` is already ~8.8 ns — ASCII float parsing is not the
  bottleneck; LDraw per-face `vertices` Vecs and color-code strings are now the main
  allocation source (~3 allocs/face). GLTF `gl_load_accessor` still re-resolves the
  accessor view and extension maps (`gl_ext_v`) clone per extension; Collada cold parsers
  (`animation_channel`, `animation_into`, `clip`) and scene-builder node copies untouched;
  PLY `ply_get_desc` still clones descriptor strings/maps; VTK XML DOM construction
  (`parse_xml`) remains the main XML cost.

## Round 11 — geometry / extras / materials / controls hot paths (w158-perf11)

New benchmark file `bench/geometry_utils_bench.blood` (`bench/run.sh geomutils` /
`blood run --release bench_geometry_utils.main`) covering ExtrudeGeometry, LatheGeometry,
TubeGeometry, TorusKnotGeometry, EdgesGeometry, WireframeGeometry,
ShapeUtils.triangulateShape, Earcut.triangulate, Curve.getPoints / getSpacedPoints,
Shape.extractPoints, ShaderMaterial / MeshStandardMaterial copy and OrbitControls.update.
It reports ns/op, allocs/op and bytes/op. Baseline = fresh scratch copy of the shared repo
+ the new bench file; after = same scratch with the changes below. Every checksum matched.

### Changes (formulas untouched)
1. **`src/extras/Curve.blood`** — added internal `curve_arc_lengths_view(mut c)` returning
   a borrowed `[f64]` of the cached arc-length table (fills the cache on a miss, no copy).
   `getLength`, `getUtoTmapping` and `updateArcLengths` use the view instead of
   `getLengths` (which cloned the 201-entry table per call — `getSpacedPoints` cloned it
   once per sample). `getPoints` / `getSpacedPoints` pre-size `Vec::with_capacity(divisions+1)`;
   `getLengths`, `computeFrenetFrames` and `frenet_frames_from_tangents` pre-size their Vecs.
2. **`src/extras/CurvePath.blood`** — same treatment: `curve_path_lengths_view` and
   `curve_path_arc_lengths_view` borrowed views used by `getPoint`, `getLength`,
   `getUtoTmapping`, `updateArcLengths` (previously every `getPoint` cloned the child-length
   table). `getCurveLengths` copies the view once. `getSpacedPoints` / `computeFrenetFrames`
   pre-size. **`src/extras/Path.blood`** — `getPoints` / `getSpacedPoints` pre-size the
   2D result Vecs.
3. **`src/extras/Earcut.blood`** — pre-size the node arena (`pointCount + 8`) and the
   triangle Vec (`(pointCount - 2) * 3`) and the hole queue; added index-based helpers
   `e_area_at`, `ec_equals_at`, `intersects_at`, `on_segment_at` that read `EarcutNode`
   fields in place instead of copying 64-byte nodes by value into `e_area` / `ec_equals` /
   `intersects` / `on_segment` on every predicate call.
4. **`src/extras/ShapeUtils.blood`** — `triangulateShape` pre-sizes the flat vertex buffer
   (`total points * 2`), hole index Vec and faces Vec.
5. **`src/geometries/ExtrudeGeometry.blood`** — `new_single` builds `parameters.shapes`
   from one copy instead of copying the shape twice before `extrude_add_shape`; pre-sizes
   `placeholder` (exact layer count), `verticesArray` / `uvArray` (exact lid + side vertex
   count), `contour` copy, movement Vecs, `holesMovements`, `expandedHoleVertices`,
   per-hole vertices and reserves hole points before appending them to `vertices`.
6. **`src/geometries/ShapeGeometry.blood`** — `new_single` copy reduction; `sg_add_shape`
   reserves hole points and the output vertices / normals / uvs / indices.
7. **`src/geometries/LatheGeometry.blood`** — pre-size indices, vertices, uvs, normals and
   `initNormals` from the exact `(segments+1) x points` counts.
8. **`src/geometries/TubeGeometry.blood`** — single `Curve.duplicate(pathIn)` shared by the
   build and `parameters.path` (three.js shares the path object too); move the Frenet frame
   Vecs into the result fields instead of cloning all three; pre-size vertices / normals /
   uvs / indices.
9. **`src/geometries/TorusKnotGeometry.blood`** — pre-size indices, vertices, normals, uvs.
10. **`src/geometries/EdgesGeometry.blood`** — edge dedup key changed from built
    `"x,y,z_x,y,z"` strings to `EdgeKey6` (`@derive(Copy, Eq, Hash)`, six canonicalised
    f64 bit patterns of the rounded endpoints: `-0.0 -> 0`, NaN canonicalised) so no
    per-edge string formatting / allocation; removed the per-edge `triVerts` array copy;
    avoids the double `hash.clone()` (one clone for `edgeKeys`, map takes the key by move)
    and moves `reverseHash` into the map.
11. **`src/geometries/WireframeGeometry.blood`** — same key change: `WfEdgeKey` six-word
    struct in a `std.Set<WfEdgeKey>` instead of building two `"x,y,z-x,y,z"` strings per
    edge (`wf_num`/`wf_point` removed).
12. **`src/materials/ShaderMaterial.blood`** — `to_copy` reads uniforms / defines /
    defaultAttributeValues through `get_view` (no cloned `Uniform` before `to_copy`),
    creates the maps with `std.Map.with_capacity(n)`, pre-sizes `uniformsGroups`, and
    copies default attribute Vecs with `with_capacity`.
13. **`src/extras/ImageUtils.blood`** — `sRGBToLinear` pre-sizes the output Vec.

### geometry_utils_bench — before → after (paired run; ns/op median / best, allocs/op, bytes/op)

| benchmark | before median / best (ns/op) | after median / best (ns/op) | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| ExtrudeGeometry.default() | 4 282 / 4 039 | 4 071 / 3 730 | **54 → 31** | **51 664 → 31 224** |
| ExtrudeGeometry square+hole bevel2 steps2 | 7 460 / 7 434 | 9 105 / 7 080* | **81 → 47** | **82 169 → 54 929** |
| ExtrudeGeometry round no-bevel | 8 981 / 8 903 | 7 609 / 7 307 | **83 → 29** | **83 384 → 49 360** |
| ExtrudeGeometry round+hole bevel2 | 38 156 / 37 495 | 29 838 / 29 008 | **131 → 49** | **409 354 → 253 138** |
| LatheGeometry.default() | 1 856 / 1 797 | 1 255 / 1 200 | **40 → 17** | **17 048 → 10 856** |
| LatheGeometry 16x32 | 12 676 / 12 245 | 7 089 / 7 059 | **57 → 16** | **213 416 → 105 480** |
| TubeGeometry.default() (64x8) | 62 952 / 61 474 | 45 183 / 42 931 | **209 → 18** | **512 392 → 122 648** |
| TorusKnotGeometry.default() (64x8) | 35 704 / 34 739 | 32 839 / 31 812 | **51 → 14** | **216 512 → 114 424** |
| EdgesGeometry(Box 2^3, 1deg) | 36 788 / 35 842 | 15 526 / 15 124 | **377 → 62** | **68 728 → 58 696** |
| EdgesGeometry(Sphere 12x8, 1deg) | 139 033 / 135 684 | 104 672 / 90 914 | **1 664 → 68** | **242 960 → 167 448** |
| WireframeGeometry(Sphere 12x8) | 295 780 / 291 823 | 43 003 / 41 567 | **3 867 → 67** | **487 460 → 211 748** |
| ShapeUtils.triangulateShape(48gon+hole24) | 13 069 / 11 756 | 10 581 / 10 384 | **28 → 6** | **29 632 → 10 208** |
| Earcut.triangulate(128-gon flat) | 10 345 / 9 933 | 9 944 / 9 312 | **14 → 2** | **23 400 → 10 704** |
| Earcut.triangulate(64-gon+hole32 flat) | 10 795 / 10 439 | 9 527 / 9 250 | **15 → 3** | **23 432 → 8 944** |
| Curve.getSpacedPoints(64) cached | 19 712 / 17 839 | 12 209 / 11 725 | **71 → 1** | **139 808 → 2 058** |
| Curve.getSpacedPoints(64) fresh CatmullRom | 47 893 / 43 705 | 42 986 / 39 124 | **79 → 3** | **144 080 → 4 312** |
| Curve.getPoints(64) open CatmullRom | 10 495 / 9 522 | 8 657 / 7 537 | **6 → 1** | **6 096 → 2 056** |
| Shape.extractPoints(12) round+hole | 4 213 / 4 018 | 3 706 / 3 551 | **25 → 13** | **7 976 → 5 640** |
| ShaderMaterial.to_copy | 921 / 895 | 757 / 733 | **29 → 26** | **4 640 → 2 336** |
| MeshStandardMaterial.to_copy | 626 / 605 | 598 / 585 | 10 → 10 | 1 888 → 1 888 |
| OrbitControls.update (damping) | 184 / 176 | 174 / 173 | 0 → 0 | 0 → 0 |

\* noisy row (machine load); its best column and deterministic allocs/bytes improved.
Deterministic evidence: Curve cached getSpacedPoints **71 → 1 alloc, 139.8 KB → 2.1 KB**
(2.9× fewer bytes, 1.6× faster); WireframeGeometry sphere **3 867 → 67 allocs, 6.9× faster**
(bit-key dedup); EdgesGeometry sphere **1 664 → 68 allocs**; TubeGeometry **209 → 18
allocs, 512 KB → 123 KB**; LatheGeometry 16x32 **57 → 16 allocs, 1.8× faster**;
Extrude round+hole **131 → 49 allocs, 409 KB → 253 KB**; Earcut **14 → 2 allocs**;
ShaderMaterial copy bytes **-50%**. OrbitControls.update was already allocation-free
(0 allocs/op) and unchanged apart from noise.

### Tests (scratch copy with all Round 11 files)

```
blood test src/geometries                   89/89 passed
blood test src/extras                      119/119 passed
blood test src/materials                   115/115 passed
blood test src/textures                     60/60 passed
blood test src/examples/jsm/controls        95/95 passed
```

(An earlier extras run refused 3 tests on `lens.clone()` of a slice in
`CurvePath.getCurveLengths`; fixed by copying the view into a pre-sized Vec.)

### Remaining ideas
- **ExtrudeGeometry** still copies the shape twice (`parameters.shapes` + working copy in
  `extrude_add_shape`); making `Shape.extractPoints` take a borrow (or a non-mut
  `extractPointsView`) would drop it to one copy. The remaining ~253 KB for round+hole is
  dominated by `computeVertexNormals` (core BufferGeometry) and the two output attribute
  Vecs. `extrude_merge_overlapping_points` still removes duplicates with an O(n) Vec shift.
- **Earcut** time is now algorithmic (z-order ear hashing); `EarcutNode` is still 64 bytes
  per node and `is_ear_hashed` reloads `nodes[...]` fields repeatedly.
- **Curve** `getPoint`/`getTangent` still `match move c.kind` (moves the enum out and back
  per sample); `CatmullRomCurve3` centripetal `pow` dominates fresh `getSpacedPoints`.
  `Curve.duplicate`/`Shape.to_copy` clone `type`/`curveType` strings per copy.
- **Lathe/Tube/TorusKnot** builders still push 3–6 floats one at a time; the remaining
  bytes are the final `Vec<f64>` attributes (inherent). `LatheGeometry` allocates a
  `Vector2`/`Vector3` temp per vertex (value types, no heap).
- **Edges/Wireframe** still deep-clone the input geometry into `parameters.geometry`
  (three.js stores a reference) — ~60 allocs and most of the remaining bytes.
- **Materials**: `MeshStandardMaterial.new()` and `to_copy` allocate a fresh `defines` map
  per call (`with_capacity(1)` / `clear()` could shave 1–2 allocs); `Material.to_copy`
  still clones `name`/`precision`; Texture `to_copy` deep-copies `mipmaps`/`cubeImages`
  by design.
- **OrbitControls.update** is allocation-free; `_panUp` / `_pan` still clone `object.up`
  and `object.position` (Copy value types, no heap) on pointer pans.

## Round 13 — exporters / utils / loader leftovers (w161-perf13)

Baseline = fresh scratch copy of the shared repo at start (`blood run --release
bench_exporters.main`, new `bench/exporters_bench.blood`); after = same scratch with the
changes below. All 13 checksums identical (the benchmark checksums the exporter output).

### Changes
1. **`ExportCommon.blood`** — added `push_js_num` / `push_js_json_num`: the `js_num`
   number formatting written straight into a `std.text.Builder` (`push_i64` for integers,
   `std.text.push_f64_shortest` + `e+` fixup otherwise) with no intermediate `str` per
   number.
2. **`OBJExporter.blood`** — attributes/index read through `geometry.attributes.get_view`
   / `geometry.index` (no deep attribute clones per `getAttribute`/`getIndex`); `v`/`vt`/
   `vn`/`f` lines and face tokens (`obj_push_face_token`) written directly into the
   builder with `push_js_num` (no per-face string concatenation).
3. **`PLYExporter.blood`** — ascii path writes directly into one pre-sized builder (no
   per-vertex `line = "${line} ..."` string rebuilding, no `ply_ascii_encode` strings);
   header built with `push_str`/`push_u64`; binary path dispatches on a numeric type code
   (`ply_type_code`) instead of string compares per component, pre-grows the output
   `Bytes`; all attribute/index reads use views; `customPropertyMapping` reads use
   `get_view`.
4. **`STLExporter.blood`** — views for position/index; ascii face text written directly
   with `push_js_num` (`stl_push_vec3`); output builder / `Bytes` pre-sized from the
   triangle count.
5. **`EXRExporter.blood`** — half-float conversion uses the shared `HalfFloatTables`
   built **once per `parse`** (`exr_to_half` / `exr_from_half`; previously every sample
   called `DataUtils.toHalfFloat`/`fromHalfFloat`, which rebuilds ~3 200 table entries per
   call — the 16×16 benchmark dropped from ~4.5 ms to ~27 µs); `Vec.filled` instead of
   per-byte push loops (`exr_reorganize`, `exr_reorder_and_predict`, deflate `head`/`prev`);
   compression scratch buffer cloned once instead of always; Adler-32 reduced once per
   4 KiB chunk instead of per byte; source pixels read through views (no `tex.source`
   clone); `Bytes` pre-grown.
6. **`KTX2Exporter.blood`** — DFD and KVD written straight into the output `Bytes`
   (`ktx2_push_dfd` / `ktx2_push_kvd`, no temp `Vec<u8>`s); identifier pushed as a block;
   pixel data and dimensions read through views (no `texture.source` clone); output
   `Bytes` pre-grown to the exact level offset + length.
7. **`GLTFExporter.blood`** — `gltf_process_accessor` encodes components directly into
   `w.bin` (reserved to `byteLength`, no intermediate `data` Vec + copy), min/max
   pre-sized; `gltf_write_json` reads the collected tables by index/view instead of
   cloning every node/mesh/primitive/accessor/material/texture/image/camera/animation/skin
   struct (the clones also cloned their `Vec`/`String` fields); mesh/node/scene processing
   borrows primitives, attributes, materials, children and nodes instead of cloning them
   (`gltf_push_attr` takes a borrow; single-group primitives move `attributes`/`targets`);
   binary image data pushed straight into `w.bin` with inline padding; base64 encoder
   writes bytes via `push_byte` into a pre-sized builder and streams into the JSON buffer
   URI (`gltf_base64_into`); GLB assembled in one pass (`gltf_build_glb` no longer copies
   JSON/BIN into two scratch Vecs and then into the output).
8. **`USDZExporter.blood`** — `usdz_vector3_array_view` / `usdz_vector2_array` push
   numbers with `push_js_num`; mesh builder uses attribute views (no position/normal/uv/
   color clones); vertex counts/indices built with pre-sized builders and `push_u64`.
9. **`BufferGeometryUtils.blood`** — `mergeGeometriesOpt` rewritten as a validate-then-
   copy pass: per-attribute plans (tag/itemSize/normalized/gpuType/total), result arrays
   allocated once and filled from geometry attribute views (`bgu_copy_views_into` has an
   `F64` typed fast path) — no `bgu_clone_attribute` of every input attribute followed by
   a second copy in `mergeAttributes`; morph targets merged the same way; merged index
   pre-sized. `mergeVertices` builds a fresh result geometry (name/groups/bounds/drawRange
   copied like `to_copy`, attributes remapped once) instead of `to_copy` deep-cloning all
   attributes and then replacing them; attribute reads via views; index Vecs pre-sized.
   `toTrianglesDrawMode` pre-sizes the new index Vec and uses views.
10. **`SceneOptimizer.blood`** — `getAttributesSignature` / `getGeometryHash` read
    attributes via `get_view` (no attribute array clone for itemSize/normalized/hash).
11. **`MeshletGeometryUtils.blood`** — `buildMeshletsCpu` / `computeMeshletBoundsCpu`
    use their slice inputs directly (no copies into fresh `Vec`s); `createMeshletsCpu`
    reads position through `get_view`; bounds Vec pre-sized.
12. **`GLTFLoader.blood`** — `gl_decode_data_uri` decodes base64 with arithmetic
    (`gl_b64_val`) instead of a 64-entry linear alphabet scan per character, no payload
    substring copy, output pre-sized; `gl_component_array` pre-sizes the typed output;
    `gl_accessor_values` allocates with `Vec.filled`; `gl_buffer_view_bytes` returns a
    slice copy.

### exporters_bench — before → after (paired runs; ns/op median / best, allocs/op, bytes/op)

| benchmark | before median / best (ns/op) | after median / best (ns/op) | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| GLTFExporter JSON (sphere 8x6) | 61 250 / 61 131 | 29 070 / 27 366 | **117 → 53** | **136 312 → 84 552** |
| GLTFExporter GLB (sphere 8x6) | 25 479 / 25 388 | 24 393 / 22 539 | **112 → 53** | **112 808 → 71 240** |
| OBJExporter box | 14 838 / 14 033 | 10 227 / 9 829 | **48 → 35** | 28 768 → 25 432 |
| OBJExporter sphere 8x6 | 63 477 / 61 200 | 39 628 / 37 965 | **304 → 36** | **99 712 → 76 768** |
| PLYExporter ascii sphere 8x6 | 53 058 / 50 554 | 30 237 / 29 133 | **487 → 31** | **270 280 → 41 726** |
| PLYExporter binary sphere 8x6 | 18 060 / 17 900 | 9 384 / 9 379 | **173 → 31** | **214 624 → 32 696** |
| STLExporter ascii sphere 8x6 | 63 059 / 60 054 | 54 475 / 52 192 | **496 → 29** | **165 256 → 108 584** |
| STLExporter binary sphere 8x6 | 9 801 / 9 723 | 8 429 / 7 792 | **37 → 27** | **39 912 → 31 704** |
| KTX2Exporter 16x16 RGBA8 | 483 / 481 | 292 / 272 | **9 → 3** | **4 872 → 3 608** |
| EXRExporter 16x16 half ZIP | 4 599 055 / 4 484 994 | **27 541 / 27 332** | **57 → 11** | **1 066 872 → 543 856** |
| EXRExporter 16x16 half RLE | 3 978 978 / 3 838 565 | **13 379 / 12 922** | **147 → 53** | 23 816 → 18 216 |
| mergeVertices sphere 8x6 non-indexed | 9 989 / 9 313 | 9 539 / 9 524* | **29.1 → 20.1** | **92 652 → 45 764** |
| mergeGeometries 4 boxes | 6 438 / 6 230 | 2 748 / 2 661 | **69.0 → 17.0** | **46 882 → 14 350** |

\* mergeVertices timing is machine-load noisy (it measured 7 366 ns in an intermediate
run); its deterministic columns improved (allocs -9/op, bytes -51%). Note each
OBJ/PLY/STL row includes building the scene (geometry + material clone, ~10 µs floor);
the export itself is a fraction of the row.

Speed-ups: EXR ZIP **167×** time (half tables built once per parse) and RLE **297×**;
mergeGeometries **2.3×** time, **4.1×** fewer allocs, **3.3×** fewer bytes; PLY ascii
**1.75×** time, **15.7×** fewer allocs, **6.5×** fewer bytes; PLY binary **1.9×** time,
**6.6×** fewer bytes; OBJ sphere **1.6×** time, **8.4×** fewer allocs; GLTF JSON **2.1×**
time, **2.2×** fewer allocs; KTX2 **1.65×** time, 3 allocs/op; STL ascii allocs **17×**
fewer, bytes -34%; mergeVertices bytes **-51%**, allocs -31%.

### Tests (scratch copy with all Round 13 files)

```
blood test src/examples/jsm/exporters   55/55 passed
blood test src/examples/jsm/utils       93/93 passed
blood test src/examples/jsm/loaders    346/346 passed
```

### Remaining ideas
- **STL ascii / OBJ / PLY ascii / USDZ** time is dominated by
  `std.text.push_f64_shortest` for every coordinate (e.g. STL ascii is ~50 µs for 960
  numbers); a faster shortest-float formatter in `std.text` (or reusing the JS `js_num`
  fast path for integer-valued floats, already done) would help all text exporters.
- **EXR** deflate `head`/`prev` are two `Vec<i64>` of 32 768 entries (512 KB per ZIP
  call, the bulk of the remaining 544 KB); switching to `i32` halves that. The fixed-
  Huffman LZ77 loop itself is the remaining ZIP time.
- **GLTFExporter** still clones `mesh.weights`/`targetNames`, `scene.animations` channels,
  `skin.joints`, and builds dedup keys with string interpolation (`gltf_process_material`
  key is a 30-field `"${...}"` string). `gltf_process_image`/`texture` keys likewise.
- **BufferGeometryUtils**: `mergeVertices` quantizes all attributes into an `f64`
  intermediate (could hash directly), and `mergeGeometries` still re-validates attribute
  sets with O(attrCount²) name scans (fine for typical 2–5 attributes).
- **GLTFLoader**: `gl_accessor_values` still re-resolves the accessor/bufferView views
  from `gl_load_accessor`; `gl_ext_v` still clones extension objects (`to_owned`) per
  lookup; `gl_at` is still used in `gl_load_buffers` (one def clone per buffer).
- **USDZExporter**: per-property `"${...}"` interpolation in `USDNode.addProperty` /
  `addPropertyMeta` and `usdz_build_*` time-sample builders still allocate per line.
- **unwrapUVs / SceneOptimizer / PLYLoader**: `unwrapUVs` reads `attributes.get` (clone)
  for position/uv; `SceneOptimizer.getGeometryHash` string-interpolates hashes;
  `PLYLoader.ply_get_desc` still clones descriptor strings/maps per element.

## Round 14 — postprocessing + texture/uniform upload (w163-perf14)

Baseline = fresh scratch copy of the shared repo at start of round; after = same scratch with
the changes below. Checksums identical on every `post_bench` row (new bench:
`bench/post_bench.blood`, run with `blood run --release bench_post.main`).

### Changes

**Postprocessing (`src/examples/jsm/postprocessing`)**
1. **`Pass.blood`** — `clone_rt` builds the `WebGLRenderTarget`/`RenderTarget` directly from
   the source fields (no `RenderTargetOptions` + `RenderTarget.new` option-resolution pass,
   no `owned_str("")` allocation). Added `FullScreenQuad.update_material`: per-frame
   `fsQuad.material = p.material` now syncs changed uniforms / shader strings / defines into
   the existing quad material in place (uniform map, material and defines are no longer
   deep-cloned per pass per frame); the base `Material.to_copy` runs only when a compared
   field actually differs.
2. **`ShaderPass.blood` / `OutputPass.blood`** — use `update_material` instead of
   `set_material(.Some(material.clone()))`. `OutputPass.render` compares the cached
   colour-space/tone-mapping against the renderer directly (no `Vec<str>` allocation per
   frame) and stores an owned colour-space copy only on change.
3. **`EffectComposer.blood`** — `render_dt`: `maskActive` is a bool local (no `Vec<bool>`
   per frame); disabled passes are skipped before cloning the ping-pong targets.
   `swapBuffers` uses the lean `clone_rt` (4 clones of ~1 alloc instead of full constructor
   copies).
4. **`PostShaders.blood`** — `set_uniform` mutates the existing `Uniform.value` in place via
   `index_of_str_opt` + `with_value_mut` (no `Uniform` clone / map reinsert per uniform set).

**Textures (`src/renderers/webgl/WebGLTextures.blood`, `src/textures/TextureSource.blood`)**
5. **Property bags** — hot paths (`setTexture2D/2DArray/3D/Cube`, `initTexture`,
   `uploadTexture`, `setTextureParameters`, `setTextureVersion`, `setSourceVersion`,
   `setWebglTexture`) read through `properties.ensure` + `values_view()` and mutate through
   `with_value_mut`; the `TextureProperties` bag (and its inner `webglTextures` map) is no
   longer cloned on every bind/upload. `putTextureProperties`/`putRenderTargetProperties`
   drop the redundant `.clone()`.
6. **`initTexture`** — common path (cache key unchanged) returns immediately with no map
   clone; changed-key path takes the per-texture source map out with `Map.remove`, updates
   the entry in place and inserts it back (no clone of the inner map for the lookup/insert).
7. **`uploadTexture`** — no `texture.source.clone()` copies: the source is taken out of the
   local `TextureRef` copy (`std.mem.take`, `TextureSource` now `@derive(std.Default)`) and
   put back after upload; `resizeImage` only runs when the source exceeds `maxTextureSize`;
   `sourceFingerprintOf` hashes the pixel bytes with `std.hash.xxh64` instead of a per-byte
   loop; mipmap list cloned only when non-empty; `updateTexture` returns early when
   `updateRanges` is empty (no range clone).
8. **`setTextureParameters`** — reads `Texture` fields directly (no whole-`Texture` clone,
   which used to deep-copy the image data), anisotropy property updated in place.

**Uniforms (`src/renderers/webgl/WebGLUniforms.blood`, `src/materials/ShaderMaterial.blood`)**
9. **`uploadNodes` / `uploadNode` / structured `setValue`** — nodes are taken out with
   `std.mem.take` (`UniformNode` is `@derive(std.Default)`) and put back instead of being
   deep-cloned (including their `seq`/`map`/`cache`) per upload; structured child names are
   read as views. Caches are cleared per upload so the upload behaviour is unchanged (every
   present uniform still uploads, as the FramePath test requires).
10. **`UniformInput.from_uniform_view`** — reads the `Uniform` through `Map.get_view` and
    copies vec/mat payloads of <= 16 elements into the stack `fixed` array (no `Vec` clone
    per vec3/mat3/mat4 per frame; larger vectors are copied without `Uniform.to_copy`).
    `V3f` non-fixed uses `f_at` (no `flatten` Vec allocation); `M2` gained a `has_fixed`
    branch so 4-element matrices take the fixed path safely.

**JsonValue / XmlValue** — inspected; no remaining per-call clone hot spots beyond the
already-optimized view accessors (rounds 8-10), and w161 owns loader cold paths, so they
were left untouched.

### post_bench — before → after (stubbed GL; ns/op median/best, allocs/op, bytes/op)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| EffectComposer.render_dt (RenderPass + ShaderPass) | 66 971 / 66 925 | 58 481 / 57 890* | **697.35 → 662.35** | **100 984 → 98 176** |
| WebGLTextures.setTexture2D upload 32x32 RGBA | 7 850 / 7 847 | **877 / 864** | **47.58 → 5.72** | **11 391 → 4 791** |
| WebGLTextures.setTexture2D upload DataTexture 32x32 | 7 853 / 7 843 | **864 / 859** | **47.58 → 5.72** | **11 391 → 4 791** |
| WebGLUniforms.upload (standard material, 41 uniforms) | 5 822 / 5 814 | **2 427 / 2 417** | **122.31 → 6.58** | **9 092 → 695** |
| WebGLUniforms.setValue mat4 (cached) | 20.1 / 19.9 | 18.4 / 18.3* | 0.01 → 0.01 | 18 → 18 |

\* timing medians were taken on a quiet machine early in the round; a final rerun on a
loaded machine showed higher wall times (composer 80 µs, uniforms 3.5 µs) with identical
allocs/bytes, so the deterministic allocation numbers are the evidence. Texture upload is
**~9× faster** (allocs 8.3× fewer, bytes 2.4× fewer: no image-data clones, no property-bag
clones, xxh64 fingerprint); uniform upload **~2.4× faster** (allocs **18.6× fewer**, bytes
**13× fewer**: no node-tree clones / vec payload clones); composer **~13% faster** and 35
fewer allocs/frame (remaining allocs are dominated by the renderer pipeline's `render` of
the scene and quad, outside this round's scope).

### Tests (scratch copy with all Round 14 files)

```
blood test src/examples/jsm/postprocessing                         105/105 passed
blood test src/renderers/webgl                                     239/239 passed
  (WebGLTextures/Uniforms/State/Programs/... incl. 41/41 Textures+Uniforms+State)
blood test src/renderers/WebGLRendererFramePath_tests.blood ...    147/147 passed
  (FramePath, Pipeline, AUDIT33, Gaps, Pmrem, JsonValue, XmlValue, src/textures)
```

### Remaining ideas
- **EffectComposer / FullScreenQuad**: `FullScreenQuad.render` still clones the quad
  `ShaderMaterial`, its one-child `Object3D`, the `BufferGeometry` (attributes maps + Vec
  arrays) and the base `Material` on every draw because
  `registerShaderMaterial` / `registerMeshFromObject` take owned values; a register-in-place
  / `registerQuad(material, geometry, child)` pipeline entry (w160 territory) would remove
  most of the remaining per-pass allocs.
- **`WebGLRenderer.setRenderTargetInternal`** calls `_copy_target_opt` → `to_owned_copy`
  (`RenderTarget.new_default` + `to_copy`) per `setRenderTarget1`, which the composer hits
  2-3× per frame; a field-wise copy or borrowing a view there would cut another ~10-20
  allocs/frame.
- **`WebGLTextures.initTexture`** still builds the cache-key string (`getTextureCacheKey`)
  and compares it textually on every upload; a numeric key/hash would avoid the
  interpolation allocation. `uploadCubeTexture` still uses the old cloned property-bag path
  and `source.clone()`.
- **`WebGLTextures.setupRenderTarget` / render-target property paths** still use
  `getRenderTargetProperties`/`putRenderTargetProperties` (clone bag) — cold, but same
  in-place treatment would apply.
- **`WebGLUniforms`**: structured uniforms still build `"${prefix}.${child}"` strings per
  upload and sampler-array setters allocate `Vec<u64>`/`Vec<f64>`/`Vec<i32>` per upload;
  `UniformNode.setValue` cache clearing is per upload by design (test-mandated).

## Round 15 — EXR i32 chains, GLTF keys/accessors, mergeVertices clone removal, loader views (w165-perf15)

Baseline = fresh scratch copy of the shared repo at start (`blood run --release
bench_exporters.main`, 13 existing cases + new `SceneOptimizer getGeometryHash sphere 8x6`
case); after = same scratch with the changes below. All 14 checksums identical.

### Changes
1. **`EXRExporter.blood`** — deflate hash chains `head`/`prev` are now `Vec<i32>` (256 KB
   instead of 512 KB per ZIP call); Adler-32 reduces once per 5552-byte chunk (zlib NMAX)
   instead of 4096; the deflate stream is written straight into the zlib output `Bytes`
   (`exr_deflate_fixed_into`, no intermediate `Vec` + copy; `exr_deflate_fixed` kept as a
   wrapper); `parse` compresses blocks from slices of `raw` (no per-block `arr` copy
   before the compressed-size check).
2. **`GLTFExporter.blood`** — material/image/texture dedup keys are structural
   (`GltfMaterialKey` / `GltfImageKey` / `GltfTextureKey` structs compared field-by-field,
   NaN-safe) instead of 30-field `"${...}"` interpolated strings; `gltf_process_accessor`
   has typed single-pass fast paths (F64→float, U16, U32 non-normalized) that compute
   min/max and write bytes in one loop via `Bytes.push_u32_le`/`push_u16_le` (no
   per-value enum dispatch through `gltf_attr_value`/`gltf_write_component`); mesh
   `weights`/`targetNames` are only cloned when non-empty; `gltf_process_animation`
   borrows the channel instead of deep-cloning it before cloning its arrays.
3. **`BufferGeometryUtils.blood`** — `mergeVertices` no longer deep-clones every input
   attribute (`a.to_owned()` into a scratch `Vec`) nor re-clones in the remap pass:
   attributes are read through `get_view` in the quantization pass, stride/offset pass and
   remap pass (the quantized pass stays one tight loop per attribute; on-the-fly
   per-vertex quantization through map lookups was measured slower, so the single
   quantized buffer is kept); `mergeGeometries` builds a name→index map when there are
   more than 8 attributes / morph names (linear scan kept below that, where it is cheaper
   than allocating the map).
4. **`SceneOptimizer.blood`** — `getGeometryHash` builds `indexHash_positionHash_sig`
   directly in one `Bytes` builder with `push_i64`/`push_str` (no `"${...}"`
   interpolation, no nested `getAttributesSignature` allocation; signature code shared
   via `getAttributesSignatureInto`).
5. **`unwrapUVs.blood`** — `uw_readMesh` reads the position attribute through a `view`
   (`uw_readMeshBody(geometry, settings, position: view BufferAttribute)`), and the UV
   read + final remap loop use `attributes.get_view` instead of `attributes.get`
   (previously every attribute was deep-cloned twice).
6. **`GLTFLoader.blood`** — `gl_accessor_values_v` takes the already-resolved accessor
   view so `gl_load_accessor` does not re-resolve the accessor in `gl_accessor_values`;
   `gl_ext_v` returns `Option<view JsonValue>` (no `to_owned()` extension clones; all 11
   material-extension call sites use `if gl_ext_v(...) is .Some(ext)`); `gl_load_buffers`
   reads each buffer definition through `gl_view_at` (`gl_load_buffer_def`) instead of
   cloning it with `gl_at`.
7. **`PLYLoader.blood`** — the element descriptor is moved into `buffer.descriptors`
   after the element loop instead of cloning it at insert (no per-element descriptor
   clone).
8. **`bench/exporters_bench.blood`** — new case `SceneOptimizer getGeometryHash sphere
   8x6` (2000 iters).

### exporters_bench — before → after (median / best ns/op, allocs/op, bytes/op)

| benchmark | before median / best | after median / best | allocs/op | bytes/op |
|---|---:|---:|---:|---:|
| GLTFExporter JSON (sphere 8x6) | 24 242 / 23 948 | **16 982 / 16 899** (last run 22 505, load) | **53 → 48** | 84 552 → 84 904 |
| GLTFExporter GLB (sphere 8x6) | 20 512 / 19 593 | **16 805 /16 788** (best observed 14 921) | **53 → 48** | 71 240 → 71 592 |
| EXRExporter 16x16 half ZIP | 25 616 / 25 243 | 21 202 / 20 635 (best observed) | **11 → 10** | **543 856 → 282 728** |
| EXRExporter 16x16 half RLE | 12 414 / 11 279 | 11 508 / 11 091 | **53 → 37** | **18 216 → 16 040** |
| mergeVertices sphere 8x6 non-indexed | 8 136 / 7 772 | **6 820 / 6 802** | **20.1 → 16.1** | **45 764 → 29 604** |
| mergeGeometries 4 boxes | 2 348 / 2 222 | 2 150 / 2 106 | 17.05 → 17.05 | 14 350 → 14 350 |
| SceneOptimizer getGeometryHash sphere 8x6 (new) | 2 494 / 2 470 | 2 111 / 2 108 | **4.005 → 3.006** | **317 → 253** |

Speed-ups / savings: GLTF JSON/GLB ~1.2–1.4× time and 5 fewer allocs/op (material key no
longer interpolates 30 fields; accessor min/max + write is one typed pass); EXR ZIP bytes
**-48%** (i32 chains; 256 KB saved per ZIP call) and RLE allocs **53 → 37**, bytes -12%;
mergeVertices time ~1.2×, allocs -20%, bytes **-35%** (no input attribute clones);
getGeometryHash allocs -25%, bytes -20%. Note the machine was load-noisy during these
runs (unrelated OBJ/PLY/STL rows moved ±30% between runs); the deterministic
allocs/bytes columns and checksums are stable.

### Tests (scratch copy with all Round 15 files)

```
blood test src/examples/jsm/exporters   55/55 passed
blood test src/examples/jsm/utils       93/93 passed
blood test src/examples/jsm/loaders    346/346 passed
```

### Remaining ideas
- **GLTFExporter**: `gltf_attr_slice` / `gltf_attr_subtract` / `gltf_attr_to_u16` still
  copy into fresh `Vec`s; `gltf_process_animation` / `gltf_process_skin` still clone their
  `times`/`values`/`inverseBindMatrices`/`joints` into `BufferAttribute`s (an accessor
  entry point taking a slice would remove those clones); `gltf_attr_component_type` /
  `gltf_write_component` fallback (normalized/integer attributes) is still per-value
  enum dispatch; JSON writer number formatting remains the bulk of GLTF JSON time.
- **EXR**: the fixed-Huffman LZ77 loop (hash-chain walk + `exr_emit_match` code search)
  is the remaining ZIP time; the distance/length code search is a linear 29/30-entry scan
  per match and could be a small lookup table; `parse` still collects blocks into
  `Vec<Vec<u8>>` before copying into the output.
- **BufferGeometryUtils**: `mergeVertices` still allocates the full `f64` quantized
  intermediate (18 KB for the 8×6 sphere); a specialized all-F64 path that quantizes
  into a stack buffer per vertex with hoisted attribute views would remove it, and
  `bgu_remap_attribute`'s non-F64 fallback is per-component `get_f64`/`set_f64`;
  `mergeGeometries` still calls `keys_view()` per geometry (clones the key strings) and
  uses `get_view(name)` per attribute per pass — a per-attribute index plan would help
  large attribute counts.
- **unwrapUVs**: weld/edge maps still build `"${x},${y},${z}"` / `"${a},${b}"` string
  keys per vertex/edge, and `result.to_copy(geometry)` deep-clones all attributes right
  before they are replaced by the remapped ones.
- **GLTFLoader**: `gl_at`/`gl_at_v` still return owned clones at ~30 cold call sites
  (node/mesh/skin/accessor/animation lookups); `gl_accessor_values_v` still fills a
  `Vec<f64>` through per-component `gl_read_component` (could read typed runs directly);
  `gl_ext` (non-view) is still used in a few places.
- **PLYLoader**: `ply_apply_element` allocates a `Color` per colored vertex and
  `ply_make_layout` rebuilds per-element layout `Vec`s (cold).
- **USDZExporter** (from Round 13): per-property `"${...}"` interpolation in
  `USDNode.addProperty` / `addPropertyMeta` and time-sample builders still allocate per
  line (not touched this round).

## Round 17 — GLTF accessor views, EXR emit/chunks, mergeVertices stack quantize, unwrapUVs numeric keys, loader/USDZ/PLY cleanup (w168-perf17)

Baseline = fresh scratch copy of the shared repo at start (Round 15 code, `blood run
--release bench_exporters.main`); after = same scratch with the changes below. All 14
existing case checksums are identical, plus two new cases (`USDZExporter sphere 8x6`,
`unwrapUVs box`, 500/200 iters) whose checksums are identical before/after.

### Changes
1. **`GLTFExporter.blood`** — `gltf_process_accessor` is now a thin wrapper over
   `gltf_process_accessor_range(w, attr: view BufferAttribute, start, count, isIndex)`
   (typed F64/U16/U32/I8/I16/I32 fast paths write `[start, start+count)` straight into
   `w.bin`; normalized attributes keep the old fallback path so their output is
   unchanged). New `gltf_process_accessor_f64` writes a raw `[f64]` slice accessor
   directly (animations `times`/`values`, skin `inverseBindMatrices` no longer clone
   their `Vec`s into a `BufferAttribute`); `gltf_process_accessor_u16` writes the
   JOINTS_0 U16 accessor from any integer attribute without the intermediate attribute;
   `gltf_process_accessor_sequential` writes group indices directly (no `Vec<u32>`);
   multi-material group index ranges use `gltf_process_accessor_range` (no
   `gltf_attr_slice` copy); relative morph targets pass views (no attribute clone).
   `gltf_attr_component_type` / `gltf_attr_value` / `gltf_attr_subtract` take views.
2. **`ExportCommon.blood`** — `jw_num` appends through `push_js_json_num` (no
   `js_json_num` string per number); `jw_u64` / `jw_i64` use `Builder.push_u64/push_i64`.
   Output bytes identical.
3. **`EXRExporter.blood`** — fixed-Huffman literals use a branchless 8-bit bit-reverse
   (`exr_rev8`) instead of the per-bit loop; length/distance code search is a binary
   search in `exr_emit_match` (same index as the old 29/30-entry scan, no array-param
   copy); LZ77 match extension compares 4 bytes at a time; `parse` writes the header
   first, reserves the offset table, compresses each block straight into the output
   `Bytes` and patches the offset table with `slice_mut` — no `Vec<Vec<u8>>` chunk list
   and no second copy of the chunk payload.
4. **`BufferGeometryUtils.blood`** — `mergeVertices` has an all-F64 fast path: hoisted
   `view Vec<f64>` slices per attribute (`Vec<[f64]>`, item sizes in a stack array) and
   a stack quantization buffer (`[f64; 4096]`) — the heap quantized intermediate is gone
   for geometries up to 4096 components; larger / non-F64 / normalized geometries use
   the previous heap `Vec` path unchanged.
5. **`unwrapUVs.blood`** — weld / edge / vertex / rebuild-lookup maps are keyed by
   `@derive(Copy, Eq, Hash)` numeric structs (`UwPointKey` f64 bits, `u64` edge key
   `(min<<32)|max`, `UwVertexKey`, `UwLookupKey`) instead of `"${...}"` strings;
   `uw_rebuildGeometry` builds the result geometry field-by-field instead of
   `result.to_copy(geometry)` (no deep clone of every attribute right before replacing
   it; morph attributes still cloned as before); `uw_remapAttribute` has an F64 copy
   fast path.
6. **`GLTFLoader.blood`** — remaining `gl_at` / `gl_at_v` call sites (~16: bounds,
   camera, skin, joint bone, node transform, instanced mesh, skinned mesh, node object,
   pointer names, animation load/decode) use `gl_view_at` / `get_view` / `at_view` and
   `gl_opt_u64_v`; `gl_apply_node_transform` takes a view and reads via `gl_f64_view`;
   `gl_accessor_values_v` hoists the buffer slice and fills typed runs per
   componentType (one dispatch per accessor instead of per component
   `gl_read_component`); `gl_f32` is `std.f32.from_bits(...).to_f64()` (no `pow` per
   component); `gl_u32/i32/u16/i16/f32` take `[u8]` slices.
7. **`PLYLoader.blood`** — `ply_apply_element` computes vertex/face colors with
   `three.math.SRGBToLinear` directly (no `Color.new` + `setRGB` per colored vertex);
   `ply_make_layout` preallocates the per-element `typeCodes`/`countCodes`/`itemCodes`
   Vecs with `properties.len()`.
8. **`USDZExporter.blood`** — new `USDNode.addPropertyBuilder` /
   `addPropertyMetaBuilder`; `usdz_vector3_array_view_into`, `usdz_vector3_array_into`,
   `usdz_vector2_array_into`, `usdz_mesh_vertex_count_into`,
   `usdz_mesh_vertex_indices_into`, `usdz_build_matrix_into` write into a `Builder`;
   mesh geometry properties (counts, indices, points, normals, uv/uv1/color) and
   transform (matrix / translate / orient / scale) build one `Builder` each instead of
   nested `"${...}"` interpolation (the old string helpers remain as wrappers).
9. **`bench/exporters_bench.blood`** — new cases `USDZExporter sphere 8x6` (500 iters)
   and `unwrapUVs box` (200 iters).

### exporters_bench — before → after (deterministic columns; ns/op is load-noisy)

| benchmark | before allocs / bytes per op | after allocs / bytes per op |
|---|---:|---:|
| GLTFExporter JSON (sphere 8x6) | 48.000 / 84 904 | 48.000 / 84 904 (checksum identical) |
| GLTFExporter GLB (sphere 8x6) | 48.000 / 71 592 | 48.000 / 71 592 (checksum identical) |
| EXRExporter 16x16 half ZIP | 10.000 / 282 728 | 10.000 / **282 712** |
| EXRExporter 16x16 half RLE | 37.000 / 16 040 | 37.000 / **15 784** |
| mergeVertices sphere 8x6 non-indexed | 16.105 / 29 604.4 | 16.105 / **14 308.4** (-52%) |
| USDZExporter sphere 8x6 (new) | 252.022 / 195 477.7 | **243.022 / 178 013.7** (-9 allocs, -9% bytes) |
| unwrapUVs box (new) | 1 027.060 / 130 319.2 | **1 019.060 / 125 839.2** (-8 allocs, -3.4% bytes) |

Timing (median / best ns/op) was measured in paired back-to-back runs on the shared
machine (load average 5–8, medians swing ±30% between runs): GLTF JSON 16 814→16 959
(best 16 632→16 903), GLB 12 998→13 072, mergeVertices 7 346→9 147 in the noisiest pair
and 8 481 vs 8 455 in an earlier pair (equal within noise), EXR ZIP 21 479→24 931
(best 21 027→22 170; ZIP time is dominated by the 256 KB head/prev table init, not the
emitter), EXR RLE 11 922→15 434 (code path untouched apart from header/chunk order;
noise), USDZ 32 174→46 334 and unwrapUVs 45 974→51 356 (both moved with load; only the
allocs/bytes columns are conclusive). GLTFExporter animation/skin/group/morph accessors
and loader changes are not covered by this bench (the sphere case has no animation, skin,
morph targets or groups).

### Tests (fresh scratch copy with all Round 17 files)

```
blood test src/examples/jsm/exporters   55/55 passed
blood test src/examples/jsm/utils       93/93 passed
blood test src/examples/jsm/loaders    346/346 passed
```

### Remaining ideas
- **GLTFExporter**: normalized attributes still take the old per-value
  `gltf_attr_value` / `gltf_write_component` fallback (and its existing
  double-normalize behavior was kept so output bytes do not change; a deliberate fix
  would need a test); `gltf_process_accessor` still allocates a `Vec<f64>` for
  `min`/`max` per accessor (stack arrays for itemSize ≤ 4 would drop 2 allocs per
  accessor); JSON writer keys/strings still go through `jw_escaped_into` per key.
- **EXR**: LZ77 time is dominated by allocating + zero-initializing the 2×32 768-entry
  `head`/`prev` tables per block (256 KB zero fill per `exr_compress_zip` call); a
  reusable per-parse table (or a smaller hash table for small blocks, which changes the
  compressed bytes) would be the next win; `exr_reorder_and_predict`/`exr_reorganize`
  still allocate their temporary `Vec<u8>` per block.
- **BufferGeometryUtils**: `mergeGeometries` still calls `keys_view()` per geometry and
  resolves attributes by name (`get_view(name)`) in every pass — a per-attribute index
  plan (and iterating `attributes.for_each`) would avoid the per-geometry key slices;
  `bgu_remap_attribute`'s non-F64 fallback is still per-component `get_f64`/`set_f64`.
- **unwrapUVs**: `edges.get(key)` / `edges.keys_view()` still iterate string-free but
  `Map<u64, Vec<UwEdgeRef>>::get` clones the edge list per edge; `uw_parameterize`
  clones `uv` for `candidate`; `uw_growCharts` clones each face's `neighbors` Vec per
  BFS step; `uw_readMeshBody` still pushes `Vector3`s into `record.points` and clones
  face normals per face.
- **GLTFLoader**: `gl_ext` (owned) is still used in a few places (e.g. `gl_load_lights`
  clones the whole `KHR_lights_punctual` extension and its lights array); `gl_arr_at`
  still clones whole arrays in `gl_load_lights`, `gl_node_is_joint`,
  `gl_build_primitive_geometry` attribute helpers; `gl_component_array` still converts
  F64 values into typed arrays element by element.
- **PLYLoader**: the per-element scalar/list temp `Vec`s and per-vertex `PlyCustomResolved`
  lookups in `ply_apply_element` remain; `ply_attr_from_f64` (non-owned path) still
  copies values element by element.
- **USDZExporter**: time-sample builders (`usdz_build_vector3_time_samples`,
  `usdz_build_quaternion_time_samples`) and the material/texture property strings still
  use `"${...}"` interpolation; `usdz_node_to_string` clones each child node
  (`n.children[c].clone()`) and builds `usd_pad_str` per node.

## Round 16 — WebGPU layer CPU perf (w166-perf16)

New bench: `bench/webgpu_bench.blood` (entry `bench_webgpu.main`, wired into `bench/run.sh`
as `webgpu`). It covers three areas:

1. **WGSLNodeGraph traversal + `WGSLNodeBuilder.buildCode`** for (a) a textured MeshBasic
   graph, (b) a MeshStandard node-material graph (`PhysicalLightingModel` default) with
   2 directional lights + ambient + a `DFGLUT()` lookup (`DFG_LUT` texture), (c) a
   MeshPhysical node-material graph (anisotropy) with 2 lights + ambient. Each prints
   ns/op, allocs/op, bytes/op and a checksum over emitted WGSL lengths + hashes.
2. **WebGPUFrame build with the mock device**: `buildTSLMaterialGraph`,
   `buildTSLStandardMaterialGraph` (2 lights), `createProgramFromBuilder` (v+f),
   bind-group creation (layout + bind group + uniform bind group),
   `addWebGPUSceneObject` on a fresh mock device / `RendererPipeline`, and the cached
   draw-token render loop (`Renderer.render` -> `WebGPUBackend.draw`).
3. **WebGPUBackend descriptor assembly**: `assembleRenderPipelineDescriptor`,
   `WebGPUPipelineUtils.createRenderPipelineForObject`,
   `WebGPUBackend.createRenderPipelineForObject`, `createProgramFromBuildCode`.

### What was changed (only `src/renderers/webgpu/nodes/WGSLNodeGraph.blood`)

- **`nodeBuilder` clones removed from the traversal hot path.** `NodeBuilder` carries the
  full `node_data` map (6 000+ entries on the standard graph); every `let nb = g.nodeBuilder`
  / `g.nodeBuilder.clone()` that was later mutated deep-copied the whole map (≈ 0.4 ms /
  4.5 MB per clone). `graphBuildNodeImpl` (id assignment + `node_setup`), `graphBuildVarying`,
  `graphBuildVar`, `graphBuildAssign`, `graphBuildProperty`, `graphBuildRangeNode`, and the
  graph entry points now move the builder out (`let nb = move g.nodeBuilder`) and move it
  back; read-only uses (`graphBuildShadowNode`, `PMREM`, `Lights`, `Member`, `Array`,
  `ArrayElement`, `Flip`, `Set`, `Bitcast`, `PackFloat`, `UnpackFloat`, `Loop`, `Environment`,
  the post-stage `graphNodeType` calls) pass `g.nodeBuilder` directly without cloning.
- **`graphCountUsage` rewrite.** Single lookup + insert on the stage key-count map (was
  `contains` + `lookup` + `insert` with three key clones), `take_data_from_node` /
  `set_data_from_node` instead of clone+write-back, no `stage.clone()` per child, and the
  child recursion now walks `n.kind` directly (`graphCountUsageChildren`) instead of
  calling `Node.children()` (which built a `Vec<Node>` and cloned every child per node).
- **Top-level structural key cache** (`graphNodeKeyCached`) — keys are unchanged textually
  (`graphNodeKeyDepth`), so emitted WGSL and all checksums are identical.
- No changes to `WGSLNodeBuilder.blood`, `WebGPUFrame.blood`, `WebGPUBackend.blood`,
  `WebGPUPipelineUtils.blood` or `src/nodes/*`.

### webgpu_bench — before → after (paired runs; ns/op median / best, allocs/op, bytes/op)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | 253 210 / 246 738 | **167 574 / 165 357** | 1 325 → **1 062** | 907 160 → **514 832** |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | 413 112 215 / 406 558 306 | **74 533 910 / 72 410 229** | 1 406 080 → **443 082** | 3 690 718 725 → **419 735 161** |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | 514 460 781 / 470 378 688 | **94 424 583 / 92 891 917** | 1 668 551 → **507 505** | 4 764 160 881 → **476 411 797** |
| WebGPUFrame buildTSLMaterialGraph | 264 534 / 257 033 | **197 116 / 195 284** | 1 478 → **1 197** | 927 408 → **534 504** |
| WebGPUFrame buildTSLStandardMaterialGraph (2 lights) | 525 439 / 492 377 | **332 297 / 329 118** | 2 623 → **2 069** | 2 059 712 → **1 005 216** |
| WebGPUFrame program creation (v+f) | 9 763 / 9 585 | 8 543 / 8 386 | 22.66 → 22.53 | 14 654 → 14 457 |
| WebGPUFrame bind groups (layout+bindgroup+uniform) | 558 / 551 | 481 / 479 | 4.02 → 4.02 | 2 014 → 2 014 |
| WebGPUFrame addWebGPUSceneObject (TSL textured, fresh mock device) | 328 294 / 296 671 | **244 204 / 242 542** | 1 846 → **1 565** | 1 025 616 → **632 712** |
| WebGPUFrame render (draw token sequence, cached) | 5 780 / 5 704 | 5 031 / 5 024 | 73.4 → 72.0 | 9 977 → 8 012 |
| WebGPUBackend assembleRenderPipelineDescriptor | 109.4 / 108.8 | 107.5 / 106.7 | 2.00 → 2.00 | 840 → 840 |
| WebGPUPipelineUtils.createRenderPipelineForObject | 361.8 / 352.4 | 440.6 / 328.5* | 6.00 → 6.00 | 1 200 → 1 200 |
| WebGPUBackend.createRenderPipelineForObject | 492.2 / 484.3 | 507.6 / 471.2* | 9.00 → 9.00 | 1 529 → 1 529 |
| WebGPUBackend.createProgramFromBuildCode | 10 794 / 10 141 | 11 978 / 10 601* | 44.0 → 44.0 | 7 650 → 7 650 |

\* untouched code paths; differences are machine-load noise (identical allocs/bytes).
All 13 checksums were **identical before and after** (emitted WGSL byte-for-byte equal).
The node-material graphs are now **5.5× faster** (standard) / **5.4× faster** (physical)
with **3.2× fewer allocs** and **~9–10× fewer bytes**; the small textured graph is ~1.5×
faster. The remaining standard-graph time is dominated by graph construction
(`lights_graph_from_entries_with_model`, ~20 ms for 1 light / ~41 ms for physical 2 lights,
6–9.5k nodes) in `src/nodes`, plus structural-key string building and `g.builder` clones.

### Tests (fresh scratch copy with the Round 16 file)

```
blood test src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood        31/31 passed
blood test src/renderers/webgpu/nodes/WGSLNodeFunction_tests.blood      8/8 passed
blood test src/renderers/webgpu/nodes/NodeLibraries_tests.blood         3/3 passed
blood test src/renderers/webgpu/nodes/WGSLNodeBuilder_graph_tests.blood 5/5 passed
blood test src/renderers/webgpu/nodes/WGSLNodeBuilder_tests.blood      29/29 passed
blood test src/renderers/webgpu/WebGPUFrame_tests.blood                 4/4 passed
blood test src/renderers/webgpu/WebGPUFrame_tsl_tests.blood            10/10 passed
blood test src/renderers/webgpu/WebGPUMockDevice_tests.blood            4/4 passed
blood test src/renderers/webgpu/WebGPUBackend_tests.blood              39/39 passed
blood test src/renderers/webgpu/WebGPUBackend_upload_tests.blood       12/12 passed
blood test src/renderers/webgpu/utils                                   29/29 passed
blood test src/renderers/webgpu/descriptors                             65/65 passed
```

### Remaining ideas
- **Graph construction** (`lights_graph_from_entries_with_model` / `PhysicalLightingModel`
  in `src/nodes`, w160 territory): 20 ms (standard 1 light) / 41 ms (physical 2 lights,
  9 572 nodes, ~100–200k allocs) before traversal even starts; a MeshPhysical graph with
  clearcoat + sheen + iridescence + anisotropy and 2 lights exceeded 4 GB during
  construction (OOM) — worth investigating there.
- **`WGSLNodeGraph` still clones `g.builder` (`WGSLNodeBuilder`) in ~30 places**
  (`g.builder.clone()` / `let wb = g.builder`) and builds `OperatorNode` / `MathNode` /
  `JoinNode` / `SplitNode` wrapper structs with `graphBaseNode(n)` + field clones per
  node in `graphBuildNodeInner`; passing borrowed fields to `generate_fields`-style
  helpers would remove most of the remaining ~170k fragment allocs.
- **Structural keys** (`graphNodeKeyDepth`) still build nested interpolated strings
  (2-level recursion) per node; a numeric hash / string-builder key would cut the
  remaining ~22k key allocs in countUsage (keys must stay behaviourally identical).
- **`graphCountUsageChildren` duplicates `Node.children()`**; if `Node.children()` in
  `src/nodes/Node.blood` exposed a borrowed/callback iteration, the duplication could go.
- **WebGPUFrame render** is ~5 µs/frame with ~72 allocs/frame (cached draw token path:
  `Renderer.render` -> `beginRender` / `draw` / `finishRender`), the next target for
  per-frame WebGPU CPU cost.

## Round 12 — CPU frame path: projectObject / renderObjects / uniform uploads / flow-code rope (w160-perf12)

Baseline = current shared repo at start of round; after = same scratch with the changes below.
Checksums are identical on every bench row (render: 100 / 1000 / 600 / 100; nodes: 510 /
102051 / 765000 / 1846200 / 846600 / 1020000 / 339660 / 3060 / 1020 / 542895 / 13872000).
Renderer baselines/afters were taken with the **new** `render_bench` described below (setup
excluded from the timed loop), so they are not directly comparable to Round 10's numbers;
Round 10's numbers with the old (setup-included) bench are quoted for reference.

### Changes

**Renderer CPU path (`WebGLRendererPipeline.blood`, `webgl/WebGLRenderLists.blood`,
`webgl/WebGLBindingStates.blood`, `webgl/WebGLUniforms.blood`,
`webgl/WebGLAttributes.blood`, `webgl/WebGLMaterials.blood`)** — quad/display-node regions
untouched:
1. **`projectObject`** — reads the registered object's scalars directly through a borrowed
   `objectsById.get_view` (no `ObjectFlags` build); the per-mesh geometry-upload check
   (`geometryUploadFrame.lookup(geoId) != frame`) is done inline before calling
   `updateObjectGeometryById` (which cost ~90–140 ns/call on its hit path — the call itself
   plus the flags struct — and is now skipped for every already-uploaded mesh); the
   geometry bounding-sphere lookup for sorting only runs when sorting and the object has no
   own bounding sphere; children are recursed through `children.get_view`. The geometry
   frustum helper takes `hasBoundingSphere` + `Sphere` directly.
2. **`sortRenderList`** — sorts the list in place (`p.renderLists.items[li].sortDefault()`)
   instead of cloning the whole `WebGLRenderList` (pooled items + buckets) per frame.
3. **`WebGLRenderList.sortDefault`** — specialized in-place quicksort (median-of-three,
   insertion sort for ≤16-element partitions, tail loop) over the `Vec<RenderItem>` with a
   plain integer comparator (no closure / function-pointer indirection per comparison, no
   temporary allocation). `sort()` with custom comparators is unchanged.
4. **`renderObjects`** — one O(nodes) DFS indexes `id → child-index path` (with a reusable
   `Object3D` scratch copy per draw: `copyObjectForRender`, no allocation and no string
   clones) instead of `findObjectShallowById`'s O(items·nodes) tree search + full shallow
   copy per item. Single-item lists keep the old path.
5. **`WebGLBindingStates.setupBorrowed`** — explicit-id geometries fast-path the
   `(geometryId, objectId, programId, wireframe)` tuple numerically (no per-draw
   `geometryBindingStateKey` string build); switching states moves the live `BindingState`
   back into the map and clones only the loaded state (previously two deep clones per
   switch); `needsUpdateInfo` reads `currentState.attributes` through the field instead of
   copying the map.
6. **`WebGLAttributes.attributeFingerprint`** — hashes the attribute bytes directly without
   allocating the intermediate `Vec<u8>`, and replaces the `% 4294967291` division per byte
   with an exact `2^32 - 5` fold (same hash value as before).
7. **`WebGLUniforms.uploadNodes` / `uploadNode`** — moves each `UniformNode` out of its
   container and back (`std.mem.take`) instead of cloning it (the old clone deep-copied its
   cache Vec / seq / map per uniform per upload); flat lookups borrow the value through
   `Map.get_view` and skip building the `prefix.name` key when there is no prefix. The
   node's cache is cleared before `setValue`, preserving the previous observable GL
   recording behaviour (cached-program re-uploads).
8. **`setProgram`** — `textures.resetTextureUnits` + recorder reset in place (no
   `TextureUnits.new` / `WebGLTextures` copy); `replayTextureUnits` returns immediately when
   no bindings were recorded (just syncs the unit counter); change detection reads a
   Copy `PropsView` scalar snapshot through `materialProps.get_view` (no string clones),
   material version updates write `hasVersion/version` in place (`setPropsVersion`), and the
   full `PipelineMaterialProps` copy + `upsertProps` write-back only happen when the draw
   actually refreshes/uploads uniforms or changes `receiveShadow`; `materialParamsIndex` is
   looked up once; the registry object lookup only runs for skinned/batched/morph draws.
9. **`WebGLMaterials.setUniform`** — moves the existing `Uniform` out of the map, moves the
   new value in (no deep `Uniform` / value clone) and re-inserts; `setUniformColor` still
   allocates one small Vec.

**Nodes / TSL**
10. **`NodeBuilder.add_line_flow_code` / `add_flow_code`** — append in place with `str.push`
    (flow moved out with `std.mem.replace`, appended, moved back) instead of rebuilding the
    whole accumulated string via interpolation on every line. `flow_code` stays a plain `str`
    field so every reader/test is unchanged. Fixes the O(N²) flow accumulation for large
    shaders (4000-line flow block: **281× faster**, allocs 4018 → 19, bytes 375 MB → 530 KB).
11. **Borrowed-field `generate_fields`** added for the remaining `Node.generate` arms that
    still cloned the node/children: `LoopNode` (params/body/header), `BitcastNode`,
    `PackFloatNode`, `UnpackFloatNode`, `BitcountNode`, `Packed4x8IntegerNode`; `Node.generate`
    dispatches to them. (`Texture`/`PassTexture`/`PassMultipleTexture`/`BufferAttribute`/
    `Code`/`FunctionCall`/`TextureSize` arms still construct structs — see remaining ideas.)

**Benchmarks**
12. **`bench/render_bench.blood`** — setup (pipeline + scene + camera) is now built once per
    sample and excluded from the timed loop; the timed loop is the per-frame path.
    `projectObject` cases now include `sortRenderList` (`projectObject+sort`), and the
    `renderObjects` case sorts the projected list first (the real frame path, which groups
    items by material). Checksums unchanged (100 / 1000 / 600 / 100).
13. **`bench/nodes_bench.blood`** — added `add_line_flow_code 4000 lines` (4000 calls on one
    builder; checksum = final flow length 13 872 000).

### render_bench — before → after (new bench, stubbed GL; setup excluded)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| projectObject+sort (100 meshes) | 68 406 / 64 768 | **7 558 / 7 371** | 3.41 → **0.395** | 2 633 472 → **34 254** |
| projectObject+sort (1000 meshes) | 272 333 / 261 981 | **109 323 / 99 865** | 8.25 → 4.10 | 2 977 628 → **351 862** |
| renderObjects (list of 100 items, sorted) | 129 324 / 128 923 | **102 106 / 101 097** | 368.5 → **122.5** | 132 893 → **89 567** |
| renderBufferDirectFull (1 draw) | 1 236 / 1 210 | **1 087 / 1 074** | 3.11 → **1.11** | 3 599 → **3 071** |

Speed-ups (median): projectObject+sort 100 **9.1×** (bytes 77× fewer — the baseline
`sortRenderList` clone / `sort_by` closure dominated small lists), projectObject+sort 1000
**2.49×**; renderObjects **1.27×** (allocs 3.0× fewer, bytes 1.5× fewer);
renderBufferDirectFull **1.14×** (allocs 2.8× fewer). For reference with the old
setup-included bench, Round 10 measured projectObject 1000 = 282–341 µs, renderObjects = 171 µs,
renderBufferDirectFull = 1.48 µs; the old bench also recreated the pipeline + 1000-mesh scene
inside every timed sample (≈115 µs/iteration at 20 iterations), which the new bench removes.

**three.js comparison**: projectObject+sort 1000 meshes is now **~100–109 µs** (best ~96 µs)
including list build + sort, vs three.js culling alone at 157.6 µs — the Blood CPU projection
path is now below the three.js culling-only number. renderBufferDirectFull ~1.07–1.09 µs is
below three.js 1.67 µs. renderObjects (100 items) is ~102 µs (was 171 µs in Round 10 on the
old bench).

### nodes_bench — before → after (ns/op; deterministic allocs/bytes)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| build 1000-op TSL graph | 75 832 715 / 71 465 610 | 82 659 388 / 77 538 200 | 500 500 → 500 500 | 792 792 000 → 792 792 000 |
| collect + type_name 1000-op graph | 250 890 854 / 196 201 463 | 261 607 950 / 201 183 192 | 1 002 010 → 1 002 010 | 1 591 806 736 → 1 591 806 736 |
| NodeBuilder.build ConstNode | 719 / 688 | 634 / 603 | 5 → 5 | 9 976 → 9 976 |
| NodeBuilder.build 15-op graph | 25 282 / 25 094 | 24 158 / 22 952 | 129 → 129 | 271 776 → 271 776 |
| NodeBuilder.build 63-op balanced graph | 121 929 / 119 359 | 120 842 / 120 394 | 617 → 617 | 1 306 848 → 1 306 848 |
| MeshStandardNodeMaterial.setup_variants | 3 928 / 3 877 | 4 228 / 4 147 | 33 → 33 | 20 840 → 20 840 |
| NodeMaterial.build (MeshStandard, PBR) | 90 438 / 88 982 | 88 528 / 86 017 | **522 → 511** | **448 759 → 445 959** |
| BloomNode.setup | 315 303 / 304 210 | 285 535 / 285 231 | 2 041 → 2 041 | 2 585 760 → 2 585 760 |
| SSAONode.setup | 360 217 / 355 408 | 323 681 / 316 206 | 2 406 → 2 406 | 2 891 320 → 2 891 320 |
| SSAONode.setup + build AO graph | 567 736 / 557 983 | 553 262 / 547 429 | **3 844 → 3 630** | **4 646 560 → 4 387 600** |
| **add_line_flow_code 4000 lines** | 20 744 444 / 20 643 998 | **73 871 / 73 706** | **4 018 → 19** | **375 207 552 → 530 416** |

`add_line_flow_code` 4000 lines is **281× faster** (allocs 211× fewer, bytes 707× fewer);
`NodeMaterial.build` allocs -11/op and bytes -2.8 KB/op; `SSAO setup + build` allocs -5.6%,
bytes -5.6%. Other rows are unchanged within machine noise (timings on the shared 8 GB Mac
varied ±15–25% between runs; allocs/bytes are deterministic and match exactly).

### Tests (scratch copy)
```
blood test src/renderers/WebGLRendererPipeline_tests.blood  33/33 passed
blood test src/renderers/WebGLRendererFramePath_tests.blood  5/5 passed
blood test src/renderers/WebGLRendererGaps_tests.blood       9/9 passed
blood test src/renderers/AUDIT33_tests.blood                15/15 passed
blood test src/renderers/WebGLRendererPmrem_tests.blood     17/17 passed
blood test src/renderers/WebGLRendererQuadPass_tests.blood  24/24 passed
blood test src/renderers/WebGLRenderer_tests.blood          16/16 passed
blood test src/renderers/webgl/WebGLBindingStates_tests.blood 9/9 passed
blood test src/renderers/webgl/WebGLPrograms_tests.blood   16/16 passed
blood test src/renderers/webgl/WebGLUniforms_tests.blood   14/14 passed
blood test src/renderers/webgl/WebGLAttributes_tests.blood  6/6 passed
blood test src/renderers/webgl/WebGLRenderLists_tests.blood 12/12 passed
blood test src/renderers/webgl/WebGLMaterials_tests.blood  11/11 passed
blood test src/nodes                                      534/539 passed (5 failed: Schlick_to_F0 builds a Node + 4 VolumetricLightingModel flow tests — pre-existing on the current shared repo: they fail identically with the shared `NodeBuilder.blood`/`AssignNode.blood` and come from the in-flux assign/flow semantics owned by w159-tslscan)
blood test src/materials/nodes                             76/77 passed (1 failed: MeshPhysicalNodeMaterial anisotropy "clamp" != "saturate" — pre-existing on the current shared repo, fails with the shared node files)
```
Two regressions were caught and fixed during the round: (a) `setProgram`'s end-of-draw
`upsertProps` was overwriting the freshly updated property bag with the stale pre-`getProgram`
copy (now the full bag is re-read only when the draw actually wrote it); (b) moving the
`UniformNode` out and back persisted its uniform cache, which suppressed the cached-program
re-upload the FramePath test requires (cache is now cleared before `setValue`, matching the
previous observable GL recording). `WebGLBindingStates` state switching was adjusted to keep
the current state also in `states` (test asserts `states.len() == 2` after switching back).

### Remaining ideas
- **Renderer**: `setProgram` is still ~0.4–0.6 µs/draw on the cached path (large function:
  ~34 bounds traps / 300 spills per `blood profile`; the remaining cost is the long chain of
  per-draw registry lookups and `geometry.attributes.lookup/contains` string hashes). A
  precomputed per-(material, geometry, program) draw-parameter cache (or a draw descriptor
  struct built once per list item) would cut the rest; `renderObjectsDraw` still does one
  `copyMaterial` per item (~40–50 ns, 2 allocs) — a by-id draw entry or borrowing material
  view would remove it; `renderBufferDirectFull` still allocates a `Vec<f32>` per matrix
  uniform upload (`to_f32_fixed`) because the GL stub interface takes `Vec<f32>`;
  `WebGLBindingStates.setupBorrowed` still clones one `BindingState` per geometry switch
  (needed to keep the current state in `states` for tests) — a numeric-keyed state table
  plus a synced view would remove it; `getProgram` still deep-clones `MaterialParams`
  (`propsOf`) and builds fresh `*Info` structs + cache key when the program changes;
  `WebGLObjects.updateGeometry` still clones the geometry + attributes once per geometry per
  frame.
- **Nodes**: `tsl_binop`/`tsl_math*` still clone both operands (value-tree graph building is
  O(N²) in chain length: `build 1000-op TSL graph` 500k allocs / 792 MB); `Node.collect` /
  `children()` return owned `Vec<Node>` so each subtree is copied once per edge; `Node.generate`
  still constructs structs for `Texture`, `PassTexture`, `PassMultipleTexture`,
  `BufferAttribute`, `TextureSize`, `Code`, `FunctionCall`, and `Node.generate_node_type`
  still clones `Operator`/`Math`/`Conditional`/`Bitcast`/`PackFloat`/`UnpackFloat`/
  `Packed4x8Integer` structs (only the `generate` arms got borrowed-field variants this round);
  `MathNode.generate` still builds a `params: Vec<str>` + `std.text.join` per call;
  `Node.generate` for `Texture` clones every child option node.
- **Bench**: `render_bench`'s `renderBufferDirectFull` case repeats one material/geometry
  (best case); a varying-material/geometry single-draw case would track the refresh path.

## Round 18 — EXR sparse LZ77 tables, USDZ node views, unwrapUVs/overlap cleanup, GLTF min/max + normalized path, PLY/loader cleanup (w170-perf18)

Baseline = fresh scratch copy of the shared repo at start (Round 17 code); after = same
scratch with the changes below. All 16 existing exporters_bench case checksums are
identical, loaders_bench checksums identical (GLTFLoader/PLYLoader rows), and
geometry_utils_bench was not re-run beyond the mergeVertices/mergeGeometries rows already
in exporters_bench.

### Changes
1. **`EXRExporter.blood`** — ZIP/ZIPS deflate no longer allocates and zero-fills the two
   32 768-entry `head`/`prev` tables per block. Blocks ≤ 16 384 bytes use a block-sized
   power-of-two open-addressed hash table (`ExrZipTables`: `Vec<u32>` slots packing
   `(hash+1)<<14 | pos`, 0 = empty) plus a push-grown `prev` chain (written in increasing
   position order, no fill); the table is reused across blocks of one `parse` and cleared
   per block. Larger blocks keep the original direct 32K tables. `reorderAndPredict` and
   `compressRLE` write into a per-parse scratch buffer (`*_into` forms, no per-block
   `Vec<u8>`), and RLE/ZIP blocks are compressed straight into the output `Bytes` (header
   size patched, `truncate` back to raw when the compressed block is not smaller) — no
   per-block `block` Vec. Output bytes identical.
2. **`GLTFExporter.blood`** — `GltfAccessor.min/max` are fixed `[f64; 16]` arrays with
   `minLen`/`maxLen` (no 2 `Vec<f64>` allocs per accessor); `gltf_process_accessor_range`
   has a normalized fast path (`gltf_norm_v`) for normalized attributes with itemSize ≤ 4
   that reproduces the old fallback value (denormalize then normalize again, then
   `gltf_write_component`) with a direct typed read — no per-component fallback dispatch.
3. **`BufferGeometryUtils.blood`** — `mergeGeometriesOpt` validates attributes/morphs and
   copies them through `values_view()` when a geometry's attribute order matches geometry
   0 (positional fast path), falling back to the name map otherwise; `bgu_attr_named`
   scan replaced `get_view("position")`; pass-2 copy and morph passes use the same
   positional check. `mergeVertices` pushes new-vertex source indices (no zero fill) and
   writes the output index buffer directly as U16 when `sourceCount <= 65535` (else U32,
   reused as the index array) — one fewer alloc/copy.
4. **`unwrapUVs.blood`** — edge lists are appended via `Map.ensure` +
   `with_value_mut` (no get-clone + re-insert per edge); the edge pairing loop iterates
   `edges.values_view()` and reuses one `pairs`/`used` pair across edges (no per-edge
   allocs); `uw_growCharts` reads `neighbors` by index instead of cloning the Vec per BFS
   step; `uw_parameterize` moves `uv` into `candidate` when LSCM is not chosen (no clone);
   `uw_hasOverlap` keys cells by a numeric `UwCellKey` (no `"${x},${y}"` strings), uses
   `ensure`/`with_value_mut` and reuses one `seen` map across triangles.
5. **`GLTFLoader.blood`** — `gl_load_lights` uses `gl_ext_v` / `get_view` / `at_view` and
   `gl_f64_view` for colors (no owned clone of the `KHR_lights_punctual` extension, its
   lights array, or each light/spot def); `gl_node_is_joint` iterates views instead of
   `gl_arr_at` clones; texture-transform and emissive-strength use `gl_ext_v`; new
   `gl_get_f64_v`; `gl_parse_variant_mappings`, `gl_build_primitive_geometry` (attributes,
   targets, no extra key clone) and `gl_compute_bounds` read views.
6. **`PLYLoader.blood`** — `parseHeader` drops redundant `trim(...).clone()` / line clones
   / `propValues` Vec (passes the token slice view to `ply_make_property`); ascii and
   binary bodies reuse one `scalars`/`listMain`/`listAlt`/`listTex` set across elements.
7. **`USDZExporter.blood`** — `usd_node_to_string_v` serializes from a borrowed node view
   (children are no longer subtree-cloned), replaces the `${...}` interpolations for
   def/name/metadata lines with `push_str`, and `usd_replace_newlines` pads with
   `usd_pad` (no per-node `usd_pad_str` Builder or per-line interpolation).
   `usdz_build_vector3_time_samples_into` / `usdz_build_quaternion_time_samples_into`
   write time samples into a `Builder` via `push_js_num`; the transform properties use
   them with `addPropertyBuilder` (old string helpers kept as wrappers).

### exporters_bench — before → after (deterministic columns; ns/op is load-noisy)

| benchmark | allocs / bytes before | allocs / bytes after |
|---|---:|---:|
| GLTFExporter JSON (sphere 8x6) | 48.000 / 84 904 | **40.000** / 85 720 (checksum identical) |
| GLTFExporter GLB (sphere 8x6) | 48.000 / 71 592 | **40.000** / 72 408 (checksum identical) |
| EXRExporter 16x16 half ZIP | 10.000 / 282 712 | 10.000 / **54 360** (-81% bytes) |
| EXRExporter 16x16 half RLE | 37.000 / 15 784 | **6.000 / 10 544** |
| mergeVertices sphere 8x6 non-indexed | 16.105 / 14 308.4 | **15.105 / 13 404.4** |
| mergeGeometries 4 boxes | 17.049 / 14 349.5 | 17.049 / 14 349.5 (unchanged; faster positional lookup) |
| USDZExporter sphere 8x6 | 243.022 / 178 013.7 | **167.022 / 162 669.7** (-76 allocs, -8.6% bytes) |
| unwrapUVs box | 1 019.060 / 125 839.2 | **877.060 / 116 547.2** (-142 allocs, -7.4% bytes) |
| OBJ/PLY/STL/KTX2/SceneOptimizer cases | — | unchanged |

Final clean run medians (ns/op, before → after): GLTF JSON 19 357→18 695, GLB 15 064→14 148,
EXR ZIP 24 845→21 663, EXR RLE 14 074→11 967, mergeVertices 7 940→7 374, mergeGeometries
2 161→1 691, USDZ 38 764→30 637, unwrapUVs 44 593→30 365. Earlier runs on a busier machine
showed EXR ZIP ~19 900 and unwrapUVs ~36 500, so treat ns deltas as indicative (±20%
noise); allocs/bytes are exact.

### loaders_bench (GLTFLoader / PLYLoader rows)

| benchmark | before allocs / bytes | after allocs / bytes |
|---|---:|---:|
| PLYLoader.parse (ascii 400v/380f) | 472.417 / 113 100.4 | **459.417 / 112 044.4** |
| PLYLoader.parse (binary 400v/380f) | 488.026 / 114 658.5 | **470.026 / 113 314.5** |
| GLTFLoader.parse_text (inline triangle) | 206.000 / 266 144 | **201.000 / 265 776** |

All loaders_bench checksums identical.

### Tests (fresh scratch copy with all Round 18 files)

```
blood test src/examples/jsm/exporters   55/55 passed
blood test src/examples/jsm/utils       93/93 passed
blood test src/examples/jsm/loaders    346/346 passed
```

### Remaining ideas
- **EXR ZIP**: `exr_reorganize` still allocates a full raw buffer and the deflate hash
  probe is linear; `exr_emit_match` binary-searches the length/distance tables per match
  (a 256-entry direct length→code table would remove both searches); `adler32` modulo is
  per 5552-byte chunk (fine).
- **GLTFExporter**: JSON writer keys still go through `jw_escaped_into` per key; the
  `GltfAccessor` struct grew to ~300 bytes (inline min/max) so bytes/op went up slightly
  while allocs dropped 8 — splitting min/max into a side table sized by itemSize would
  recover the bytes; normalized itemSize > 4 and the generic fallback still use
  `gltf_attr_value` per component.
- **BufferGeometryUtils**: `mergeGeometries` allocs unchanged (17.049: merged arrays +
  `setAttribute` key clones dominate); `mergeVertices` still allocates `f64Slices`
  (`Vec<[f64]>`), `sourceIndicesAll`, `table`, `remap`; `bgu_remap_attribute` non-F64
  fallback is per-component.
- **unwrapUVs**: still 877 allocs/op on the box — the remainder is in `uw_packCharts`
  binary search (`uw_packAt` clones `boxes` each of up to 24 iterations, `uw_packShelves`
  allocates `shelves` per trial), `uw_copyChart` field clones in packing, and
  `uw_splitFaces` recursion re-parameterizing charts; `uw_solveLSCM` still clones
  `rows`/`fixed` into `mul` (`mul.rows = rows.clone()`).
- **GLTFLoader**: `parse_with_bin` still deep-clones geometry in
  `gl_apply_final_flags(pr.geometry.clone())`, clones every material (`GLTFMaterial`
  holds a full material graph), `result.nodes[i].clone()`, `result.scenes[sceneIndex].clone()`,
  `p.errors.clone()`; `gl_add_morph_targets` uses `targets.at(i)` (owned clone) per
  target; `gl_load_mesh` calls `get_str("name")` twice.
- **PLYLoader**: header `split_ws` still clones every token (`Vec<str>` per line);
  `ply_apply_element` per-vertex custom-attribute lookup via `index_of_str_opt`; binary
  body re-reads `ply_bin_read_code`/`ply_bin_size_code` per component.
- **USDZExporter**: `usdz_build_header_timed` / material & texture property strings still
  use `"${...}"` interpolation; `usdz_build_scene` builds `"${usdz_build_header()}\n${meshObject.toString()}"`
  (two extra strings per file); `USDZNode.toString` Builder starts without capacity.

## Round 19 — WebGPU graph construction + WGSLNodeGraph / cached render leftovers

### What was changed
- **`src/nodes/PhysicalLightingModel.blood` + `src/nodes/LightsNode.blood`**
  - Fixed the MeshPhysical (clearcoat + sheen + iridescence + anisotropy) construction
    blowup. Blood `Node` is a recursive value type: reusing a node in an expression
    deep-copies its whole subtree, and `evalIridescence` reused `R12` / `R23` / `T121` /
    `Rs` / `Cm` / `I` inside the spectral series loop, multiplying the `dotNV` graph
    exponentially (12 M allocs / 12 GB for iridescence alone; >43 GB for all features).
  - `evalIridescenceNamed(..., prefix)` now binds each shared intermediate once to a
    named variable (`Stack` statement) and references it via tiny `expression_typed`
    nodes; unique prefixes (`irD` / `irM`) keep the two evaluations in one function
    scope distinct. `evalIridescence` keeps its 5-arg API.
  - `PhysicalLightingModel` carries a `preamble: Vec<Node>` of named declarations for
    the iridescence terms (dotNV, Fresnel dielectric/metallic, F0 dielectric/metallic);
    `lights_graph_from_entries_with_model` / `LightsNode.setup` wrap the final graph in
    a `Stack` with that preamble (`lighting_model_attach_preamble`). Standard /
    anisotropy graphs have an empty preamble and emit byte-identical WGSL.
  - Removed full-model deep clones in the lighting-model dispatch: `start` / `indirect`
    take `move` model instances, `finish` borrows the model and moves
    `context.outgoing_light` out; `setup_direct_light` / `setup_direct_rect_area_light`
    move `ctx.model` out and back instead of `ctx.model.clone()` (which copied all
    model Node fields, including the big DFG / multi-scattering terms, per light).
- **`src/renderers/webgpu/nodes/WGSLNodeGraph.blood`**
  - Removed all 48 `g.builder.clone()` sites: mutating builder calls use
    `move g.builder` / `g.builder = move wb`; read-only calls (`format`,
    `getType`, `getTypeFromLength`, `getDataFromNode`, `generateArrayDeclaration`,
    `generateTextureSize`, …) use `g.builder` directly. This avoids deep-copying the
    `WGSLNodeBuilder` maps on every node.
  - `graphBuildOperator` / `graphBuildMath` / `graphBuildSplit` / `graphBuildJoin` /
    `graphBuildConditional` now take the borrowed `NodeKind` fields directly and call
    the existing `*_fields` helpers instead of constructing `OperatorNode` /
    `MathNode` / `SplitNode` / `JoinNode` / `ConditionalNode` wrappers with
    `graphBaseNode(n)` + per-field clones per node.
- **`src/renderers/webgpu/WebGPUBackend.blood` + `src/renderers/common/RendererPipeline.blood`**
  - `beginRender` / `draw` / `_draw` / `finishRender` / `drawInto` / `updateViewport` /
    `updateScissor` take the render-context record out of `b.renderContexts`
    (`takeRenderContextData`, no deep clone of its Vecs) and put it back after
    mutating; `drawInto` no longer clones `currentSets` (writes in place for the
    active pass / bundle set); `renderBundles` / bundle vectors are `.clear()`ed
    instead of reallocated.
  - `Renderer._renderScene`: mutates the `RenderContext` fields in place instead of
    clone-mutate-assign (3 blocks), passes the context to `backend_begin_render` /
    `backend_finish_render` directly (no `rcForBackend` clones), and passes
    `renderList` to `RenderLists.put` without an outer `.clone()`.
- **`bench/webgpu_bench.blood`**: added
  `WGSLNodeGraph+buildCode physical all (clearcoat+sheen+iridescence+anisotropy, 2 lights)`
  (`physical_all_graph`, 2 iters). It previously OOM'd (>4 GB) during construction.

### webgpu_bench — Round 16 → Round 19 (ns/op is machine-load noisy; allocs/bytes are exact)
| benchmark | Round 16 median (allocs/op, bytes/op) | Round 19 median (allocs/op, bytes/op) | checksum |
|---|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | 167 574 (1 062, 514 832) | 196 800 (657, 353 072) | 2302142040 (same) |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | 74 533 910 (443 082, 419 735 161) | 44 519 403 (218 138, 202 135 513) | 2193220830 (same) |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | 94 424 583 (507 505, 476 411 797) | 50 949 073 (242 482, 220 629 837) | 1462186720 (same) |
| WGSLNodeGraph+buildCode physical all (cc+sheen+irid+aniso, 2 lights) | OOM (>4 GB during construction) | 347 720 417 (1 422 334, 1 196 191 174) | 732094510 (new; 732687750 after w181, 732060960 after w184 — see note below) |
| WebGPUFrame buildTSLMaterialGraph | 197 116 (1 197, 534 504) | 282 730 (778, 372 296) | 2302144080 (same) |
| WebGPUFrame buildTSLStandardMaterialGraph (2 lights) | 332 297 (2 069, 1 005 216) | 358 605 (1 096, 507 528) | 17823901515 (same) |
| WebGPUFrame render (draw token sequence, cached) | 5 031 (72.0, 8 012) | 9 390 (54.9, 6 203) | 1020 (same) |
| WebGPUFrame addWebGPUSceneObject (TSL textured) | 244 204 (1 565, 632 712) | 451 448 (1 146, 470 504) | 227250288 (same) |
| WebGPUFrame program creation (v+f) | 8 543 (22.53, 14 457) | 12 161 (22.33, 14 377) | 24928800 (same) |

The new all-features graph completes in ~0.35 s with 1.42 M allocs / 1.2 GB total bytes
allocated and **peak RSS ≈ 0.95 GB** for the whole bench process (was >4 GB OOM).
Graph construction alone: iridescence 5.2 s / 12.2 M allocs / 12 GB → ~0.05 s / ~64 k
allocs / ~70 MB; all-features 43.5 s / 44 M allocs / 43 GB → ~0.04–0.2 s / ~0.24–0.4 M
allocs / ~0.24–0.4 GB (warm). Standard construction 20.6 ms / 112 k allocs → ~6–12 ms /
~64–86 k allocs. All existing checksums are **byte-identical**; the only new checksum is
the added all-features case.

### Tests (fresh scratch copy with Round 19 files)
```
blood test src/renderers/webgpu/nodes src/renderers/webgpu/utils                105/105 passed
blood test src/renderers/webgpu/WebGPUFrame_tests.blood \
  WebGPUFrame_tsl_tests.blood WebGPUMockDevice_tests.blood                      18/18 passed
blood test src/renderers/webgpu/WebGPUBackend_tests.blood \
  WebGPUBackend_upload_tests.blood src/renderers/webgpu/descriptors             116/116 passed
blood test src/nodes/LightingModels_tests.blood LightsGraph_tests.blood \
  LightsNode_tests.blood                                                        40/40 passed
```

### Remaining ideas
- **Node representation**: every `Node` clone is a deep copy of a 768 B `NodeKind` cell
  (`NodeValue::Mat3/Mat4` inline makes `Node` ~300 B and `Operator` ~768 B). Boxing the
  large `NodeValue` variants / shrinking `Node` would cut every remaining copy across
  `src/nodes` and WGSLNodeGraph; a shared/borrowed node handle would remove the
  value-copy cost entirely (largest structural win left).
- **WGSLNodeGraph**: `graphNodeKeyDepthSlow` still builds nested interpolated strings
  (~22k allocs on the standard graph); a bytes-builder / numeric hash key would remove
  them. `graphBaseNode(n)` wrappers remain for `PMREM`, `Range`, `Member`,
  `ArrayElement`, `Bitcast` (lower frequency). `graphCountUsageChildren` still
  duplicates `Node.children()`.
- **WebGPUFrame render**: cached frame is now ~55 allocs/frame; the remainder is
  mostly `Renderer._renderScene` (`renderList` clone from `RenderLists.get`, the
  `opaque/transparent/transparentDoublePass` Vec clones, `RenderList.begin()` new Vecs)
  and `drawInto`'s per-draw `Info`/record work. Passing borrowed `RenderList` views and
  reusing cleared Vecs in `RenderList.begin()` are the next targets.
- **PhysicalLightingModel**: standard graphs still deep-copy the DFG / multi-scattering
  terms at every light use; binding those via the same preamble would cut standard
  construction another ~4× but changes the emitted WGSL (inlines vs named variables),
  so it was left out to keep existing checksums identical.

## Round 20 — WebGL renderer hot path: setProgram stack/cold-path split, allocation-free matrix uniforms, renderObjects scratch reuse (w176-perf20)

Baseline = fresh scratch copy of the shared repo at start of round (Round 12/14/18 code);
after = same scratch with the changes below. Renderer rows are `bench/render_bench.blood`
(stubbed GL, setup excluded from the timed loop). Checksums are identical on every row
(render: 100 / 1000 / 600 / 100). Timings on the shared 8 GB Mac moved ±20–30% between
runs (busy machine); allocs/bytes are exact. Best-of-two after values are quoted.

### Changes

**`src/renderers/WebGLRendererPipeline.blood`**
1. **`setProgram` cold-path split + fixed setters** — the camera/projection refresh,
   shadow-map sampler arrays, skinning/batching/morph uniforms, material/fog/environment
   refresh+upload, and custom-shader `uniformsNeedUpdate` blocks moved into
   `@inline(never)` helpers (`spCameraUniforms`, `spUploadShadowMaps`,
   `spUploadObjectUniforms`, `spRefreshMaterial`, `spShaderUniformsNeedUpdate`). The hot
   function shrank 20 352 → 7 936 bytes; its unconditional 15 368-byte stack `bzero` per
   call (37.6% of the draw in `blood profile`) is gone (stack frame still large from
   spills, but no per-call memset). The `objectIndex` lookup for skinning/batching/morph is
   now only done for those draw kinds; `modelViewMatrix` / `normalMatrix` / `modelMatrix`
   / sprite `center` use the new allocation-free fixed setters; the empty
   `replayTextureUnits` fast path is inlined.
2. **`propsMetaForDraw` + `writePropsBack`** — the draw's property-bag copy no longer clones
   `cacheKey` / `outputColorSpace` strings; `setProgram` writes back only the fields it
   mutates (`receiveShadow`, `uniforms`) into the registered bag in place (falling back to
   `upsertProps` when absent). `getUniformList` borrows the property bag instead of
   `propsOf`'s full deep clone (uniform map included).
3. **`getProgram`** — reads `MaterialParams` through `get_view` (env kind / envMap) instead
   of cloning the whole record per program build.
4. **`renderObjects`** — reusable per-pipeline scene-graph path buffers (map/paths/offsets/
   lengths/scratch path taken out of the pipeline, cleared, restored), plus a stored path
   offset per node (removes the per-item O(slot) prefix sum). `renderBufferDirectFull`:
   `rbEnsureBindingProgram`, `rbFillScratchBinding`, `rbBatchedMultiDraw` extracted as
   `@inline(never)` helpers; the scratch `BindingObject` is mutated directly and passed
   from `p.scratchBinding` (no local copy); the 3 304-byte per-call stack `bzero` is gone
   (21 KB → 2.1 KB code).

**`src/renderers/webgl/WebGLUniforms.blood`**
5. New allocation-free `setMat4Fixed` / `setMat3Fixed` / `setVec2Fixed` setters (name →
   node lookup, 16/9/2-element cache check, `uniformMatrix*fv` from a stack `[f32; 16]`
   slice). `applySetter` M3/M4 fixed branches also upload from `to_f32_stack` (no
   `Vec<f32>` allocation when a matrix changes, e.g. moving objects / camera changes).

**`src/renderers/webgl/WebGLMaterials.blood`**
6. `setUniformColor` / `setUniformVec2` reuse the existing `UniformValue.F64Vec` storage
   in place instead of allocating a fresh `Vec<f64>` on every material refresh.

**`src/renderers/webgl/WebGLObjects.blood`**
7. `updateInstancedAttributes` uses `attributes.updateBorrowed` (version check first, no
   per-frame `BufferAttribute` clone of `instanceMatrix` / `instanceColor`).

### render_bench — before → after (best-run medians; stubbed GL, setup excluded)

| benchmark | before median / best | after median / best | allocs/op before → after | bytes/op before → after |
|---|---:|---:|---:|---:|
| projectObject+sort (100 meshes) | 8 585 / 8 352 | 6 742 / 6 608 (unchanged code) | 0.395 → 0.395 | 34 254.2 → 34 254.2 |
| projectObject+sort (1000 meshes) | 117 096 / 116 121 | 94 400 / 91 513 (unchanged code) | 4.10 → 4.10 | 351 861.6 → 351 861.6 |
| renderObjects (list of 100 items) | 133 227 / 119 592 | **55 545 / 55 498** | 122.5 → **74.28** | 89 567.2 → **65 824.8** |
| renderBufferDirectFull (1 draw) | 1 384 / 1 357 | **656 / 649** | 1.108 → 1.104 | 3 071.0 → 3 070.3 |

`renderObjects` is ~2.4× faster on the baseline run and allocs -48.2/op (-39%), bytes
-23.7 KB/op (-27%). Steady-state (warm) `renderObjects` loop: 40 → 24 allocs/call
(4 352 → 1 728 bytes/call) — the remaining 24 allocs are the `WebGLBindingStates` cached
`BindingState` clones on geometry switches (6 switches × 4 allocs: 3 `Vec<i32>` + attribute
map). `renderBufferDirectFull` is ~2.1× faster; its steady-state allocation count is 0
(the bench's 1.104 allocs/op is the setup amortised over 500 draws), and the per-call
stack memset/bzero (15 KB in `setProgram`, 3.3 KB in `renderBufferDirectFull`) is gone.
A 2 M-draw profile probe of `renderBufferDirectFull` went 1 663 ms → 957 ms after the
`setProgram` split (then further with the helper extraction).

### Tests (scratch copy with the Round 20 files)

```
blood test src/renderers/WebGLRendererPipeline_tests.blood   33/33 passed
blood test src/renderers/WebGLRendererFramePath_tests.blood  5/5 passed
blood test src/renderers/WebGLRendererGaps_tests.blood       9/9 passed
blood test src/renderers/AUDIT33_tests.blood                15/15 passed
blood test src/renderers/WebGLRendererPmrem_tests.blood     17/17 passed
blood test src/renderers/WebGLRendererQuadPass_tests.blood  24/24 passed
blood test src/renderers/WebGLRenderer_tests.blood          16/16 passed
blood test src/renderers/WebGLRendererShadowGpu_tests.blood 3/3 passed
blood test src/renderers/WebGLRendererTargetShadow_tests.blood 2/2 passed
blood test src/renderers/webgl                         239/239 passed (all files)
blood test src/renderers/common                        169/169 passed (all files)
```

### Remaining ideas
- **Renderer**: `WebGLBindingStates.setupBorrowed` still clones the cached `BindingState`
  (3 `Vec<i32>` + attribute `Map`) on every geometry switch (24 allocs/call in the
  `renderObjects` benchmark; the map/`states` contract is asserted by tests, so a
  numeric-indexed state store with the string map kept only for compatibility would be
  needed); `needsUpdateInfo` still computes `attributeFingerprint` (hashes every
  attribute's bytes) per attribute per draw — a version-keyed fingerprint memo on the
  geometry/attribute would remove the byte scan for large meshes while keeping the
  replacement check; `renderObjectsDraw` still does one `copyMaterial` per item
  (~40–50 ns, 0 heap allocs) because a `get_view` of `p.materialsById` cannot be passed
  alongside `mut p` — an internal material-id draw variant would remove it;
  `propsView` still returns a 128-byte struct (`PropsView {}` zero-init + copy) every
  draw; `setProgram` still has a ~20 KB stack frame (766 spills/traps in helpers) —
  splitting the remaining hot-path `get_view`/registry lookups into a draw-descriptor
  cache keyed by `(material_id, program_index, geometry_id)` is the next step.
- **BindingStates**: `states` key strings are built by interpolation on switch (inline
  small strings today, but large ids could spill to the heap).
- **Nodes/TSL**: untouched this round (left to w172/w174 to avoid overlap).

## Round 21 — WebGPU graph key builder + cached render frame allocations (w180-perf21)

### What was changed
- **`src/renderers/webgpu/nodes/WGSLNodeGraph.blood`**
  - `graphNodeKeyDepthSlow` no longer builds keys with nested `"${k}${...}"`
    interpolation. `graphKeyAppend` / `graphKeyAppendOpt` / `graphKeyAppendBool`
    append into one `std.text.with_capacity` `str` buffer (numeric fields via
    `push_u64`/`push_i64`), preserving the exact key text (same prefixes, separators,
    depth-2 `id:<id>` cutoff, and interpolation for `f64` / `Option` fields).
  - `graphNodeKeyCached` now uses the previously-unused `key_cache` (node id ->
    structural key), so the count and build passes compute each node's key once.
  - Map lookups in the cache/count paths use `lookup_str` and the cache key is built
    in one buffer; `cache_key` is cloned at most twice instead of four times.
  - Removed the remaining `graphBaseNode(n)` wrapper structs:
    - `PMREMNode.setup_fields` (new borrowed-field helper; `setup` delegates),
    - `RangeNode.setup_fields` (existing helper, called directly),
    - `MemberNode.has_member_fields` / `generate_node_type_fields` (new helpers),
    - `ArrayElementNode.generate_node_type_fields` (existing helper),
    - `bitcast_generate_node_type_fields` (new helper in `BitcastNode.blood`).
  - Removed unnecessary `.clone()` of `Node` / `Vec<Node>` elements passed to
    borrowed parameters (`OutputStruct` members, `Stack` items, `Array`/`Struct`
    values, `FunctionCall` parameters/named values, texture `gradNode`).
  - `graphBuildNodeImpl` reads/writes `NodeData` with `take_data_from_node` instead of
    `get_data_from_node` (no `NodeData` clone, which includes `output_node`).
- **`src/nodes/PMREMNode.blood`, `src/nodes/MemberNode.blood`, `src/nodes/BitcastNode.blood`**
  - Added the borrowed-field helpers listed above (existing APIs delegate / unchanged).
- **`src/renderers/common/ChainMap.blood`**
  - `chainMapKey` builds `"<len>:<id>,..."` in a pre-sized `str` instead of repeated
    interpolation.
- **`src/renderers/common/RenderLists.blood`**
  - `get`: computes the chain key once, updates the stored list's `frameId` in place
    (`with_value_mut`), and clones the list once (was two full `RenderList` clones +
    two extra key builds per call). Added `put_move` (stores an owned list without
    cloning) for the render path; `put` keeps its borrowed API.
- **`src/renderers/common/RenderList.blood`**
  - `begin()` and `clear()` call `.clear()` on `opaque` / `transparentDoublePass` /
    `transparent` / `bundles` / `lightsArray` instead of allocating new Vecs.
- **`src/renderers/common/RendererPipeline.blood`**
  - `_renderObjects` / `_renderTransparents` take `[RenderItem]` slices (no Vec
    clones at the call sites, and no `.clone()` of the pass lists inside).
  - `_renderScene` / compile path / `_renderBundle` pass `renderList.opaque` /
    `transparent` / `transparentDoublePass` / `bundles` directly (removed 4 Vec clones
    per frame).
  - `projectDefault` takes `move list` and fills it in place on the `projectItems`
    fallback (removed the `projectItems` clone and `projectFromList`'s list clone).
  - `defaultGetRenderObject` reads via `get_view` and mutates the matched entry in
    place (`with_value_mut`) instead of allocating an ids Vec and cloning the
    `RenderObject` (with its attribute map) per draw.
  - `buildDrawRequest` reads the `RenderObject` and `PipelineRecord` via `get_view`
    (no `RenderObject` clone per draw).
  - `backend_draw` WebGPU path reads the drawable via `get_view`.
  - `_renderScene` updates the `ClippingContext` in place instead of clone/mutate/assign.
- **`src/renderers/webgpu/WebGPUBackend.blood`**
  - `drawInto` takes `data.currentSets` / `data.bundleSets[idx]` with `std.mem.take`
    and restores with `std.mem.replace` instead of cloning the sets twice per draw;
    `@derive(std.Default)` added to `WebGPURenderContextSets`.

### webgpu_bench — Round 19 → Round 21 (ns/op is machine-load noisy; allocs/bytes are exact)
| benchmark | Round 19 median (allocs/op, bytes/op) | Round 21 median (allocs/op, bytes/op) | checksum |
|---|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | 196 800 (657, 353 072) | 129 030 (603, 355 936) | 2302142040 (same) |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | 44 519 403 (218 138, 202 135 513) | 39 128 660 (203 009, 202 359 205) | 2193220830 (same at Round 21; **superseded** — 2193663210 after w194, **2190910860** after w227; see Round 27 addendum) |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | 50 949 073 (242 482, 220 629 837) | 44 029 667 (223 875, 220 548 145) | 1462186720 (same at Round 21; **superseded** — 1462359560 after w194, **1461277740** after w227; see Round 27 addendum) |
| WGSLNodeGraph+buildCode physical all (cc+sheen+irid+aniso, 2 lights) | 347 720 417 (1 422 334, 1 196 191 174) | 378 441 604 (1 284 542, 1 187 189 454) | 732687750 at Round 21 (w181 delta; 732060960 after w184; 730786740 after w194; **730560930** after w227 — see Round 27 addendum) |
| WebGPUFrame buildTSLMaterialGraph | 282 730 (778, 372 296) | 154 136 (724, 375 160) | 2302144080 (same) |
| WebGPUFrame buildTSLStandardMaterialGraph (2 lights) | 358 605 (1 096, 507 528) | 232 924 (950, 502 448) | 17823901515 (same) |
| WebGPUFrame render (draw token sequence, cached) | 9 390 (54.9, 6 203) | 2 755 (27.66, 4 188) | 1020 (same) |
| WebGPUFrame addWebGPUSceneObject (TSL textured) | 451 448 (1 146, 470 504) | 218 742 (1 092, 473 368) | 227250288 (same) |
| WebGPUFrame program creation (v+f) | 12 161 (22.33, 14 377) | 8 896 (22.30, 14 378) | 24928800 (same) |

Alloc deltas: basic −54/op, standard −15 129/op, physical −18 607/op, physical all
−137 792/op, buildTSLMaterialGraph −54/op, buildTSLStandardMaterialGraph −146/op,
cached frame render **54.9 → 27.66 allocs/frame (−49.6%), 6 203 → 4 188 bytes/frame
(−32.5%), 9.4 µs → ~2.5–2.8 µs/frame** (was 4.3–9.4 µs pre-round). Key strings are
now one pre-sized buffer (64 B) instead of nested interpolations, so bytes/op on the
graph benchmarks is roughly flat (+0.1% on standard) while alloc count drops sharply.
All existing checksums are **byte-identical** except the "physical all" case, which
was listed above as unchanged at 732094510 in error: that value predates the w181
`smoothstep` arg-order fix in `src/nodes/TSLCompat.blood`, which changed the
all-features graph's WGSL to checksum **732687750** (see the checksum-history note
below the table). Round 21 itself did not alter any checksum.

**"physical all" checksum history** (the only benchmark whose checksum moved; the WGSL
is byte-identical across each non-listed step):

| value | when | why |
|---:|---|---|
| 732094510 | Round 19 (ddabab7) | original all-features graph, before the w181 fix |
| 732687750 | b1cadcf … 4612504 (Round 21, audit-50) | w181 `smoothstep` arg-order fix in `src/nodes/TSLCompat.blood` (only src change between Round 19 and Round 21) |
| 732060960 | w184 … w193 (unchanged by w188) | w184 iridescence statement fix; allocs 1 279 238, bytes 1 178 312 618, WGSL 169 461 B |
| 730786740 | w194 … w208 (re-measured Round 25 on HEAD bbfdf13, 2026-12-26; **superseded**) | w194 audit-51 fixes (assignment-as-expression eliminated, lighting-model stack semantics; WGSL 169 461 → 51 KB class shrink): basic **2302142040**, standard **2193663210**, physical **1462359560**, physical all **730786740**; allocs basic 779, standard 134 348, physical 149 781, physical all 341 923; cached frame 1020 unchanged. |
| 731343420 / 2193542970 / 1461007060 | w209 … w226 (boxing + sheen/variance fixes) | w209 Phase C boxing (`Node` 768→360 B, `NodeKind` 488→80 B) + sheen/variance fixes: basic unchanged 2302142040, standard 2193542970, physical 1461007060, physical-all 731343420. |
| **730560930 / 2190910860 / 1461277740** | **current as of 545372a (w227-varid; re-measured Round 27 addendum below)** | w227 per-construction `std.sync.next_unique_id()` token for unnamed `VarNode` identity (audit-56 P1): CSE hoist disappearance + id shift; semantics verified equivalent (4 audit repros fixed + 4 regression tests). basic **2302142040**, standard **2190910860**, physical **1461277740**, physical-all **730560930**; allocs 784 / 124 275 / 139 661 / 284 530, bytes 313 272 / 63 213 176 / 69 136 376 / 154 527 248; cached frame 1020 unchanged. |

**Correction (Round 25):** the earlier "current" line above (732060960 / standard
2193220830 / physical 1462186720) was stale — those values were already superseded by
w194 (a09b51c) before Round 25. **Correction (Round 27 addendum, as of 545372a):** the
w194 row (730786740 / 2193663210 / 1462359560) was itself superseded by w209
(731343420 / 2193542970 / 1461007060) and then w227 (730560930 / 2190910860 /
1461277740) — see the "Round 27 addendum" section at the end of this file for the full
history. The Round 19 table
cell records the value as measured at Round 19; the current values are in the Round 27
addendum (basic unchanged throughout; standard/physical moved at w194, w209 and w227). The w188 `key_cache` collision fix
(shallow structural-key fingerprint per cache entry, see AUDIT-50) keeps every
checksum byte-identical and costs one small extra alloc per cached-node key lookup:
basic 603 → 715, standard 203 009 → 228 567, physical 223 875 → 252 652, physical all
1 279 238 → 1 485 517 allocs/op (bytes 1 178 312 618 → 1 198 427 026); cached frame
render 27.66 → 28.22 allocs/op / 4 188 → 4 245 bytes/op (its one-time graph build is
amortized over 200 draws).

### Tests (fresh scratch copy with Round 21 files)
```
blood test src/renderers/webgpu/nodes src/renderers/webgpu/utils                 105/105 passed
blood test src/renderers/webgpu/descriptors                                      65/65 passed
blood test src/renderers/webgpu/WebGPUFrame_tests.blood \
  WebGPUFrame_tsl_tests.blood WebGPUMockDevice_tests.blood                       18/18 passed
blood test src/renderers/webgpu/WebGPUBackend_tests.blood \
  WebGPUBackend_upload_tests.blood                                               51/51 passed
blood test RendererPipeline_tests.blood RendererPipeline_wire_tests.blood \
  RendererPipeline_webgpu_tests.blood Renderer_tests.blood \
  RenderLists_tests.blood RenderList_tests.blood ChainMap_tests.blood \
  StandardDrawingPipeline_tests.blood                                            49/49 passed
blood test src/nodes/PMREMNode_tests.blood BitcastNode_tests.blood \
  RangeNode_tests.blood ArrayElementNode_tests.blood                             14/14 passed
```

### Remaining ideas
- **Node structural copies (task 3, measured only)**: WGSLNodeGraph standard is still
  ~203 k allocs / ~202 MB, dominated by `Node` / `NodeKind` value copies inside
  `node_setup` lowering (each lowered node rebuilds an `OperatorNode` / `MathNode`
  with cloned children, ~768 B per `Operator` cell) rather than the traversal itself.
  Boxing the large `NodeValue` variants / shrinking `Node`, or lowering in place, is
  the next big win but needs a `src/nodes` representation change (out of scope here).
- **Cached render frame (~27.7 allocs)**: remaining allocs are `RenderLists.get`'s one
  `RenderList` clone (empty/near-empty Vec clones), `projectDefault` pushes into
  `renderItems` / `opaque`, `resolveRenderObject`'s per-draw `WebGPURenderObject`
  `bindings` / `vertex_buffers` Vec allocations, `buildDrawRequest`'s `attrs` Vec +
  `DrawInput` clone, and `RenderLists.update`'s `allKeys` Vec. Reusing a
  preallocated draw record / scratch Vecs in `resolveRenderObject` and a key Vec in
  `update` would remove most of the rest; `RenderLists.get` could take the stored
  list out and restore it on `put_move` (like `takeRenderContextData`) if all callers
  put it back (compile path currently does not).
- **WGSLNodeGraph**: `graphValueKey` still interpolates `NodeValue` components
  (Const/Uniform nodes); texture/uniform registration still clones `TextureInfo` /
  `Texture` several times per node; `graphBuildTexture` clones `gradNode` entries into
  a Vec for `generateTextureGrad`.
- **WebGPUBackend**: `drawInto` still builds a fresh `WebGPURenderObject` (Vecs) per
  draw via `resolveRenderObject`; `buildDrawRequest`'s `attrs` Vec is built even on the
  WebGPU path that only reads `valid` / `record`.

## Round 20 audit-47 fixes (w182-a47render)

- **`WebGLRenderList.sortDefault` stability** (`src/renderers/webgl/WebGLRenderLists.blood`):
  `RenderItem` gains `rank` (bucket insertion index, maintained by `push`/`unshift`);
  `cmp_item` uses it as the final tie-break after the painter keys, so the existing
  in-place quicksort keeps equal keys in original bucket order (matches three.js stable
  `Array.prototype.sort`). No allocation; one extra compare only on full ties.
  `render_bench` checksums unchanged (100 / 1000 / 600 / 100), allocs/op identical to the
  pre-change baseline (0.395 / 4.100 / 74.280 / 1.104); `RenderItem` is 8 B larger so the
  pooled `renderItems` bytes/op at pipeline setup grow slightly (34.3 → 36.9 KB at 100).
- **`WebGLBindingStates.setupBorrowed`** (`src/renderers/webgl/WebGLBindingStates.blood`):
  numeric fast path now also requires `currentKey != ""`, and the live-state move-back only
  runs for a non-empty key, so after `releaseStatesOfGeometry/Program/Object` the next draw
  creates a fresh VAO/BindingState instead of reusing the deleted one.
- **`renderObjects` duplicate ids** (`src/renderers/WebGLRendererPipeline.blood`):
  `indexObjectPaths` only inserts the first pre-order slot for an id (matches old
  `findObjectShallowById`); path offsets were already stored (audit-47 #6 was fixed in w175).
- **AUDIT-49 P1 cached `setProgram` uniform wipe** (`src/renderers/WebGLRendererPipeline.blood`):
  the `receiveShadow` change check compares the registry snapshot (`pv.receiveShadow`) instead
  of the placeholder props copy, and `writePropsBack` only writes `uniforms` back when
  `spRefreshMaterial` owned/refilled the map (`mutRefreshMaterial`), so a cached draw or a
  receiveShadow-only change no longer empties the material's uniform bag.
- Tests added: 3 stable-sort tests (`WebGLRenderLists_tests`), 2 release-then-draw tests
  (`WebGLBindingStates_tests`), duplicate-id resolution + cached setProgram uniform-map tests
  (`WebGLRendererPipeline_tests`). Suites: `src/renderers/webgl` 244/244, `src/renderers/common`
  169/169, `WebGLRendererPipeline_tests` 35/35, `WebGLRenderer_tests` 16/16, `AUDIT33_tests`
  15/15, FramePath 5/5, Gaps 9/9, QuadPass 24/24, ShadowGpu 3/3, TargetShadow 2/2.

## Round 22 — full-frame CPU profile + LTO/PGO (w191-profile)

Baseline = fresh scratch copy of the shared repo (Round 20/21 code); no `src/` change in
this round (bench + docs only). New bench: `bench/fullframe_bench.blood` (entry
`bench_fullframe.main`, wired into `bench/run.sh fullframe`). Stubbed GL, setup excluded.

### fullframe_bench — the whole frame

Scene: 40 groups x 30 meshes = **1200 Mesh** objects (Box 1x1x1 + Sphere 0.6 8x6, shared
geometry templates), mixed **MeshStandardMaterial** (5/10) / **MeshPhysicalMaterial**
(2/10) / **MeshLambertMaterial** (2/10) / **MeshBasicMaterial** (1/10) from pools of
24/12/12/12 materials, two 32x32 RGBA **DataTextures** used as `map`; **5 lights**
(ambient, 2 directional, 2 point), key directional casts a 512x512 shadow when shadows
are on; 400 meshes castShadow, 600 receiveShadow; PerspectiveCamera(50, 4:3, 0.1..200) at
(0, 8, 38) looking at the origin, frustum culling on. Setup ~9 ms, warm frame compiles
programs; 3 warm + 30 timed frames per phase (per-frame median). Shadows-off scene draws
1185 calls / 54 544 tris; shadows-on 1313 calls / 60 432 tris (126 shadow draws + 1187
main). Checksums (identical on every run): `0.435 / -0.682 / 36.435 / 701.610 / 1671.870 /
1852.350`.

| phase | median ns/frame | allocs/frame | bytes/frame |
|---|---:|---:|---:|
| 1. updateMatrixWorld (clean walk, 1241 nodes) | 24 583 | 0 | 0 |
| 2. updateMatrixWorld (40 groups moved → all 1200 children recomposed) | 25 250 | 0 | 0 |
| 3. projectObject + sortRenderList | 2 225 708 | 27 048 | 16 983 272 |
| 4. project+sort + renderObjects (opaque+transparent lists, scene+cam by value) | 5 784 459 | 30 195 | 20 021 904 |
| 5. **full frame render() — shadows off** | **6 894 500** (best 5 659 333) | **42 029** | **30 268 720** |
| 6. **full frame render() — shadows on** | **20 309 209** (best 17 016 250) | **96 366** | **107 882 576** |

(Medians on a busy 8 GB Mac drift ±20–30%; bests: 5.66 ms / 17.0 ms. `renderObjects`-only
≈ phase 4 − phase 3 ≈ 3.5 ms; the no-shadow full frame adds ~1.1 ms over phase 4 for the
facade copies, setupLights, background and camera updates. Shadow pass ≈ 14.4 ms of the
20.3 ms shadow frame — ~2.1x the whole no-shadow frame.)

Takeaways:
- **The frame allocates 42 k heap blocks / 30 MB with shadows off and 96 k / 108 MB with
  one shadow light** — allocation + copy traffic is the dominant CPU cost, not math.
- updateMatrixWorld is noise (25 µs, 0 allocs); the time is in list build (2.2 ms),
  draw submission (≈3.5 ms) and the shadow pass (≈14 ms).
- Phase 3's 27 048 allocs/frame come from `projectObject` deep-cloning the scene root
  (`scene.object.clone()` → retain/drop of every Object3D), copying geometry/attribute
  data on the frustum-miss path, and per-item registry clones.

### blood profile (release, `--sample`, 10 190 samples; shares normalised to non-idle work = 7 929 samples)

| # | function | self % | incl % | main callers |
|---:|---|---:|---:|---|
| 1 | `_platform_memmove` | 15.4 | 15.4 | `buf_copy_val_aligned` 57%, `findObjectById` 18%, `xzm_realloc` 7.5%, `objectIntersectsFrustumRegistered` 5.6% |
| 2 | `_tlv_get_addr` | 12.6 | 12.6 | `buf_copy_val_aligned`, `buf_grow_val`, `buf_free_bytes`, `cache_take`, `__blood_schedule_drop/clone` |
| 3 | `attributeFingerprint` (`WebGLAttributes`) | 11.3 | 11.3 | `geometryIndexKey` 99.6% |
| 4 | `uploadLightUniforms` | 1.6 | **25.1** | self-recursive; builds `UniformInput` arrays + array strings per draw |
| 5 | `WebGLRenderer.setProgram` | 1.1 | **30.1** | `renderBufferDirectFull` (incl. `uploadLightUniforms`, `spUploadShadowMaps`) |
| 6 | `findObjectById` | 0.9 | **17.1** | `renderObjects` / `renderObject` / `shadowDrawItemGpu` (recursive value copies of Object3D) |
| 7 | `copyGeometry` | 1.0 | **11.6** | `objectIntersectsFrustumRegistered` 49%, `shadowRenderObject` 29%, `objectIntersectsFrustum` 17% |
| 8 | `drop<Object3D>` / `retain<Object3D>` / `retain<Buf_Object3D>` | 1.1 / 0.4 / 0.5 | 4.4 / 9.1 / 8.0 | `findObjectById`, `projectObject`, `indexObjectPaths` |
| 9 | `BufferGeometry.computeBoundingSphere` + `geom_box_from_attribute` | 0.6+0.8 | 2.7 | `objectIntersectsFrustumRegistered` (registered geometry has no cached boundingSphere → recomputed per object per frame) |
| 10 | `WebGLRenderer.projectObject` | 0.3 | 19.1 | self-recursive; `p.objectIndex` / `materialIndex` / `geometryIndex` map lookups (`std.seek` 0.7%, `hash_bytes` 0.3%) |
| 11 | `copyObjectForRender` / `copyMaterial` / `copyAttribute` / `propsView` | 0.7 / 0.3 / 0.4 / 0.2 | 0.7 / 0.8 / 3.6 / 0.3 | `renderObjects`, `renderObjectsDraw`, `copyGeometry` |
| 12 | `drop<UniformInput>` / `drop<Buf_UniformInput>` / `dispose<Buf_UniformInput>` / `drop<Buf_Str>` | 0.8 / 0.6 / 0.5 / 0.1 | 7.2 / 12.7 / 9.6 / 1.5 | `uploadLightUniforms` / `dispose` |
| 13 | `spUploadShadowMaps` / `shadowStructInput` | 0.8 / 0.4 | 1.3 / 1.7 | `setProgram` / `uploadLightUniforms` (shadow on) |
| 14 | `qsort_items` (`WebGLRenderLists`) | 0.7 | 0.8 | `sortRenderList` |
| 15 | `WebGLBindingStates.setupBorrowed` | 0.3 | 1.4 | `renderBufferDirectFull` |
| 16 | `_xzm_free` / `buf_free_bytes` / `buf_grow_val*` / `_platform_memset` | 0.7 / 1.9 / 1.5 / 2.0 | — | allocator churn from the copies above |
| 17 | `WebGLRenderer.renderBufferDirectFull` (self) | <0.3 | — | per-draw |
| 18 | `three.renderers.copyGeometry` etc. in shadow pass (`shadowRenderObject`) | — | ~2.5 of copyGeometry 11.6 | shadow on only |

### Top 5 whole-frame CPU opportunities (ranked)

1. **`uploadLightUniforms` per draw (incl. 25%, self 1.6%, all under `setProgram`)** —
   every draw rebuilds the light uniform payload (`UniformInput` structs, `directionalLights[i]`
   etc. array strings via `structArrayInput` → `std.text` formatting, `Map.put`, growable
   Vecs, `drop<UniformInput>`). Cache the built payload per (lights-state version, program
   uniform layout) or write into the existing `Uniform` nodes directly. Expected **1.2–1.3x**
   on the no-shadow frame (bigger with shadows, where `spUploadShadowMaps` adds more).
2. **`findObjectById` / `copyObjectForRender` value-copy traversal in renderObjects (incl. 17%,
   memmove 18%, retain/drop<Object3D> ~20% incl.)** — `renderObjects` already builds
   `objPaths/objOffsets` scratch but `renderObject`/`renderObjectsDraw` still call
   `findObjectById`/`findObjectShallowById` and copy the Object3D subtree by value
   (retain/drop of children Vec + Str fields). Resolve the object through the prebuilt path
   with borrowed views only. Expected **1.15–1.2x**.
3. **Geometry boundingSphere not cached on registration → `copyGeometry` +
   `computeBoundingSphere` per object per frame (incl. 11.6% + 2.7%)** —
   `objectIntersectsFrustumRegistered` clones the whole registered geometry and recomputes
   its bounding sphere when `g.boundingSphere` is `.None` (true for every `registerMesh*`
   geometry). Compute the bounding sphere once in `upsertGeometry` (or memoize on the
   registry entry) and test the borrowed sphere. Expected **1.10–1.13x** (plus removes a
   large chunk of the 27 k allocs/frame in projectObject).
4. **`attributeFingerprint` via `geometryIndexKey` (self 11.3%)** — hashes every attribute's
   bytes on every geometry switch (`needsUpdateInfo`). Memoize the fingerprint per
   (attribute id, version) — the version check is already the replacement contract — so
   only changed attributes are re-hashed. Expected **1.10–1.12x** (biggest single pure-CPU
   hotspot; for large meshes scales with vertex bytes).
5. **Shadow pass (14.4 ms of the 20.3 ms shadow frame; 96 k allocs / 108 MB/frame)** —
   `shadowRenderObject` copies geometry/attributes per caster, `shadowDrawItemGpu` resolves
   objects via `findObjectById` and re-runs `setProgram` (shadow-map uploads +
   `uploadLightUniforms`) for every shadow draw, then the main pass re-uploads the shadow
   arrays per draw. Cache per-caster shadow state, borrow geometry, and hoist the
   shadow-array uniform upload out of the per-draw path. Expected **1.5–2x** on
   shadow-casting frames.

Also ranked lower: `projectObject` map lookups (`objectIndex/materialIndex/geometryIndex`, `std.seek`
+ `hash_bytes` ~1.5% incl. in projectObject) → numeric id→index arrays; `propsView` /
`copyMaterial` / `copyObjectForRender` per draw (≈1.5%); `renderBufferDirectFull` still
builds a `BindingObject` scratch and `setupBorrowed` clones `BindingState` on geometry
switches (1.4% incl., 24 allocs/call in render_bench).

### Phase F — compiler runtime flags (`bench_render.main` binary, 5 interleaved runs, best of 5; scratch bins)

| flag | build wall (user) | proj+sort 100 | proj+sort 1000 | renderObjects 100 | renderBufferDirectFull |
|---|---:|---:|---:|---:|---:|
| `--release` (baseline) | 33 s (62 s) | 8 581 ns | 115 825 ns | 74 473 ns | 1 243 ns |
| `--lto=thin` | 23 s (59 s) | 8 229 (0.96x) | 114 046 (0.98x) | 66 694 (0.90x) | 1 170 (0.94x) |
| `--lto=full` | 98 s (23 s user, serialized) | 6 845 (**0.80x**) | 99 792 (**0.86x**) | 63 055 (**0.85x**) | 1 273 (1.02x) |
| `--pgo generate=DIR` + `use=merged.profdata` | 32 s gen + 20 s use | 7 601 (**0.89x**) | 114 183 (0.99x) | 74 105 (1.00x) | 1 351 (1.09x) |

Alloc counts and checksums identical for every flag (0.395 / 4.100 / 74.280 / 1.104;
100 / 1000 / 600 / 100). Notes:
- `--lto=thin`: small consistent gain on `renderObjects` (~10%) and `renderBufferDirectFull`
  (~6%), nothing on projectObject; cheapest LTO (build did not get slower).
- `--lto=full`: real gain on projectObject 100 (-20%), 1000 (-14%) and renderObjects (-15%),
  neutral/slightly slower on `renderBufferDirectFull`; build user time similar but full
  link is single-threaded (observed wall up to ~1.5 min on the busy machine).
- `--pgo`: `--pgo generate=DIR` writes `DIR/default_<hash>_0.profraw` at run time; the
  compiler's `--pgo use=` wants a **merged profdata file**, not the directory
  (`use=DIR` fails with store I/O errno 21). Merge with
  `xcrun llvm-profdata merge -o DIR/merged.profdata DIR/*.profraw`. The build warns
  `2927 live fn(s) unprofiled across 99/108 unit(s)` because only the bench run was
  profiled; the resulting gain is only on projectObject 100 (~11%), neutral elsewhere and
  slightly negative on `renderBufferDirectFull`. Not worth adopting as-is; a profile from
  the full-frame bench merged over the whole workspace would be needed for a fair test.
- Full-frame check with `--lto=thin` (`bench_fullframe.main` binaries, 3 runs, best):
  project+sort 2 085 → 1 786 µs (0.86x), phase 4 4 931 → 4 513 µs (0.92x), full frame
  no-shadow 5 274 → 4 705 µs (0.89x), full frame shadows on 16 626 → 14 838 µs (0.89x);
  allocs/bytes identical. Thin LTO is a free ~10% on the whole frame; full LTO likely a
  bit more.

### Phase E note (threading)
The profile confirms the frame is single-threaded CPU copy/alloc-bound: the only parallel
candidate with real weight is the shadow pass + per-draw uniform packing, while
updateMatrixWorld is 25 µs and not worth a thread. Phase E should start with removing the
per-frame copies (items 1–5) before sharding across threads.

### Files changed
- `bench/fullframe_bench.blood` (new), `bench/run.sh` (adds `fullframe`),
  `bench/RESULTS.md` (this section), `docs/PORT_DEBT.md` (Phase E/F status).
- No `src/` files touched.

## Round 23 — real CPU rendering (EGL/llvmpipe) full-frame characterization (w196-cpuframe)

First full-frame characterization of the port through the **real** EGL/llvmpipe backend
(`src/renderers/gl/gl_backend.c`, Mesa 26.3.3 from Homebrew), i.e. the VPS target path.
New bench: `bench/render_cpu_frame_bench.blood` (entry `bench_render_cpu_frame.main`,
`bench/run.sh cpuframe`); `bench/render_cpu_bench.blood` (64 boxes) is unchanged and
still passes. No `src/` change in this round (bench + docs only).

Machine: 8 GB Apple Silicon, 8 cores (`hw.ncpu = 8`), macOS 26 arm64, Mesa 26.3.3
(`libEGL`/`libGLESv2` from `/opt/homebrew/lib`), llvmpipe LLVM 23.1.8 128-bit, GLES 3.2.
The machine was shared during the run (load average 4.4–7.0 from other agents), so every
number is a **min/median over several process runs** and the quiet-run value is quoted as
the headline; treat ±30 % as noise, the deterministic outputs (checksums, PPMs) are not
affected.

### Scene (same shape as `fullframe_bench`, 300 meshes so 640x360 + shadows stays fast)

12 groups (6 columns x 2 rows) x 25 meshes = **300 Mesh** (5x5 grid per group, spacing
0.92, scale 0.86): Box 1x1x1 + Sphere 0.6 (8x6 segs), shared geometry templates; materials
5/10 `MeshStandardMaterial` (pool 24, 8 with `map`), 2/10 `MeshPhysicalMaterial` (pool 12,
clearcoat 0.4, `map`), 2/10 `MeshLambertMaterial` (pool 12), 1/10 `MeshBasicMaterial`
(pool 12); two 32x32 RGBA **DataTexture** (sRGB, mipmapped, RepeatWrapping); **5 lights**
(ambient 0.6, key directional 2.2 casting a 512x512 PCF shadow when shadows are on, fill
directional 0.8, 2 point lights); 100 meshes `castShadow`, 150 `receiveShadow`;
`PerspectiveCamera(50, w/h, 0.1..200)` at (0, 4.5, 21) looking at the origin (aspect
follows the render target: 1.0 at 256x256, 16:9 at 640x360), frustum culling on. The
meshes cover 32 % (256x256) / 21 % (640x360) of the frame (`pixels_lit`), i.e. a real but
not worst-case raster load. Setup (both envs) ~5 ms.

4 configs, each: frame 1 (shader JIT / uploads / FBO), then 8 steady frames timed around
`render()` only, then 3 "sync" frames timed as `render()` + `readRenderTargetPixels` (+ an
immediate second readback = pure copy). `frame_total = sync_render + sync_readback` is the
honest per-frame cost: **llvmpipe defers most rasterization to the first readback**
(`steady` render() alone is 3–10 ms, `sync_readback` 2–4 ms, while a second readback is
0.03 ms). `projectObject + sortRenderList` alone is 0.44–0.52 ms. Front-end = the same
bench binary run with `THREE_GL_STUB=1` (recording stub: identical Blood code, no
rasterization).

### Baseline — real EGL/llvmpipe vs stub front-end (LP_NUM_THREADS default = 8)

| # | config | calls / tris | frame1 (warm cache) | steady render() med | sync render | readback (raster flush) | pure readback | **frame_total** (quiet run; range) | stub front-end (steady) | raster + driver (share) |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 256x256 shadows off | 284 / 12 656 | 38.8 ms | 3.05 ms | 3.17 | 2.00 | 0.036 | **5.17 ms** (5.17–10.04) | 1.06 ms | 4.11 ms (80 %) |
| 2 | 256x256 shadows on | 360 / 15 948 | 55.1 ms | 8.45 ms | 9.17 | 2.10 | 0.021 | **11.28 ms** (11.28–23.26) | 4.35 ms | 6.93 ms (61 %) |
| 3 | 640x360 shadows off | 300 / 13 392 | 3.50 ms | 3.15 ms | 3.92 | 2.36 | 0.031 | **6.27 ms** (6.27–10.24) | 1.39 ms | 4.88 ms (78 %) |
| 4 | 640x360 shadows on | 376 / 16 684 | 8.84 ms | 10.38 ms | 11.06 | 2.98 | 0.049 | **14.04 ms** (14.04–18.25) | 4.76 ms | 9.28 ms (66 %) |

| # | pixels_lit | checksum | PPM (size, md5) |
|---|---|---|---|
| 1 | 21 205 / 65 536 (32.4 %) | 21762754 | `three_cpuframe_256x256_sh0.ppm` 196 623 B, `5dd9120901fc7f38b39cfdd0996c6037` |
| 2 | 21 205 / 65 536 (32.4 %) | 21612629 | `three_cpuframe_256x256_sh1.ppm` 196 623 B, `ce72b2122d21b3e61014311f15d63bd0` |
| 3 | 47 892 / 230 400 (20.8 %) | 68563815 | `three_cpuframe_640x360_sh0.ppm` 691 215 B, `fbba89939b184ffed588e6b6248e8d5e` |
| 4 | 47 892 / 230 400 (20.8 %) | 68266204 | `three_cpuframe_640x360_sh1.ppm` 691 215 B, `487f75075ba40a5ce756aba85c7bf0ee` |

- Background pixel is `13,18,26` in all configs (clear of scene background 0.05/0.07/0.1).
- Checksums and PPM MD5s are **identical across every run and every LP_NUM_THREADS
  value** (1/2/4/8): deterministic. Shadows-on checksums differ from shadows-off (real
  shadowing: the shadowed region is visibly darker in the PPM).
- RSS (`/usr/bin/time -l`, bench binary only): **197 MB max real EGL** vs 24 MB stub
  (Mesa + LLVM JIT + llvmpipe workers). Peak well under 1 GB.
- `frame1` is the first frame of each shadows group in a process **with the default warm
  Mesa shader cache** (`~/.cache/mesa_shader_cache`): 39 ms (no-shadow program set) and
  55 ms (shadow program set, adds depth-material + shadow-enabled main programs); the
  next config of the same group is 3.5–8.8 ms (new RT only).
- Front-end vs raster share: with no shadows the front-end is ~20–22 % of the frame and
  llvmpipe ~78–80 %; with the 512x512 shadow pass the front-end doubles (1.1→4.4 ms at
  256x256, 1.4→4.8 ms at 640x360) so its share rises to 34–39 %, and the shadow pass
  itself adds ~2.3–3.4 ms of raster. `projectObject+sort` is only ~0.5 ms (7–10 % of the
  front-end); the rest is per-draw submission, uniform packing and the shadow pass.
- The 640x360 frame is only ~1.1–1.3x the 256x256 frame: at 21–32 % coverage the frame is
  dominated by per-draw cost and fixed raster setup, not pixel fill. Higher coverage (a
  full-screen PBR mesh) would move the ratio toward fill-rate.

### Thread scaling (`LP_NUM_THREADS=1,2,4,8`; 3 runs each, T8 = 6 runs; min / median)

| config | T1 | T2 | T4 | T8 | T1→T8 (min) |
|---|---|---|---|---|---|
| 256x256 shadows off | 8.75 / 10.13 ms | 8.25 / 11.06 | 6.06 / 6.09 | 5.67 / 9.58 | 1.54x (raster-only 7.7→4.6 ms, 1.67x) |
| 256x256 shadows on | 16.48 / 22.06 | 13.91 / 20.42 | 11.22 / 14.10 | 12.18 / 18.60 | 1.35x (raster-only 12.1→7.8 ms, 1.55x) |
| 640x360 shadows off | 12.94 / 23.45 | 9.26 / 13.09 | 9.10 / 10.18 | 7.21 / 8.94 | 1.79x (raster-only 11.6→5.8 ms, 1.98x) |
| 640x360 shadows on | 23.05 / 25.44 | 17.68 / 27.76 | 16.25 / 16.45 | 15.41 / 19.81 | 1.50x (raster-only 18.3→10.7 ms, 1.72x) |

(frame_total min/median; "raster-only" = frame_total − stub front-end.) `LP_NUM_THREADS`
does take effect (the readback wait drops from 6–16 ms at T1 to 2–5 ms at T8), but at this
frame size 8 workers give only **~1.5–2x** over 1 worker: the serial front-end (1.1–4.8 ms)
caps the gain and llvmpipe's per-frame binning/setup + worker wake-up are not free. 2–4
threads already capture most of it; on a small VPS (2–4 vCPU) `LP_NUM_THREADS=$(nproc)` is
the right setting.

### Shader warm cache / startup (`frame1_ms` per process)

| process / env | 256x256 off | 256x256 on | 640x360 off | 640x360 on |
|---|---:|---:|---:|---:|
| fresh `MESA_SHADER_CACHE_DIR`, run 1 | 588 ms | 951 ms | 7.0 ms | 11.1 ms |
| fresh dir, run 2 (cache warm) | 40.1 ms | 88.2 ms | 8.2 ms | 11.7 ms |
| `MESA_SHADER_CACHE_DISABLE=1`, run 1 / run 2 | 519 / 407 ms | 839 / 723 ms | 6.1 / 3.0 ms | 10.5 / 10.4 ms |
| default cache `~/.cache/mesa_shader_cache` (warm) | 36–42 ms | 49–59 ms | 3.5–5.7 ms | 8.8–16 ms |

- Mesa's disk shader cache is **on by default** and caches llvmpipe's compiled shaders:
  cold JIT of the whole program set costs ~0.6 s (no-shadow) + ~0.95 s (shadow) in frame 1
  of a process; a second process with the same cache pays only 40 ms / 88 ms (**10–15x
  less**). The cache dir for this scene is 2.3 MB. What remains in the warm frame1
  (36–60 ms) is program link, buffer/texture upload and FBO creation, not JIT.
- For the VPS: keep the default cache enabled (do not set `MESA_SHADER_CACHE_DISABLE=1`),
  point `MESA_SHADER_CACHE_DIR` at a persistent path if `$HOME` is not persistent across
  deploys, and let the first frame after a deploy (or a shader change) absorb the ~0.5–1 s
  JIT. `GALLIUM_DRIVER=llvmpipe` is the only driver to use (no GPU); `LP_NUM_THREADS=$(nproc)`
  (cap 8). The backend exports `GALLIUM_DRIVER` from `THREE_GL_DRIVER` when set.

### `blood profile` — where the CPU time goes now

**Real EGL run** (`blood profile --release --sample bench_render_cpu_frame.main`, 4 519
samples): 84.2 % `__psynch_cvwait` (llvmpipe worker threads idle-waiting between frames),
11.7 % `???` (llvmpipe/LLVM inside the dlopen'd Mesa dylibs — no symbols), 0.7 %
`_platform_memmove`, 0.4 % mutex wait, 0.3 % `_tlv_get_addr`. The Blood side is ~1–2 % of
wall samples: in the real backend **llvmpipe (and its worker-thread wait) dominates the
sampler and is opaque**; the Blood front-end share has to be measured with the stub
(above) and by subtraction.

**Stub front-end profile of the same 300-mesh bench** (`THREE_GL_STUB=1
BENCH_CPU_REPEAT=12 blood profile --release --sample --no-checksum`, 2 740 samples,
40.8 M allocs over 3.69 s → regime = ALLOCATOR_BOUND):

| # | function | self % | incl % | main callers |
|---:|---|---:|---:|---|
| 1 | `_tlv_get_addr` | 15.6 | 15.6 | `buf_grow_val` 32 %, `buf_free_bytes` 14 %, `buf_copy_val_aligned` 11 %, `__blood_schedule_drop` 10 % |
| 2 | `_platform_memmove` | 9.8 | 9.8 | `buf_copy_val_aligned` 44 %, `xzm_realloc` 26 %, `findObjectById` 14 %, `objectIntersectsFrustumRegistered` 4 %, `upsertMaterialParams` 3 % |
| 3 | `_xzm_free` | 5.3 | 7.3 | `rt_host_free` 86 % |
| 4 | `uploadLightUniforms` | 4.6 | **65.1** | self-recursive (per-draw light uniform payload rebuild: `UniformInput` arrays, `directionalLights[i]` strings, grows, drops) |
| 5 | `std.rt.buf_free_bytes` | 3.2 | 16.0 | `drop<UniformInput>` 47 % |
| 6 | `_platform_memset` | 2.7 | 2.7 | `_xzm_free` 64 %, `findObjectById` 15 % |
| 7 | `_xzm_xzone_malloc_tiny` / `_malloc_zone_malloc` / `_xzm_xzone_malloc` | 2.5 / 1.5 / 1.4 | — | `rt_host_alloc_aligned` |
| 8 | `drop<Buf_UniformInput>` / `drop<UniformInput>` / `dispose<Buf_UniformInput>` | 2.4 / 2.2 / 1.1 | 33.1 / 19.1 / 25.2 | all under `uploadLightUniforms` |
| 9 | `buf_grow_val` | 2.4 | 7.4 | `uploadLightUniforms` 89 % |
| 10 | `drop<Buf_Str>` / `drop<Buf_u32>` / `drop<Str>` / `drop<Buf_i64>` / `drop<Buf_u64>` | 2.1 / 1.9 / 1.8 / 1.6 / 1.6 | — | `drop<UniformInput>` 80–100 % |
| 11 | `findObjectById` (memmove + memset) | ~2 | — | `renderObjects` / `shadowRenderObject` value copies |

So the front-end is still **allocation/copy-bound**, and on this scene the single biggest
lever is the per-draw light-uniform payload rebuild (`uploadLightUniforms` incl. 65 % of
front-end CPU; every `drop<…>`/`buf_grow_val`/`_tlv_get_addr` line above is mostly its
children), then `findObjectById`/Object3D value copies and `objectIntersectsFrustumRegistered`
(geometry copies). Since the front-end is 20–39 % of a real frame, removing it would take
the 640x360 no-shadow frame from 6.3 → ~5.2 ms and the shadow frame from 14.0 → ~9.5 ms;
the bigger absolute win stays llvmpipe raster (4.1–9.3 ms), which needs fewer pixels /
cheaper shaders, not Blood work.

### VPS guidance (short form; details in docs/renderer-webgl.md Phase B)

- `THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe LP_NUM_THREADS=$(nproc)` (cap 8).
- Keep Mesa's shader cache on (`MESA_SHADER_CACHE_DIR` persistent); first frame after a
  deploy costs ~0.5–1 s JIT, later processes ~40–90 ms.
- Expected throughput on an 8-core Apple Silicon box for this 300-mesh, 4-material-family
  PBR scene: **640x360 ≈ 160 fps without shadows (6.3 ms), ≈ 70 fps with a 512x512 PCF
  shadow (14.0 ms); 256x256 ≈ 190 fps / 90 fps**. Simple scenes (64 Basic boxes, 256x256)
  are 0.57 ms steady. A Linux VPS with fewer/slower cores will be slower (raster scales
  ~1.5–2x from 1→8 threads here; front-end is single-threaded).
- Memory: ~200 MB RSS for this scene incl. Mesa/LLVM; llvmpipe JIT is per process.

### Files changed
- `bench/render_cpu_frame_bench.blood` (new; entry `bench_render_cpu_frame.main`),
  `bench/run.sh` (adds `cpuframe`), `bench/package.blood` (adds `.Env` capability for the
  env echo / `BENCH_CPU_REPEAT`), `bench/RESULTS.md` (this section),
  `docs/renderer-webgl.md` (Phase B: Round 23 measurements + VPS guidance),
  `docs/PORT_DEBT.md` (Phase B/E notes).
- No `src/` files touched. `render_cpu_bench.blood` untouched and still passing.

## Round 24 — VPS batch rendering (orbit bench + frame sharding) (w201-vps)

Phase E offline-video path: an animated **camera orbit** around the Round 23
300-mesh scene, rendered frame by frame through the real EGL/llvmpipe backend
(`WebGLRenderer.render` + `readRenderTargetPixels`), one binary PPM per frame,
plus the Linux VPS batch helper (`tools/render_vps.sh`) and runbook
(`docs/VPS.md`). No `src/` change in this round (bench + tools + docs only).

New: `bench/render_orbit_bench.blood` (entry `bench_render_orbit.main`,
`bench/run.sh renderorbit`), `tools/render_vps.sh`, `docs/VPS.md`;
`bench/run.sh` adds `renderorbit`, `bench/package.blood` adds the `.Fs`
capability (the bench creates `BENCH_ORBIT_DIR` with `std.sys.Fs.make_dir_all`).

Machine: same 8 GB Apple Silicon, 8 cores, macOS 26 arm64, Mesa 26.3.3
Homebrew (`/opt/homebrew/lib/libEGL.dylib`, llvmpipe LLVM 23.1.8 128-bit, GLES
3.2). **Load average 5.8–6.2 from other agents during the runs**; timings are
ranges over processes, the deterministic outputs (checksums, PPM MD5s) are not
affected.

### Bench shape

- Scene: identical to `render_cpu_frame_bench` — 300 Mesh (12 groups x 25; Box
  1x1x1 + Sphere 0.6 8x6), materials 5/10 Standard (pool 24, 8 with map), 2/10
  Physical (clearcoat, map), 2/10 Lambert, 1/10 Basic; two 32x32 RGBA
  DataTextures; 5 lights (ambient, key directional with a 512x512 PCF shadow
  when shadows are on, fill directional, 2 point). 371 draw calls / 16 488
  triangles (shadows on), 295 / 13 196 (shadows off).
- Animation: frame with **absolute** index `i` places the camera at
  `angle = 2π·(i mod PERIOD)/PERIOD` (PERIOD default 120 = 5 s at 24 fps),
  `pos = (21·sin a, 4.5 + 1.2·sin 2a, 21·cos a)`, `lookAt(0,0,0)`,
  `PerspectiveCamera(50, w/h, 0.1..200)`. Pixels depend only on `i` and the
  env — never on process/order — so frame sharding is exact.
- Per frame: `render()` + `readRenderTargetPixels` timed (readback forces
  llvmpipe to finish), `pixels_lit` / checksum, then
  `<BENCH_ORBIT_DIR>/three_orbit_<iiii>.ppm` (`flip_y`, P6).
- Env: `BENCH_ORBIT_W`/`_H` (640x360), `_SHADOWS` (1), `_PERIOD` (120),
  `_START` (0), `_END` (24; `_FRAMES` alias), `_STEP` (1), `_DIR` (`.`).
  Default run: 24 frames, 640x360, shadows on. `THREE_GL_STUB=1` / no EGL:
  front-end only (`mode=stub(front-end only)`, no PPMs), exit 0.
- Output: per frame `frame=0000 angle_rad=… ms=… render_ms=… readback_ms=…
  pixels_lit=… checksum=… ppm_written=1`; `summary: mode=real frames=24
  first_ms=… steady_median_ms=… best_ms=… mean_ms=… total_ms=…
  pixels_lit_min=… pixels_lit_max=… combined_checksum=… calls=… triangles=…
  ppm_written=24 ppm_failed=0`; `info: … wall_ms(incl. checksum+PPM write)`.

### Baseline — 24 frames, 640x360, LP_NUM_THREADS=8, warm shader cache

Binary run directly (`build/render_orbit`, built with
`blood build --release bench_render_orbit.main -o build/render_orbit`, 2.4 MB,
62 s build on the loaded box); RSS from `/usr/bin/time -l`.

| config | first frame | steady median | mean/frame | total 24 frames | RSS max | combined checksum | PPM set MD5 |
|---|---:|---:|---:|---:|---:|---:|---|
| shadows on, run b1 | 179.5 ms | 16.95 ms | 24.5 ms | 588 ms | 141.6 MB | 8064790271667627 | `29a0f88c…` |
| shadows on, run b2 | 66.7 ms | 15.43 ms | 18.7 ms | 450 ms | 146.7 MB | 8064790271667627 | `29a0f88c…` |
| shadows on, run b3 | 72.2 ms | 16.05 ms | 19.7 ms | 473 ms | 147.3 MB | 8064790271667627 | `29a0f88c…` |
| shadows on, quiet `blood run` process | 52.9 ms | 11.25 ms | 12.8 ms | 307 ms | — | 8064790271667627 | `29a0f88c…` |
| shadows off (T8) | 48.0 ms | 7.82 ms | 9.9 ms | 239 ms | 104.1 MB | 2193485463057759 | `d1c1bd80…` |
| shadows off, quiet `blood run` process | 37.8 ms | 4.94 ms | 6.3 ms | 151 ms | — | 2193485463057759 | `d1c1bd80…` |
| 320x180, shadows on | 57.0 ms | 10.09 ms | 12.1 ms | 291 ms | — | 3209203048543976 | frame0 `7b4c61da…` |
| stub front-end (`THREE_GL_STUB=1`) | 10.5 ms | 5.18 ms | 5.6 ms | 134 ms | 16.4 MB | — (no PPMs) | — |

- `pixels_lit` 46 628–54 550 of 230 400 over the orbit (20.2–23.7 %): the
  camera sweeps a quarter turn in 24 frames; coverage peaks at frame 0021.
- `frame 0000` (angle 0) is pixel-identical to the Round 23 static-camera
  frame: md5 `487f75075ba40a5ce756aba85c7bf0ee` shadows on, `fbba8993…`
  shadows off, `pixels_lit=47892`, checksum `68266204` — same render path,
  same camera.
- 320x180 is only ~20–25 % cheaper than 640x360 with shadows on (10.1 vs
  11.3–16 ms steady median) → **per-draw bound** at this size (300–371 draw
  calls), not fill bound.
- RSS: **141.6–147.3 MB** shadows on, **104.1 MB** shadows off, **16.4 MB**
  stub (includes `blood run` only when run through it; these are the bench
  binary alone).

### Thread scaling (`LP_NUM_THREADS=1/2/4/8`, 24 frames, 640x360, shadows on)

| | T1 | T2 | T4 | T8 | T1→T8 |
|---|---:|---:|---:|---:|---:|
| steady median | 25.49 ms | 17.81 ms | 13.40 ms | 11.25 ms | 2.27x |
| mean/frame | 28.90 ms | 19.84 ms | 15.49 ms | 12.81 ms | 2.26x |
| total 24 frames | 693.5 ms | 476.3 ms | 371.8 ms | 307.4 ms | 2.26x |

All four give the identical `combined_checksum=8064790271667627` and the same
24 PPM MD5s (`29a0f88c…`). Same shape as Round 23: 2 workers capture ~1.5x,
4 workers ~1.9x, 8 workers ~2.3x; the serial front-end caps it. 2–4 threads on
a small VPS is the right setting; cap at 8.

### Shader cache warmup (orbit bench, shadows on, 640x360, 24 frames)

| process / env | first frame | mean/frame | total 24 frames |
|---|---:|---:|---:|
| fresh `MESA_SHADER_CACHE_DIR`, run 1 | 785.9 ms | 53.8 ms | 1 291 ms |
| same dir, run 2 (warm) | 112.6 ms | 21.3 ms | 510 ms |
| default warm cache (runs b2/b3, `blood run`) | 53–72 ms | 12.8–19.7 ms | 307–473 ms |
| `MESA_SHADER_CACHE_DISABLE=1` | 850.1 ms | 61.3 ms | 1 471 ms |

Cache dir written: 412 KB (orbit bench, 640x360 shadow-on program set; Round 23
saw 2.3 MB for the sweep with 256x256 + 640x360 and both shadow kinds). All
four produce identical PPMs (`29a0f88c…`). Cold JIT is ~0.7–0.8 s once per
process; warm first frame is 50–110 ms of link/upload/FBO setup.

### Frame sharding (exactness) + VPS helper

`tools/render_vps.sh` (bash, `bash -n` clean, macOS + Linux) builds
`build/render_orbit` with `blood build --release bench_render_orbit.main -o
build/render_orbit` when missing/stale (or uses `--bin`), exports
`THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe LP_NUM_THREADS=$(nproc)
MESA_SHADER_CACHE_DIR=$HOME/.cache/mesa_shader_cache`, maps
`--out/--frames/--start/--end/--step/--shard I/K/--width/--height/--shadows/
--period/--threads/--stub/--encode/--ffmpeg` (and `FRAME_START/FRAME_END/
FRAME_STEP/OUT_DIR` env) to the bench env, checks that every expected PPM
exists, and optionally encodes with ffmpeg.

- **Shard = sequential, byte for byte**: `--shard 0/2` (frames 0,2,…,22) and
  `--shard 1/2` (frames 1,3,…,23) in separate processes vs the full 24-frame
  run: every frame's PPM MD5 matches (`0000 487f7507…`, `0001 cad8c83b…`,
  `0002 b13073b2…`, `0003 26f2e0e8…`, `0010 2f405397…`, `0011 b1630399…`,
  `0012 45923dfb…`, `0022 763dd183…`, `0023 5ac96267…`). The two shards also
  match `--start 0 --end 24 --step 2` (`combined_checksum=3772285699777315`,
  12 frames, 180.7 ms).
- `FRAME_START=4 FRAME_END=10 FRAME_STEP=3` with `--bin` → frames 0004, 0007
  only; `--stub --frames 2` → stub lines, no files, exit 0; `--start 24
  --frames 24` → "empty frame range", exit 0; unwritable dir → bench prints
  `error: 1 PPM frame(s) could not be written` and `ppm_failed=1`.
- `--encode` (ffmpeg 8 present locally): 24 frames 640x360 → `o_vpsEnc.mp4`
  140 404 B, h264 yuv420p 24 fps, 24 frames (verified with ffprobe); the same
  run's PPMs give `combined_checksum=8064790271667627` and md5 set
  `29a0f88c…`.
- `bench/run.sh renderorbit` (BENCH_ORBIT_FRAMES=3) → 3 PPMs, exit 0.
- `render_vps.sh` env note: on macOS the default Mesa cache dir is not
  `$HOME/.cache/mesa_shader_cache` (the script creates it explicitly and the
  first run there is cold: 727 ms first frame, then 53–72 ms warm).

### PPM samples (640x360, shadows on, orbit)

| frame | md5 | pixels_lit | checksum |
|---|---|---|---:|
| 0000 | `487f75075ba40a5ce756aba85c7bf0ee` | 47 892 | 68266204 |
| 0001 | `cad8c83bae0b4c2a2b2512ff0b28f613` | 47 510 | 68373724 |
| 0006 | `4fe90824d6a6b648fc41cad3180ac1bc` | 46 633 | 69018555 |
| 0012 | `45923dfbf99790fb5241e5064560dfa4` | 49 856 | 69805122 |
| 0023 | `5ac9626703d638aa571d315ad8a95d21` | 53 664 | 68763785 |

Size 691 215 B each (15 B `P6\n640 360\n255\n` header + 640·360·3), background
pixel `13,18,26`. Shadows-off frame 0000 `fbba89939b184ffed588e6b6248e8d5e`
(691 215 B); 320x180 frame 0000 `7b4c61daa1f1a878dd268d89601bd461`
(172 815 B).

### Docs

`docs/VPS.md`: Contabo-class Ubuntu 22.04/24.04 runbook — apt packages
(`libegl1 libegl-mesa0 libgl1 libgl1-mesa-dri libgles2 ffmpeg`), prebuilt vs
on-VPS Blood build, the helper's flags and env table, frame sharding across K
instances + rsync + ffmpeg, expected performance (Round 23 + Round 24 tables),
memory/disk sizing, honest limits (llvmpipe fill-rate at 1080p ~9x pixels,
no MSAA, one context, per-draw bound at small sizes, PPM only, shader cache
warmup), troubleshooting (backend string, `THREE_GL_STUB=1`, EGL errors,
`MESA_SHADER_CACHE_DISABLE`).

### Tests / verification

- `blood test src/renderers/gl/GlEgl_tests.blood` → 6/6 passed (real EGL
  auto-selected).
- `bench_render_cpu.main` real: frame1 16.8 ms, steady median 0.617 ms,
  readback 1.017 ms, `pixels_lit=8464/65536`, checksum 55224318, PPM 196 623 B
  (matches Round 23); `THREE_GL_STUB=1`: skipped, exit 0.
- `bench_render_orbit.main`: real (24 frames, 640x360, shadows on/off, 320x180,
  T1/2/4/8, cold/warm/no cache, sharded, step 2, single frame, nested output
  dir) and stub — all exit 0; determinism verified as above.
- `tools/render_vps.sh`: `bash -n` ok; `--help`, `--frames 24`, `--shard 0/2`,
  `--shard 1/2`, `--stub`, `--bin`, `--ffmpeg`, `--encode`, env
  `FRAME_START/END/STEP`, empty range, build-on-missing (62 s), frame-file
  check — all verified locally on macOS with Mesa.
- Not verified: an actual Linux VPS (same `dlopen` EGL/GLES path; the runbook
  covers install + diagnostics). No full-package checks; no `src/` edits.

### Files changed

- `bench/render_orbit_bench.blood` (new), `bench/run.sh` (adds `renderorbit`),
  `bench/package.blood` (adds `.Fs`), `tools/render_vps.sh` (new, executable),
  `docs/VPS.md` (new), `bench/RESULTS.md` (this section),
  `docs/PORT_DEBT.md` (Phase E status), `docs/renderer-webgl.md` (one-line
  pointer to `docs/VPS.md`).

## Phase A f32 storage — bench checksum notes (w204-benchfix, 2026-12-26)

Phase A converted float `BufferAttribute` storage from `AttributeArray.F64(Vec<f64>)`
to `AttributeArray.F32(Vec<f32>)` (Float32Array), matching three.js. This section
records the bench side of that change; it is additive and does not rewrite the
earlier rounds. Where an earlier round says "all checksums identical/matched", that
was true *within* that round under the then-current storage (f64); the numeric
checksums below are the post-Phase-A reference values.

### `bench/loaders_bench.blood` — OBJ checksum fix

`bench_obj_parse` only matched `.F64` for the `position` and `normal` arrays. After
the loaders emit F32, those arms never fired and the OBJ checksum collapsed to
`2040.000` (object/material counts only — geometry values no longer summed). Added
`.F32(v)` arms that widen each element with `.to_f64()` before the same weighted sum
as before; the `.F64` arms are kept for explicit double attributes. No integer /
index handling changed. `OBJLoader.parse` checksum is back to a geometry-dependent
`70609704.072`.

The other loader rows (PLY ascii/binary, STL ascii/binary, VTK legacy/XML, TIFF,
GLTF, Collada, LDraw) never matched `.F64`: their checksums are counts (vertices /
indices / faces / nodes / bytes), so they are unchanged by the F32 storage switch.
No `.F32` arm is needed there.

### New checksums (identical across two consecutive runs of each binary)

`loaders_bench` (`blood build --release bench_loaders.main`):

| benchmark | checksum |
|---|---:|
| OBJLoader.parse (400v/900f ascii) | 70609704.072 |
| PLYLoader.parse (ascii 400v/380f) | 2356200.000 |
| PLYLoader.parse (binary 400v/380f) | 3927000.000 |
| STLLoader.parse (ascii 300 facets) | 1377000.000 |
| STLLoader.parse (binary 300 facets) | 4590000.000 |
| VTKLoader.parse (legacy ascii 400v/380p) | 1570800.000 |
| VTKLoader.parse (XML ascii 400v/380p) | 785400.000 |
| TIFFLoader.parse (64x64 RGB uncompressed) | 41779200.000 |
| GLTFLoader.parse_text (inline triangle) | 20400.000 |
| ColladaLoader.parse (sample scene) | 5100.000 |
| LDraw parse_ldraw_text (400 faces) | 612000.000 |

OBJ row deterministic columns: allocs/op `998.085`, **bytes/op 967,150 → 902,374
(-6.7%)** — F32 position/normal/uv arrays halve the loader's per-op heap bytes.
(Alloc/bytes of the other rows are unchanged except where noted in PORT_DEBT; PLY
double input stays F64.)

`geometry_utils_bench` (`bench_geometry_utils.main`) — values read via
`getX/getY/...` (f64 widened from f32), so the last digits move vs pre-Phase-A:

| benchmark | checksum |
|---|---:|
| ExtrudeGeometry.default() | 1869720.933 |
| ExtrudeGeometry square+hole bevel2 steps2 | 3459390.552 |
| ExtrudeGeometry round no-bevel | 2856086.132 |
| ExtrudeGeometry round+hole bevel2 | 8829575.667 |
| LatheGeometry.default() | 2079182.790 |
| LatheGeometry 16x32 | 5485030.416 |
| TubeGeometry.default() (64x8) | 3050495.385 |
| TorusKnotGeometry.default() (64x8) | 6066211.093 |
| EdgesGeometry(Box 2^3, 1deg) | 469200.000 |
| EdgesGeometry(Sphere 12x8, 1deg) | 1826576.429 |
| WireframeGeometry(Sphere 12x8) | 1321288.215 |
| ShapeUtils.triangulateShape(48gon+hole24) | 1968804.000 |
| Earcut.triangulate(128-gon flat) | 38678400.000 |
| Earcut.triangulate(64-gon+hole32 flat) | 29376000.000 |
| Curve.getSpacedPoints(64) cached | 671670.000 |
| Curve.getSpacedPoints(64) fresh CatmullRom | 335835.000 |
| Curve.getPoints(64) open CatmullRom | 3356852.784 |
| Shape.extractPoints(12) round+hole | 3216825.000 |
| ShaderMaterial.to_copy | 331704.000 |
| MeshStandardMaterial.to_copy | 443700.000 |
| OrbitControls.update (damping) | 1156538.181 |

`exporters_bench` (`bench_exporters.main`) — exporter output bytes/strings differ
where f32-rounded vertex data is serialized (GLTF/OBJ/PLY/STL/USDZ/unwrapUVs);
`getGeometryHash` hashes native f32 bits so it also moves:

| benchmark | checksum |
|---|---:|
| GLTFExporter JSON (sphere 8x6) | 4646258.100 |
| GLTFExporter GLB (sphere 8x6) | 3770970.600 |
| OBJExporter box | 10862184.000 |
| OBJExporter sphere 8x6 | 21003636.000 |
| PLYExporter ascii sphere 8x6 | 16653616.500 |
| PLYExporter binary sphere 8x6 | 16999422.000 |
| STLExporter ascii sphere 8x6 | 48420318.000 |
| STLExporter binary sphere 8x6 | 41752680.000 |
| KTX2Exporter 16x16 RGBA8 | 13023992.400 |
| EXRExporter 16x16 half ZIP | 1114821.750 |
| EXRExporter 16x16 half RLE | 6874351.200 |
| mergeVertices sphere 8x6 non-indexed | 62566.800 |
| mergeGeometries 4 boxes | 497627.400 |
| SceneOptimizer getGeometryHash sphere 8x6 | 747670.200 |
| USDZExporter sphere 8x6 | 23934134.250 |
| unwrapUVs box | 24516.720 |

`geometry_bench` / `raycast_bench` / `render_bench` (all deterministic across two
runs; only `SphereGeometry.computeVertexNormals` moved in the last digit because the
normal accumulation now rounds each write to f32 like three.js):

| benchmark | checksum |
|---|---:|
| geometry: BoxGeometry.new(1,1,1,1,1,1) | 24990000.000 |
| geometry: BoxGeometry.new(2,2,2,8,8,8) | 49674000.000 |
| geometry: SphereGeometry.default() (32x16) | 57222000.000 |
| geometry: SphereGeometry.new(64x32) | 54697500.000 |
| geometry: BoxGeometry(8^3).computeVertexNormals | 25500.000 |
| geometry: SphereGeometry(32x16).computeVertexNormals | -999.730 (was -999.728) |
| geometry: SphereGeometry(32x16).computeBoundingBox | 255000.000 |
| geometry: SphereGeometry(32x16).computeBoundingSphere | 255000.010 |
| geometry: mergeVertices(Box 4^3 non-indexed) | 1535100.000 |
| raycast: Mesh.raycast box(4^3) hit | 102000.000 |
| raycast: Mesh.raycast box(4^3) miss (bounding sphere) | 1020000.000 |
| raycast: Mesh.raycast box(4^3) near miss (bounding box) | 255000.000 |
| raycast: Mesh.raycast box(4^3) 16-ray grid | 897600.000 |
| raycast: Mesh.raycast sphere(32x16) hit | 12827.911 |
| raycast: Raycaster.intersectObject (no hook) | 1020000.000 |
| render: projectObject+sort (100 meshes) | 100.000 |
| render: projectObject+sort (1000 meshes) | 1000.000 |
| render: renderObjects (list of 100 items) | 600.000 |
| render: renderBufferDirectFull (1 draw) | 100.000 |

### Memory savings (Phase A)

- Float attribute arrays: **8 → 4 B per element** (F64 → F32). BoxGeometry 1×1×1:
  72 floats = 288 B instead of 576 B; SphereGeometry 32×16: 17,450 floats = 69.8 KB
  instead of 139.6 KB. Index arrays stay U16/U32.
- Generators: all 16 `src/geometries/*` store position/normal/uv as F32; objects
  (InstancedMesh instanceMatrix/instanceColor, Sprite, Line/LineSegments
  lineDistance, BatchedMesh, QuadMesh, Storage*BufferAttribute) keep F32.
- Helpers (`src/helpers/*`) build position/color as F32; `InterleavedBuffer.array`
  is `Vec<f32>`; `BufferGeometryUtils.interleaveAttributes` / `deinterleaveAttribute`
  and `unwrapUVs` produce F32 attributes.
- Loaders emit F32 geometry (OBJ bytes/op 967,150 → 902,374, -6.7%); PLY `double`
  input stays F64. See `docs/PORT_DEBT.md` Phase A for the remaining gaps (DRACO
  normalized-int, USD skinIndex F64, empty placeholder F64 attributes).

### Sanity after edits

- `GlEgl_tests` (real EGL): 6/6 passed.
- `bench_render_cpu.main` real: checksum `55224318`, `pixels_lit=8464/65536`
  (matches Rounds 23/24); stub mode skipped, exit 0.
- `bench_render_orbit.main` 4 frames 320x180 shadows on: 4 PPMs written, exit 0,
  `combined_checksum=38648253870252`.
- `bench/run.sh`: `bash -n` clean (targets unchanged).

## Round 25 — re-measure real CPU rendering after perf round 23B (w214-rebench)

Re-measurement of the Round 22/23/24 benches on the shared repo **after perf round 23B
(bbfdf13, w197)** and the Phase A F32 storage switch, plus a refresh of the WGSL
checksums. No `src/` change in this round (bench + docs only). Machine: same 8 GB
Apple Silicon, 8 cores, macOS 26 arm64, Mesa 26.3.3 Homebrew (llvmpipe LLVM 23.1.8
128-bit, GLES 3.2), **load average 5.5–6.5 from other agents during the runs** (same
as Round 23/24) — timings are min/median over processes, deterministic outputs
(checksums, PPMs) are not affected. Default warm Mesa shader cache
(`~/.cache/mesa_shader_cache`), `THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe
LP_NUM_THREADS=8` unless noted.

### 1. `fullframe_bench` (stub GL, 1200 meshes) — Round 22 vs Round 25

Same scene and checksums as Round 22 (`0.435 / -0.682 / 36.435 / 701.610 / 1671.870 /
1852.350`; 1185 calls / 54 544 tris no-shadow, 1313 / 60 432 shadow). 3 processes,
median and best ns/frame:

| phase | Round 22 median (best) | Round 25 median range (best) | allocs/frame R22 → R25 | bytes/frame R22 → R25 |
|---|---|---|---|---:|---:|
| 1. updateMatrixWorld (clean) | 24 583 | 26.5–29.2 µs (25.9 µs) | 0 → 0 | 0 → 0 |
| 2. updateMatrixWorld (40 groups moved) | 25 250 | 27.2–68.4 µs (26.5 µs) | 0 → 0 | 0 → 0 |
| 3. projectObject + sortRenderList | 2 225 708 | 0.300–0.595 ms (**best 0.269 ms**) | 27 048 → **48** | 16 983 272 → **1 071 272** |
| 4. project+sort + renderObjects | 5 784 459 | 2.26–2.48 ms (**best 2.215 ms**) | 30 195 → **1 575** | 20 021 904 → **3 497 360** |
| 5. **full frame render() — shadows off** | 6 894 500 (best 5 659 333) | 3.15–5.77 ms (**best 2.420 ms**) | 42 029 → **2 342** (−94.4 %) | 30 268 720 → **2 611 128** (−91.4 %) |
| 6. **full frame render() — shadows on** | 20 309 209 (best 17 016 250) | 7.53–8.72 ms (**best 4.835 ms**) | 96 366 → **5 561** (−94.2 %) | 107 882 576 → **3 434 552** (−96.8 %) |

- Whole-frame best: **2.42 ms no-shadow (was 5.66 ms, 2.34x)** and **4.84 ms shadow (was
  17.02 ms, 3.52x)**; medians 2.2x / 2.6x under the same load. projectObject+sort is
  10x faster (2.23 → 0.22–0.27 ms) with 27 048 → 48 allocs. updateMatrixWorld unchanged
  (25–30 µs, 0 allocs). Matches w197's reported 2.41 / 4.99 ms and 2342 / 5561 allocs.

### 2. `render_cpu_frame_bench` — real EGL vs stub front-end, Round 23 vs Round 25

8 real processes + 5 stub processes; min / median. `frame_total = sync_render +
sync_readback` (llvmpipe rasterization forced at readback). Deterministic outputs
unchanged from Round 23: checksums `21762754 / 21612629 / 68563815 / 68266204`,
pixels_lit 21 205/65 536 and 47 892/230 400, PPM MD5s `5dd91209…` / `ce72b212…` /
`fbba8993…` / `487f7507…`, sizes 196 623 / 691 215 B.

| # | config | calls / tris | frame1 warm (min/med) | steady render() med (min) | sync render min | readback min | **frame_total min / med** | R23 frame_total | stub front-end min / med | R23 stub | raster min (share) |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 256x256 shadows off | 284 / 12 656 | 35.1 / 39.3 ms | 2.77 (2.58) | 2.65 | 2.07 | **4.97 / 6.80 ms** | 5.17 | **0.553 / 0.560 ms** | 1.06 | 4.42 ms (**89 %**) |
| 2 | 256x256 shadows on | 360 / 15 948 | 47.8 / 51.7 ms | 7.18 (5.51) | 4.75 | 2.38 | **7.21 / 9.71 ms** | 11.28 | **0.798 / 0.847 ms** | 4.35 | 6.41 ms (**89 %**) |
| 3 | 640x360 shadows off | 300 / 13 392 | 2.58 / 2.96 ms | 3.10 (2.84) | 2.93 | 3.06 | **6.27 / 7.25 ms** | 6.27 | **0.659 / 0.700 ms** | 1.39 | 5.61 ms (**89 %**) |
| 4 | 640x360 shadows on | 376 / 16 684 | 5.24 / 5.86 ms | 8.84 (5.19) | 5.50 | 3.11 | **9.37 / 9.78 ms** | 14.04 | **1.005 / 1.059 ms** | 4.76 | 8.36 ms (**89 %**) |

- **Front-end improvement (stub steady median, R23 → R25):** 1.06 → 0.55 ms (−48 %),
  4.35 → 0.80 ms (−82 %), 1.39 → 0.66 ms (−53 %), 4.76 → 1.01 ms (−79 %). The shadow
  pass front-end collapsed 5.4x (it was the shadow-pass copies/clones). `projectObject
  + sortRenderList` alone is now **0.060–0.075 ms** (was 0.44–0.52 ms, ~7x).
- **Whole-frame improvement (frame_total min, R23 → R25):** 5.17 → 4.97 ms (1.04x),
  11.28 → 7.21 ms (**1.56x**), 6.27 → 6.27 ms (1.00x), 14.04 → 9.37 ms (**1.50x**).
  The shadow frames gain most; the no-shadow frames were already raster-dominated.
- **Front-end vs raster share after 23B:** front-end is now **11 %** of every config
  (0.55–1.01 ms of 4.97–9.37 ms); llvmpipe raster + driver is **89 %** (4.42–8.36 ms).
  Round 23 had 20–22 % (no shadows) / 34–39 % (shadows). Front-end CPU is no longer
  the lever — **llvmpipe rasterization is ~9/10 of the frame** on all four configs.
- RSS (`/usr/bin/time -l`, bench binary): **238 MB** max real EGL vs 23.5 MB stub
  (Round 23: 197 MB; +41 MB — Mesa/LLVM JIT pages / build difference, still < 1 GB).

### 3. Thread scaling (`LP_NUM_THREADS=1/2/4/8`, frame_total ms min / median)

6 processes for T1/T4/T8, 3 for T2 (load ≈ 6; mins are the meaningful comparison).

| config | T1 | T2 | T4 | T8 | T1→T8 (min) | raster-only T1→T8 |
|---|---|---|---|---|---|---|
| 256x256 shadows off | 8.51 / 9.33 | 6.21 / 6.31 | 5.07 / 7.02 | 4.74 / 7.60 | 1.80x | 7.96→4.19 ms (1.90x) |
| 256x256 shadows on | 13.62 / 16.61 | 9.69 / 20.27 | 7.25 / 11.04 | 7.33 / 10.71 | 1.86x | 12.82→6.53 ms (1.96x) |
| 640x360 shadows off | 12.06 / 12.49 | 7.78 / 10.09 | 6.96 / 8.28 | 5.57 / 9.32 | 2.17x | 11.40→4.91 ms (2.32x) |
| 640x360 shadows on | 17.56 / 24.55 | 12.02 / 12.62 | 10.18 / 13.16 | 8.39 / 12.42 | 2.09x | 16.55→7.38 ms (2.24x) |

Same shape as Round 23 (~1.8–2.2x from 1 to 8 workers; 2–4 workers capture most of
it). With the front-end now ~0.6–1.0 ms serial, the remaining cap is llvmpipe's
per-frame binning/setup + worker wake-up, not Blood. `LP_NUM_THREADS=$(nproc)` (cap 8)
remains right.

### 4. `render_orbit_bench` — 24 frames 640x360, Round 24 vs Round 25

Real EGL T8, warm cache, 3 processes each; RSS from `/usr/bin/time -l`.

| config | first frame | steady median | mean/frame | total 24 frames | RSS max | combined checksum |
|---|---:|---:|---:|---:|---:|---|
| shadows on, R25 (3 runs) | 64.7–89.1 ms | 14.04–16.57 ms | 17.0–19.1 ms | **408–459 ms** | 136.0 MB | 8064790270792416 |
| shadows on, R24 (b1–b3) | 66.7–179.5 ms | 15.43–16.95 ms | 18.7–24.5 ms | 450–588 ms | 142–147 MB | 8064790271667627 |
| shadows off, R25 (3 runs) | 43.4–53.1 ms | 7.66–8.95 ms | 9.47–11.19 ms | **227–269 ms** | 103.1 MB | 2193485462182548 |
| shadows off, R24 | 48.0 ms | 7.82 ms | 9.9 ms | 239 ms | 104.1 MB | 2193485463057759 |
| stub front-end, R25 (3 runs) | 8.1–9.9 ms | **1.17–1.76 ms** | 1.69–2.18 ms | **40.7–52.4 ms** | 15.9 MB | — (no PPMs) |
| stub front-end, R24 | 10.5 ms | 5.18 ms | 5.6 ms | 134 ms | 16.4 MB | — (no PPMs) |

- Orbit front-end (stub steady median) **5.18 → 1.17 ms (4.4x faster)**; whole-run
  total ~12–20 % faster under the same load (load-bound raster dominates: 367 ms of
  the 408 ms shadow run is raster). Front-end share of a real frame: ~8–15 %.
- `pixels_lit` 46 628–54 550 / 230 400 (unchanged). **PPM bytes are identical to
  Round 24**: per-frame MD5s `0000 487f75075ba40a5ce756aba85c7bf0ee`,
  `0001 cad8c83bae0b4c2a2b2512ff0b28f613`, `0006 4fe90824d6a6b648fc41cad3180ac1bc`,
  `0012 45923dfbf99790fb5241e5064560dfa4`, `0023 5ac9626703d638aa571d315ad8a95d21`;
  shadows-off `0000 fbba89939b184ffed588e6b6248e8d5e`; 691 215 B each. Set MD5
  (`md5 -q three_orbit_*.ppm | md5 -q`): shadows on `b1849a7b20609c4586d845cf2664890d`,
  off `a32e2d3c792a33f29d34f0e125a958ca`.
- **Combined checksums moved slightly vs Round 24** (8064790271667627 →
  8064790270792416 on; 2193485463057759 → 2193485462182548 off) although every PPM
  byte is unchanged: the checksum accumulates pixel values and now sums them as
  Phase A **F32** instead of F64 (rounding only, not a render change). Record the new
  values; PPM MD5s are the pixel-exact reference.
- Sharding re-checked after 23B: `--start 0 --end 4 --step 2` → frames 0000/0002
  MD5s `487f7507…` / `b13073b2…` identical to the full 24-frame run.

Thread scaling (24 frames, 640x360, shadows on, 2 processes each):

| | T1 | T4 | T8 | T1→T8 |
|---|---:|---:|---:|---:|
| steady median | 23.15 / 24.68 ms | 18.83 / 20.33 ms | 9.97 / 11.48 ms | 2.32x |
| mean/frame | 27.10 / 29.93 ms | 21.21 / 24.43 ms | 13.46 / 15.39 ms | 2.01x |
| total 24 frames | 650.4 / 718.3 ms | 509.1 / 586.4 ms | 323.1 / 369.3 ms | 2.01x |

All thread counts give `combined_checksum=8064790270792416` and the same PPM MD5s.

### 5. WGSL checksums (`bench_webgpu`, shared HEAD bbfdf13, 2026-12-26)

Re-measured after w194 (a09b51c). **w209 sheen/variance fixes were not yet in the
shared repo at measurement time and may move these again.** *(Correction, Round 27
addendum: these four checksums were superseded by w209 then w227 — current values as
of 545372a are basic 2302142040, standard 2190910860, physical 1461277740, physical-all
730560930; the table below is kept as the Round 25 snapshot.)*

| graph | checksum | allocs/op | bytes/op | median ns/op |
|---|---:|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | **2302142040** | 779 | 377 248 | 198 924 |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | **2193663210** (superseded; now 2190910860) | 134 348 | 116 740 896 | 23 616 847 |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | **1462359560** (superseded; now 1461277740) | 149 781 | 147 846 912 | 27 036 021 |
| WGSLNodeGraph+buildCode physical all (clearcoat+sheen+iridescence+anisotropy, 2 lights) | **730786740** (superseded; now 730560930) | 341 923 | 302 346 788 | 73 137 083 |
| WebGPUFrame buildTSLMaterialGraph | 2302144080 | 900 | 396 472 | 184 022 |
| WebGPUFrame buildTSLStandardMaterialGraph (2 lights) | 17823901515 | 1 256 | 536 208 | 263 302 |
| WebGPUFrame render (draw token sequence, cached) | 1020 | 28.49 | 4 284 | 2 598 |

The stale checksum-history lines in the Round 21 section (physical-all 732060960,
standard 2193220830, physical 1462186720) are corrected there: the current values are
the w194 set above (history: 732094510 → 732687750 → 732060960 → **730786740**).
Physical-all allocs dropped from 1 485 517 (w188) to 341 923 (w194).

### 6. Remaining hotspots / gaps after 23B

- **llvmpipe rasterization is now 89 % of a real frame** on the 300-mesh bench
  (4.4–8.4 ms of 5.0–9.4 ms) and ~85–92 % in the orbit bench. The front-end is no
  longer where the time is; further front-end work would move whole-frame time by
  < 11 %. The remaining raster cost is per-draw setup + binning at 300–376 draws
  (320x180 was only ~20 % cheaper than 640x360 in Round 24) and fill at higher
  coverage. Ideas: fewer draw calls (instancing/merging static meshes), cheaper
  fragment shaders (Standard → Lambert/Basic where possible), larger output only
  when fill-bound.
- **Front-end remainder (~0.55–1.0 ms, stub):** still alloc-bound — `renderObjects`
  per-draw object/material views and the 1575 allocs / 3.5 MB in phase 4; the shadow
  pass adds ~0.35 ms and ~3200 allocs over no-shadow (0.80 vs 0.55 ms at 256x256).
  `projectObject+sort` is down to 0.06–0.08 ms. Not worth another dedicated round
  for real-frame throughput.
- **Threading:** Blood threads for the front-end are not worth it now (serial 0.6–1.0
  ms); process-level frame sharding (Round 24) + `LP_NUM_THREADS=$(nproc)` (cap 8)
  remain the scaling answer. T1→T8 is 1.8–2.2x, capped by llvmpipe per-frame setup.
- **WGSL node graph** is still the heaviest CPU path in the port (standard 23.6 ms /
  134 k allocs, physical-all 73 ms / 342 k allocs) — out of scope here (w209 owns
  `src/nodes`); cached frame render is 2.6 µs / 28.5 allocs.
- **Open:** actual Linux VPS run, desktop GL 3.3 fallback pass; RSS grew 197 → 238 MB
  on this box (Mesa/LLVM pages; still well under 1 GB).

### Tests / verification (fresh scratch copy of shared HEAD bbfdf13)

- `blood test src/renderers/gl/GlEgl_tests.blood src/renderers/gl/GlEglBackend_tests.blood`
  (real EGL): **23/23 passed** (GlEgl_tests 6 + GlEglBackend_tests 17).
- `bench_render_cpu.main` real: frame1 13.5 ms, steady median 0.602 ms, readback
  0.591 ms, `pixels_lit=8464/65536`, checksum **55224318**, PPM 196 623 B MD5
  `69ff7b4bcc2781ee08ddc08d09e000e9`; `THREE_GL_STUB=1`: skipped, exit 0.
- `bench_render_orbit.main`: real (24 frames 640x360 shadows on/off, T1/T4/T8, step 2
  shard) and stub — exit 0, deterministic as above.
- `bench_render_cpu_frame.main`: real 8 runs + stub 5 runs, T1/T2/T4/T8, exit 0.
- `fullframe_bench` 3 runs, checksums identical.
- `bench_webgpu.main` exit 0, checksums above.
- `bash -n tools/render_vps.sh` ok; `sh -n bench/run.sh` ok; `bench/run.sh renderorbit`
  (stub, 3 frames) exit 0; `bench/run.sh` default target list includes `fullframe
  cpuframe renderorbit`.

### Files changed

- `bench/RESULTS.md` (this section + Round 21 checksum-history correction),
  `docs/PORT_DEBT.md` (Phase B/D/E status), `docs/VPS.md` (performance numbers),
  `docs/renderer-webgl.md` (Phase B Round 25 subsection). No `bench/*.blood` or `src/`
  changes needed; scratch dir deleted.

## Round 26 — where the remaining real CPU frame time goes: llvmpipe raster levers (w215-rastertune)

After perf round 23B the front-end is ~11 % of a real frame and llvmpipe raster is
~89 %. This round adds **`bench/raster_bench.blood`** (entry `bench_raster.main`,
`bench/run.sh raster`), which renders the **same 300-mesh / 5-light / 2-texture scene
as `render_cpu_frame_bench`** through the real EGL/llvmpipe backend and varies one
lever at a time: draw count (300 individual Mesh vs InstancedMesh vs merged static
geometry), material model (Basic / Lambert / Standard / Physical), resolution
(256x256 / 640x360 / 1280x720) and shadows (off, map size 256/512/1024, caster count
0 / 34 / 100). No `src/` change in this round (bench + docs only).

Method: Mesa 26.3.3 Homebrew llvmpipe LLVM 23.1.8 128-bit GLES 3.2, 8 threads
(`LP_NUM_THREADS=8 GALLIUM_DRIVER=llvmpipe`), warm default shader cache, load average
4.5–6.5 from other agents. Per config: frame 1 = warm-cache link/upload/draw, 2
untimed warmup frames, then **8 steady frames timed as `frame_total = render() +
readRenderTargetPixels`** (the readback forces rasterization). Numbers are **min
frame_total over 7 processes** (median of the per-process medians in brackets) unless
noted; front-end (`fe`) is the same config on the recording stub (`THREE_GL_STUB=1`,
steady `render()` median, no raster), **raster = frame_total_min − fe**. Deterministic
outputs are identical in all 7 runs. Baseline configs reproduce the
`render_cpu_frame_bench` checksums exactly (`68563815` 640x360 off, `68266204` 640x360
on, `21762754` 256x256 off, `274294025` 1280x720 off, pixels_lit 47892/21205/191533).

### 1. Draw count: baseline vs instanced vs merged (640x360, 8 threads)

Instanced = the same 300 transforms bucketed by (2 geometries x 4 material kinds) =
**8 InstancedMesh draws**; merged = the same transforms baked into geometry with
`mergeGeometriesDefault` per material kind = **4 draws**. Both use one shared material
per kind (pool[0]; Standard/Physical mapped) and all of their objects cast/receive
shadows, so their pixels differ from the baseline's mixed 30-material pools by design
(instanced vs merged checksums agree within F32 instance-matrix vs F64 baked-vertex
rounding: 53283057 vs 53282950 off). Instanced objects are `frustumCulled = false`
(the registry would cull an InstancedMesh by the un-instanced geometry sphere).

| variant | shadows | calls / tris | fe stub | **frame_total min (med)** | raster (share) | render_min | readback med | pixels_lit | checksum |
|---|---|---:|---:|---:|---:|---:|---:|---|---:|
| baseline (300 Mesh) | off | 300 / 13 392 | 0.547 | **3.36 (5.45) ms** | 2.81 (84 %) | 1.77 | 2.91 | 47892/230400 | 68563815 |
| instanced (8 draws) | off | 8 / 13 392 | 0.075 | **2.88 (3.79) ms** | 2.80 (97 %) | 0.97 | 2.60 | 47892/230400 | 53283057 |
| merged (4 draws) | off | 4 / 13 392 | 2.003 | **4.47 (5.11) ms** | 2.46 (55 %) | 2.58 | 2.29 | 47892/230400 | 53282950 |
| baseline | on 512 | 376 / 16 684 | 0.750 | **6.71 (8.24) ms** | 5.96 (89 %) | 4.03 | 3.46 | 47892/230400 | 68266204 |
| instanced (8+8 draws, all 300 instances cast) | on 512 | 16 / 26 784 | 0.120 | **5.62 (7.47) ms** | 5.50 (98 %) | 3.16 | 3.68 | 47892/230400 | 52898950 |
| merged (4+4 draws, all cast) | on 512 | 8 / 26 784 | 1.847 | **7.09 (10.21) ms** | 5.24 (74 %) | 4.53 | 4.17 | 47892/230400 | 52898899 |

- **InstancedMesh is the best lever at 300 objects: 1.17x off (3.36 → 2.88 ms) and
  1.19x on (6.71 → 5.62 ms)** even with all 300 instances casting shadows. The gain is
  mostly front-end (0.55 → 0.08 ms, 7.3x; render_min 1.77 → 0.97 ms) plus ~0.2–0.4 ms
  raster: llvmpipe per-draw setup for 300 tiny draws is small but not zero.
- **Merged static geometry reduces raster the most (2.81 → 2.46 ms off, 5.96 → 5.24 ms
  on) but is a net loss in the port today** because the front-end costs **2.0 ms** for
  the 4 merged meshes vs 0.55 ms for 300 small ones. Cause: `updateObjectGeometryById`
  (`src/renderers/WebGLRendererPipeline.blood`) passes an owned `BufferGeometry` copy
  to `WebGLObjects.updateGeometry` once per unique geometry per frame, so 4 merged
  geometries (12 816 vertices, F64 attributes) are deep-copied every frame (~1.7 ms
  on this box). Baseline/instanced/sweep share 2 tiny geometry ids (2001/2002) and pay
  nothing. **Needed src change (w213):** pass a borrowed view / skip the copy when the
  geometry was already uploaded this frame; merged would then be ~2.5–2.7 ms off
  (~1.3x baseline) and ~5.5 ms on. Until then prefer InstancedMesh, or give each
  merged mesh its own explicit `geometry.id` (does not help — the copy is per unique
  geometry, not per id).
- Draw count is not the whole story: baseline → instanced cuts calls 37x but
  frame_total only 1.17x. At 640x360 the frame is now mostly **fragment work** (see
  §3/§4).

### 2. Material complexity sweep (300 individual Mesh, 640x360, 12 mapped materials per kind)

Same geometry/transforms/lights/shadows as baseline; every mesh uses one material
kind, all with the 32x32 `map` (baseline pools: Standard 8/24 mapped, Physical mapped,
Lambert/Basic unmapped).

| material | shadows off: frame_total min (med) | raster | vs Basic | shadows on: frame_total min (med) | raster | vs Basic |
|---|---:|---:|---:|---:|---:|---:|
| MeshBasicMaterial | 2.24 (2.98) ms | 1.94 | 1.00x | 2.74 (3.44) ms | 2.29 | 1.00x |
| MeshLambertMaterial | 2.92 (3.66) ms | 2.52 | 1.30x | 5.46 (6.24) ms | 4.84 | 2.11x |
| MeshStandardMaterial | 3.73 (7.04) ms | 3.37 | 1.74x | 7.32 (11.49) ms | 6.72 | 2.93x |
| MeshPhysicalMaterial (clearcoat) | 4.19 (5.78) ms | 3.84 | 1.98x | 6.87 (8.39) ms | 6.27 | 2.74x |

- **Raster cost multiplier on llvmpipe: Basic 1.0x, Lambert 1.3x, Standard 1.7x,
  Physical 2.0x without shadows; with shadows on: 1.0x / 2.1x / 2.9x / 2.7x** (front-end
  is 0.30–0.62 ms in all of them). Material choice is the biggest single lever when
  shadows are on: Basic 2.74 ms vs Standard 7.32 ms = **2.7x**.
- Checksums (identical in all 7 runs): Basic `66441159` off / `66441159` on (unlit, so
  shadows do not change it); Lambert `54513426` off / `54262855` on (receives the
  shadow map); Standard `55199559` / `55007056`; Physical `54844135` / `54664068`.
- **Correction note (w222, post-Round 26):** the table above replaces the original
  Round 26 sweep, whose `mat_basic` and `mat_lambert` both read checksum `45444492`.
  That was **not** a Lambert/Program bug: `make_texture` built the map as
  `dt.texture.clone()` and never called `needsUpdate()`. three.js `Texture.clone()` is
  `new Texture().copy(this)` and `copy()` bumps `version` (0 → 1), so the clone
  uploads on first use; Blood's derived `clone()` keeps `version == 0`, and
  `WebGLTextures.setTexture2D(View)` only uploads when `version > 0` (the same gate
  as three.js). So every `map` in the bench sampled black: all 47 892 lit pixels of
  `mat_basic` and `mat_lambert` were exactly `(0,0,0)` (Standard/Physical only showed
  their emissive `(3,2,5)`), hence the identical checksum. The Lambert program was
  compiled and bound correctly (`lambert,...` cache key, 1 program, `MaterialParams`
  kind `Lambert`, 12 `MeshLambertMaterial`s registered) — the sweep materials were
  never swapped to Basic. Fix: `t.needsUpdate()` after the clone in
  `bench/raster_bench.blood::make_texture`. With the map actually uploaded, Lambert
  differs from Basic off and on and its shadow-on frame time rises as expected.
  Same correction applies to the Round 26 baseline numbers used for the intro and
  the other tables: re-measured 640x360 baseline = **3.71 (4.94) ms off / checksum
  `71072807`**, **5.94 (10.98) ms on 512 / checksum `70669021`** (fe 0.46 / 0.73,
  raster 3.25 / 5.21 ms; was 3.36 / 6.71 ms with checksums `68563815` / `68266204`).
  The other Round 26 tables (instanced, merged, resolution, shadows, env tuning) were
  measured with the same black map; **Round 27 (below) re-measured them with real
  maps** (all 20 raster configs) — use Round 27's checksums there, and its
  `render_cpu_frame` / `render_orbit` / `fullframe` tables. The port fix landed as
  `Texture.duplicate()` (`new + to_copy`, bumping `version`; Blood's compiler reserves
  the `clone` method name so `clone()` itself cannot be redefined — see Round 27).

### 3. Resolution scaling (baseline, shadows off) and 1080p extrapolation

| resolution | total px | pixels_lit | calls/tris | fe | frame_total min (med) | raster | ms / Mpx (raster) | ns / lit px |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 256x256 | 65 536 | 21 205 | 284 / 12 656 | 0.62 | **2.83 (4.22) ms** | 2.21 | 33.7 | 104 |
| 640x360 | 230 400 | 47 892 | 300 / 13 392 | 0.55 | **3.36 (5.45) ms** | 2.81 | 12.2 | 59 |
| 1280x720 | 921 600 | 191 533 | 300 / 13 392 | 0.71 | **6.78 (8.95) ms** | 6.07 | 6.6 | 32 |

- Fit on the two larger sizes: **raster ≈ 1.7 ms fixed + 4.7 ns per output pixel**
  (= ~22 ns per lit pixel at this scene's ~21 % coverage). The 300-draw baseline has
  ~1.7 ms of fixed per-frame cost (setup/clear/binning/readback) plus linear fill.
- **1080p extrapolation (1920x1080 = 2.07 M px, ~431 k lit at the same coverage):
  raster ≈ 1.7 + 9.8 = 11.5 ms, + front-end 0.76 ≈ 12.3 ms/frame shadows off, ~15.4
  ms/frame with the 512 shadow** on the 8-core dev box at 8 threads. That is ~4.5x
  the 640x360 raster cost, not 9x (the 1.7 ms fixed part does not scale). A
  full-screen PBR scene (100 % coverage) is ~5x that fill term — the Round 23
  "~100 ms/frame at 1080p full-screen PBR" order of magnitude still applies there.
  Measure the real scene at 1080p before promising frame rates; a small VPS with
  fewer/slower cores scales roughly with `LP_NUM_THREADS` (see §5).

### 4. Shadows on llvmpipe (baseline 640x360, 512x512 PCF)

| config | calls / tris | fe | frame_total min (med) | raster | Δ vs off | checksum |
|---|---|---:|---:|---:|---:|---:|
| shadows off | 300 / 13 392 | 0.55 | **3.36 (5.45) ms** | 2.81 | — | 68563815 |
| on, map 256, 100 casters | 376 / 16 684 | 0.76 | **6.74 (8.56) ms** | 5.98 | +3.17 ms | 68261765 |
| on, map 512, 100 casters | 376 / 16 684 | 0.75 | **6.71 (8.24) ms** | 5.96 | +3.15 ms | 68266204 |
| on, map 1024, 100 casters | 376 / 16 684 | 0.75 | **7.67 (9.09) ms** | 6.92 | +4.11 ms | 68263443 |
| on, map 512, **0 casters** | 300 / 13 392 | 0.61 | **5.46 (7.06) ms** | 4.85 | +2.04 ms | 68563815 |
| on, map 512, **34 casters** | 327 / 14 464 | 0.62 | **5.83 (8.29) ms** | 5.21 | +2.40 ms | 68503416 |
| on, map 512, **100 casters** | 376 / 16 684 | 0.75 | **6.71 (8.24) ms** | 5.96 | +3.15 ms | 68266204 |

- **Shadows roughly double the frame (+3.15 ms, +94 % at 512)**. The cost is mostly
  **receiver-side**: shadows on with 0 casters already costs +2.04 ms (PCF sampling /
  shadow-receive shader variant), the 100-caster shadow-map pass adds ~1.1 ms and the
  front-end ~0.15–0.3 ms. Fewer casters helps a little (34 casters: +0.4 ms over 0,
  100 casters: +1.25 ms over 0).
- **Shadow map resolution is a weak lever at this size:** 256 → 512 is flat (6.74 vs
  6.71), 512 → 1024 adds ~1.0 ms (bigger depth pass + cache footprint). Don't shrink
  the map expecting a win; turn shadows off on receivers (or use Basic/unlit materials)
  to avoid the PCF shader cost.
- Note: instanced/merged shadow-on configs cast from all 300 objects (26 784 tris),
  so their shadow cost is not directly comparable to the 100-caster baseline; their
  raster was still 5.50 / 5.24 ms vs baseline 5.96 ms.

### 5. Environment tuning (baseline 640x360 off / on, `BENCH_RASTER_SET=base`, 3 runs each)

**`LP_NUM_THREADS`** (frame_total min, ms; warm cache, load 4.5–6.5):

| threads | shadows off | shadows on 512 | off speedup | on speedup |
|---|---:|---:|---:|---:|
| 1 | 9.15 | 14.75 | 1.00x | 1.00x |
| 2 | 5.68 | 9.13 | 1.61x | 1.62x |
| 4 | 4.57 | 7.30 | 2.00x | 2.02x |
| 8 | 3.89 | 6.27 | **2.35x** | **2.35x** |

Same shape as Round 25 (`render_cpu_frame_bench` 1.8–2.2x): 2–4 workers capture most
of it, 8 workers ~2.35x. Set `LP_NUM_THREADS=$(nproc)` (cap 8–16 on bigger boxes);
never leave it at 1.

**Mesa shader cache** (fresh `MESA_SHADER_CACHE_DIR` vs warm vs disabled; frame 1 =
link/JIT + upload + first frame, steady frame_total unaffected):

| cache state | frame1 off / on | frame_total min off / on | cache dir size |
|---|---:|---:|---:|
| fresh dir, first process | 379 / 628 ms | 4.11 / 7.31 ms | 620 KB (base configs) |
| same dir, second process (warm) | 35 / 74 ms | 4.25 / 6.63 ms | — |
| warm default cache (7-run set) | 33–40 / 45–55 ms (med) | 3.36 / 6.71 ms | — |
| `MESA_SHADER_CACHE_DISABLE=1` (every process cold) | 403 / 709 ms | 8.55 / 6.91 ms | — |

Keep the cache ON and point `MESA_SHADER_CACHE_DIR` at a persistent dir across deploys
(warm first frame is **~10x cheaper**: 35–74 ms vs 379–709 ms). Disabling it costs
~0.4–0.7 s per process/frame 1, which dominates short runs (24-frame orbit: ~1.3–1.5 s
total vs ~0.4 s).

**Other env vars** (checked against `strings /opt/homebrew/lib/libgallium-26.3.3.dylib`):

- `LP_TILE_SIZE` **does not exist** in Mesa 26.3.3 (not in the binary's option
  strings) — nothing to tune there. Available LP/GALLIUM knobs are `LP_NUM_THREADS`,
  `LP_DEBUG`, `LP_PERF`, `LP_NO_RAST`, `LP_NATIVE_VECTOR_WIDTH`, `GALLIUM_DRIVER`,
  `GALLIUM_THREAD`, `GALLIUM_OVERRIDE_CPU_CAPS`, `GALLIUM_HUD/TRACE/DDEBUG` (debug).
- `GALLIUM_DRIVER=llvmpipe` (or `THREE_GL_DRIVER=llvmpipe`, exported by the backend as
  `GALLIUM_DRIVER`) is the working driver. `GALLIUM_DRIVER=softpipe` and `=swrast`
  **fail to create a screen in this Homebrew Mesa build** (`eglInitialize failed
  eglGetError=0x3001`, `MESA-EGL: failed to create dri2 screen`) → backend falls back
  to stub. Only llvmpipe (and zink, which needs a GPU) is built.
- `LP_NATIVE_VECTOR_WIDTH=256` works (backend line reports `llvmpipe (LLVM 23.1.8, 256
  bits)`), but **no steady gain**: frame_total 4.41 / 6.58 ms vs 3.89 / 6.27 at 128
  bits (within load noise; first frame is cold again because the JIT differs, 407 /
  881 ms). Not recommended; keep the 128-bit default.
- **GLES3 vs desktop GL 3.3:** the backend always tries GLES3 first and only falls back
  to desktop GL 3.3 if GLES3 context creation fails; there is no env to force GL3.3
  (`THREE_GL_BACKEND=egl|stub`, `THREE_GL_STUB=1`, `THREE_GL_DRIVER` only). So the
  desktop-GL fallback speed comparison is **not measured** (same open gap as Round 25).

### 6. Levers ranked (640x360, 8 threads, baseline = 300 Mesh / mixed materials / shadows off = 3.36 ms)

| # | lever | measured effect | notes |
|---|---|---|---|
| 1 | **Shadows off (or Basic/unlit receivers)** | 6.71 → 3.36 ms (**2.0x** frame, −3.15 ms raster) | +2.04 ms is the PCF receive shader even with 0 casters; 100-caster pass ~1.1 ms; map size 256→512 flat, 1024 +1 ms |
| 2 | **Simpler materials (Physical → Basic)** | 3.82 → 2.50 ms off (**1.53x**); 5.75 → 2.86 ms on (**2.01x**) | Standard 1.47x / Physical 1.59x vs Basic off; with shadows 2.1x / 2.2x |
| 3 | **Resolution** | 720p → 640x360 **2.0x**; 640x360 → 256x256 1.19x | raster = 1.7 ms + 4.7 ns/px (shadows off); 1080p ≈ 12 ms off / ~15 ms on (extrapolated) |
| 4 | **InstancedMesh** (one draw per geometry×material bucket) | 3.36 → 2.88 ms off (**1.17x**); 6.71 → 5.62 ms on (**1.19x**) | front-end 0.55 → 0.08 ms (7.3x); 300 → 8 draws; use it for repeated geometry+material; static-merge is better only after the pipeline geometry-copy fix |
| 5 | **Merged static geometry** | raster 2.81 → 2.46 ms off, 5.96 → 5.24 ms on (**1.14x** raster) | **net loss today** (4.47 ms off, 7.09 ms on) because of the per-frame geometry copy (fe 2.0 ms) — see §1; needs the w213 pipeline fix |
| 6 | **`LP_NUM_THREADS` 1 → 8** | **2.35x** (9.15 → 3.89 off, 14.75 → 6.27 on) | 2 workers 1.6x, 4 workers 2.0x |
| 7 | **Fewer shadow casters (100 → 34 → 0)** | 6.71 → 5.83 → 5.46 ms (1.15x / 1.23x) | shadow-map pass is only ~1.1 ms of the +3.15 ms |
| 8 | **Shadow map 1024 → 512/256** | 7.67 → 6.71 ms (1.14x) | 256 vs 512 no difference |
| 9 | **Warm Mesa shader cache** | frame 1 379–709 → 35–74 ms (**~10x** first frame) | steady frames unchanged; keep `MESA_SHADER_CACHE_DIR` persistent |
| — | `LP_NATIVE_VECTOR_WIDTH=256`, `LP_TILE_SIZE`, softpipe | no gain / unavailable | see §5 |

Recommended CPU VPS configuration: `LP_NUM_THREADS=$(nproc)` (cap 8–16), warm
persistent `MESA_SHADER_CACHE_DIR`, `GALLIUM_DRIVER=llvmpipe` (default); render at
640x360–720p unless the client needs 1080p; use InstancedMesh for repeated geometry and
Basic/Lambert for anything that does not need PBR; keep shadow casters to the key
objects and expect ~2x from shadows alone. The levers were measured one at a time
(not combined); they act on different parts of the frame (front-end vs fill vs
shadow pass), so expect them to compound on fill-bound frames.

### 7. Remaining gaps

- **Pipeline per-frame geometry copy** (`updateObjectGeometryById` → owned
  `BufferGeometry`): costs 2.0 ms/frame for 4 large merged geometries (55 % of merged
  frame_total); fix belongs to w213. Reported, not edited here (no `src/` edits in
  this round).
- `mat_lambert` checksum equals `mat_basic` in the sweep (45444492) — check Lambert
  shading path with mapped materials.
- Desktop GL 3.3 fallback still unmeasurable (no env to force it); Linux VPS run still
  not done; `softpipe`/`swrast` not present in Homebrew Mesa 26.3.3.
- 1080p is extrapolated from 256/640/720p, not measured directly in this round.
- RSS: the bench binary peaks at **~288 MB** (20 configs in one process, full pipeline
  + 20 envs; measured runs 2/3 after compile: 288 / 278 MB). The Blood compiler itself
  peaks at ~0.9–1.0 GB while building the bench (not the renderer).

### Tests / verification (fresh scratch copy of shared HEAD, 2026-12-26)

- `blood test src/renderers/gl/GlEgl_tests.blood src/renderers/gl/GlEglBackend_tests.blood`
  (real EGL): **23/23 passed**.
- `bench_render_cpu.main` real: checksum **55224318**, `pixels_lit=8464/65536` ✓.
- `bench/run.sh raster` (full 20 configs, 8 threads): exit 0, all checksums stable
  across 7 processes; `BENCH_RASTER_SET=base` env-tuning runs exit 0; stub run
  (`THREE_GL_STUB=1`) exit 0 with the same 20 configs as front-end times.
- `bench/run.sh` default target list now includes `raster`; `sh -n bench/run.sh` ok;
  `bash -n tools/render_vps.sh` ok.

### Files changed

- `bench/raster_bench.blood` (new), `bench/run.sh` (`raster` target), `bench/RESULTS.md`
  (this section), `docs/VPS.md` (§4.3 making it faster on CPU + §6 1080p bullet),
  `docs/renderer-webgl.md` (Phase B Round 26 subsection). No `src/` edits; scratch dir
  deleted.

## Round 27 — `Texture.duplicate()` (three.js `clone()` semantics) + real-map re-measure (w226-texclone)

Root cause (found by w222, exposed by the Round 26 material sweep): three.js
`Texture.clone()` is `new this.constructor().copy( this )`, and `Texture.copy()`
ends with `this.version ++` (0 → 1), so a cloned texture is uploaded on first use.
Blood's `.clone()` is the compiler's built-in structural copy: it copies `version`
as-is, so `dt.texture.clone()` on a fresh (version 0) texture stays 0, and
`WebGLTextures.setTexture2D(View)` — which has the same `version > 0` gate as
three.js — never uploads it. Every `map` in the Round 23–26 benches was therefore
sampled black.

**Language constraint:** Blood reserves `copy`/`clone` as method names
(`[load] rejected reserved_copy`), so `Texture.clone()` cannot be redefined on the
type. The fix is a three.js-semantics helper:

- `Texture.duplicate(t) -> Texture` = `Texture.default().to_copy(t)` (i.e. `new +
  copy`): deep-copies name/source/mipmaps/mapping/wraps/filters/anisotropy/format/
  type/normalized/offset/repeat/center/rotation/matrix/flipY/unpackAlignment/
  colorSpace/compareFunction/renderTarget flags/subtype markers/cubeImages and bumps
  `version` 0 → 1 (source is deep-copied with its version preserved, matching
  three.js's shared-source version).
- `duplicate()` added on all 15 subtypes (`DataTexture`, `CubeTexture`,
  `CompressedTexture`, `CompressedArrayTexture`, `CompressedCubeTexture`,
  `CubeDepthTexture`, `DataArrayTexture`, `Data3DTexture`, `DepthTexture`,
  `ExternalTexture`, `FramebufferTexture`, `HTMLTexture`, `VideoTexture`,
  `VideoFrameTexture`, `CanvasTexture`) as `Type.default()` + `to_copy` — same
  result as three.js `new this.constructor().copy(this)` (e.g. Canvas/HTML/
  Framebuffer constructors already bump version to 1, so their duplicate is
  version 2, as in three.js).
- Built-in `.clone()` is unchanged (structural, version-preserving). It is safe for
  clones of an already-versioned texture (e.g. the material-pool `tex0.clone()`
  after `make_texture` produced version 1), but a `.clone()` of a fresh version-0
  texture still needs `needsUpdate()` or `duplicate()`.
- `bench/render_cpu_frame_bench.blood`, `bench/render_orbit_bench.blood`,
  `bench/fullframe_bench.blood`, `bench/raster_bench.blood`: `make_texture` now uses
  `dt.texture.duplicate()` (raster's w222 `t.needsUpdate()` replaced by the same
  helper; equivalent).
- Not changed (reported): `Material.clone()`/`BufferGeometry.clone()`/`Object3D.clone()`
  are structural too — they copy `id`/`version` where three.js's `new + copy` gives a
  fresh `id` and (for Material) keeps `version` 0; `RenderTarget.clone()` is structural
  (its textures are render-target textures, uploaded by `setupRenderTarget`, not by
  the version gate). No failure observed from these in the benches.

### 1. `render_cpu_frame_bench` (real EGL/llvmpipe, single warm-cache run, 8 threads default)

| # | config | frame1 | steady med (best) | sync render | readback | **frame_total** | pixels_lit | checksum (old) | PPM MD5 (old) |
|---|---|---:|---:|---:|---:|---:|---|---:|---|
| 1 | 256x256 off | 45.7 ms | 2.319 (2.194) | 2.244 | 1.653 | **3.897 ms** | 21 205 / 65 536 | **22809252** (21762754) | `36f16980ac848d0d4ba6da43fc42ea87` (`5dd91209…`) |
| 2 | 256x256 on | 48.9 ms | 5.630 (3.183) | 4.040 | 1.972 | **6.013 ms** | 21 205 / 65 536 | **22633316** (21612629) | `537ed6ae6235f6316646ada0de46e5e4` (`ce72b212…`) |
| 3 | 640x360 off | 2.6 ms | 2.275 (2.084) | 2.309 | 2.697 | **5.006 ms** | 47 892 / 230 400 | **71072807** (68563815) | `4b1c0cd3f524bee58fbc86bd6d55cf5c` (`fbba8993…`) |
| 4 | 640x360 on | 5.0 ms | 4.817 (3.700) | 4.336 | 2.891 | **7.226 ms** | 47 892 / 230 400 | **70669021** (68266204) | `8a4648f4ff34a57a9bfcd9323db39227` (`487f7507…`) |

- `pixels_lit`, `calls`/`triangles` (284/12 656, 360/15 948, 300/13 392, 376/16 684)
  and PPM sizes are unchanged; only the mapped pixels change colour (checksums and
  PPM MD5s above are the new pixel-exact references). 256x256 checksum `22809252` /
  `71072807` are reproduced by the raster bench baseline at the same sizes.
- Times are one process under load, so compare with Round 25's 8-process mins
  (4.97 / 7.21 / 6.27 / 9.37 ms) only loosely: they are in the same band (slightly
  lower here, load-dependent). **Real map sampling cost on llvmpipe is small at
  this scene** (only 8/24 Standard + all Physical pool materials are mapped, 32x32
  RGBA SRGB with mipmaps, nearest in cache): no measurable regression vs the
  black-map frames beyond noise; raster remains ~85–90 % of frame_total.

### 2. `render_orbit_bench` (real EGL, 640x360)

3 frames shadows on (frames 0–2), single run: frame 0000 `ms=249.975` (cold first
frame, render 247.321 + readback 2.654) `pixels_lit=47892 checksum=70669021`
`three_orbit_0000.ppm` MD5 `8a4648f4ff34a57a9bfcd9323db39227` (identical to
cpuframe 640x360 on); frame 0001 `ms=6.821` `pixels_lit=47510 checksum=70772881`
MD5 `2df88ae9a663f3776663565c9459d1f8`; frame 0002 `ms=6.442` `pixels_lit=47145
checksum=70838591` MD5 `5ed90c55ec45e63f14ed3b643fd25a37`; `combined_checksum`
(3 frames) `1222108892020`, `steady_median_ms=6.821 best=6.442 total=263.237`.
Shadows off, frame 0000: `ms=147.168`, `pixels_lit=47892 checksum=71072807`,
MD5 `4b1c0cd3f524bee58fbc86bd6d55cf5c` (identical to cpuframe 640x360 off).
Old (black-map) reference frame 0000: `68266204` / `487f7507…` on, `68563815` /
`fbba8993…` off. The old 24-frame `combined_checksum`s (`8064790270792416` on,
`2193485462182548` off) are superseded; re-run the 24-frame orbit for a full new
set if needed.

### 3. `raster_bench` full 20-config run (real EGL, single run, warm cache)

Checksums/pixels_lit are deterministic; timings are one run under load — use the
checksums and the ranking, not exact multipliers (w222's 7-process material-sweep
and baseline numbers in Round 26 §2 still stand; this run reproduces all their
checksums exactly).

| cfg | config | frame_total min (med) | render_med | readback_med | pixels_lit | checksum (old) |
|---:|---|---:|---:|---:|---|---:|
| 1 | baseline 640x360 off | 3.936 (4.313) | 2.023 | 2.311 | 47892 | **71072807** (68563815) |
| 2 | baseline 256x256 off | 3.218 (3.510) | 1.976 | 1.633 | 21205 | **22809252** (21762754) |
| 3 | baseline 1280x720 off | 7.140 (7.544) | 2.336 | 5.157 | 191530 | **284376423** (274294025) |
| 4 | baseline 640x360 on 512 | 6.578 (9.415) | 4.437 | 5.144 | 47892 | **70669021** (68266204) |
| 5 | baseline 640x360 on 256 | 7.690 (8.097) | 4.504 | 3.576 | 47892 | **70663671** (68261765) |
| 6 | baseline 640x360 on 1024 | 7.692 (7.765) | 4.982 | 2.810 | 47892 | **70666048** (68263443) |
| 7 | baseline on 512 cast=0 | 5.799 (6.107) | 3.337 | 2.640 | 47892 | **71072807** (68563815) |
| 8 | baseline on 512 cast=34 | 5.731 (6.439) | 3.667 | 2.697 | 47892 | **70943661** (68503416) |
| 9 | instanced 640x360 off | 3.488 (3.690) | 1.243 | 2.442 | 47892 | **55615197** (53283057) |
| 10 | instanced 640x360 on | 12.690 (15.105) | 7.155 | 8.158 | 47892 | **54915696** (52898950) |
| 11 | merged 640x360 off | 4.614 (6.034) | 1.310 | 3.969 | 47892 | **55615055** (53282950) |
| 12 | merged 640x360 on | 6.978 (7.283) | 3.713 | 3.571 | 47892 | **54915589** (52898899) |
| 13 | mat_basic off | 3.064 (3.224) | 1.658 | 1.558 | 47892 | **66441159** (45444492) |
| 14 | mat_basic on | 3.583 (3.805) | 2.133 | 1.579 | 47892 | **66441159** (45444492) |
| 15 | mat_lambert off | 4.989 (6.612) | 2.751 | 4.192 | 47892 | **54513426** (45444492) |
| 16 | mat_lambert on | 5.859 (6.893) | 4.625 | 2.477 | 47892 | **54262855** (45444492) |
| 17 | mat_standard off | 3.957 (4.515) | 1.928 | 2.591 | 47892 | **55199559** (45444492) |
| 18 | mat_standard on | 8.720 (12.765) | 7.487 | 5.962 | 47892 | **55007056** (45444492) |
| 19 | mat_physical off | 4.779 (9.034) | 3.645 | 5.908 | 47890 | **54844135** (45444492) |
| 20 | mat_physical on | 8.000 (8.972) | 4.564 | 4.436 | 47890 | **54664068** (45444492) |

- Baseline (1, 2, 3, 4) and 1280x720 now match `render_cpu_frame_bench` (and
  `render_orbit` frame 0000) checksums exactly: `71072807` / `70669021` /
  `22809252` / `284376423`; pixels_lit 47 892 / 21 205 / 191 530 (1280x720 was
  191 533 — physical-pool lit pixels shift by 3 with real map alpha).
- Instanced/merged checksums moved because their shared pool[0] Standard/Physical
  materials are mapped and now sample the texture (they were `53283057`/`53282950`
  off, `52898950`/`52898899` on). Material sweep checksums match w222's corrected
  Round 26 table exactly (`66441159 / 54513426 / 55199559 / 54844135` off,
  `66441159 / 54262855 / 55007056 / 54664068` on).
- Ranking is unchanged: Basic < Standard ≈ Lambert < Physical off; with shadows
  Basic (3.58) ≪ Lambert (5.86) < Physical (8.00) < Standard (8.72) in this run
  (single-run noise; w222's 7-process mins: 2.74 / 5.46 / 6.87 / 7.32).

### 4. `fullframe_bench` (stub GL, 1200 meshes, single run)

Checksums identical to Round 22/25: `0.435 / -0.682 / 36.435 / 701.610 / 1671.870 /
1852.350` (front-end state hash does not depend on texture upload; stub does not
sample maps). Single-run times: phase 3 `237 250 ns`, phase 4 `1 488 417 ns`, phase
5 (no shadow) `1 136 584 ns`, phase 6 (shadow) `1 458 792 ns`; calls/tris unchanged
(1185 / 54 544, 1313 / 60 432). (The stub does not rasterize, so the black-map bug
never affected its numbers; only the real-EGL benches did.)

### 5. Tests (fresh scratch copy of shared HEAD, 2026-12-26)

- `blood test src/textures`: **60/60 passed** (52 executed + 8 cached).
- `blood test src/renderers/webgl/WebGLTextures_tests.blood`: **19/19 passed**.
- `blood test src/renderers/webgl`: **244/244 passed** (232 executed + 12 cached;
  includes WebGLMaterials/WebGLPrograms/WebGLRenderer suites).
- `blood test src/materials`: **107/115 passed, 8 failed** — all 8 are the known
  in-flight `MaterialReferenceNode` failures in `src/materials/nodes/*` (w225),
  unrelated to textures.
- `blood test src/renderers/gl/GlEgl_tests.blood` (real EGL): **6/6 passed**.
- Benches: `bench_render_cpu_frame.main`, `bench_render_orbit.main`,
  `bench_raster.main` (real EGL) and `THREE_GL_STUB=1 bench_fullframe.main` all
  exit 0 with the outputs above.
- Test-update suggestion (tests not edited here): add a texture test asserting
  `dt.texture.duplicate().version == 1` and that `.clone()` keeps `version == 0`
  (documents the language-level difference); no existing test asserts clone
  version semantics.

### 6. Files changed

- `src/textures/Texture.blood` (+ `duplicate()`, header note), `src/textures/
  {CanvasTexture,CompressedArrayTexture,CompressedCubeTexture,CompressedTexture,
  CubeDepthTexture,CubeTexture,Data3DTexture,DataArrayTexture,DataTexture,
  DepthTexture,ExternalTexture,FramebufferTexture,HTMLTexture,VideoFrameTexture,
  VideoTexture}.blood` (+ `duplicate()`).
- `bench/render_cpu_frame_bench.blood`, `bench/render_orbit_bench.blood`,
  `bench/fullframe_bench.blood`, `bench/raster_bench.blood` (`make_texture` uses
  `duplicate()`).
- `bench/RESULTS.md` (this section + Round 26 correction note pointer),
  `docs/VPS.md` (§4.1/§4.2/§4.3 corrected numbers + `duplicate()` note),
  `docs/PORT_DEBT.md` (texture clone gap).

## Round 27 addendum — current WGSL checksum history (as of `545372a`) + Phase A/C/D/E bench status (w232-docsfix)

Docs/checksum reconciliation only (no `src/` or `bench/*.blood` edits). Fresh scratch
copy of shared HEAD `545372a` (w227-varid), 2026-12-26; `bench_webgpu` re-run under
`alarm 300`.

### Current WGSL checksum history (as of `545372a`)

`bench_webgpu` (`blood run --release bench_webgpu.main`). The **basic** graph has been
`2302142040` at every step (never moved); the cached frame render has been `1020` at
every step. Only standard / physical / physical-all moved:

| step | standard | physical | physical-all | why |
|---|---:|---:|---:|---|
| Round 19 (`ddabab7`) | 2193220830 | 1462186720 | 732094510 | original graphs |
| w181 (Round 21, `b1cadcf`…`4612504`) | 2193220830 | 1462186720 | 732687750 | `smoothstep` arg-order fix in `src/nodes/TSLCompat.blood` (all-features graph only) |
| w184 (… `w193`) | 2193220830 | 1462186720 | 732060960 | iridescence statement fix (all-features graph only) |
| w194 (`a09b51c`) | 2193663210 | 1462359560 | 730786740 | audit-51: assignment-as-expression eliminated, lighting-model stack semantics |
| w209 (boxing + sheen/variance P1) | 2193542970 | 1461007060 | 731343420 | Phase C `Node` 768→360 B / `NodeKind` 488→80 B boxing + sheen/variance fixes |
| **w227 (`545372a`, current)** | **2190910860** | **1461277740** | **730560930** | per-construction `std.sync.next_unique_id()` token for unnamed `VarNode` identity (audit-56 P1): CSE hoist disappearance + id shift; semantics verified equivalent (4 audit repros fixed + 4 regression tests; nodes 552/552, materials/nodes 77/77, webgpu 259/259) |

### Measured on `545372a` (this reconciliation run, single run)

| benchmark | checksum | allocs/op | bytes/op | median ns/op |
|---|---:|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | **2302142040** | 784 | 313 272 | 200 523 |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | **2190910860** | 124 275 | 63 213 176 | 18 847 250 |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | **1461277740** | 139 661 | 69 136 376 | 21 595 375 |
| WGSLNodeGraph+buildCode physical all (cc+sheen+irid+aniso, 2 lights) | **730560930** | 284 530 | 154 527 248 | 44 607 500 |
| WebGPUFrame buildTSLMaterialGraph | 2302144080 | 905 | 335 344 | 172 772 |
| WebGPUFrame buildTSLStandardMaterialGraph (2 lights) | 17823901515 | 1 261 | 419 680 | 259 359 |
| WebGPUFrame render (draw token sequence, cached) | **1020** | 28.51 | 3 979 | 2 403 |
| WebGPUFrame program creation (v+f) | 24928800 | 22.39 | 14 357 | 7 671 |
| WebGPUFrame bind groups | 9792000 | 4.02 | 2 014 | 485 |
| WebGPUFrame addWebGPUSceneObject (TSL textured) | 227250288 | 1 259 | 429 538 | 192 400 |
| WebGPUBackend assembleRenderPipelineDescriptor | 5610000 | 2.00 | 840 | 105 |
| WebGPUPipelineUtils.createRenderPipelineForObject | 36749373397429911552000 | 6.00 | 1 200 | 328 |
| WebGPUBackend.createRenderPipelineForObject | 36749373397429911552000 | 9.00 | 1 529 | 523 |
| WebGPUBackend.createProgramFromBuildCode | 15565200 | 44.01 | 7 650 | 10 202 |

The w227 alloc/byte drop vs the Round 25 table (standard 134 348 → 124 275 allocs,
116.7 → 63.2 MB; physical 149 781 → 139 661, 147.8 → 69.1 MB; physical-all 341 923 →
284 530, 302.3 → 154.5 MB; basic bytes 377 248 → 313 272) is the Phase C boxing
landing (w209) plus w227; the byte totals are the same ones recorded in
`docs/PORT_DEBT.md` Phase C.

### Phase A/C/D/E bench status (reference values after the Phase A F32 switch)

- `fullframe_bench` (stub GL, 1200 meshes) — checksums unchanged since Round 22/25:
  `0.435 / -0.682 / 36.435 / 701.610 / 1671.870 / 1852.350` (phases 1–6; front-end
  state hash, independent of texture upload).
- `render_bench` — checksums unchanged: `100 / 1000 / 600 / 100`
  (`projectObject+sort` 100, `projectObject+sort` 1000, `renderObjects` 100 items,
  `renderBufferDirectFull` 1 draw).
- `render_cpu_frame_bench` (real EGL/llvmpipe, 300 meshes, Round 27 real-map
  reference; the old black-map values are superseded): 256x256 off `22809252`,
  256x256 on `22633316`, 640x360 off `71072807`, 640x360 on `70669021` (pixels_lit
  21 205 / 21 205 / 47 892 / 47 892; see Round 27 §1 for frame times and PPM MD5s).
- `render_cpu_bench` (64 boxes, real EGL): checksum `55224318`, `pixels_lit=8464/65536`
  (unchanged since Round 23).
- `webgpu_bench` values: table above (basic 2302142040, standard 2190910860, physical
  1461277740, physical-all 730560930, cached frame 1020).
- Loaders/exporters/geometry_utils/geometry/raycast post-Phase-A reference tables:
  see "Phase A f32 storage — bench checksum notes (w204-benchfix)" above.

### Files changed (w232-docsfix)

`bench/RESULTS.md` (this section + inline correction notes on the Round 21 history
table and Round 25 §5 table), `docs/PORT_DEBT.md`, `README.md`, `docs/COVERAGE.md`,
`docs/VERIFICATION.md`. No `src/`, `tests/` or `bench/*.blood` changes; no commit.

---

## Round 28 — WebGL DrawDescriptor cache, CPU texture drop, Phase C part 2 (`Mat3`/`Mat4` boxing + WGSL fast paths + TSL CSE), WebGPU cache/bundles, `--lto=thin` evaluation

Measured on macOS ARM64 (8 GB, Mesa 26.3.3 llvmpipe, LLVM 23.1.8, Blood 0.0.22).
All checksums across every benchmark remained **100% bit-for-bit identical** to the
`ec969ee` baseline and prior Rounds 25–27 reference values.

### Summary of changes
1. **Wave 1 (WebGL front-end & orchestration — Items 1, 5, 7)**:
   - `DrawDescriptor` cache in `WebGLRendererPipeline.blood` keyed by
     `(material_id, geometry_id, variantBits)` with full invalidation guards
     (material/geometry/params/lights versions, `WebGLPrograms.releaseVersion`,
     per-material `explicitVersion`, `clippingEpoch`, `wireframe`, `vertexColors`,
     `color.itemSize`, `toneMapped`/`toneMapping`, `outputColorSpace`, default RT vs
     renderTarget, `fog`, clipping plane counts, `tangent`, index presence/version/count)
     + `setProgramFast` + `bindingProgramVec` O(1) lookup.
   - Material-id draw variant in `renderObjects` (hoists `drawMaterial` once per
     material run instead of per-draw `copyMaterialInto`).
   - Numeric `geoIndexCache` (`getIndexFast`/`updateAndGetIndexFast`) in
     `WebGLAttributes.blood` (removes `geometryIndexKeyCached` string builds);
     `EnabledCapabilities` bitmask fast path in `WebGLState.blood`; cached numeric
     uniform slots in `WebGLUniforms.blood`; dirty-versioned `syncFromPipeline()` +
     zero-alloc `copyFrom` in `WebGLRenderer.blood`/`WebGLState`/`WebGLRenderLists`/
     `WebGLRenderStates`; `WebGLPipeline.placeholder()` replacing 15 full struct
     allocs; `renderBackgroundWithCamera`/`setupLightsView` taking views (eliminates
     per-frame 1,200-mesh `Scene` tree deep clone!); shadow-pass O(N) path index +
     in-place depth `MaterialParams` cache + `shadowMapUniformIds` dedupe; fixed
     `WebGLLights` `spotLightMatrix` truncation + zero-alloc stack-index `setupView`;
     fixed `WebGLGeometries` id-0 hashed key (`"h<hash>/"`) disposal; fixed
     `WebGLPrograms.releaseProgram` destroy-before-pop bug and `setProgram`/`getProgram`
     recompilation after release.
2. **Wave 2 (CPU texture drop — Item 6)**:
   - `WebGLTextures.isUploadedAtVersion(id, version)` + post-upload drop of CPU
     pixel `Vec<u8>`s from pipeline copies (`textureRefValues`, `matTexRefValues`,
     `materialParamsById`) in `replayTextureUnits` (skips `.Video`, preserves all
     dimensions/mip metadata, tracks `droppedCpuTextureBytes`, re-uploads cleanly on
     re-registration with bumped version).
3. **Wave 3 (Phase C part 2 + WGSL/Nodes — Items 3, 4, 5, 7)**:
   - Boxed `NodeValue.Mat3(std.Box<Matrix3>)` / `Mat4(std.Box<Matrix4>)` and boxed
     `NodeData.output_node: Option<std.Box<Node>>`; `Node.update_type` kept as `str`
     for 1:1 public API fidelity (static literals in `tsl_vec_type` instead).
   - `RenderObject` exact `u64` `% 4294967291u64` in `hashString64`/`hashArray64`
     (eliminated `fmod` hotspot).
   - `WGSLNodeGraph`: O(1) amortized `graphLine`/`graphStageCodes`, `recorded_type()`
     fast path, `allow_fast_key_cache` O(1) key hits, `node_has_setup` skip (~85% of
     nodes), direct `mut g.nodeBuilder`, iterative `graphCollectVaryingNodes` with
     depth cap 200 (AUDIT-61 P2-4), `.Property { varying: true }` vertex-write
     tracking (AUDIT-61 P2-5), context-scoped `expr_cache` + per-context usage
     counting (AUDIT-61 P2-3).
   - Node fidelity leftovers: `TextureNode` non-`vec4` `node_type` (`DepthFormat` ->
     `float`, `IntType` -> `ivec4`, `UnsignedIntType` -> `uvec4`), `NodeContext`
     `get_texture_level_node` + `force_uv_context`, `UVUtils.replaceDefaultUVNode`,
     `MaterialProps.gradientMap` + `materialReferenceWithProps`, `ToonLightingModel`
     `gradientMap` via `ContextNode(get_uv, get_texture_level(0.0))`, general TSL
     `NodeBuilder.optimize_tsl_cse` pass (exact structural keys, no reassociation).
4. **Wave 4 (WebGPU cached frame & render bundles + LTO — Items 2, 9)**:
   - Wired `Renderer._renderBundle` absent-hook fallbacks into
     `WebGPUBackend.{beginBundle, finishBundle, addBundleByContextId}` +
     `RendererPipeline.{registerBundleRef, projectBundles}` for end-to-end bundle
     recording and cached replay through `Renderer.render()`.
   - Eliminated per-frame allocations on the cached WebGPU path: `RenderContexts`
     default-canvas fast cache, `RenderLists.take`/`put_move` swap, `Lighting`
     `pop()` + in-place `setLights`, `backend_update_timestamp_uid` dead-string skip,
     `WebGPUBackend.{beginRenderView, finishRenderView, drawDrawable}` + zero-alloc
     single-canvas pass descriptor fast path + `resetWebGPUSets` capacity reuse.
   - Added opt-in `BENCH_LTO=off|thin|full` in `bench/run.sh` and `--lto off|thin|full`
     (`RENDER_ORBIT_LTO`) in `tools/render_vps.sh`.

### Before / After — WebGL CPU hot path (`THREE_GL_STUB=1`, `--release`)

| benchmark | Round 25 (`18a47c9`) | Session baseline (`ec969ee`) | **Round 28 (now)** | speedup vs base / R25 | allocs/op (base → now) | bytes/op (base → now) | checksum |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fullframe`: 5. full frame — shadows off (1200 meshes) | 2 420 µs (best) | 1 707.2 µs | **695.5 µs** (best 669.5 µs; 646.8 µs scratch) | **2.45× / 3.48×** | 332 → **133** (R25: 962) | 969 KB → **91.3 KB** (−90.6%; R25: 1.03 MB) | `1671.870` (unchanged) |
| `fullframe`: 6. full frame — shadows on (1200 + 400 casters) | 4 835 µs (best) | 2 295.3 µs | **808.7 µs** (best 805.8 µs; 796.0 µs scratch) | **2.84× / 5.98×** | 437 → **164** (R25: 1 798) | 1 050 KB → **146.5 KB** (−86.0%; R25: 1.16 MB) | `1852.350` (unchanged) |
| `render_bench`: `renderObjects` (100 items) | 55.5 µs | 81.8 µs | **48.4 µs** (best 45.2 µs; 36.6 µs scratch) | **1.69× / 1.15×** | 51.0 → 51.2 | 64.4 KB → 64.5 KB | `600.000` (unchanged) |
| `render_bench`: `renderBufferDirectFull` (1 draw) | 656 ns | 743.5 ns | **445.4 ns** (best 413.0 ns; 369.3 ns scratch) | **1.67× / 1.47×** | 1.132 → 1.146 | 3 087 B → 3 093 B | `100.000` (unchanged) |
| `cpuframe` STUB 256×256 off / on (300 meshes) | 0.55 / 0.80 ms | 0.54 / 0.76 ms | **0.210 / 0.274 ms** (best 0.195 / 0.253 ms) | **2.57× / 2.77×** | — | — | stub front-end |
| `cpuframe` STUB 640×360 off / on (300 meshes) | 0.66 / 1.01 ms | 0.54 / 0.76 ms | **0.202 / 0.258 ms** (best 0.200 / 0.256 ms) | **3.27× / 3.91× vs R25** | — | — | stub front-end |

### Before / After — Real EGL / llvmpipe (`LP_NUM_THREADS=8`, `--release`)

| config (300 meshes, real Mesa 26.3.3 llvmpipe) | R25/R27 `frame_total_ms` | **Round 28 `frame_total_ms`** | `steady_best_ms` | stub front-end share | checksum |
|---|---:|---:|---:|---:|---:|
| `cpuframe` 256×256 shadows off | 4.97 ms | **3.405 ms** | 1.819 ms | 0.210 ms (**6.2%**; raster 93.8%) | `22809252` (unchanged) |
| `cpuframe` 256×256 shadows on | 7.21 ms | **4.402 ms** | 2.405 ms | 0.274 ms (**6.2%**; raster 93.8%) | `22633316` (unchanged) |
| `cpuframe` 640×360 shadows off | 6.27 ms | **3.655 ms** (`--lto=thin`: **3.549 ms**) | 1.466 ms | 0.202 ms (**5.5%**; raster 94.5%) | `71072807` (unchanged) |
| `cpuframe` 640×360 shadows on | 9.37 ms | **5.042 ms** (`--lto=thin`: **4.866 ms**) | 2.412 ms | 0.258 ms (**5.1%**; raster 94.9%) | `70669021` (unchanged) |
| `raster_bench` base 640×360 off / on | — | **3.378 / 5.165 ms** (min 3.114 / 4.800 ms) | — | — | `71072807` / `70669021` |

*Item 8 (Threading) validation*: With front-end now down to **0.20–0.27 ms** (**5.1–6.2%**
of a real 300-mesh llvmpipe frame; raster 93.8–94.9%), threading the WebGL front-end has a
< 6% ceiling and is confirmed not worthwhile; process-level frame sharding
(`tools/render_vps.sh`) + `LP_NUM_THREADS` remains the optimal scaling path.

### Before / After — `webgpu_bench` (`--release` and `BENCH_LTO=thin`)

| benchmark | `ec969ee` baseline (`--release`) | **Round 28 `--release`** | **Round 28 `--lto=thin`** | speedup (base → R28 / thin) | allocs/op (base → now) | bytes/op (base → now) | checksum |
|---|---:|---:|---:|---:|---:|---:|---:|
| `WGSLNodeGraph` basic textured | 228.5 µs | **83.3 µs** (best 65.2 µs) | **73.0 µs** | **2.74× / 3.13×** | 784 → **627** (−20%) | 313.3 KB → **192.3 KB** (−38.6%) | `2302142040` |
| `WGSLNodeGraph` standard 2 lights + DFG | 25.59 ms | **12.77 ms** (best 12.40 ms) | **11.55 ms** | **2.00× / 2.22×** | 124 275 → 127 011 | 63.2 MB → **46.1 MB** (−27.0%) | `2190910860` |
| `WGSLNodeGraph` physical (aniso, 2 lights) | 31.24 ms | **14.65 ms** (best 14.41 ms) | **12.52 ms** | **2.13× / 2.50×** | 139 661 → 140 754 | 69.1 MB → **51.9 MB** (−24.9%) | `1461277740` |
| `WGSLNodeGraph` physical all | 65.62 ms | **30.65 ms** (best 30.02 ms) | **27.39 ms** | **2.14× / 2.40×** | 284 530 → **278 348** | 154.5 MB → **102.3 MB** (−33.8%) | `730560930` |
| `WebGPUFrame buildTSLMaterialGraph` | 172.8 µs | **67.6 µs** | **62.5 µs** | **2.56× / 2.76×** | 905 → **748** | 335.3 KB → **215.0 KB** | `2302144080` |
| `WebGPUFrame buildTSLStandardMaterialGraph` | 259.4 µs | **104.8 µs** | **95.7 µs** | **2.47× / 2.71×** | 1 261 → **1 018** | 419.7 KB → **297.2 KB** | `17823901515` |
| `WebGPUFrame bind groups` | 485 ns | **427 ns** | **295 ns** | **1.14× / 1.64×** | 4.02 → 4.02 | 2 014 B → 2 014 B | `9792000` |
| `WebGPUFrame addWebGPUSceneObject` | 192.4 µs | **94.8 µs** | **87.0 µs** | **2.03× / 2.21×** | 1 259 → **1 107** | 429.5 KB → **309.7 KB** | `227250288` |
| **`WebGPUFrame render (cached)`** | **3 420 ns** (w232: 2 403 ns) | **1 251 ns** (best 1 236 ns) | **1 120 ns** | **2.73× / 3.05×** | **27.7 → 5.78** (−79.1%) | **3 361 B → 1 659 B** (−50.6%) | **`1020`** |
| `WebGPUBackend.createRenderPipelineForObject` | 523 ns | **412 ns** | **306 ns** | **1.27× / 1.71×** | 9.00 → 9.00 | 1 529 B → 1 529 B | unchanged |

### `--lto=thin` evaluation (Item 9)
- `blood run` does not accept `--lto`; only `blood build --release --lto=thin` does.
- On `bench_webgpu`, `--lto=thin` delivers a consistent **−7% to −30%** speedup across
  every row (`physical all` 30.65 → 27.39 ms, `cached frame` 1.25 → 1.12 µs, `bind groups`
  427 → 295 ns). On real EGL `cpuframe`, `--lto=thin` gives −3% to −9% (3.655 → 3.549 ms
  off, 5.042 → 4.866 ms on).
- On stub `bench_render`, ThinLTO was mixed/negative on Apple Silicon (e.g.
  `renderBufferDirectFull` 369 → 655 ns due to cross-module over-inlining / core
  scheduling). Therefore `--lto=thin` is exposed as **opt-in** (`BENCH_LTO=thin` in
  `bench/run.sh`, `--lto thin` / `RENDER_ORBIT_LTO=thin` in `tools/render_vps.sh`) rather
  than forced globally.

### Spot-check checksums (all unchanged)
- `loaders_bench`: `OBJLoader.parse` `70609704.072` (336.8 µs, 902.4 KB)
- `exporters_bench`: `GLTFExporter JSON` `4646258.100`, `GLB` `3770970.600`
- `geometry_bench`: `BoxGeometry(1,1,1,1,1,1)` `24990000.000`
