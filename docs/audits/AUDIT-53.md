# AUDIT-53 — Phase A loader F32 conversion (w200, eb30cd5) + VPS batch runner (w201, 8fd981b)

Auditor: independent read-only. Repo snapshot: HEAD `b473b18` (w202 test copy-back on top of 8fd981b/eb30cd5).
Scratch: `.../agents/audit-53` (fresh `git archive` copy; deleted after audit). Real EGL used: Mesa 26.3.3, llvmpipe LLVM 23.1.8.
First test pass was on `8fd981b`; after w202 landed at `b473b18` the scratch was re-synced and suites re-run.

## Verdict

- **A. Loaders F32 (w200): PASS** on fidelity for all converted loaders; 1 P1 (bench checksum blind to F32), several P2 gaps/debt (USD skinIndex, DRACO normalized-int, BufferGeometryLoader, utils not converted, bgu type-compat collapse, docs).
- **B. VPS runner (w201): PASS** — determinism, sharding parity, PPM bytes, checksums, MD5s, RSS, cold-cache numbers and ffmpeg encode all reproduced exactly on this machine. Only P2 issues (script flag semantics vs docs, env stub, exit codes, stale frames, doc arithmetic).

---

## A. Phase A loaders → F32

### A1. What was verified (PASS)

Scratch-only probe test (`src/examples/jsm/loaders/Audit53Probe_tests.blood`, not committed), 6/6 pass:
- **OBJ**: position/normal/uv are `.F32`; `0.1/0.3/0.7` stored as `0.1f32.to_f64()` (≠ f64 literal) — matches three.js `new Float32Array(array)`.
- **PLY ascii**: `float` → `.F32` (rounded); `double` → `.F64` with **exact** f64 values (0.3, 0.7); `int` → I32/U32, `uchar` → U8 unchanged. Binary path same helper (`ply_attr_from_f64_owned`, PLYLoader.blood:611-622).
- **STL ascii**: position/normal `.F32`, f32-rounded.
- **GLTF**: `componentType 5126` accessor → `.F32`; `5123` index stays `.U16`; `gl_load_accessor`/sparse/morph all funnel through `gl_component_array` (GLTFLoader.blood:559-589, 748-758). `gl_accessor_values` (animations/IBM) stays f64 (JS numbers) — correct.
- **DRACO**: `isFloat32` attribute → `.F32` rounded; non-float (`isFloat32=false`) → `.F64` with `normalized = !isFloat32` (color normalized=true) — documented gap confirmed.
- **GaussianSplatUtils.createGaussianSplatGeometry**: position/covariance/color `.F32`; `color.normalized == true`; SH attribute `.U32` words, itemSize 3, count 1 — matches three.js `GaussianSplatUtils.js:187-215` + `createSphericalHarmonicsAttribute` (Uint32Array).

Code inspection (diff of eb30cd5, all 27 files): each converted site replaces `.F64(...)` with `BufferAttribute.from_f64(...)` which rounds once via `to_f32()` (BufferAttribute.blood:144-152) — identical to JS `Float32Array` store of a parsed f64. Integer/index attributes untouched (`setIndexArray`, `.U16/.U32/.U8/.I32`). Normalized flags: PLY `ply_attr_from_f64(_owned)` keeps `normalized`; GLTF keeps accessor `normalized`; DRACO keeps `!isFloat32`; GSU color normalized=true; others false as in three.js. 3DM/3MF/AMF/FBX/LWO/MD2/MDD/OBJ/PCD/PDB/STL/SVG/TDS/VOX/VRML/VTK/XYZ/GCode/LDraw/Collada(+composer)/USD: all float attrs converted; only non-converted `.F64` float sites left in `loaders/` are the intended placeholders (ColladaLoader:717, GLTFLoader:1430/2035), the DRACO normalized-int branch (:243), PLY double (:604/619), USD skinIndex (:1718). `ColladaComposer` skinIndex → F32 matches three.js dev (ColladaLoader/ColladaComposer builds from plain JS arrays → `new BufferAttribute(array,4)` → Float32Array); the old "Uint16Array" memory is outdated.

