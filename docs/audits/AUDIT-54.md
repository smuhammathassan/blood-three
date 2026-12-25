# AUDIT-54 — Phase A remainder F32 (w199, 636035d) + w202 tests (847c462) + VPS fixes (w205, 2ee5bba)

Auditor: independent read-only. Scratch: `.../agents/audit-54` (fresh tar copy of shared repo at HEAD `2ee5bba`; deleted after audit).
During the audit the shared repo advanced to `65c4986` (w204 bench/docs) and `a09b51c` (w194) — neither touches the files audited here except `bench/loaders_bench.blood`, `bench/RESULTS.md`, `docs/PORT_DEBT.md` (noted below).
Mesa 26.3.3 / llvmpipe, real EGL used. Reference ground truth: `.../opencode/three/build/three.module.js` (0.188.0) run in Node, plus the reference sources (`src/helpers/*.js`, `examples/jsm/utils/BufferGeometryUtils.js`, `unwrapUVs.js`, `examples/jsm/lines/LineSegmentsGeometry.js`).

## Verdict

- **A. w199-f32rest + w202-testf32b: PASS.** Helpers, InterleavedBuffer/Attribute/InstancedInterleavedBuffer, BGU interleave/deinterleave, unwrapUVs, LineSegmentsGeometry/2 instance buffers are F32 and match three.js bit-for-bit on every probe I ran (helpers ground-truthed against real three.js in Node). All 11 w202 test files are non-vacuous; the only edits to existing asserts tighten them (exact f32 literals, 1e-9 tolerance vs f32-rounded expectation). No P0/P1. Remaining P2/P3 gaps below (mostly pre-existing debt that w199 did not close or that AUDIT-53 already listed).
- **B. w205-vpsfix: PASS.** Every AUDIT-53 B P2 (P2-7…P2-15) is fixed and reproduced here, except two residuals: implicit EGL→stub fallback still ends in `rc=2` (now documented) and stub+empty-range exits 0 (P3). Docs byte sizes and behavior notes are accurate and re-measured. No P0/P1.

## Test runs (scratch, `perl alarm 240; blood test ...`, one compiler command at a time)

| suite | result |
|---|---|
| src/helpers | 72/72 |
| src/core | 124/124 |
| src/examples/jsm/utils | 106/106 |
| src/examples/jsm/lines | 37/37 |
| src/examples/jsm/loaders | 350/350 |
| src/renderers/webgl (incl. my scratch probe) | 244/244 (+ probe 1/1) |
| src/renderers/gl/GlEgl_tests.blood | 6/6 |
| src/renderers/gl/GlEglBackend_tests.blood (real EGL) | 16/16 |
| same with `THREE_GL_STUB=1` | 16/16 |

w206-gldepth had **not** landed at snapshot time (GlEglBackend_tests has 16 tests, not 23); both modes pass.

---

## A. Phase A remainder (w199) + tests (w202)

### A1. Helpers — PASS

- All 19 directly constructed attributes in `src/helpers/*.blood` use `Float32BufferAttribute.new_default` (f64 accumulation → one f32 rounding): Arrow 1, Axes 2, Box3 1, Box 1, Camera 2, DirectionalLight 2, Grid 2, HemisphereLight 1, Plane 2, PolarGrid 2, Skeleton 2, SpotLight 1. The remaining helper geometry comes from F32 generators (`PolyhedronGeometry/SphereGeometry/CylinderGeometry` use `BufferAttribute.from_f64`, verified in src/geometries), so PointLight (SphereGeometry 4×2), Arrow cone (ConeGeometry 5) and Hemisphere octahedron are F32 too (HelperF32Contract_tests asserts `.F32` for PointLight/Arrow). Index attrs stay `.U16` (Box/Box3) as in three.js. `setColors`/update paths write via `setXYZ` on the F32 attr (f32-rounded, `needsUpdate`).
- Bit-exact vs real three.js (Node on `three.module.js`, compared against the values w202 tests assert):
  - Axes default: color[1].g = 0.6000000238418579 ✓; pos identical.
  - Grid(10,10,0x444444,0x888888): count 44; color[0].g = 0.2462013214826584; color[20].g = 0.05780543014407158; pos[0..11] identical ✓ (sRGB→linear f64 then f32 store, as three.js).
  - PolarGrid default: count 1056; color[0].g / color[2].g same literals ✓; pos[0..6] identical.
  - CameraHelper(PerspectiveCamera(60,1.5,0.1,100)): count 50; pos[8] = -86.6025390625 ✓; color[0] = (1, 0.4019777774810791, 0) ✓; `camhelper_near` now 1e-9 against `b.to_f32()` (stricter, not weaker).
  - SkeletonHelper (Group→Bone y=1.1→Bone y=2.2): pos = [0, 3.299999952316284, 0, 0, 1.100000023841858, 0], col = [0,0,1, 0,1,0] ✓ (my Node probe reproduced the exact port-test values).
  - SpotLightHelper: cone count 74, p10 = (1,0,1), p11.x = 0.9807852506637573 = f32(cos 2π/32) ✓.
  - HemisphereLight(Color(.1,.2,.3),Color(.4,.5,.6)): color[0] = (0.10000000149011612, 0.20000000298023224, 0.30000001192092896) ✓.
  - Directional/Plane/Box3/Arrow/PointLight vertex arrays and counts (23/15) match reference Node output.
