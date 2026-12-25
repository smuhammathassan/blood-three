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