Downstream readers audited (all handle `.F32`; no silent `.F64`-only match found in non-test source except the items below):
- `WebGLAttributes.blood`: fingerprint (:86), bytesPerElement (:208), arrayBytes (:393), GLType (:455) — F32 arms present.
- `webgl-fallback/utils/WebGLAttributeUtils.blood:62-150`, `common/RenderObject.blood:493`, `webgl-fallback/nodes/GLSLNodeBuilder.blood:1082`, `webgpu/WebGPUFrame.blood:380` (uniform value enum, not AttributeArray).
- `core/BufferGeometry.blood`: computeVertexNormals fast paths (:271/:545/:613/:732) only engage for `.F64` and fall back to the generic `getX/setX` path for F32; `toNonIndexed` `geom_convert_buffer_attribute` (:1113-1123) preserves F32 via `set_f64` (round-trip f32→f64→f32 exact).
- `core/BufferAttribute.blood`: get/set/len, `to_copy` clones variant (GLTF `gl_clone_attribute` placeholder safe), applyMatrix/applyNormalMatrix F32 arms.
- `objects/Mesh.blood:251-290` raycast has explicit F32 fast path; `objects/BatchedMesh.blood:156`, `objects/Line.blood`, `objects/Points.blood` generic getters.
- `modifiers/EdgeSplitModifier.blood:45-70`, `SimplifyModifier.blood:148` F32 arms.
- `utils/BufferGeometryUtils.blood`: `bgu_alloc`/`bgu_copy_views_into`/`bgu_remap_attribute` F32 fast paths with generic `get_f64/set_f64` fallback; `unwrapUVs.blood:1427-1455` F32 fast path + generic fallback; `SceneOptimizer.blood:84-90` F32 hash arm.
- `objects/GaussianSplat.blood`: `gs_attr_f64` widens F32 (:302-318); SH via `gs_attr_u32` (U32) — correct.
- `exporters/GLTFExporter.blood:1125-1140` F32 fast path; `gltf_attr_component_type` F32→FLOAT; `ExportCommon.attr_is_float` F32=true; PLYExporter maps F32→"float".
- Loaders that build splats (SPLAT/KSPLAT/SPZ/GaussianSplatPLY/GLTFGaussianSplatLoaderExtension) all go through `createGaussianSplatGeometry`; GLTF-GS SH packing reads coef attrs via `getX/Y/Z` (F32-safe).

### A2. Tests run (scratch, `perl alarm 240; blood test ...`)

| suite | snapshot 8fd981b | snapshot b473b18 (after w202) |
|---|---|---|
| src/examples/jsm/loaders | 328/347, **19 fail** (all `.F64`-only test matches: ColladaLoader_tests:126, FBXLoader_tests:311, KSPLATLoader_tests:82, LWO_tests:152/496, MD2Loader_tests:76, Parsers_tests:184/251, PCDLoader_tests:37/72, SPLATLoader_tests:42, SPZLoader_tests:75, USDLoader_tests:32/108/129/274/387/416/486 via `usd_test_f64` returning empty on F32) | **350/350 pass** |
| src/examples/jsm/utils | — | **101/103, 2 fail**: `BufferGeometryUtils_tests.blood:80` (0.20000000298 != 0.2) and `:382` (0.10000000149 != 0.1) — interleaveAttributes now emits f32; pre-existing w189 debt already listed in PORT_DEBT.md:83-85 |
| src/examples/jsm/objects | — | 76/76 |
| src/examples/jsm/modifiers | — | 22/22 |
| src/examples/jsm/exporters | — | 56/56 |
| src/core | — | 118/118 |
| src/geometries | — | 90/90 |
| src/renderers/gl/GlEgl_tests.blood | — | 6/6 |

The 19 failures at 8fd981b are test-expectation debt only (each line is `match ... { .F64(..) => ..., _ => assert false }` or `usd_test_f64` helper); no value mismatches. w202's copy-back fixes them all.

### A3. Issues

