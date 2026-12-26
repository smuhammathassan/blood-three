# Port debt — JS/1:1 representation costs and the plan to remove them

The 1:1 port keeps the public three.js API and observable behaviour. Some of the
remaining cost is not rendering work but **JS-shaped internal representation**
carried over from three.js (reference graphs, f64 numbers, string-keyed maps,
tagged unions with inlined variants, closures, dynamic bags). This file tracks
that debt and the phases that remove it **behind the same API**.

Measured baseline (native CPU, GL stubbed): `renderObjects 100` = 55.5 µs /
74 allocs / 66 KB (steady state 24 allocs / 1.7 KB per call), per draw
`renderBufferDirectFull` = 656 ns (0 steady allocs), `projectObject+sort 1000`
= 94 µs, WGSL standard graph = 39.1 ms / 203 k allocs / 202 MB, cached WebGPU
frame = 27.7 allocs / 4.2 KB / ~2.6 µs. Full-frame real rasterization is not
measurable yet (GL is a recording stub). *(Updated 2026-12-26: a native EGL/llvmpipe
backend now exists and real CPU frames are measured — 300 meshes at 640x360 ~5–7 ms
off / ~7–10 ms on, raster ~89 % of the frame, RSS ~200–240 MB; see Phases B/E and
`bench/RESULTS.md` Rounds 23–27. The numbers in this opening paragraph are the
original baseline at the start of the effort.)*

## Phase A — f32 attribute storage (matches three.js typed arrays)
- `BufferAttribute.array` currently stores floats as `AttributeArray.F64(Vec<f64>)`;
  three.js geometry uses `Float32Array`. Every upload/hash converts f64→f32.
- Add `F32(Vec<f32>)` as the default for geometry generators (position, normal,
  uv, color, ...), keep F64 for explicit double attributes. `getX/getY/...`
  return f64 converted from f32; upload path emits f32 directly (no per-element
  conversion); `attributeFingerprint` hashes native f32 bits.
- Expected: ~2× less geometry memory, 2× SIMD lanes, no conversion on upload.
- Tests derived from three.js must assert f32-rounded values where three.js
  stores Float32Array; no weakening elsewhere.