- Memory: `estimateBytesUsed` asserts 144 B (Axes), 1056 B (Grid), 25344 B (PolarGrid), 1200 B (Camera) = 4 B/elem; all pass.
- Nit: `docs/PORT_DEBT.md:72` says "PointLightHelper already used OctahedronGeometry" — the port (and three.js 0.188) use `SphereGeometry(sphereSize, 4, 2)`; comment only.

### A2. InterleavedBuffer / Attribute / InstancedInterleavedBuffer — PASS

- `InterleavedBuffer.blood`: `array: Vec<f32>`; `new(Vec<f64>,stride)` rounds via `to_f32` once; `new_f32` no conversion; `to_copy` deep-copies array/count/stride/usage (matches three.js `copy`); `copyAt` per-record f32 copy (Node: `[1,2,7,8,5,6]` ✓); `set`/`set_from_start`/`fromArray` narrow; `fromArray_f32` native; `toArray` widens; `arrayBytes()` = LE f32 bytes via `std.f32.to_bits` (test verifies 0x3F800000→00 00 80 3F, -2.5, 0.1→CD CC CC 3D ✓). `count` guarded for stride 0.
- `InterleavedBufferAttribute.blood`: getters widen (`to_f64`), setters narrow (`to_f32`), normalized `_denormalize/_normalize` = identity for Float (matches three.js `denormalize(value, Float32Array)`), `deinterleave` widens f32→f64 in record order. Test literals match Node reference (0.2→0.20000000298023224 etc.).
- `InstancedInterleavedBuffer.blood`: `new` (f64 rounds), `new_default`, `new_f32`, `new_f32_default`, forwarded API; tests assert meshPerAttribute/count/values ✓.
- Consumers/readers: grep for `InterleavedBuffer` / `.data.array` across `src/` (non-test) found **no remaining Vec<f64> assumption**. `WebGLAttributes.updateInterleaved` (`WebGLAttributes.blood:642-678`) uses `buffer.arrayBytes()`, `size = len*4`, `bytesPerElement = 4`, `type_ = FLOAT`, range byte offsets `start*4`/`count*4`. Scratch probe (`Audit54Probe_tests.blood`, not committed, now deleted with scratch) with the recording stub: first upload records exactly one `bufferData` (kind 20) with `a = 16` bytes for 4 f32 elements, target ARRAY_BUFFER; record `{size:16, bytesPerElement:4, type_:FLOAT, version:0}`; version bump advances; updateRange path clears `updateRanges`; resized array sets `lastError` and keeps version. (Pre-w199 it used `f64ArrayBytes(Vec<f64>)` → identical f32 bytes, so GL bytes unchanged.)
- `BufferGeometryLoader.blood:216-290`: decodes `Float32Array` bytes → f64 → `InterleavedBuffer.new` (round-trips exactly to f32); integers within 2^24 exact; non-float TypedArray kinds collapse to f32 storage (documented port note, three.js keeps Uint16/Uint32 etc.). `bgl_deinterleave` (`:252`) still emits `.F64` for morph attrs.
- `LineSegmentsGeometry/2`: instance buffers built with `InstancedInterleavedBuffer.new_f32` (`lines_to_f32`), update branches assign `Vec<f32>`, `computeLineDistances` builds f32 distances (`new_f32`, stride 2, offsets 0/1); `applyMatrix4` reads via getX/getY/getZ and writes setXYZ (f32). Tests assert `.F32`, exact f32 values and 24-byte `arrayBytes` ✓.
- `GLTFLoader` de-interleaves bufferViews into packed `BufferAttribute`s (`gl_component_array`, F32) — no InterleavedBuffer use. `BufferAttributeNode`, `NodeMaterialObserver`, `WebGPUAttributeUtils`, `Backend.getBufferAttribute`, `RenderObject.attributeArrayKindName` handle F32 (`.F32 => "Float32Array"`); no `.array` arithmetic on f64 remains outside core/BGL. Exporters do not export interleaved attributes (same as three.js).