**P1-1 — `bench/loaders_bench.blood:124-142` `bench_obj_parse` checksum ignores F32 geometry.**
Only `.F64` arms; after w200 OBJ attributes are `.F32`, so `mut_sum` = children + materials counts only (the geometry values are skipped by `_ => {}`). The reported "OBJ bench checksum changed" is exactly this blind spot, not a real numeric drift. PLY/STL/VTK benches checksum counts only (pos.count/idx.count) so unaffected; geometry_utils/exporters benches use `getX/getY`/`get_f64` and only show expected f32 last-digit drift.
Repro: read lines 124-142 at b473b18 (still `.F64`-only); `blood run --release bench_loaders.main` → OBJ checksum differs from pre-eb30cd5 and is independent of vertex data.
Fix: add `.F32(v) => { for k: mut_sum += v[k].to_f64() * ((k%7)+1).to_f64() }` and same for `nrm`.

**P2-1 — USD `skinIndex` still F64 (three.js uses Uint16Array).** `USDComposer.blood:1718` (`new_default(.F64(r.0), 4)`); three.js `USDComposer.js:1931-1937` allocates `new Uint16Array(numVertices*4)` for skinIndex and Float32Array for skinWeight. Also `usd_build_geometry_with_subsets` joint remap (`USDComposer.blood:3702-3713`) matches only `.F64` — will silently skip remap once skinIndex becomes U16/F32. Fix: emit `.U16` (or `.F32`) and add the arm to the remap match.

**P2-2 — DRACO normalized integer attributes still F64.** `DRACOLoader.blood:238-244`. three.js draco decoded integer attributes are Int8/Uint8/Int16/Uint16 (with normalized flag) — here they stay F64 (normalized=true, rendered as f32 by GL upload → values still match since normalized ints are small). Documented only in the commit message; not in `docs/PORT_DEBT.md`.

**P2-3 — `src/loaders/BufferGeometryLoader.blood:83-88` maps JSON `Float32Array` → `.F64`.** Not in Phase A scope; three.js `BufferGeometryLoader` produces Float32Array. Numerically fine, storage/perf gap.

**P2-4 — Utils still emit F64 from F32 loader geometry (scope gap, inconsistent round-trip):**
- `utils/LDrawUtils.blood:67,76,92-94` `extractGroup` / merge emit `.F64` position/normal/control0/1/direction even when LDrawLoader gave `.F32`.
- `utils/BufferGeometryUtils.blood:1158,1160,1482` `computeMorphedAttributes` outputs `.F64`.
- `exporters/GLTFExporter.blood:735` `gltf_attr_subtract` and `:1881-1888` build `.F64` intermediates (serialized bytes identical because the F64 fast path pushes f32 bits; perf/memory only).

**P2-5 — `bgu_tag_compat` collapses `.F32` and genuine Float64 (PLY `double`) into one type class.** `BufferGeometryUtils.blood:51-53`, used at `:156` mergeAttributes, `:355/:498` mergeGeometries/morph, `:556-562` interleaveAttributes. Now that PLY double is the only true F64 float attribute, `interleaveAttributes([float32Attr, plyDoubleAttr])` returns `Some` with values downgraded to f32, and mergeGeometries accepts mixed Float32/Float64, whereas three.js returns `null` ("Attributes must have the same type"). Fix: only treat F64 as Float32-compatible when explicitly opted in, or distinguish "legacy F64" vs "true double" (e.g. a flag on BufferAttribute), and return None on F32↔double mix.

**P2-6 — docs:** `docs/PORT_DEBT.md` has no w200 entry (loaders F32 done, DRACO/USD skinIndex/BufferGeometryLoader gaps, PLY double exception). Only the commit message records it.

---

## B. VPS batch runner (w201)

### B1. Verified (PASS)