- **Status (w189): storage + readers + generators landed.**
  - `AttributeArray.F32(Vec<f32>)` added; `AttributeArray` helpers (`len`, `get_f64`,
    `set_f64`, `kind`), `BufferAttribute.from_f64` and `Float32BufferAttribute.new` /
    `.new_default` / `.new_count` build native f32 attributes (values rounded to f32).
    `F64(Vec<f64>)` kept for explicit double attributes; all F64 paths unchanged.
  - `applyMatrix4` / `applyNormalMatrix` / `transformDirection` gained native F32 fast
    paths (math in f64, store rounded to f32, like three.js JS numbers ↔ Float32Array).
  - Upload/hash hot paths read native f32 bytes with no per-element conversion:
    `WebGLAttributes` (`attributeFingerprint`, `attributeArrayBytes`, bytes/GL type),
    `WebGLAttributeUtils` (`subArrayBytes`, `attributeBytes`, bytes/GL type),
    `WebGPUFrame.attributeFloatBytes`. Fingerprints of an F32 attribute and an F64
    attribute holding the same f32-rounded values are identical (F64 hashes the
    narrowed f32 bits, as before).
  - `BufferGeometry`: bounding box/sphere, `computeVertexNormals` (indexed/non-indexed
    accumulation rounds each write to f32 like three.js Float32Array), in-place
    `normalizeNormals`, `toNonIndexed`, `setFromPoints` (new position is F32),
    new `normal`/`tangent` attributes are F32, fast paths handle F32.
  - Generators: all `src/geometries/*.blood` (Box, Capsule, Circle, Cylinder, Edges,
    Extrude, Lathe, Plane, Polyhedron, Ring, Shape, Sphere, Torus, TorusKnot, Tube,
    Wireframe) store position/normal/uv as F32; index arrays stay U16/U32.
  - Objects/renderer helpers: `InstancedMesh` instanceMatrix/instanceColor, `Sprite`
    geometry, `Line`/`LineSegments` lineDistance, `BatchedMesh` zero arrays keep the
    source array kind (F32), `QuadMesh` quad geometry, `StorageBufferAttribute` /
    `StorageInstancedBufferAttribute` default float allocations are F32, `RenderObject`
    array kind name, `GLSLNodeBuilder.getTypeFromAttribute`, `Mesh.raycast` F32 fast
    path (narrows to f64 once per raycast).
  - Examples updated for the new variant (no behaviour change on F64 inputs):
    `BufferGeometryUtils` (F32 tag 0, F64 tag 7, F32 alloc/copy fast path),
    `GLTFExporter` (F32 component type + typed fast path), `ExportCommon.attr_is_float`,
    `SceneOptimizer.attributeToHash`, `EdgeSplitModifier` grow, `SimplifyModifier` alloc.
  - Memory: float attribute arrays are now `4 B/elem` instead of `8 B/elem` (e.g.
    BoxGeometry 1×1×1: 72 floats = 288 B instead of 576 B; SphereGeometry 32×16:
    17 450 floats = 69.8 KB instead of 139.6 KB). Bench checksums unchanged.
  - Remaining: `src/helpers/*` still build position/color attributes as F64 (converting
    them makes 6 helper tests fail on exact f64 equality: AxesHelper_tests:20,
    CameraHelper_tests:44/64/89, GridHelper_tests:27, PolarGridHelper_tests:29 — these
    need f32-rounded expectations first). `InterleavedBuffer.array` is still `Vec<f64>`.
    Two geometry tests assert f64-exact values that differ by f32 rounding and are left
    unchanged for the independent test agent: `ExtrudeGeometry_tests.blood:68`
    (`|z + 0.2|` = 2.98e-9 vs 1e-9 tol for z = depth+bevelThickness = 1.2) and
    `LatheGeometry_tests.blood:56` (normal −0.7071067811865476 vs f32
    −0.70710677, tol 1e-9).
  - **Status (w199): helpers + InterleavedBuffer + unwrapUVs landed.**
    - `src/helpers/*` (Arrow, Axes, Box3, Box, Camera, DirectionalLight, Grid,
      HemisphereLight, Plane, PolarGrid, Skeleton, SpotLight) build position/color with
      `Float32BufferAttribute.new_default` (f64 accumulation, one f32 rounding at
      construction, like three.js). PointLightHelper builds its light mesh from
      `SphereGeometry(sphereSize, 4, 2)` (three.js 0.188), which is F32.
    - `InterleavedBuffer.array` is `Vec<f32>` (Float32Array): `new(Vec<f64>, stride)`
      rounds to f32, `new_f32(Vec<f32>, stride)` is conversion-free; `set`/`fromArray`
      narrow, `toArray` widens, `arrayBytes()` emits native LE f32 bytes for
      `WebGLAttributes.updateInterleaved`. `InterleavedBufferAttribute` getters widen
      f32→f64, setters narrow, `array()` returns `[f32]`. `InstancedInterleavedBuffer`
      gained `new_f32`/`new_f32_default`.
    - `BufferGeometryUtils.interleaveAttributes` builds an f32 buffer and
      `deinterleaveAttribute` returns an F32 attribute (three.js Float32Array);
      `LineSegmentsGeometry`/`LineSegments2` store instance buffers as f32
      (`lines_to_f32`); `BufferGeometryLoader` reads interleaved f32.
    - `unwrapUVs`: the new output attribute is `Float32BufferAttribute`; remapped
      attributes keep their source kind with an F32 fast path.
    - Tests needing f32-rounded expectations (not edited): helpers 6
      (AxesHelper:20, CameraHelper:44/64/89, GridHelper:27, PolarGridHelper:29) and
      `BufferGeometryUtils_tests` interleave/deinterleave exact-0.1/0.2/0.4 f64 asserts
      (lines 80, 87, 382, 383). All other suites pass (core 118, geometries 90,
      objects 103, webgl 244, common 170, webgpu 242, utils 101/103, lines 36,
      exporters 56, modifiers 22).
  - **Status (w204-benchfix, 2026-12-26): Phase A f32 storage DONE — final.**
    - Core attributes, readers/writers, all 16 geometry generators, objects
      (InstancedMesh, Sprite, Line/LineSegments, BatchedMesh, QuadMesh,
      Storage*BufferAttribute), renderer upload/hash (WebGLAttributes,
      WebGLAttributeUtils, WebGPUFrame.attributeFloatBytes — native f32 bytes, no
      per-element conversion), `BufferGeometry` (bounds/normals/toNonIndexed/
      setFromPoints), helpers (`src/helpers/*`), `InterleavedBuffer` (+
      InstancedInterleavedBuffer, LineSegments2), `unwrapUVs` /
      `BufferGeometryUtils` interleave/deinterleave, loaders (OBJ, PLY, STL, VTK,
      GLTF, Collada, LDraw, FBX, 3MF, etc. emit F32 float attributes) and
      `GaussianSplatUtils` (`createGaussianSplatGeometry` F32) are all on F32
      storage. Index arrays stay U16/U32.
    - Bench side: `bench/loaders_bench.blood` `bench_obj_parse` gained `.F32` arms
      (widen to f64) so the OBJ checksum depends on geometry values again
      (`70609704.072`; it had collapsed to `2040.000` once loaders emitted F32).
      Other loader rows checksum counts only and are unaffected. New post-Phase-A
      checksums for geometry_utils_bench / exporters_bench / loaders_bench /
      geometry_bench / raycast_bench / render_bench and the memory numbers are in
      `bench/RESULTS.md` "Phase A f32 storage — bench checksum notes". The earlier
      line above "Bench checksums unchanged" (w189) is superseded: float-valued
      checksums now differ in the last digits from f32 rounding; integer/count rows
      are unchanged.
    - Memory: float attributes 8 → 4 B/elem (BoxGeometry 1×1×1 288 B vs 576 B;
      SphereGeometry 32×16 69.8 KB vs 139.6 KB); loaders_bench OBJ bytes/op
      967,150 → 902,374 (-6.7%).
    - Remaining gaps (intentional / documented, not regressions):
      1. `PLYLoader`: `double`/`float64` input stays `F64` (matches three.js
         Float64Array for double properties).
      2. `DRACOLoader`: normalized integer attribute types (non-Float32 DRACO
         types) still use `F64` storage; Float32 attributes are native F32.
      3. `USDComposer`: `skinIndex` is built as `F64` (integer joint indices;
         three.js uses Uint16/Float32 depending on path) — left as F64.
      4. Empty placeholder attributes created with `.F64(Vec.new<f64>())` in bench
         fallbacks (`?? BufferAttribute.new_default(...)`) are placeholders only
         (count 0) and never read.
      5. Tests still asserting f64-exact values on f32 storage (owned by test
         agent, not weakened here): helpers 6 (AxesHelper:20, CameraHelper:44/64/89,
         GridHelper:27, PolarGridHelper:29), `BufferGeometryUtils_tests` lines
         80/87/382/383, `ExtrudeGeometry_tests.blood:68`,
         `LatheGeometry_tests.blood:56`.
  - **Status (w211-f32gaps, 2026-12-26): AUDIT-53/54 P2 type-kind fidelity fixes.**
    - `BufferGeometryUtils.bgu_tag_compat` no longer collapses `.F32` into `.F64`:
      typed-array constructors are compared like three.js (`Float32Array` vs
      `Float64Array` are different). `mergeAttributes`, `mergeGeometries` (+ morph
      targets) and `interleaveAttributes` now return `None` on mixed F32/F64 (three.js
      `null`, "Attributes must have the same type"); F32+F32 -> F32, F64+F64 -> F64
      (PLY `double` preserved), non-float mismatches still rejected.
      `InterleavedBuffer.array` is still `Vec<f32>`: same-kind non-float interleave
      (e.g. U16+U16) builds an f32 interleaved buffer (three.js keeps Uint16Array), and
      F64+F64 interleave rounds to f32 storage — documented gap.
    - `BufferGeometryLoader`: JSON typed-array kinds now match three.js
      `getTypedArray` (`Float32Array` -> `.F32` rounded, `Float64Array` -> `.F64`, other
      integer kinds unchanged). Interleaved morph de-interleave emits `.F32` (f32
      storage round-trip exact; three.js keeps the InterleavedBufferAttribute view).
      Non-float interleaved kinds (`Uint16Array`, ...) still widen to f32
      `InterleavedBuffer` storage (documented deviation).
    - `unwrapUVs.uw_remapAttribute`: preserves the source attribute kind for ALL kinds
      (was F64 for non-float), copies `usage`, `name`, `gpuType` (three.js
      `remapAttribute`), and `rebuildGeometry` now remaps `morphAttributes` through the
      new vertex list like three.js (was copied unremapped). Interleaved attributes are
      not supported (Blood `attributes` holds plain `BufferAttribute`).
    - `GLTFExporter`: `gltf_attr_subtract` (non-relative morph deltas) now keeps the
      source typed-array kind and `normalized` flag like three.js `attribute.clone()` +
      `setX/Y/Z/W` (was always F64/false); `EXT_mesh_gpu_instancing` translation/
      rotation/scale/color attributes are F32 (`Float32BufferAttribute`) like three.js
      `new Float32Array(...)` (accessor min/max now computed on f32-rounded values;
      serialized bytes unchanged). Bench checksums unchanged (exporters/loaders/
      geometry_utils all match the w204 reference table).
    - Tests: w198's 4 "mixes F32/F64 succeeds" tests now fail and need updating to
      expect `None`/`null` for a genuine Float64Array: `BufferGeometryUtils_tests.blood`
      lines 283 (`mergeAttributes: mixes native F32 and F64 float arrays`), 335
      (`mergeGeometries: F32 BoxGeometry + F64 loader-style geometry`), 368
      (`mergeGeometries: mixed F32/F64 morph targets`), 379
      (`interleaveAttributes: mixes native F32 and F64 float arrays`). Same-kind
      F32/F32 and F64/F64 assertions in those tests stay valid.
  - **Status (w210-a54fix, 2026-12-26): AUDIT-54 P2/P3 follow-ups (Phase A remainder).**
    - `LineSegmentsGeometry.new`: template `position` / `uv` attributes are now
      `Float32BufferAttribute` (F32, `from_f64`) like three.js (they were F64;
      values are small integers so numerics are unchanged, 4 B/elem instead of 8).
      `lsg_mirror` packed mirrors of the interleaved instance attributes
      (`instanceStart/End`, `instanceColorStart/End`, `instanceDistanceStart/End`)
      are now F32 `BufferAttribute.from_f64` (the f32 interleaved buffer widens
      exactly in `deinterleave` and rounds back to the same f32). Instance buffers
      were already f32 (`lines_to_f32` / `InstancedInterleavedBuffer.new_f32`).
    - `Line.computeLineDistances` / `LineSegments.computeLineDistances` were
      already aligned with three.js: accumulation in f64 JS-number style, one f32
      rounding when the `lineDistance` attribute is built (`from_f64` → `.F32`);
      verified against the three.js r189dev sources (`Line.js:141-172`,
      `LineSegments.js:39-70`). No change needed.
    - `lines_compute_line_distances` (`LineSegments2.blood`, shared by
      LineSegments2 / Line2 / Wireframe): each stored distance is now f32-rounded
      before being used as the base of the next segment, matching three.js's
      `new Float32Array(2 * count)` store (`lineDistances[j+1] = lineDistances[j]
      + dist` with f32 rounding on store). Integer-length tests unchanged; long
      polylines now match three.js bit-for-bit in the last f32 bit.
    - `bench/render_cpu_frame_bench.blood`: PPMs go to `BENCH_CPUFRAME_DIR`, default
      `${TMPDIR:-/tmp}/blood_bench_render_cpu_frame` (created if missing, printed
      as `ppm_dir:`; `.` = cwd). `bench/run.sh cpuframe` defaults
      `BENCH_CPUFRAME_DIR=${TMPDIR:-/tmp}/blood_bench_render_cpu_frame`, clears old
      `three_cpuframe_*.ppm` there and prints the directory, so no run pollutes the
      repo checkout. `docs/VPS.md` updated.
    - Remaining gaps (documented, intentionally NOT in this change):
      1. `bgu_tag_compat` (`BufferGeometryUtils.blood:51-53`) still collapses
         `.F64` → F32 class, so `interleaveAttributes` / `mergeGeometries` accept
         mixed F32+F64 float inputs where three.js returns `null`/throws on a
         constructor mismatch; integer arrays interleaved become F32 (three.js
         keeps e.g. Uint16Array). A w202 test ("mixes native F32 and F64 float
         arrays") cements the mixing behaviour. Handled separately.
      2. `BufferGeometryLoader`: non-float TypedArray interleaved kinds collapse to
         F32 storage; `bgl_deinterleave` emits `.F64` for morph attributes.
      3. `unwrapUVs.uw_remapAttribute`: non-float kinds become F64; `usage`/`gpuType`
         not copied; `morphAttributes` not remapped.
      4. `docs/VPS.md` P3 residuals: stub + empty frame range exits 0 in
         `render_orbit_bench` (prints `error: empty frame range`); implicit
         EGL→stub fallback still ends `rc=2` in `render_vps.sh`; `--encode` log
         line prints the plain glob command while the executed ffmpeg uses the
         staged symlink dir (cosmetic).
      5. PLY `double` stays F64; DRACO non-float types F64; USDComposer skinIndex
         F64 (see the Phase A gap list above).

- **Status (final, 2026-12-26, as of HEAD `18a47c9` (status unchanged since `545372a`)): Phase A DONE.**
  - F32 attribute storage everywhere: core attributes/readers, all 16 geometry
    generators, `src/helpers/*`, `InterleavedBuffer` (+ `InstancedInterleavedBuffer`,
    `LineSegments2`), `unwrapUVs`, `BufferGeometryUtils` interleave/deinterleave,
    loaders (OBJ, PLY, STL, VTK, GLTF, Collada, LDraw, FBX, 3MF, …), addon geometries,
    `GaussianSplatUtils`; upload/hash paths emit native f32 bytes with no per-element
    conversion.
  - `bgu_tag_compat` strict constructors (w211): mixed F32/F64 returns `None`/`null`
    like three.js (`Float32Array` vs `Float64Array` are different types); F32+F32 →
    F32, F64+F64 → F64; `GLTFExporter` morph deltas / `EXT_mesh_gpu_instancing` keep
    typed-array kinds; `BufferGeometryLoader` JSON typed-array kinds match three.js.
  - Remaining documented gaps (intentional): `PLYLoader` `double` stays F64;
    `DRACOLoader` normalized-int (non-Float32) types stay F64; `USDComposer`
    `skinIndex` is F64; `computeMorphedAttributes` (BufferGeometryUtils) stays F64;
    non-float `InterleavedBuffer` kinds widen to f32 storage; empty placeholder
    attributes in bench fallbacks are F64 count-0.
  - Contract tests added (independent): `src/geometries/GeometryF32Contract_tests.blood`
    (6), `src/helpers/HelperF32Contract_tests.blood` (7),
    `src/examples/jsm/geometries/AddonGeometryF32Contract_tests.blood` (3).

## Phase B — real headless GL backend (`gl_egl.c`)
- `src/renderers/gl/gl_stub.c` only records calls. Add an EGL surfaceless +
  Mesa llvmpipe backend (dlopen `libEGL.so.1`/`libGL.so.1`, FBO render,
  `glReadPixels`, PNG/raw output, env fallback to the recording stub when EGL
  is absent so macOS tests keep working).
- Enables measuring real CPU rasterization on a PC / Contabo VPS and the
  llvmpipe tuning work (`LP_NUM_THREADS`, shader warm cache, frame sharding).
- **Status:** implemented in `src/renderers/gl/gl_backend.c` (dlopen EGL
  surfaceless + GLES3/GL3.3, stub fallback, `GlEgl` helpers, `bench_render_cpu`);
  see `docs/renderer-webgl.md` "Phase B — native headless GL backend".
  **Verified end-to-end on macOS with Homebrew Mesa 26.3.3** (llvmpipe, GLES 3.2,
  LLVM 23.1.8): 64 boxes → 256×256 RT, frame1 8.6–11.1 ms, steady ~0.6 ms,
  readback ~0.45 ms, 8464 lit pixels, checksum 55224318, PPM 196 623 B, bench
  RSS ~109 MB, LP_NUM_THREADS 1/4/8 identical output. Fixed DSA `glCreate*` →
  `glGen*`/`glDelete*` (GLES3 lacks DSA). GlEgl_tests 6/6 (real FBO clear +
  readback), webgl 244/244, WebGLRenderer 16/16, FramePath 5/5, QuadPass 24/24;
  stub fallback re-verified. Remaining: Linux VPS run + desktop GL 3.3 fallback
  pass not exercised; frame sharding still open.
  **Round 23 (w196-cpuframe): real full-frame characterization on EGL/llvmpipe**
  (`bench/render_cpu_frame_bench.blood`, 300 meshes / 4 material families / 5
  lights / 2 DataTextures, 256x256 + 640x360, shadows off/on; see RESULTS.md
  Round 23): frame_total 5.17 / 11.28 / 6.27 / 14.04 ms, RSS 197 MB, checksums
  and PPMs deterministic across LP_NUM_THREADS 1/2/4/8. Front-end (stub) is
  1.06–4.76 ms/frame (20–39 %); llvmpipe raster + driver is 4.1–9.3 ms (61–80 %).
  Threads 1→8: ~1.5–2x (2–4 workers capture most of it). Shader warm cache:
  Mesa's default disk cache cuts first-frame JIT from ~0.6–0.95 s to 40–90 ms
  (10–15x); cache dir 2.3 MB. `blood profile` on real EGL shows 84 % worker
  cvwait + 12 % unsymbolized Mesa/LLVM; stub front-end profile: 
  `uploadLightUniforms` 65 % incl., `_tlv_get_addr` 15.6 %, memmove 9.8 %,
  `findObjectById` copies. Remaining: Linux VPS run, desktop GL 3.3 fallback,
  frame sharding; bench authors must keep `r.pipeline` inside the renderer for
  `setRenderTarget`/`render` on the real backend.
  **Round 24 (w201-vps) / post-Phase-A check (w204-benchfix):** frame sharding on
  this backend is done via `bench/render_orbit_bench.blood` + `tools/render_vps.sh`
  and the Ubuntu runbook `docs/VPS.md` (see RESULTS.md Round 24; shards byte-identical
  to sequential). `GlEgl_tests` 6/6 (real EGL) and `bench_render_cpu.main`
  (checksum 55224318, 8464/65536 lit) / `bench_render_orbit.main` (4 frames 320x180)
  re-verified after Phase A. Still open: actual Linux VPS run + desktop GL 3.3
  fallback pass.
  **Round 25 (w214-rebench): re-measured after perf 23B (bbfdf13) on Mesa 26.3.3
  llvmpipe** (see RESULTS.md Round 25): 300-mesh frame_total 256x256 4.97/7.21 ms
  (off/on), 640x360 6.27/9.37 ms (was 5.17/11.28 and 6.27/14.04); stub front-end
  0.55/0.80/0.66/1.01 ms (was 1.06/4.35/1.39/4.76) = **11 % of the frame**, raster
  89 %; T1→T8 1.8–2.2x; RSS 238 MB. Orbit 24 frames 640x360 shadows on 408–459 ms
  (was 450–588), stub 1.17 ms/frame (was 5.18), PPM MD5s identical to Round 24
  (combined checksums changed only by Phase A F32 accumulation). WGSL checksums
  re-recorded: basic 2302142040, standard 2193663210, physical 1462359560,
  physical-all 730786740 (w194; superseded after w209/w227 by the final values in
  Phase C below: basic 2302142040, standard 2190910860, physical 1461277740,
  physical-all 730560930).
  GlEgl_tests + GlEglBackend_tests 23/23 real EGL; bench_render_cpu checksum
  55224318 / 8464 lit. Still open: Linux VPS run, desktop GL 3.3 fallback.

- **Status (final, 2026-12-26, as of HEAD `18a47c9` (status unchanged since `545372a`)): Phase B DONE.**
  - Native headless GL backend in `src/renderers/gl/` (`gl_backend.c` +
    `gl_egl_*.c/.inc/.h`, generated by `tools/gen_gl_egl_backend.py`): dlopen EGL
    surfaceless + GLES3/GL3.3, FBO render, `glReadPixels`, stub fallback when EGL is
    absent; `GlEgl` helpers. Verified end-to-end on macOS with Homebrew Mesa 26.3.3
    (llvmpipe, GLES 3.2, LLVM 23.1.8).
  - GLES3 fixes: DSA `glCreate*` → `glGen*`/`glDelete*`, GLES3 wrapper layer.
  - Tests: `GlEgl_tests` 6/6 and `GlEglBackend_tests` 17/17 (real EGL) — 23/23.
  - Measurements: Round 23 (first real full-frame characterization), Round 24 (VPS
    orbit/sharding), Round 25 (re-measure after 23B), Round 26 (llvmpipe raster
    levers), Round 27 (real-map re-measure after `Texture.duplicate()`) — all in
    `bench/RESULTS.md`.
  - VPS runner: `tools/render_vps.sh` + Ubuntu runbook `docs/VPS.md`.
  - Still untested: an actual Linux VPS run, and the desktop GL 3.3 fallback path
    (only the GLES3/llvmpipe path has been exercised).

## Phase C — handles/ids + boxed NodeKind (remove value-copy storms)
- `Node` is a ~768 B value struct with a giant inlined `NodeKind`; graph
  construction is dominated by Node/NodeKind copies (203 k allocs / 202 MB per
  standard graph).
- Box large `NodeKind`/`NodeValue` variants and/or store nodes in arenas
  addressed by ids; registries keep ids instead of copies; `copyMaterial` per
  item replaced by an internal material-id draw path.
- Expected: several × on graph build, large memory drop.
- **Status (2026-12-26, as of HEAD `18a47c9` (status unchanged since `545372a`)): Phase C IN PROGRESS.**
  - Landed (w209): `Node` boxed 768 → 360 B, `NodeKind` 488 → 80 B (large variants
    boxed); WGSL standard graph bytes 116.7 → 63.2 MB, physical 147.8 → 69.1 MB,
    physical-all 302.3 → 154.5 MB (allocs 134 348 → 124 275, 149 781 → 139 661,
    341 923 → 284 530); basic bytes 377 248 → 313 272.
  - Landed (w227-varid): per-construction `std.sync.next_unique_id()` token in
    `NodeKind.Var` for unnamed `VarNode` identity (audit-56 P1) — `var_ids` keyed by
    token, structural hash removed; checksums standard 2190910860, physical 1461277740,
    physical-all 730560930, basic 2302142040 / cached frame 1020 unchanged; CSE hoist
    disappearance + id shift, semantics verified equivalent.
  - Landed (w231-matcapuv / w237-wgsluv): `NodeContext.get_uv_node` + `with_get_uv`,
    `MeshMatcapNodeMaterial.setup_variants` wraps `materialReference('matcap','texture')`
    in a `ContextNode` with `get_uv_node = matcapUV(...)` like three.js; `TextureNode`
    fallback order is explicit `uvNode` > `context.get_uv_node` > `uv(channel)`; WGSL
    `graphBuildTexture` / usage+key traversal consult `context.get_uv_node` (see
    "Audit-57/58 follow-ups, matcap/context path, renderer fixes" below).
  - **Status (Round 28, 2026-12-26): Phase C DONE (part 2 landed).**
    - Boxed `NodeValue.Mat3(std.Box<Matrix3>)` and `NodeValue.Mat4(std.Box<Matrix4>)`
      (`NodeUtils.blood`, `NodeValue.mat3`/`mat4` helpers) plus boxed
      `NodeData.output_node: Option<std.Box<Node>>` (`NodeBuilder.blood`);
      WGSL bytes dropped another 25–39%: basic 313 → **192 KB**, standard
      63.2 → **46.1 MB**, physical 69.1 → **51.9 MB**, physical-all
      154.5 → **102.3 MB**; times dropped >2× (basic 228 → **83 µs**, standard
      25.6 → **12.8 ms**, physical 31.2 → **14.7 ms**, physical-all
      65.6 → **30.7 ms**; 73 µs / 11.6 ms / 12.5 ms / 27.4 ms with `--lto=thin`),
      all WGSL checksums unchanged.
    - `Node.update_type` / `update_before_type` / `update_after_type` remain `str`
      (verified public API constraint: `NodeUpdateType.*` constants and multiple test
      suites assert string values directly); hot-path string allocations in
      `tsl_vec_type` / `tsl_vec_from_mat` replaced with static literals instead.
    - General TSL CSE pass added: `NodeBuilder.optimize_tsl_cse(root)` (exact
      structural keys, no reassociation, respects `Loop`/`Context`/`Assign`/`Var`
      boundaries).
    - AUDIT-61 P2-3/4/5 closed: context-scoped `expr_cache` + per-context
      `graphCountUsage` (restores intra-context CSE without cross-context collisions
      or duplicate `let` bindings), iterative `graphCollectVaryingNodes` with depth
      cap 200 (eliminates stack overflow on deep id-0 trees), and `.Property { varying: true }`
      vertex write tracking.
    - Node fidelity leftovers closed: `TextureNode` non-`vec4` `node_type`
      (`DepthFormat` → `float`, `IntType` → `ivec4`, `UnsignedIntType` → `uvec4`),
      `NodeContext.get_texture_level_node` / `force_uv_context`,
      `UVUtils.replaceDefaultUVNode`, `MaterialProps.gradientMap` +
      `materialReferenceWithProps`, and `ToonLightingModel.getGradientIrradiance`
      using `ContextNode(get_uv, get_texture_level(0.0))` matching three.js.

## Phase D — numeric keys/enums on hot paths
- `WebGLBindingStates.states: Map<str, BindingState>` (key built by string
  interpolation on geometry switch, BindingState clone = 24 allocs/call):
  numeric-indexed state store, string map kept only for API compatibility.
- `attributeFingerprint`: version-keyed memo instead of hashing every
  attribute byte per draw.
- Uniform upload: numeric uniform ids / cached name→node resolution instead of
  string map lookups per uniform per draw.
- Draw descriptor cache keyed by `(material_id, program_index, geometry_id)`;
  `PropsView` 128 B return → borrow/out-param.
- WGSL structural keys: numeric/u64 keys (byte-identical emitted WGSL);
  interned enums for stage/type strings.
- **Status (Round 23B, w197-perf23B, bbfdf13) + Round 25 re-measure (w214):**
  most Phase D WebGL hot paths are done: `WebGLBindingStates` numeric state store,
  `attributeFingerprint` memo, cached uniform node indices, `propsViewInto`
  (w190); light-uniform payload cache + view setters, shadow-pass views/no clones,
  boundingSphere memo, texture replay without copies, `findObjectByIdView` wiring
  (w197). Measured: `fullframe_bench` projectObject+sort 2.23 ms / 27 048 allocs →
  0.22–0.27 ms / 48 allocs (10x); full frame 1200 meshes no-shadow 5.66 → 2.42 ms
  (2.34x), shadow 17.02 → 4.84 ms (3.52x), allocs 42 029 → 2 342 / 96 366 → 5 561
  (−94 %), bytes 30 → 2.6 MB / 108 → 3.4 MB. Real EGL 300-mesh front-end (stub
  steady) 1.06/4.35/1.39/4.76 → **0.55/0.80/0.66/1.01 ms** (−48 % to −82 %);
  `projectObject+sort` 0.44–0.52 → 0.06–0.075 ms. Front-end is now ~11 % of every
  real frame (llvmpipe raster 89 %), so remaining Phase D ideas (draw descriptor
  cache, numeric WGSL keys, remaining renderObjects per-draw allocs — 1575
  allocs / 3.5 MB in phase 4) have little whole-frame payoff. WGSL node graph is
  still the heaviest CPU path (standard 23.6 ms / 134 k allocs, physical-all 73 ms
  / 342 k allocs after w194; w209 owns `src/nodes`).

- **Status (Round 28, 2026-12-26): Phase D DONE.**
  - Landed in Round 28 on top of Rounds 12–23C:
    - **`DrawDescriptor` cache + `setProgramFast`** in `WebGLRendererPipeline.blood`
      keyed by `(material_id, geometry_id, variantBits)` with full invalidation
      guards (`material.version`, registry/params/lights versions,
      `WebGLPrograms.releaseVersion`, per-material `explicitVersion`,
      `clippingEpoch`, `wireframe`, `vertexColors` + `color.itemSize`, `toneMapped`/
      `toneMapping`, `outputColorSpace`, default RT vs renderTarget, `fog`, clipping
      counts, `tangent`, index presence/version/count) + O(1) `bindingProgramVec`.
    - **Material-id draw variant** in `renderObjects` (hoists `drawMaterial` once
      per bucket instead of per-draw `copyMaterialInto`).
    - **Hot-path numeric/bitmask upgrades**: `WebGLAttributes` numeric `geoIndexCache`
      (`getIndexFast`/`updateAndGetIndexFast`, removes `geometryIndexKeyCached`
      string builds), `WebGLState.EnabledCapabilities` bitmask fast path for the 7
      standard GL capabilities, `WebGLUniforms` cached numeric slots (`receiveShadow`,
      `toneMappingExposure`, camera/light/shadow-map slots), `RenderObject` exact
      `u64` `% 4294967291u64` in `hashString64`/`hashArray64`.
    - **Orchestration & subsystem sync**: `WebGLPipeline.placeholder()`, dirty-versioned
      `syncFromPipeline()` + zero-alloc `copyFrom` for `renderLists`/`renderStates`/
      `state`, `renderBackgroundWithCamera`/`setupLightsView` taking views (removed
      per-frame 1,200-mesh `Scene` tree clone), shadow-pass O(N) path index + in-place
      depth `MaterialParams` cache + `shadowMapUniformIds` dedupe, `WebGLLights`
      `spotLightMatrix` truncation + zero-alloc stack-index `setupView`, id-0
      `WebGLGeometries` hashed-key (`"h<hash>/"`) disposal, `WebGLPrograms.releaseProgram`
      destroy-before-pop fix + stale-program recompilation after release.
    - **CPU texture drop after GPU upload (Item 6)**: `replayTextureUnits` frees CPU
      pixel `Vec<u8>` buffers from renderer copies (`textureRefValues`,
      `matTexRefValues`, `materialParamsById`) once `WebGLTextures.isUploadedAtVersion`
      confirms upload (skips `.Video`, preserves metadata, re-uploads on version bump).
    - **WebGPU cached frame & render bundles (Item 2)**: wired `Renderer._renderBundle`
      absent-hook fallbacks to `WebGPUBackend.{beginBundle, finishBundle,
      addBundleByContextId}` + `RendererPipeline.{registerBundleRef, projectBundles}`;
      zero-alloc `WebGPUBackend.drawDrawable` + `RenderContexts`/`RenderLists`/
      `Lighting` fast paths cut cached WebGPU frame **3.42 → 1.25 µs** (1.12 µs
      `--lto=thin`), allocs **27.7 → 5.78** (−79%), bytes **3 361 → 1 659 B**
      (−51%), checksum `1020` unchanged. Real GPU-driven indirect draws / GPU culling /
      persistent mapped GPU buffers remain blocked on a native WebGPU FFI (`wgpu-native`
      / Dawn) or browser JS `wgpu_*` host bridge (mock device only today).
  - Measured Round 28 results (all checksums unchanged):
    - `fullframe_bench` (stub GL, 1200 meshes): shadows off **695.5 µs** (best 669.5 µs;
      133 allocs, **91.3 KB** vs R25 2.42 ms / 962 allocs / 1.03 MB); shadows on
      **808.7 µs** (best 805.8 µs; 164 allocs, **146.5 KB** vs R25 4.84 ms / 1 798
      allocs / 1.16 MB).
    - `render_bench` (stub GL): `renderObjects` 100 items **48.4 µs** (best 45.2 µs),
      `renderBufferDirectFull` **445.4 ns** (best 413.0 ns; vs three.js 1.67 µs).
    - Real EGL 300-mesh front-end (stub steady): **0.20–0.27 ms** (**5.1–6.2%** of
      the 3.4–5.0 ms real llvmpipe frame; raster 93.8–94.9%).
  - Remaining non-perf / architectural notes: shadow-only registration
    (`registerShadowLight` without `registerLight`) still only applies to direct
    `renderShadowMap` callers (full `render()` requires registering shadow lights as
    lights, matching three.js); `auto-flow` stays scoped to plain-clip vertex roots
    so hand-pinned vertex shaders keep byte-identical output.

## Phase E — threading + server rendering
- Blood threads for world-matrix updates, projection/culling/sort, uniform
  packing, skinning/morph prep, animation, loaders; GL submit serial.
- Pipeline overlap with llvmpipe; frame-range sharding across VPS instances for
  offline video.
- **Status (Round 22, w191-profile)**: full-frame CPU profile done
  (`bench/fullframe_bench.blood`, 1200 meshes / 5 lights; see RESULTS.md Round 22).
  updateMatrixWorld is 25 µs (not worth a thread). The frame is copy/alloc-bound:
  no-shadow frame 42 k allocs / 30 MB, shadow frame 96 k / 108 MB. Deferred to
  single-thread wins first: (1) per-draw light-uniform payload rebuild
  (`uploadLightUniforms`, incl. 25%), (2) `findObjectById`/Object3D value copies in
  renderObjects (incl. 17%), (3) geometry boundingSphere not cached at registration
  (`copyGeometry`+`computeBoundingSphere` per object/frame, incl. 14%), (4)
  `attributeFingerprint` byte hashing per geometry switch (self 11%), (5) shadow
  pass (14 ms of a 20 ms shadow frame). Threading candidates after those: shadow
  pass and uniform packing only.
- **Status (Round 23, w196-cpuframe)**: real-EGL measurements set the ceiling for
  threading: on the 300-mesh scene the serial front-end is 1.06–4.76 ms/frame
  (20–39 % of the frame) and llvmpipe raster 4.1–9.3 ms; LP_NUM_THREADS 1→8 gives
  only ~1.5–2x on frame_total (front-end serial + per-frame binning), 2–4 workers
  capture most of it. So the pay-off order is: (1) front-end single-thread wins
  (`uploadLightUniforms` is now 65 % incl. of the front-end; `findObjectById`
  copies), (2) llvmpipe threads = nproc (2–4 on a small VPS), (3) pipeline
  overlap / frame sharding across processes for offline video, not Blood threads.
  Expected throughput (8-core Apple Silicon, 300 meshes): 640x360 ~160 fps
  no-shadow / ~70 fps with a 512x512 PCF shadow; 256x256 ~190 / ~90 fps.
- **Status (Round 24, w201-vps)**: VPS batch-rendering path done — the shippable
  form of "frame-range sharding across VPS instances for offline video".
  `bench/render_orbit_bench.blood` (`bench/run.sh renderorbit`) renders an
  orbiting-camera animation of the 300-mesh scene through real EGL/llvmpipe
  (render + readback per frame) and writes one PPM per frame; frames are a pure
  function of their absolute index, so shards are byte-identical to a
  sequential run (verified `--shard 0/2` + `1/2` vs full: same per-frame MD5s).
  24 frames at 640x360 shadows on: 450–588 ms total (mean 18.7–24.5 ms/frame)
  under load, quiet process 307 ms (12.8 ms/frame); shadows off 151–239 ms
  (6.3–9.9 ms/frame); 320x180 only ~20–25 % cheaper (per-draw bound);
  LP_NUM_THREADS 1→8 = 693/476/372/307 ms (2.3x); first frame 53–72 ms warm
  cache, 786 ms cold, 850 ms cache disabled; RSS 142–147 MB shadows on /
  104 MB off / 16 MB stub. `tools/render_vps.sh` (bash, build-once, sharding,
  ffmpeg encode) and `docs/VPS.md` (Ubuntu 22.04/24.04 runbook: apt packages,
  env table, sharding, performance, sizing, limits, troubleshooting) added.
  Linux VPS itself not exercised (macOS + Homebrew Mesa verified); Blood
  threads / pipeline overlap with llvmpipe remain open (Round 23 profile says
  single-thread front-end wins first, then process-level sharding).
- **Status (Round 25, w214-rebench, after 23B):** the single-thread front-end wins
  landed (w197): real-frame front-end is 0.55–1.01 ms (11 % of the frame), llvmpipe
  raster 89 % (4.4–8.4 ms); orbit front-end 1.17 ms/frame. Whole-frame: 640x360
  no-shadow 6.27 ms (~160 fps), shadow 9.37 ms (~107 fps); 256x256 4.97 / 7.21 ms
  (~200 / ~140 fps). LP_NUM_THREADS 1→8 = 1.8–2.2x (raster-only 1.9–2.3x; capped by
  llvmpipe per-frame setup, not the front-end) → 2–4 workers capture most, cap 8.
  Remaining ideas: (a) reduce draw calls (instancing / merge static meshes) and
  shader cost (Standard → Lambert/Basic) — the only levers left on real frames;
  (b) Blood threads are not worth it for the front-end now; keep process-level
  frame sharding (`tools/render_vps.sh`); (c) pipeline overlap render()/readback
  would only hide the 0.6–1.0 ms front-end. Shader warm cache unchanged (default
  Mesa cache; first frame 35–52 ms warm at 256x256, 2.6–5.2 ms at 640x360).

- **Status (final, 2026-12-26, as of HEAD `18a47c9` (status unchanged since `545372a`)): Phase E DONE** (VPS runner +
  Rounds 24–27; Linux VPS itself untested).
  - `tools/render_vps.sh` (build-once, sharding, ffmpeg encode) + `docs/VPS.md`
    Ubuntu runbook; `bench/render_orbit_bench.blood` shards are byte-identical to a
    sequential run.
  - Round 25 (after 23B): 640x360 no-shadow 6.27 ms / shadow 9.37 ms; 256x256
    4.97 / 7.21 ms; LP_NUM_THREADS 1→8 = 1.8–2.2x (2–4 workers capture most, cap 8);
    front-end 11 % / raster 89 %.
  - Round 26 raster levers: **instancing 1.17–1.19x**, **material model 1.5–2.9x**
    (Basic 1.0x / Lambert 1.3x / Standard 1.7x / Physical 2.0x off; 1.0 / 2.1 / 2.9 /
    2.7x on), **shadows ~2x** (off → on), **resolution ~2x** (256x256 → 1280x720),
    **threads 2.35x** (1 → 8). Merged static geometry reduces raster but was a net
    loss because of the per-unique-geometry copy in the front-end; fixed afterwards —
    merged front-end is now **0.044 ms** (was 2.0 ms), making merge competitive
    (~1.3x baseline off).
  - Round 27 (`Texture.duplicate()` = three.js `clone()` semantics): real-map
    re-measure; cpuframe checksums 22809252 / 22633316 / 71072807 / 70669021; raster
    stays ~85–90 % of the frame; map sampling cost on llvmpipe is small at this scene.
  - Still untested: an actual Linux VPS run; desktop GL 3.3 fallback. Blood threads
    were evaluated and are not worth it for the front-end now — process-level frame
    sharding is the shipped form.

## Phase F — compiler runtime flags (free experiment)
- `blood build --release --lto=thin|full --pgo=generate=DIR|use=FILE` exist; benches
  currently use plain `--release`.
- **Status (Round 22, w191-profile)**: measured on `bench_render.main` (best of 5
  interleaved runs) and `bench_fullframe.main` (3 runs). `--lto=thin` is a free
  ~10% on renderObjects / full frame (build not slower). `--lto=full` gives 0.80–0.86x
  on projectObject/renderObjects but ~1.0x on renderBufferDirectFull and a slow
  single-threaded link. `--pgo`: `generate=DIR` writes `DIR/default_<hash>_0.profraw`;
  `use=` needs a merged profdata file (`xcrun llvm-profdata merge -o DIR/merged.profdata
  DIR/*.profraw`), not the directory. Bench-only profile warns 99/108 units unprofiled
  and gives only ~0.89x on projectObject 100, neutral elsewhere. Recommendation:
  enable `--lto=thin` for release benches; revisit PGO with a whole-workspace profile.

- **Status (Round 28, 2026-12-26): Phase F done (opt-in `--lto=thin` wired).**
  `blood run` does not accept `--lto`; `blood build --release --lto=thin` gives a
  consistent −7% to −30% on `bench_webgpu` and −3% to −9% on real EGL `cpuframe`,
  while stub `bench_render` showed mixed/negative sensitivity on Apple Silicon. Added
  opt-in `BENCH_LTO=thin` to `bench/run.sh` and `--lto thin` (`RENDER_ORBIT_LTO`) to
  `tools/render_vps.sh`. PGO remains not worth enabling with a bench-only profile.

## Audits 46–61 (reports in `docs/audits/`)

- Reports present: `AUDIT-46.md` … `AUDIT-61.md` (AUDIT-46/47/48/49/50/51/52/53/54/55
  landed and their findings fixed in the perf/Phase A/B/C waves above; AUDIT-56 P1
  unnamed `VarNode` identity fixed by w227-varid; AUDIT-57 landed, report committed in
  `b20afc8`, both P1s + P2s fixed by **w230-a57fix**; AUDIT-58 report committed at
  `495df66`, P2s fixed by **w243-a58fix** / **w247**; AUDIT-59 report committed at
  `d3bbde3`, fixed by **w248-a59fix**; AUDIT-60 report committed at `186e979`, P1s
  fixed by **w246-a60fix** (`1cef156`); AUDIT-61 report committed at `2620e63` —
  PASS core, findings resolved: 2 stale `Pmrem` tests fixed by **w258-pmremfix**,
  duplicate vertex varying emission (P2-1) fixed by **w259-vclipfix**, missing WGSL
  tests (P2-2) added by **w256-testwgslctx**; remaining minor P2-3/4/5 notes; full
  sweep v6 at `18a47c9` clean).
- **AUDIT-61 — report at `2620e63` (audited w243/w246/w248/w249/w251/w254 HEAD);
  source fixes correct, test tree RED at audit time (webgpu/nodes 89/92,
  `WebGLRendererPmrem_tests` 15/17) — both fixed by w256/w258; no P0.**
  Findings: stale WGSL expectations after w246 auto-flow/context changes (fixed by
  w256-testwgslctx: 3 tests updated, +9 new; webgpu/nodes 99/99); 2 stale `Pmrem`
  expectations after w243's `pmremVersion` reset (fixed by w258-pmremfix:
  `copyTextureOwned`/`copyTextureRef`/`registerMaterialSlot`/`textureSlotRef` carry
  `pmremVersion` so renderer-owned texture stand-ins keep the PMREM/background-blur
  generation stamp; `Pmrem` 17/17); P2-1 duplicate vertex varying assignments from
  w246 auto-flow (`graphBuildVarying` re-entered for already-assigned varyings; fixed
  by w259-vclipfix: `graphBuildVarying` short-circuits when
  `vertex_assigned_varyings` already has the name, matcap vertex assigns
  `positionLocal`/`v_clipSpace`/`positionView`/`v_positionViewDirection`/
  `normalLocal`/`v_normalViewGeometry` exactly once; checksums unchanged);
  P2-2 no committed w246 regression tests (fixed by w256). **Remaining minor P2
  notes (not fixed)**: P2-3 `no_cache_depth` disables cache lookup as well as
  let-binding (perf + stale test at `WGSLNodeGraph.blood:1064`); P2-4
  `graphCollectVaryingNodes` recursion is unguarded; P2-5 plain-clip detection only
  sees `graphBuildVarying`.