### A3. BufferGeometryUtils / unwrapUVs — PASS (with known gap)

- `interleaveAttributes` (`BufferGeometryUtils.blood:550-605`): allocates `Vec<f32>` of `sum(array.len())`, stride `sum(itemSize)`, fills via `get_f64(...).to_f32()`, emits one `InterleavedBuffer.new_f32` copy per attribute with correct itemSize/offset/normalized/name. Node reference (Float32Array attrs) gives identical array `[1,2,3,0.1f,0.2f,4,5,6,0.3f,0.4f]`, stride 5, offsets 0/3, `getX(1)=4`, `getY(0)=0.20000000298023224` ✓. Empty → `None`; U16 mismatch → `None` ✓ (Node: prints "cannot be interleaved", returns null).
- `deinterleaveAttribute` (`:608-625`): always `.F32`, itemSize/normalized preserved, values via getX/Y/Z/W (f32-exact); matches three.js (`new Float32Array(count*itemSize)`). Copies `name` (three.js leaves name "" — harmless addition).
- `bgu_remap_attribute` (`:668-711`): F32→F32 generic get/set (exact), F64→F64 fast path; preserves usage/name/gpuType.
- `unwrapUVs.blood`: output uv attr is `Float32BufferAttribute.new_default(values, 2)` (`:1775`) ✓ (three.js `new Float32BufferAttribute(values, 2)`); `uw_remapAttribute` (`:1426-1472`) keeps `.F32` for F32 sources (raw f32 copy), `.F64` for F64 sources; non-float kinds become F64 (three.js preserves e.g. Uint8Array — pre-existing, not hit by standard float attrs); does not copy `usage`/`gpuType` (three.js `remapAttribute` does) and does not remap `morphAttributes` (three.js line 725 does) — pre-existing gaps.
- **P2-rem (carried from AUDIT-53 P2-5, still open):** `bgu_tag_compat` (`BufferGeometryUtils.blood:51-53`) still maps `.F64`→F32 class, so `interleaveAttributes([F32, F64])` returns `Some` (and a w202 test "mixes native F32 and F64 float arrays" now cements this), and mergeGeometries/morph accept F32+F64 mixes, whereas three.js returns `null`/throws on constructor mismatch. Fix: distinguish "legacy F64" from true PLY double (or stop collapsing) and update that test to expect `None` for a genuine Float64Array. Also integer arrays interleaved become F32 (three.js keeps Uint16Array) — document or add kind dispatch.
- **P2-rem:** `LineSegmentsGeometry.blood:93-94` builds the template quad `position`/`uv` as `.F64` while three.js uses `Float32BufferAttribute` (values are small integers so numerics are identical; 8 B/elem instead of 4). `lsg_mirror` (`:141-146`) packed mirrors are `.F64`. Fix: `.F32`/`from_f64` for the template, optionally F32 mirrors.

### A4. w202 tests (11 files) — non-vacuous