- `bash -n tools/render_vps.sh` clean; `shellcheck` not installed.
- Build: `blood build --release bench_render_orbit.main -o build/render_orbit` → 2,443,593 B (doc "~2.4 MB" ✓) in 63 s (doc ~60 s ✓).
- **Shard parity (real EGL, 640x360, shadows on, period 120, warm cache):** sequential `--frames 4` vs `--shard 0/2` and `--shard 1/2` → byte-identical PPMs: `0000 487f75075ba40a5ce756aba85c7bf0ee`, `0001 cad8c83bae0b4c2a2b2512ff0b28f613`, `0002 b13073b2eacbcd55f562524822a9f300`, `0003 26f2e0e892ef1110db269ac8718bd4ff` — all four match `bench/RESULTS.md` Round 24. `--start 0 --end 4 --step 2` gives `combined_checksum=9011426177` identical to `--shard 0/2`.
- **Round 24 numbers reproduced exactly** (direct binary, warm cache): 24f shadows on: `combined_checksum=8064790271667627`, md5-of-md5s `29a0f88c9a46bff8fa81a14cf099536a`, calls=371, tris=16488, pixels_lit 46628–54550, first_ms 166 (load), steady 13.7 ms, RSS 146,538,496 B (doc 141.6–147.3 MB ✓). Shadows off 24f: checksum `2193485463057759`, set md5 `d1c1bd803ca87940bbf3a67c0750ea9b`, frame0 `fbba8993…`, calls=295/tris=13196 ✓. 320x180 frame0 `7b4c61da…`, 172,815 B ✓. Cold cache first frame 785.97 ms ✓ (doc 785.9). `frame=0000` checksum 68266204, pixels_lit 47892 ✓.
- Stub: `--stub --frames 2` → `mode=stub`, no files, exit 0; `THREE_GL_STUB=1` binary run → 16.5 MB RSS, calls 376/16684 ✓.
- Thread scaling sanity (10 frames, warm): T1 steady 23.43 ms vs T8 14.98 ms (1.56x on a loaded box), identical `combined_checksum` and frame-9 md5 across T1/T8 ✓.
- PPM: header `P6\n640 360\n255\n` (15 B) + 691,200 B = 691,215 B ✓, flip_y=1 gives top-down image identical to Round 23 static frame.
- `--encode`: ffmpeg 8 present, 2-frame encode → h264 640x360 24/1, 2 frames ✓.
- Script arg parsing/sharding math: `--shard I/K` → START=I STEP=K, validation rejects non-numeric / I>=K / K<1; `NFRAMES=(END-START+STEP-1)/STEP` and verify loop `i=START; i<END; i+=STEP` are consistent; `--start 1 --end 4 --step 3` → only frame 0001 ✓; empty range `--start 24 --frames 24` → message, exit 0 ✓.
- Frame-index determinism: `set_orbit_camera` uses `2π*(fi % period)/period` only (`render_orbit_bench.blood:296-306`); no process state in pixels; period=0 guarded to 120; step=0 guarded to 1 (`:448`); u64 overflow guard `fi + step < fi` (`:343,:398`); checksum fold overflow-safe (max sum ≈ 6.5e8 < 2^36; `9e15*131 < 2^64` comment correct). Per-frame `checksum` independent of sharding; `combined_checksum` order-dependent by design (documented).

### B2. Issues (all P2, no P0/P1)

**P2-7 — `--ffmpeg` renders before printing.** `tools/render_vps.sh:107` sets `ENCODE=print`, but the print branch is at `:248-251`, after build/run/verify. Docs `docs/VPS.md:114,149` say "print the ffmpeg command and exit". Observed: `--out ff --frames 1 --ffmpeg` wrote `ff/three_orbit_0000.ppm` before printing. Fix: handle `ENCODE=print` right after shard/numeric validation (before `mkdir -p`/build/run).

**P2-8 — `--bin PATH` still builds.** Docs `docs/VPS.md:110` "use this prebuilt binary, never build"; script `:165-187` sets `need_build=1` if `! -x "$BIN"`, `--rebuild`, or source newer, and runs `blood build ... -o "$BIN"` into the given path. Observed: `BLOOD=/bin/false tools/render_vps.sh --bin nope/missing ...` enters the build path and dies with the "compiler not on PATH" message (misleading). Fix: if `BIN_ARG` non-empty, skip build logic and `die "binary not executable: $BIN"`.