- **AUDIT-58 — PASS with 5 P2 notes (no P0/P1)** on `5da8f0e` (w226/w225/w228/w229).
  Status of the 5 notes after **w243-a58fix** (`f6f67a9`) + **w247** (test expectation
  updates): **fixed** —
  1. `Texture.to_copy` now resets `pmremVersion` to 0 (three.js `clone()` resets it;
     `TextureDuplicate_tests` updated);
  2. `MaterialReferenceNode` explicit-material texture ref falls back to the context
     material (no context texture leak) — `MaterialReferenceNode_tests` +2 blocks;
  3. `NodeMaterial.setup_environment` uses the `cubeTexture` path for a cube-flagged
     envMap (`setup_variants` no longer always requests `'texture'`);
  4. wrapper `get_node_type` returns the setup node type (`vec4`/`float`/`color`)
     instead of `'texture'`/`'cubeTexture'` (the `TextureNode` type itself is still
     always `vec4` — unrepresentable in the current `NodeKind` type model);
  5. matcapUV context closed in GLSL (w231) / WGSL (w237); gradientMap still open
     (see below).
  **Remaining documented gaps (not regressions)**: `ToonLightingModel` gradientMap
  `.context({getUV, getTextureLevel})` is not modelled; explicit standard-material
  texture refs are unrepresentable in the current material-ref model; `TextureNode`
  type is always `vec4`. Details in the updated notes section below.