- New files/tests: `HelperF32Contract_tests.blood` (7 tests: Skeleton, Spot, Hemisphere, Arrow, Directional, PointLight, Box), new F32-contract tests in Axes/Grid/PolarGrid/Camera, InterleavedBuffer (3), InterleavedBufferAttribute (2), InstancedInterleavedBuffer (1), LineSegmentsGeometry (1), BufferGeometryUtils (1), unwrapUVs (2). Each asserts the `.F32` variant **and** exact f32 literals/byte payloads that would fail under F64 (e.g. `0.6000000238418579`, 8-byte `arrayBytes`, 24/40/144/1056/1200/25344 B sizes).
- Edits to existing asserts are strictness-preserving: f64 exact values replaced by exact f32 literals; CameraHelper `camhelper_near` tightened 1e-6 → 1e-9 against f32-rounded expectation. No tolerance widened, no assert removed.
- One caveat: `BufferGeometryUtils_tests.blood:375-398` (existing) still asserts F32/F64 mixing succeeds (see P2-rem above).

---

## B. w205-vpsfix (2ee5bba) — PASS

### B1. Item-by-item vs AUDIT-53 B P2s

| AUDIT-53 | status | evidence (reproduced in scratch) |
|---|---|---|
| P2-7 `--ffmpeg` rendered before printing | **fixed** | `--out frames --frames 24 --ffmpeg` from an empty cwd prints the absolute-path command, rc=0, creates no `frames/` dir, no build. `tools/render_vps.sh:152-156` (before mkdir/build/run). Bad shard/numeric still rejected first (rc=2). |
| P2-8 `--bin` still built | **fixed** | `BLOOD=/bin/false tools/render_vps.sh --bin nope/missing` → rc=2 `--bin binary not found or not executable: …`; same with `--rebuild`. Relative `--bin build/render_orbit` resolves against caller cwd (`/tmp/a54cwd/build/render_orbit`, rc=2), never invokes blood (`:191-194`). |
| P2-9 env `THREE_GL_BACKEND=stub` | **fixed** (explicit) | `THREE_GL_BACKEND=stub … --bin build/render_orbit --frames 1 --out …` → `render_vps: stub mode … exiting 0`, rc=0, no dir created. Residual: implicit fallback (egl/auto with libEGL missing) still ends `rc=2` missing frames — now documented honestly in `docs/VPS.md:120-124`; header `:34-35` still reads "runs the stub: no PPMs, exit 0" (binary, not script). Optional fix: tee binary output and treat `backend: stub` as stub. |
| P2-10 bench `main` always 0 | **fixed** | `render_orbit_bench.blood:459,512-520`: `run_orbit -> bool`, `main` returns 1 on failure. Measured: real EGL into a read-only dir → binary rc=1 + `error: render failed … -> exit 1`, script rc=2 `render binary exited with status 1`; empty range `START=5 END=5` real → rc=1; stub normal → rc=0. `render_cpu_frame_bench.blood:323,392-393,438-441,449-452,474-488`: built and ran; stub rc=0 (4 configs), real rc=0 (4 PPMs 196,623/691,215 B), read-only cwd → rc=1 with `error: one or more configs failed … -> exit 1`. |
| P2-11 PPM size arithmetic | **fixed** | Script `ppm_digits`/`HDR=9+digits(W)+digits(H)` (`:249-253`) and docs. Measured via script: 320x180 = 172,815 B (15 B hdr), 640x360 = 691,215 B (15), 1280x720 = 2,764,816 B (16), 1920x1080 = 6,220,817 B (17) — all match `docs/VPS.md:326-339` and `write_ppm`'s `fprintf("P6\n%d %d\n255\n")` (gl_egl_helpers.c:31). |
| P2-12 bench/run.sh pollutes repo root | **fixed** | `bench/run.sh:41-50` defaults `BENCH_ORBIT_DIR=${TMPDIR:-/tmp}/blood_bench_render_orbit`, clears old `three_orbit_*.ppm` there, prints the dir. `bench/run.sh renderorbit` → 24 PPMs in `$TMPDIR/blood_bench_render_orbit`, 0 `*.ppm` in repo root, `combined_checksum=8064790271667627`, steady 13.1 ms (matches Round 24). Residual (documented in run.sh header + VPS.md:180-186): `cpuframe` (in default targets) still writes 4 `three_cpuframe_*.ppm` into cwd (691,215 B each) — P3. |
| P2-13 stale PPMs not cleaned / encoded | **fixed** | Out dir pre-seeded with `STALE0` as `0000`, plus garbage `0009`/`0010`; `--frames 2 --encode` → `0000`/`0001` real (md5 `487f7507…`/`cad8c83b…`), `0009`/`0010` untouched (8/9 B), mp4 = 2 frames h264 640x360 24/1 (ffprobe `nb_read_frames=2`). Cleanup loop `:220-225` removes only `[start,end)` stride step; encode stages symlinks (`:266-281`). |
| P2-14 relative `--out`/`--bin` vs repo root | **fixed** | `CALLER_PWD=$PWD`; OUT/BIN resolved before `cd "$ROOT"` (`:146-150`). From `/tmp/a54cwd`: `--out frames` → `/tmp/a54cwd/frames/three_orbit_0000.ppm`, nothing in scratch root; `--ffmpeg` shows `/tmp/a54cwd/frames/…`. |
| P2-15a BENCH_ORBIT_END fallback | **fixed** | `BENCH_ORBIT_END=abc BENCH_ORBIT_FRAMES=3` (stub) → `frames=[0,3)`. |
| P2-15b FPS validation | **fixed** | `FPS=abc --ffmpeg` → rc=2 numeric message (`:138-140`). |
| P2-15d RESULTS last-frame labels | fixed in docs (VPS.md:310-312 now says "`info.render` counters as reported at the last frame; shadows off: 295 / 13 196"). |