**P2-9 — env `THREE_GL_BACKEND=stub` not treated as stub.** Script only skips output verification when `--stub` sets `STUB=1` (`:147,:223`). Observed: `THREE_GL_BACKEND=stub tools/render_vps.sh --bin build/render_orbit --out envstub --frames 1` → binary prints `backend: stub`, writes no PPMs, exit 0; script then dies at `:242` "missing frame file", rc=2. Docs `:120` list `stub` as a supported env value. Fix: `[ "$BACKEND" = stub ] && STUB=1` (or detect `mode=stub` in captured output).

**P2-10 — bench `main` always returns 0.** `render_orbit_bench.blood:503-517` returns `0u8` even when readback fails (`:352-357` early return, no summary), empty range (`:404`), or `ppmFail > 0` (`:419-421`). Script catches missing files in real mode, but direct `build/render_orbit`/`--bin` users get rc 0 on failure. Fix: track a failure flag and return 1.

**P2-11 — PPM size arithmetic in docs/script is wrong for 4-digit dims.** `docs/VPS.md:31` and §5: 1280x720 = 2,764,816 B and 1920x1080 = 6,220,816 B (16-B header: `P6\n1280 720\n255\n`); doc says `2 764 815` / `6 220 815`. Script `:244` prints `BYTES + 15` (only valid for 3-digit W/H); 640x360 (691,215) and 320x180 (172,815) are correct.

**P2-12 — `bench/run.sh` default suite now dumps 24 PPMs (16.6 MB) into repo root.** `renderorbit` added to default targets (`bench/run.sh:15`) and `BENCH_ORBIT_DIR` defaults to `"."` (`render_orbit_bench.blood:454`), script cd's to ROOT. Documented as "PPMs in cwd" (`docs/VPS.md:137`) but a plain `bench/run.sh` pollutes the checkout. Fix: default dir under `build/`/tmp for the bench (or have run.sh export `BENCH_ORBIT_DIR`).

**P2-13 — stale PPMs not cleaned before verify/encode.** `tools/render_vps.sh:229-244` only checks expected files exist; `--encode` globs `three_orbit_*.ppm` (`:263`), so re-running `--frames 24` into a dir that already holds 120 frames encodes 120 frames. Fix: delete `$OUT/three_orbit_*.ppm` before run (or verify exact count / encode only [START,END) list).

**P2-14 — relative `--out`/`--bin` resolve against repo root, not caller cwd.** `tools/render_vps.sh:36-37` `cd "$ROOT"` though header says "run from anywhere"; `--out frames` from another cwd lands in `<repo>/frames`. Docs example `--out frames` likewise. Fix: resolve relative OUT against `$PWD` before cd (or document).

**P2-15 — minor:** (a) `BENCH_ORBIT_END` set but unparsable falls back to 24 instead of `BENCH_ORBIT_FRAMES` (`render_orbit_bench.blood:446-449`); (b) `FPS` not validated in the numeric `case` (`render_vps.sh:125`); (c) `docs/VPS.md:122` says 1→8 gives "~1.5–2.3x" while Round 24 table is 2.26x — consistent, fine; (d) `bench/RESULTS.md` Round 24 "371 draw calls / 16 488 triangles (shadows on), 295 / 13 196 (shadows off)" are `info.render` counters at the *last* frame (frame 23): shadows-off frame 1 reports 300/13,392 — worth labelling as last-frame values.

### B3. Not verified / out of scope
- Linux VPS itself (macOS + Homebrew Mesa only; same dlopen EGL/GLES path) — docs state this honestly (`docs/VPS.md:335-340`).
- `bench/run.sh` full suite (no full-package checks per instructions); only `renderorbit` built and exercised.
- `--encode` on a full 120-frame orbit (2-frame encode validated; 24-frame mp4 size 140,404 B from RESULTS not re-checked).

---

## Suggested fix order
1. P1-1 `bench/loaders_bench.blood` `.F32` arm in `bench_obj_parse` (restores geometry-dependent checksum).
2. P2-1 USD skinIndex → `.U16` + remap arm; P2-2/P2-3 record DRACO/BufferGeometryLoader in PORT_DEBT (P2-6); P2-5 bgu type-compat for true Float64.
3. P2-7/8/9/10 script & bench exit-code/flag semantics; P2-12 default PPM dir; P2-11 doc byte sizes.