- **AUDIT-59 — report at `d3bbde3`; P1s + P2s fixed by w248-a59fix (`0dca39d`).**
  Findings: P1-1 regression (`copyMaterialInto` restored the scratch material version
  and so dropped the source `material.version` → `needsUpdate`/`setAlphaTest` never
  recompiled); P1-2 pre-existing (`WebGLLights.setupView` indexed lights in unsorted
  traversal order while `setup` sorted them → colours/directions mismatched); P2-1
  `V1fArray` 1-element `F64Vec` uploaded nothing; P2-2 `destroyGeometryById` memory
  counter decremented on untracked/double dispose; P2-3 shadow-only write-back wiped
  by `setup`'s truncate(0); P2-4 `spotLightMatrix.len()` can exceed the layout count
  (mirrors three.js). Fixed in w248: `copyMaterialInto`/`copyMaterial` set
  `c.version = m.version` so `needsUpdate` recompiles; `setupView` sorts lights like
  `setup`; `V1fArray` 1-element `F64Vec` uploads; `destroyGeometryById` decrements
  memory only when the geometry is tracked. Fullframe allocs **962 / 1798** (off/on),
  bytes **1.03 / 1.16 MB**, checksums unchanged; webgl **293** (incl. audit probes),
  common **183**. **Remaining notes** (documented, not fixed): `setupView`'s
  `lights.clone()` allocation per frame; `spotLightMatrix` can grow past the layout
  count when spots have neither shadow nor map (same as three.js); shadow-only
  registration (`registerShadowLight` without `registerLight`) no longer reaches the
  main pass; id-0 geometry keys (`<hash>/…`) are not freed by `destroyGeometryById(0)`.