### B2. Shell hygiene / script checks

- `bash -n tools/render_vps.sh` clean; `--help` prints header+flags, rc=0; unknown arg → rc=2; `--shard 2/2` / `0/0` → rc=2; empty range `--start 24 --frames 24` → message, rc=0, no binary run.
- Real EGL 2-frame sequential: md5 `487f75075ba40a5ce756aba85c7bf0ee`, `cad8c83bae0b4c2a2b2512ff0b28f613` (identical to AUDIT-53 / Round 24); `--shard 0/2` and `--shard 1/2` produce byte-identical single frames; each PPM 691,215 B; `frames ok … each 691215 bytes expected` message correct.
- No repo-root pollution from any script run (`frames/`, `*.ppm`, `*.mp4` absent from scratch root; only my own `run_tests*.sh`/`testlog*.txt` were there and were deleted with scratch).
- `--encode` log line (`render_vps.sh:280`) prints `FFMPEG_CMD` (the plain glob command) although the executed command uses the staged dir — cosmetic P3; docs only promise the `--ffmpeg` print is the glob form.
- P3: stub + empty range returns 0 (`render_orbit_bench.blood:459` `if !real { return true }` precedes `framesDone > 0`), yet prints `error: empty frame range` and docs say empty range → exit 1. Fix: `if !real { return framesDone > 0u64 }`.
- P3 (fidelity, pre-existing): `lines_compute_line_distances` (`LineSegments2.blood:257-273`) accumulates prefix distances in f64 then rounds once via `lines_to_f32`; three.js accumulates in a Float32Array (`lineDistances[j-1]` already f32-rounded). Integer-length tests pass; long polylines can differ in the last f32 bit. Fix: round each stored value through f32 (`to_f32().to_f64()`) before use.
- P3: `render_cpu_frame_bench` PPM path still cwd-relative (`three_cpuframe_*.ppm`), so `bench/run.sh` default run still adds ~1.8 MB to the checkout (documented).
- `docs/VPS.md` behaviour notes checked against observed behavior: cwd resolution, `--bin` never builds, `--ffmpeg` prints first, stub mode, stale cleanup, encode staging, exit codes (0/2, binary 1 passed through as 2) — all accurate except the two P3 nuances above (stub+empty range; implicit fallback rc=2 is documented).

## Suggested fix order (all low severity)
1. P2: `bgu_tag_compat` F32/F64 collapse (+ update the "mixes native F32 and F64" test to expect `None` for a true Float64Array).
2. P2: `LineSegmentsGeometry` template position/uv → F32 (`LineSegmentsGeometry.blood:93-94`).
3. P3: stub empty-range exit code; encode log line; cpuframe PPM dir; `computeLineDistances` f32 accumulation; PORT_DEBT PointLightHelper comment; document BufferGeometryLoader non-float interleaved collapse + `bgl_deinterleave` F64.