- **AUDIT-60 — report at `186e979`; PASS on the requested w231/w236/w237 behaviour
  with 2 P1 + 6 P2 (WGSL). P1s fixed by w246-a60fix (`1cef156`).** P1-1: the WGSL
  context-sensitive texture cache gate only covered the Texture node itself, so a
  cacheable Operator/Math/Convert ancestor of a context-sensitive Texture was reused
  across contexts (`context(expr, getUV)` over an expression containing a texture
  sampled the first context's UV) -> `graphBuildContextNode` bumps `no_cache_depth`
  when `get_uv_node` differs (PROBE K now emits both UVs). P1-2: matcap fragment
  graph needed the vertex root to emit `v_positionViewDirection` /
  `v_normalViewGeometry` varyings (no production matcap frame vertex root) ->
  `VaryingNode` auto-flows to the vertex stage for plain-clip roots, so the matcap
  full graph assigns both varyings; `NodeBuilder.assign_ids` assigns ids to context
  `get_uv_node`. Checksums unchanged; webgpu/nodes 86/86, nodes 553/553 reported.
  **Remaining P2s**: `graphKeyAppend` `.Context` ignores context fields other than
  child + `get_uv_node`; no `getTransformedUV`/`flipY` for implicit-UV textures;
  `forceUVContext`/gradientMap context gaps (w237 WGSL tests were added by w241).
  (Status: P1s fixed by w246; the w246 duplicate-varyings defect P2-1 was fixed by
  w259-vclipfix and the missing WGSL tests P2-2 added by w256-testwgslctx; see
  AUDIT-61 above.)
- Older AUDIT-32..45 reports were lost with the session temp dir and survive only as
  summaries in `docs/PORTING.md` / the session audit ledger.

## Audit-57/58 follow-ups, matcap/context path, renderer fixes (w230–w240, 2026-12-26)

- **w231-matcapuv (GLSL) + w237-wgsluv (WGSL) — matcap `get_uv_node` path**:
  - `NodeContext` gained `get_uv_node: Option<Node>` and `with_get_uv(node)`
    (`src/nodes/ContextNode.blood` / `NodeContext.blood`); `MeshMatcapNodeMaterial.setup_variants`
    wraps `materialReference('matcap','texture')` in `ContextNode(context(get_uv_node =
    matcapUV(...)))` matching three.js `MeshMatcapNodeMaterial.js:62`
    (`.context({getUV: () => matcapUV})`).
  - GLSL (`src/nodes/TextureNode.blood`): `TextureNode` uv fallback order is now
    **explicit `uvNode` > `builder.context.get_uv_node` > `uv(channel)`** — a matcap
    texture node with no explicit uv samples the `matcapUV` formula, not `uv()`.
  - WGSL (`src/renderers/webgpu/nodes/WGSLNodeGraph.blood`): `graphBuildTexture`
    consults `nodeBuilder.context.get_uv_node`; the `graphCountUsageChildren` and
    `graphKeyAppend` `.Context` arms include `get_uv_node` (usage counting + structural
    key); the texture cache gate is context-sensitive (`Texture { uvNode: None }` with
    a set `context.get_uv_node` is never bound/cached across contexts); top-level
    `buildWGSLNodeGraphWithContext` / `buildWGSLComputeGraphWithContext` thread the
    context id/usage. WGSL probe emits `textureSample(matcap, ..., matcapUV formula)`.
    WGSL checksums unchanged (basic 2302142040, standard 2190910860, physical
    1461277740, physical-all 730560930, cached frame 1020).
  - Tests (w236): `src/materials/nodes` **77/77**, `TextureNode_tests` **9/9**,
    `src/renderers/webgpu/nodes` **86/86** (was 76 blocks; +10), `WGSLNodeBuilder`
    29/29. The matcap tests (`MeshMatcapNodeMaterial_tests` 2 blocks,
    `NodeMaterials_tests` 21 blocks) now expect a `ContextNode` wrapping the
    `MaterialReferenceNode` (suite total 77 blocks).
  - Remaining gaps: `UVUtils.replaceDefaultUV` legacy callback is still not ported as a
    callback (nodes doc); three.js `forceUVContext` is **not ported** (the
    `context.get_uv_node` override is only consumed by `TextureNode` / matcap);
    gradientMap (`ToonLightingModel`) and envMap (`NodeMaterial.setup_environment`)
    `.context({getUV, getTextureLevel})` overrides are not modelled — audit-60
    checked them; envMap cube path was fixed by w243, gradientMap context is still
    open (see "Audit-58 P2 notes" below).
- **w230-a57fix (audit-57 P1/P2)**:
  - `WebGLLights.setup` truncates all per-type state arrays (`directional`,
    `directionalShadow`, `directionalShadowMap`, `directionalShadowMatrix`, `spot`,
    `spotLightMap`, `spotShadow`, `spotShadowMap`, `spotLightMatrix`, `rectArea`,
    `point`, `pointShadow`, `pointShadowMap`, `pointShadowMatrix`, `hemi`) before
    pushing, so repeated frames no longer grow the arrays or leave stale light
    uniforms (ambient is accumulated into the local `r/g/b`); the light-payload
    `valueVersion` fast path now fires with lights (audit-57 P1-1 closed).
  - `WebGLUniforms` fixed-input uploads: `applySetterView` `.V1fArray`…`.V4fArray`
    read the `v.fixed` payload (not `v.nums` only) and `applySetter` `.M2`/`.M2Array`
    upload mat2 / matrix-array values from fixed inputs (audit-57 P1-NEW closed).
  - `copyMaterialInto` restores the scratch material `version` after the draw, so the
    alphaTest scratch-version drift (audit-57 P2) is gone.
  - `fullframe_bench` (stub, 1200 meshes): allocs/frame **1196 → 961** (off) /
    **4124 → 1797** (on), bytes **1.03 MB** (off) / **1.16 MB** (on); checksums
    unchanged. Tests: webgl 244 at w230, common 183, all renderer suites pass.
- **w238-geodispose — GL buffer leak on geometry dispose**:
  - `WebGLAttributes.removeByPrefix(ctx, "<id>/")` deletes every fingerprinted key
    under that geometry id (not only one key) and `WebGLGeometries` calls it plus
    `WebGLAttributes.invalidateGeometryMemo(id)` on geometry dispose, so the
    `geometryAttributeKeyCached` memo cannot return a stale key after a same-version
    attribute replacement. Fixes the GL buffer leak where disposed geometries kept
    their buffers.
  - Limitation: geometry `id == 0` (default id) still hashes keys under `"0/"`, so
    `removeByPrefix("0/")` would also drop sibling default-id geometries — three.js
    uses a WeakMap so this cannot happen there; internal code assigns real ids before
    registration.
- **w239 / w240 tests (independent, no src changes)**: webgl **287/290+** passing
  (290 blocks in tree; `WebGLLights` setup/change/shrink incl. stale-uniform removal,
  `WebGLUniforms` fixed-input array/mat2/matrix-array uploads, light updates across
  frames, alphaTest scratch version restore, `WebGLGeometries` `destroyGeometryById`
  / `removeByPrefix`, `WebGLAttributes` memo invalidation, `WebGLState` / shadow-map
  tests). Full-suite numbers as reported by the test agents; docs agent did not re-run
  them.

### Audit-58 P2 notes — fixed by w243-a58fix (`f6f67a9`) / w247; remaining gaps

1. **`Texture.to_copy` superset — FIXED (w243)**: `to_copy` now resets
   `pmremVersion` to 0 like three.js `clone()` (`TextureDuplicate_tests` updated to
   the new expectation; this reset left 2 stale `Pmrem` tests, fixed by
   w258-pmremfix). `compareFunction` is still copied in the base copy (three.js
   copies it only in `DepthTexture.copy`; harmless, base default is `None` and
   Depth/CubeDepth copy it explicitly).
2. **`MaterialReferenceNode` explicit-material refs — FIXED (w243)**: an explicit
   `materialReference("map","texture", Some(material))` now resolves the material's
   texture from the context material (no context texture leak to an explicit ref);
   `MaterialReferenceNode_tests` grew 6 → 8 blocks. **Remaining**: explicit
   *standard*-material texture refs (non-context material object) are still
   unrepresentable in the current material-ref model; only the `material_props`
   snapshot resolves.
3. **`NodeMaterial.setup_environment` envMap — FIXED (w243)**: a cube-flagged envMap
   now takes the `cubeTexture` path instead of always requesting `'texture'`; the
   stale "no cube flag" comment is gone.
4. **Wrapper `get_node_type` — FIXED (w243)**: returns the setup node's type
   (`vec4` / `float` / `color`) for a `MaterialReferenceNode` instead of
   `'texture'`/`'cubeTexture'`. **Remaining**: `TextureNode` type itself is always
   `vec4` in the current type model.
5. **MatcapUV / gradientMap contexts**: matcapUV closed in GLSL (w231) and WGSL
   (w237); `ToonLightingModel` gradientMap `.context({getUV, getTextureLevel})`
   remains **unmodelled** (audit-60 notes it as still open).

### Post-sweep-v5 fixes (targeted, w249–w259; **all confirmed clean by full sweep v6 at `18a47c9`**)

- **City generator parts F32 — w249-cityfix (landed in checkpoint `f118022`)**:
  `CityGeneratorUtils` `partId`, `CarGenerator` / `PersonGenerator` /
  `SkyscraperGenerator` custom attributes + instanced `paintColor` / `personSeed`
  now build F32 (`Float32BufferAttribute`) like three.js. `mergeGeometriesDefault`
  no longer returns `.None` on the F32/F64 tag mismatch (`bgu_tag_compat`), so
  `buildCarGeometry` / `buildPersonGeometry` produce real geometries. Fixes the 2
  generator failures recorded in sweep v5: `VehicleAndPeople` **6/6**, generators
  **36/36**.
- **RoomEnvironment instanced boxes test — w250 (root cause) + w251-testroom
  (`b1ee756`)**: the sweep-v5 failure was a stale f64 tolerance in the test;
  `InstancedMesh.instanceMatrix` is F32 (`Float32Array`). Test now asserts exact
  f32 values (box0/box5 pos/scale, count 6 / itemSize 16, matrix elements).
  environments **8/8**, `InstancedMesh` **8/8**, math 250. With w249 this resolves
  all 3 sweep-v5 failures (confirmed clean in full sweep v6 at `18a47c9`).
- **w254-testa59 — audit-59 regression tests landed**: +7 blocks in
  `WebGLRendererPipeline_tests` (+2: `copyMaterialInto` version tracking /
  needsUpdate recompile), `WebGLLights_tests`, `WebGLUniforms_tests` and
  `WebGLGeometries_tests` (committed in `1cef156`; webgl 290 → **294** blocks,
  renderers recursive 1,002 → **1,009** after w256). w248's audit-59 fixes revealed
  2 stale `Pmrem` tests from w243's `pmremVersion` reset — fixed by w258-pmremfix.
- **w246-a60fix (`1cef156`) — audit-60 P1s fixed** (see the AUDIT-60 bullet above):
  WGSL context cache gate ancestors + matcap vertex-root varyings; checksums
  unchanged; webgpu/nodes 86/86, nodes 553/553 reported.
- **w252-testcity — new test file**:
  `src/examples/jsm/generators/city/CityGeneratorF32Contract_tests.blood`
  (10 blocks, 744 lines) — city generator F32 contract tests; generators area 8
  files / 46 blocks.
- **w256-testwgslctx (audit-61 P2-2 + stale tests)**: +9 new WGSL context/varying
  tests and 3 stale tests updated (PROBE K both UVs, nested contexts, matcap full
  graph vertex varying assignments, default branch, hand-pinned graphs
  byte-identical, custom named varying auto-flow, `assign_ids` Context
  `get_uv_node` ids); `WGSLNodeGraph_tests` 92 → **99** blocks; webgpu/nodes
  **99/99**, webgpu **272/272**, materials/nodes 78, `ShaderValidity` 12,
  `WebGLRendererQuadPass` 24.
- **w258-pmremfix (audit-61 stale `Pmrem` tests)**: `copyTextureOwned`,
  `copyTextureRef`, `registerMaterialSlot` and `textureSlotRef` in
  `WebGLRendererPipeline.blood` carry `pmremVersion` from the source texture
  (`Texture.to_copy` resets it to 0 like three.js `copy()`, but renderer-owned
  stand-ins must keep the source's PMREM / background-blur generation stamp);
  PMREM and background-blur regeneration fixed; `WebGLRendererPmrem_tests`
  **17/17**.
- **w259-vclipfix (audit-61 P2-1)**: `graphBuildVarying` short-circuits when
  `vertex_assigned_varyings` already has the varying name; the matcap vertex
  assigns `positionLocal`/`v_clipSpace`/`positionView`/`v_positionViewDirection`/
  `normalLocal`/`v_normalViewGeometry` exactly once; checksums unchanged;
  webgpu/nodes **99/99**.
- **w260-verify6 — FINAL full sweep v6 at `18a47c9`**: **clean** — 1,051
  row-files / 906 distinct test files, 5,753 picked / 5,059 executed / 5,753
  passed / 0 failed / 0 refused / 0 skipped / 694 cached; all 23 EGL tests fresh
  pass (see `docs/VERIFICATION.md` top).
- **w253-sanity** bench compile check: no result recorded in the repo at this
  refresh.

## Known language-level gaps (clone fidelity)

- **`Texture.clone()` cannot match three.js.** three.js `clone()` is
  `new this.constructor().copy(this)` and `Texture.copy()` ends with
  `this.version ++` (0 → 1), so a cloned texture uploads on first use. Blood's
  compiler reserves the `clone` method name (`[load] rejected reserved_copy`) and
  `.clone()` is the structural field copy, which keeps `version == 0`; a cloned
  fresh texture is then never uploaded by `WebGLTextures.setTexture2D` (same
  `version > 0` gate as three.js) and samples black. Mitigation landed (w226):
  `Texture.duplicate(t)` (+ `duplicate()` on all 15 texture subtypes) =
  `Type.default()` + `to_copy`, i.e. three.js `new + copy` (deep-copies
  properties/source, bumps `version`; Canvas/HTML/Framebuffer give version 2 like
  three.js). Use `duplicate()` (or `needsUpdate()` after `.clone()`) wherever a
  cloned texture must be sampled; the four real-EGL benches now do. Proper fix
  would be a compiler hook for a custom clone body (not available in v0.0.22/23).
- Same structural-clone caveat (not fixed, no observed failure): `Material.clone()`
  and `BufferGeometry.clone()` copy `id`/`version` where three.js `new + copy`
  gives a fresh `id` and Material `version == 0`; `Object3D.clone()` copies
  `id`/`uuid`. `RenderTarget.clone()` is structural but its textures are
  render-target textures uploaded via `setupRenderTarget`, not the version gate.

## Rules
- Public API and observable behaviour stay 1:1; internal representation may
  change.
- Tests are strengthened by independent test agents; implementers never weaken
  tests. Every change verified in scratch, copied back, audited, checksums kept
  identical unless a documented fidelity fix changes them.
