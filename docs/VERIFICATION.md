# Verification snapshot — `blood test` by area

**FINAL: sweep v7 clean (0 failures, 0 refused) — Round 28 perf + fidelity waves.**

## Verified sweep v7 (Round 28)

Full sweep taken 2026-12-26 across all 56 swept areas (plus explicit `src/examples/demo`,
`src/renderers/gl`, and the 3 top-level files `src/Three_tests.blood`,
`src/utils_tests.blood`, `src/examples/jsm/Addons_tests.blood`) with Mesa 26.3.3 llvmpipe
EGL enabled (`THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe LP_NUM_THREADS=8`). One
`blood test <area> --format=json` at a time, each wrapped in
`perl -e 'alarm 240; exec @ARGV'`. During the initial sweep pass, 1 pre-existing test
(`RendererPipeline.defaultGetRenderObject returns the FIRST matching render object`)
failed on our new `drawableByObjMat` map overwriting duplicate `(object_id, material_id)`
entries; fixed (`!contains` guard) and all 6 renderer areas (`src/renderers`, `webgl`,
`common`, `webgpu`, `webgpu/nodes`, `gl`) were re-run to 0 failures.
**1053 row-files / 908 distinct test files (plus 3 top-level + `demo` = all 911 test files),
5809 picked / 5809 passed / 0 failed / 0 refused / 0 skipped** (1407 cached verdicts from
the initial sweep / parent-directory runs; `picked = passed + failed + refused + skipped`,
`picked = executed + cached`). Tree totals: 1,123 source + 911 `*_tests.blood` =
2,034 `.blood` files, 445,717 lines (313,074 source + 132,643 tests), 4,889 `test "..." { }`
blocks.

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 250 | 250 | 250 | 0 | 0 | 0 | 0 |  |
| src/core | 14 | 124 | 124 | 124 | 0 | 0 | 0 | 0 |  |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 |  |
| src/cameras | 6 | 36 | 36 | 36 | 0 | 0 | 0 | 0 |  |
| src/scenes | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 |  |
| src/geometries | 23 | 96 | 96 | 96 | 0 | 0 | 0 | 0 |  |
| src/materials | 39 | 116 | 116 | 116 | 0 | 0 | 0 | 0 | incl. nodes |
| src/materials/nodes | 20 | 78 | 29 | 78 | 0 | 0 | 0 | 49 | 49 cached from materials run |
| src/textures | 18 | 77 | 77 | 77 | 0 | 0 | 0 | 0 |  |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 |  |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 |  |
| src/extras | 26 | 132 | 132 | 132 | 0 | 0 | 0 | 0 |  |
| src/helpers | 14 | 72 | 72 | 72 | 0 | 0 | 0 | 0 |  |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/renderers | 148 | 1041 | 334 | 1041 | 0 | 0 | 0 | 707 | incl. all subdirs (+WebGLDrawDescriptor, +WebGLTextureDrop) |
| src/renderers/webgl | 29 | 298 | 53 | 298 | 0 | 0 | 0 | 245 | 245 cached from parent run (53 re-executed) |
| src/renderers/common | 52 | 188 | 37 | 188 | 0 | 0 | 0 | 151 | 151 cached from parent run (37 re-executed) |
| src/renderers/webgpu | 39 | 276 | 68 | 276 | 0 | 0 | 0 | 208 | 208 cached from parent run (68 re-executed) |
| src/renderers/webgpu/nodes | 6 | 103 | 56 | 103 | 0 | 0 | 0 | 47 | 47 cached from parent run (56 re-executed) |
| src/nodes | 159 | 562 | 562 | 562 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/curves | 5 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/environments | 3 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/exporters | 8 | 61 | 61 | 61 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/generators | 8 | 46 | 46 | 46 | 0 | 0 | 0 | 0 | incl. CityGeneratorF32Contract_tests |
| src/examples/jsm/geometries | 9 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lines | 7 | 37 | 37 | 37 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/loaders | 57 | 353 | 353 | 353 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/objects | 13 | 76 | 76 | 76 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/postprocessing | 25 | 105 | 105 | 105 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/shaders | 35 | 85 | 85 | 85 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/tsl | 74 | 480 | 480 | 480 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/utils | 15 | 107 | 107 | 107 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 |  |
| **TOTAL** | **1053** | **5809** | **4402** | **5809** | **0** | **0** | **0** | **1407** | 908 distinct test files |

Extra explicit runs outside the 56-row table (all 0 failed, 0 refused, 0 skipped):
- `src/renderers/gl`: **25 picked / 23 executed / 25 passed** (all 23 real Mesa EGL tests `GlEgl_tests` 6 + `GlEglBackend_tests` 17 ran fresh).
- `src/examples/demo`: **8 picked / 8 executed / 8 passed**.
- Top-level 3 (`src/Three_tests.blood`, `src/utils_tests.blood`, `src/examples/jsm/Addons_tests.blood`): **15 picked / 15 executed / 15 passed**.

Delta vs sweep v6 (`18a47c9`, 5,753 picked / 5,753 passed / 0 failed): **+56 picked, +56 passed, 0 failed, 0 refused, 0 skipped** across the 56-row table (+39 unique new test blocks in 2 new files `WebGLDrawDescriptor_tests.blood` (14) and `WebGLTextureDrop_tests.blood` (5), plus strengthened tests in `webgl` +4, `common` +5, `webgpu/nodes` +4, `nodes` +7 — all authored by an independent test agent under strict test-ownership policy).

### Failures / refusals

**None.** 0 failed, 0 refused, 0 skipped across all 56 areas + 3 extra runs.

## Verified sweep v6 (w260, HEAD `18a47c9`)

Fresh full sweep taken 2026-12-26 in a fresh scratch copy of the shared repo at
`18a47c9` (clean tree at copy time; shared HEAD was still `18a47c9` with a clean tree
when the sweep finished). One `blood test <area> --format=json` at a time, each wrapped in
`perl -e 'alarm 300; exec @ARGV'`; every area ran whole-directory (no per-file batching,
no timeouts, no OOM kills, no retries, no EGL flakes). **1051 row-files / 906 distinct
test files, 5753 picked / 5059 executed / 5753 passed / 0 failed / 0 refused / 0 skipped**
(694 of the passes were cached verdicts from the parent-directory runs in the same scratch;
`picked = passed + failed + refused + skipped`, `picked = executed + cached`). No stray
scratch/probe test files were present. Tree at `18a47c9`: 1,123 source + 909
`*_tests.blood` = 2,032 `.blood` files, 440,994 lines, 4,850 `test "..." { }` blocks;
the 3 test files outside any swept area are `src/Three_tests.blood`,
`src/utils_tests.blood`, `src/examples/jsm/Addons_tests.blood`.

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 250 | 250 | 250 | 0 | 0 | 0 | 0 |  |
| src/core | 14 | 124 | 124 | 124 | 0 | 0 | 0 | 0 |  |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 |  |
| src/cameras | 6 | 36 | 36 | 36 | 0 | 0 | 0 | 0 |  |
| src/scenes | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | fresh (not cached) this sweep |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 |  |
| src/geometries | 23 | 96 | 96 | 96 | 0 | 0 | 0 | 0 |  |
| src/materials | 39 | 116 | 116 | 116 | 0 | 0 | 0 | 0 | incl. nodes |
| src/materials/nodes | 20 | 78 | 29 | 78 | 0 | 0 | 0 | 49 | 49 cached from materials run |
| src/textures | 18 | 77 | 77 | 77 | 0 | 0 | 0 | 0 |  |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 |  |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 |  |
| src/extras | 26 | 132 | 132 | 132 | 0 | 0 | 0 | 0 |  |
| src/helpers | 14 | 72 | 72 | 72 | 0 | 0 | 0 | 0 |  |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/renderers | 146 | 1009 | 1009 | 1009 | 0 | 0 | 0 | 0 | incl. all subdirs |
| src/renderers/webgl | 29 | 294 | 51 | 294 | 0 | 0 | 0 | 243 | 243 cached from renderers run (51 re-executed) |
| src/renderers/common | 52 | 183 | 34 | 183 | 0 | 0 | 0 | 149 | 149 cached from renderers run (34 re-executed) |
| src/renderers/webgpu | 39 | 272 | 65 | 272 | 0 | 0 | 0 | 207 | 207 cached from renderers run (65 re-executed) |
| src/renderers/webgpu/nodes | 6 | 99 | 53 | 99 | 0 | 0 | 0 | 46 | 46 cached from webgpu run (53 re-executed) |
| src/nodes | 159 | 555 | 555 | 555 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/curves | 5 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/environments | 3 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/exporters | 8 | 61 | 61 | 61 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/generators | 8 | 46 | 46 | 46 | 0 | 0 | 0 | 0 | incl. CityGeneratorF32Contract_tests |
| src/examples/jsm/geometries | 9 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lines | 7 | 37 | 37 | 37 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/loaders | 57 | 353 | 353 | 353 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/objects | 13 | 76 | 76 | 76 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/postprocessing | 25 | 105 | 105 | 105 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/shaders | 35 | 85 | 85 | 85 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/tsl | 74 | 480 | 480 | 480 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/utils | 15 | 107 | 107 | 107 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 |  |
| **TOTAL** | **1051** | **5753** | **5059** | **5753** | **0** | **0** | **0** | **694** | 906 distinct test files |

Notes:
- `files` is the per-row sum; parent `src/materials`, `src/renderers` and `src/renderers/webgpu`
  rows include their subdirectories (whose rows are cached re-runs), hence 1051 rows vs 906
  distinct covered test files (909 `*_tests.blood` in the tree minus the 3 top-level files
  listed above).
- All renderer rows incl. `GlEgl_tests` (6) and `GlEglBackend_tests` (17) — 23 EGL tests —
  ran fresh (`cached=false`, engine `native`, observation `Complete`) on Mesa real EGL with
  no retries and no flakes.
- Delta vs sweep v5 (`f034115`, 5689 picked / 4985 executed / 5686 passed / 3 failed / 704
  cached): **+64 picked, +74 executed, +67 passed, -3 failed, -10 cached**. Areas that
  changed: `materials` 115→116 (+1, w243/w247 MaterialReference/Texture), `materials/nodes`
  77→78, `renderers` 989→1009 (+20: `webgl` 290→294 w254 audit-59 tests, `webgpu` 259→272,
  `webgpu/nodes` 86→99 w241/w256 WGSL tests), `nodes` 553→555, `environments` 7+1 failed →
  8 passed (w251-testroom RoomEnvironment f32 fix), `generators` 36 (2 failed) → 46 passed
  (8 files: w249-cityfix Car/Person F32 + w252 CityGeneratorF32Contract_tests 10 blocks).
  All 3 sweep-v5 failures are now passing; no other area changed counts.

### Failures / refusals

**None.** 0 failed, 0 refused, 0 skipped, 0 omitted, no exclusions reported by any of the 57
area runs (`ok=true`, `exit_code=0` for every run).

## Verified sweep v5 (w245, HEAD `f034115`)

Fresh full sweep taken 2026-12-26 in a fresh scratch copy of the shared repo at
`f034115` (clean tree at copy time; shared HEAD moved to `d3bbde3` — audit-59 report +
w243-a58fix, plus an in-flight working-tree edit to `src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood`
— during the sweep). The 3 failing tests below were re-checked in a second fresh scratch at
`d3bbde3` (with that working-tree edit present) and still fail identically. One
`blood test <area> --format=json` at a time, each wrapped in `perl -e 'alarm 300; exec @ARGV'`;
every area ran whole-directory (no per-file batching, no timeouts, no OOM kills, no retries,
no EGL flakes). **1050 row-files / 905 distinct test files, 5689 picked / 4985 executed /
5686 passed / 3 failed / 0 refused / 0 skipped** (704 of the passes were cached verdicts
from the parent-directory runs in the same scratch; `picked = passed + failed + refused + skipped`,
`picked = executed + cached`). No stray scratch/probe test files were present. Tree at
`d3bbde3`: 1,123 source + 908 `*_tests.blood` = 2,031 `.blood` files, 4,823 `test "..." { }`
blocks; 3 test files are outside any swept area (`src/Three_tests.blood`, `src/utils_tests.blood`,
`src/examples/jsm/Addons_tests.blood`).

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 250 | 250 | 250 | 0 | 0 | 0 | 0 |  |
| src/core | 14 | 124 | 124 | 124 | 0 | 0 | 0 | 0 |  |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 |  |
| src/cameras | 6 | 36 | 36 | 36 | 0 | 0 | 0 | 0 |  |
| src/scenes | 3 | 14 | 0 | 14 | 0 | 0 | 0 | 14 | cached from pre-sweep probe run |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 |  |
| src/geometries | 23 | 96 | 96 | 96 | 0 | 0 | 0 | 0 |  |
| src/materials | 39 | 115 | 115 | 115 | 0 | 0 | 0 | 0 | incl. nodes (fresh) |
| src/materials/nodes | 20 | 77 | 28 | 77 | 0 | 0 | 0 | 49 | 49 cached from materials run |
| src/textures | 18 | 77 | 77 | 77 | 0 | 0 | 0 | 0 |  |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 |  |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 |  |
| src/extras | 26 | 132 | 132 | 132 | 0 | 0 | 0 | 0 |  |
| src/helpers | 14 | 72 | 72 | 72 | 0 | 0 | 0 | 0 |  |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/renderers | 146 | 989 | 989 | 989 | 0 | 0 | 0 | 0 | incl. all subdirs |
| src/renderers/webgl | 29 | 290 | 49 | 290 | 0 | 0 | 0 | 241 | cached from renderers run (49 re-executed) |
| src/renderers/common | 52 | 183 | 34 | 183 | 0 | 0 | 0 | 149 | cached from renderers run (34 re-executed) |
| src/renderers/webgpu | 39 | 259 | 53 | 259 | 0 | 0 | 0 | 206 | cached from renderers run (53 re-executed) |
| src/renderers/webgpu/nodes | 6 | 86 | 41 | 86 | 0 | 0 | 0 | 45 | cached from webgpu run (41 re-executed) |
| src/nodes | 159 | 553 | 553 | 553 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/curves | 5 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/environments | 3 | 8 | 8 | 7 | 1 | 0 | 0 | 0 | 1 failure, see below |
| src/examples/jsm/exporters | 8 | 61 | 61 | 61 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/generators | 7 | 36 | 36 | 34 | 2 | 0 | 0 | 0 | 2 failures, see below |
| src/examples/jsm/geometries | 9 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lines | 7 | 37 | 37 | 37 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/loaders | 57 | 353 | 353 | 353 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/objects | 13 | 76 | 76 | 76 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/postprocessing | 25 | 105 | 105 | 105 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/shaders | 35 | 85 | 85 | 85 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/tsl | 74 | 480 | 480 | 480 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/utils | 15 | 107 | 107 | 107 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 |  |
| **TOTAL** | **1050** | **5689** | **4985** | **5686** | **3** | **0** | **0** | **704** | 905 distinct test files |

Notes:
- `files` is the per-row sum; parent `src/materials`, `src/renderers` and `src/renderers/webgpu`
  rows include their subdirectories (whose rows are cached re-runs), hence 1050 rows vs 905
  distinct covered test files (908 `*_tests.blood` in the tree minus the 3 top-level files
  listed above).
- `src/scenes` was a pre-sweep probe run (cached, same result); `src/math` ran fresh in the
  sweep (v4 had it cached).
- All renderer rows incl. `GlEgl_tests` (6) and `GlEglBackend_tests` (17) passed on Mesa
  real EGL with no retries needed.

### Failures (3 tests, 2 areas — reproduce on `d3bbde3`)

| test | location | message |
|---|---|---|
| `three.examples.environments.RoomEnvironment new: instanced boxes` | `src/examples/jsm/environments/RoomEnvironment_tests.blood:43` | `assert failed ... RoomEnvironment_tests.blood:43` — `assert room_env_approx(pos.x, -10.906)` after `boxes.getMatrixAt(0, mut m); m.decompose(...)` (matrix from `room_env_set_box(..., -10.906, 2.009, 1.846, -0.195, ...)`; test is stale or `getMatrixAt`/`decompose` regressed) |
| `three.examples.generators.city.CarGenerator body and full geometry` | `src/examples/jsm/generators/city/VehicleAndPeople_tests.blood:58` | `0 <= 1000` — `assert pos.count > 1000u64`: `buildCarGeometry` returned a geometry with no `position` attribute (falls back through `mergeGeometriesDefault(...) ?? BufferGeometry.new()` at `CarGenerator.blood:543`; `mergeGeometriesOpt` returns `.None` on an attribute/index compatibility mismatch) |
| `three.examples.generators.city.PersonGenerator walk and stand geometry` | `src/examples/jsm/generators/city/VehicleAndPeople_tests.blood:124` | `0 <= 200` — `assert wp.count > 200u64`: `buildPersonGeometry` returned a geometry with no `position` attribute (same `mergeGeometriesDefault` fallback, `PersonGenerator.blood:334`) |

Likely shared root cause for the 2 generator failures: `three.examples.utils.mergeGeometriesDefault`
returns `.None` for the car/person part lists (mixed indexed/non-indexed or attribute
tag/`bgu_tag_compat` mismatch), so the fallback empty `BufferGeometry` has `position.count == 0`.
The RoomEnvironment failure is independent (InstancedMesh matrix / Matrix4.decompose path).
No refusals, skips, exclusions or omissions were reported by any area.

### Post-sweep-v5 fixes (historical — targeted runs only; **superseded by sweep v6 at `18a47c9` above**, which verified all of these clean)

All 3 sweep-v5 failures were resolved by targeted per-area runs after sweep v5 (later
confirmed by full sweep v6; numbers in the v5 table above are NOT rewritten):

| sweep-v5 failure | root cause / fix | who | result |
|---|---|---|---|
| `RoomEnvironment new: instanced boxes` (environments) | stale f64 tolerance in the test — `InstancedMesh.instanceMatrix` is F32 (`Float32Array`); root cause confirmed by **w250**, test updated to exact f32 values (box0/box5 pos/scale, count 6 / itemSize 16, matrix elements) | w250 (root cause) + **w251-testroom** (`b1ee756`) | environments **8/8**, `InstancedMesh` **8/8**, math 250 |
| `CarGenerator body and full geometry` + `PersonGenerator walk and stand geometry` (generators) | city generator parts now build F32: `CityGeneratorUtils` partId, Car/Person/Skyscraper custom attributes + instanced `paintColor`/`personSeed` — `mergeGeometriesDefault` no longer returns `.None` on the F32/F64 tag mismatch | **w249-cityfix** (landed in checkpoint `f118022`) | `VehicleAndPeople` **6/6**, generators **36/36** |

Other post-v5 notes (historical snapshot HEAD `7d97eed` + untracked `CityGeneratorF32Contract_tests.blood`; the 2 stale `Pmrem` tests were fixed by **w258-pmremfix** — `copyTextureOwned`/`copyTextureRef`/`registerMaterialSlot`/`textureSlotRef` carry `pmremVersion`, `Pmrem` 17/17; w256 added the WGSL context/varying tests, webgpu/nodes **99/99**; w259-vclipfix deduped vertex varying auto-flow; all clean in sweep v6):
- **w248-a59fix** (`0dca39d`, audit-59 fixes: `copyMaterialInto`/`copyMaterial`
  `c.version = m.version`; `setupView` sorts lights like `setup`; `V1fArray` 1-element
  `F64Vec`; `destroyGeometryById` memory decrement guarded; fullframe allocs
  962/1798, checksums unchanged) introduced **no new failures** in the reported runs
  (webgl 293 incl. probes, common 183) but **revealed 2 stale `Pmrem` tests** left by
  w243's `pmremVersion` reset (`Texture.to_copy` now resets `pmremVersion` to 0 like
  three.js `clone()`). **w254-testa59** has landed its audit-59 regression tests
  (`WebGLRendererPipeline_tests`, `WebGLLights_tests`, `WebGLUniforms_tests`,
  `WebGLGeometries_tests`: +7 blocks, committed in `1cef156`; webgl now **294**
  blocks) — the 2 stale `Pmrem` tests were still pending at that refresh (fixed
  later by **w258-pmremfix**, `Pmrem` 17/17).
- **w246-a60fix** (`1cef156`, audit-60 P1 fixes): `graphBuildContextNode` bumps
  `no_cache_depth` when `get_uv_node` differs (both context UVs emit); `VaryingNode`
  auto-flows to the vertex stage for plain-clip roots (matcap full graph assigns
  `v_positionViewDirection` / `v_normalViewGeometry`); `NodeBuilder.assign_ids`
  assigns ids to context `get_uv_node`. Checksums unchanged; webgpu/nodes 86/86,
  nodes 553/553 reported.
- **w253-sanity** bench compile check: **pending** (no result in the repo at this
  refresh).
- **w252-testcity** added a new test file (untracked at this snapshot):
  `src/examples/jsm/generators/city/CityGeneratorF32Contract_tests.blood`
  (**10** blocks, 744 lines; generators area 8 files / **46** blocks).
- Tree at snapshot: **1,123** source + **909** `*_tests.blood` = **2,032** `.blood`
  files, **440,558** lines (310,639 source + 129,919 tests), **4,843**
  `test "..." { }` blocks (sweep v5 recorded 4,823 at `d3bbde3`; `4e72a93` had
  4,817; `c40c1c9` had 4,826 / 439,277 lines). New test files since sweep v5: 1
  (w252 city F32 contract, above); the other added blocks are in existing files:
  `WGSLNodeGraph_tests` 34 → 40 blocks (w241, 6 new matcap/context tests;
  webgpu/nodes **92** blocks), `NodeMaterials_tests` 21 → 22 and
  `MaterialReferenceNode_tests` 6 → 8 (w243), w254's audit-59 regression tests
  (+7, webgl 290 → 294 blocks; renderers recursive **1,002** blocks), plus
  expectation edits in `RoomEnvironment_tests` (w251) and `TextureDuplicate_tests`
  (w243 pmremVersion reset).
- Not re-verified after the fixes: `src/nodes` **555** blocks, `materials/nodes` **78**
  blocks, `webgpu` **265** blocks, `webgpu/nodes` **92** blocks are the current tree
  counts (w241/w243/w246/w247 test edits); reported numbers: webgpu/nodes 92/92
  (w241) and 86/86 (w246 subset), nodes 553/553 (w246), materials/nodes 77/77 at w236
  (now 78 blocks, w243/w247 updated expectations).

## Post-sweep-v4 status (docs refresh round 6, HEAD `4e72a93`, 2026-12-26)

> **Superseded by sweep v5 (HEAD `f034115`) and sweep v6 (HEAD `18a47c9`, top of
> file). Kept as historical record of the round-6 refresh.**

**No full sweep v5 had been run at that time — sweep v4 at `3c106ec` was the latest
verified full sweep.** This block records what changed after it (per-area runs
reported in commit messages, not a whole-package run):

- Tree at `4e72a93`: **1,123** source `.blood` files + **908** `*_tests.blood` files =
  2,031 files; **438,718** lines (310,456 source + 128,262 tests); **4,817**
  `test "..." { }` blocks. (At `545372a`: 2,031 files / 437,513 lines (310,306 +
  127,207) / 4,803 blocks; the +14 blocks are `src/nodes` +1 `TextureNode`, webgl
  +11, `src/renderers` top +2 from w230–w240.) Sweep v4 saw 898 test files / 4,580
  blocks (then 1,122 sources).
- **All 3 distinct failures recorded at sweep v4** (4 failed rows — stale `saturate`
  expectations left by w156's `saturate` → `clamp` lowering) were **fixed by
  w176-testsat** (`b34899f`): `Schlick_to_F0`, `MeshPhysicalNodeMaterial`,
  `SpotLightNode`, `TileShadowNodeHelper`; nodes **539/539**, materials/nodes
  **77/77**. No known failing test at `545372a`.
- **New test files added after sweep v4** (10 files, 88 blocks):
  - `src/geometries/GeometryF32Contract_tests.blood` (6) — Phase A f32 contract
  - `src/helpers/HelperF32Contract_tests.blood` (7)
  - `src/examples/jsm/geometries/AddonGeometryF32Contract_tests.blood` (3)
  - `src/textures/TextureDuplicate_tests.blood` (17) — `Texture.duplicate()` (w226)
  - `src/renderers/webgl/TextureDuplicateUpload_tests.blood` (4)
  - `src/renderers/common/ClippingContext_tests.blood` (13)
  - `src/renderers/gl/GlEgl_tests.blood` (6) and `GlEglBackend_tests.blood` (17) —
    real EGL/llvmpipe backend (23/23 real EGL on macOS + Homebrew Mesa 26.3.3)
  - `src/renderers/webgpu/nodes/WGSLAssignRegression_tests.blood` (7) — w227-varid
    audit-56 repros
  - `src/renderers/webgpu/WebGPUBackend_descriptors_tests.blood` (8)
  - plus many existing test files updated for Phase A f32 storage / strict
    `bgu_tag_compat` (core attributes, interleaved buffers, loaders, exporters, TSL
    emit hardening).
- **Latest per-area results reported at/after `545372a`** (not a full sweep):
  w227-varid nodes **552/552**, materials/nodes **77/77**, webgpu **259/259**;
  w228-testmat materials/nodes **77/77**, materials **115/115**; w226 textures
  **60/60** (52 executed + 8 cached), `WebGLTextures` **19/19**, `src/renderers/webgl`
  **244/244** (232 executed + 12 cached), `GlEgl_tests` **6/6**; w211/w210 per-area
  runs: core **118/118**, geometries **90/90**, objects **103/103**, webgl **244/244**,
  common **170/170**, lines **36/36**, exporters **56/56**, modifiers **22/22**
  (the F32-contract test files above were added afterwards by the test agent).
  After `545372a`: **w230-a57fix** webgl **244/244** (244 blocks then), common
  **183/183**, all renderer suites pass; **w231/w236** materials/nodes **77/77**,
  `TextureNode` **9/9**, webgpu/nodes **86/86**; **w237-wgsluv** webgpu/nodes
  **86/86**, `WGSLNodeBuilder` **29/29**; **w238-geodispose** geometry dispose tests;
  **w239/w240** webgl **287/290+** (290 blocks in tree; lights setup/change/shrink,
  uniform fixed-input arrays, light updates across frames, alphaTest scratch
  version, geometry dispose / memo invalidation, state / shadow-map tests).
  **w241** (webgpu/nodes tests) was in flight when this block was written. These
  numbers are as reported by the implementer/test agents; the docs agent did not
  re-run the suites.
- **Audits**: `docs/audits/AUDIT-46.md` … `AUDIT-58.md` present (AUDIT-57 P1s/P2
  fixed by w230-a57fix; AUDIT-58 = PASS with 5 P2 documented in `docs/PORT_DEBT.md`);
  audit-59/60 in flight.
- **Weak spots / untested**: full sweep v5 pending; Linux VPS run untested; desktop
  GL 3.3 fallback untested; real EGL exercised on macOS + Homebrew Mesa 26.3.3 only;
  the recording GL stub / `MockWebGPUDevice` remain the default test backends; wasm
  build blocked on wasm32 clang / `wasm-ld`; `EventDispatcher.dispatchEvent` cannot
  invoke listeners (Blood 0.0.22).
- `bench/RESULTS.md` Round 27 addendum holds the current WGSL checksums as of
  `545372a` (basic 2302142040, standard 2190910860, physical 1461277740, physical-all
  730560930, cached frame 1020) and the Phase A/C/D/E bench status.

## Verified sweep v4 (w173, HEAD `3c106ec`)

Fresh full sweep taken 2026-12-26 in a fresh scratch copy of the shared repo at
`3c106ec` (clean tree at copy time; shared HEAD moved to `6338a25` — docs-only — during
the sweep, and the 3 failing tests were re-checked on `6338a25` + the in-flight
w170/w172 perf working-tree changes and still fail). One `blood test <area> --format=json`
at a time, each wrapped in `perl -e 'alarm 300; exec @ARGV'`; every area ran
whole-directory (no per-file batching, no timeouts, no OOM kills, no retries).
**1035 row-files / 894 distinct test files, 5357 picked / 4309 executed / 5353 passed / 4 failed / 0 refused / 0 skipped**
(1048 of the passes were cached verdicts from the parent-directory runs in the same
scratch; `picked = passed + failed + refused`). No stray scratch/probe test files
(`Probe43_tests`, `Zprobe_tests`, `TmpGraph_tests`, `zz_probe_tests`) were present.

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 250 | 0 | 250 | 0 | 0 | 0 | 250 | pre-sweep probe run cached (same result) |
| src/core | 14 | 108 | 108 | 108 | 0 | 0 | 0 | 0 |  |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 |  |
| src/cameras | 6 | 36 | 0 | 36 | 0 | 0 | 0 | 36 | cached from pre-sweep probe run |
| src/scenes | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 |  |
| src/geometries | 22 | 89 | 89 | 89 | 0 | 0 | 0 | 0 |  |
| src/materials | 39 | 115 | 115 | 114 | 1 | 0 | 0 | 0 | incl. nodes; 1 failure (also listed under materials/nodes) |
| src/materials/nodes | 20 | 77 | 1 | 76 | 1 | 0 | 0 | 76 | same MeshPhysicalNodeMaterial failure |
| src/textures | 17 | 60 | 60 | 60 | 0 | 0 | 0 | 0 |  |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 |  |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 |  |
| src/extras | 26 | 122 | 122 | 122 | 0 | 0 | 0 | 0 |  |
| src/helpers | 13 | 61 | 61 | 61 | 0 | 0 | 0 | 0 |  |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/renderers | 140 | 873 | 873 | 873 | 0 | 0 | 0 | 0 | incl. all subdirs |
| src/renderers/webgl | 28 | 239 | 10 | 239 | 0 | 0 | 0 | 229 | cached from renderers run |
| src/renderers/common | 51 | 169 | 23 | 169 | 0 | 0 | 0 | 146 | cached from renderers run |
| src/renderers/webgpu | 37 | 239 | 4 | 239 | 0 | 0 | 0 | 235 | cached from renderers run |
| src/renderers/webgpu/nodes | 5 | 76 | 0 | 76 | 0 | 0 | 0 | 76 | cached from renderers run |
| src/nodes | 159 | 539 | 539 | 538 | 1 | 0 | 0 | 0 | 1 failure, see below |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/curves | 5 | 38 | 38 | 38 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/environments | 3 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/exporters | 8 | 55 | 55 | 55 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/generators | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/geometries | 8 | 35 | 35 | 35 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/lines | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/loaders | 57 | 346 | 346 | 346 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/objects | 13 | 75 | 75 | 75 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/postprocessing | 25 | 105 | 105 | 105 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/shaders | 35 | 85 | 85 | 85 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 |  |
| src/examples/jsm/tsl | 74 | 466 | 466 | 465 | 1 | 0 | 0 | 0 | whole-dir 32 s; 1 failure, see below |
| src/examples/jsm/utils | 15 | 93 | 93 | 93 | 0 | 0 | 0 | 0 | whole-dir 17 s (no OOM this time) |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 |  |
| **TOTAL** | **1035** | **5357** | **4309** | **5353** | **4** | **0** | **0** | **1048** | 894 distinct test files |

Notes:
- `files` is the per-row sum; parent `src/renderers`, `src/materials` and
  `src/renderers/webgpu` rows include their subdirectories (whose rows are cached
  re-runs), hence 1035 rows vs 894 distinct covered test files. 898 `*_tests.blood`
  are in the tree: 3 top-level files are not covered (`src/Three_tests.blood`,
  `src/utils_tests.blood`, `src/examples/jsm/Addons_tests.blood`) and
  `src/examples/demo/SceneDemo_tests.blood` is outside the listed areas — run
  separately it passed **8/8** (1 file, 0 failed, 0 cached). `src/web` has no tests.
- Whole sweep wall time was ~10 min (the scratch started with a cold verdict cache);
  largest areas: `src/renderers` 68 s, `src/nodes` 36 s, `jsm/tsl` 32 s, `jsm/loaders` 26 s.
- Delta vs sweep v3 (5136 picked / 5127 passed / 9 failed): **+221 picked, +226 passed,
  +1 distinct test file covered**; test waves landed since v3: ShaderValidity 9,
  TslEmitHardening, VolumetricLightingModel 6, w162 (50 files) + w164 (19 files),
  postprocessing 84→105, shaders 43→85, jsm/objects 59→75, curves 26→38,
  geometries 27→35, webgpu 233→239, common 167→169, renderers 843→873,
  nodes 521→539, tsl 408→466, extras 119→122, utils 89→93, math 249→250.
- `jsm/utils` no longer OOMs whole-directory (17 s; v3 needed 3 batches of 5).

### Remaining failures at `3c106ec` / re-checked at `6338a25` (dirty perf tree) — 3 distinct tests (4 failed rows)

All three are **stale test expectations left by w156 (`06c237b`)**, which changed
`MathNode.saturate` to lower to `clamp( value, 0.0, 1.0 )` (GLSL has no `saturate`
builtin). They assert the old `"saturate"` method name / emitted `saturate(` text; the
port's emitted GLSL is valid and no runtime behaviour is wrong. Not fixed in the
docs-only task that recorded the sweep; **all three were fixed afterwards by
w176-testsat (`b34899f`)** — nodes 539/539, materials/nodes 77/77.

| area | test | location | detail |
|---|---|---|---|
| materials / materials/nodes | MeshPhysicalNodeMaterial: anisotropy normalisation, saturation and TBN vectors | src/materials/nodes/MeshPhysicalNodeMaterial_tests.blood:111 | `"clamp" != "saturate"` — asserts `aniso.kind.Math.method == "saturate"`, now `"clamp"` |
| nodes | Schlick_to_F0 builds a Node | src/nodes/Schlick_to_F0_tests.blood:42 | assert failed — expects `saturate( ( 1.0 - 0.5 ) )` in emitted code; now emitted as `clamp(...)` |
| examples/jsm/tsl | TileShadowNodeHelper: vertex and output nodes generate GLSL | src/examples/jsm/tsl/shadows/TileShadowNodeHelper_tests.blood:104 | assert failed — expects `otext.contains("saturate(")`; now emitted as `clamp(...)` |

### Remaining refusals at `3c106ec`: **0**

All areas exited with `refused=0` and no refusal entries in the JSON output.

---

## Verified sweep v3 (w145, HEAD `07043cc`)

> **Post-snapshot status (docs refresh round 4, HEAD `1d84531`, 2026-12-26):** all 5
> distinct failures recorded in sweep v3 were fixed after the snapshot, and none is
> current:
> 1. `WebGLRenderer: compile compiles scene materials once and honours targetScene` —
>    fixed in `304a3d6` (compile pipeline pushes `targetScene` lights into the target
>    render state before scene lights); `WebGLRenderer_tests` 16/16.
> 2. `DFG_LUT single texture binding` (`WebGPUFrame_tsl_tests`) — fixed by
>    `w151-wgslreapply` (DFG_LUT stable texture id + WGSL texture identity dedupe;
>    WGSLNodeGraph 31/31, WebGPUFrame_tsl 10/10, WGSLNodeBuilder 29/29, WebGPUBackend
>    39/39).
> 3. `WGSLNodeGraph distinct WGSL texture names` — fixed by `w151-wgslreapply`
>    (colliding texture names suffixed).
> 4. `WebGPURenderer API surface (setAnimationLoop / host bridge / dispose)` —
>    fixed by `w147-webgpufix` (landed: methods delegate to the embedded common
>    `Renderer`; `WebGPUBackend` animation-loop expectation updated to frame 3).
> 5. `EffectComposer.setSize/setPixelRatio buffer aliasing` — fixed by `w142-ppfix`
>    (in `304a3d6`; Postprocessing 39/39).
>
> The sweep v3 tables below are kept **as recorded at `07043cc` (dirty tree)** — they
> are historical, not a current run. **No full re-sweep has been run since v3.** Test
> files and blocks have grown since: 898 test files / 4,580 blocks at HEAD `1d84531`
> (sweep v3 covered 891 of the then-895 files / 4,369 blocks). Post-v3 test waves
> (independent tests, not weakened):
> - **w144** — 59 test files / 66 new tests (36 shader GLSL exact-match, 19
>   postprocessing pass render-path via GL stub, 5 node/TSL emitted-GLSL); exposed the
>   `CubeTexturePass` placeholder `Object3D` bug (fixed w152).
> - **w150** — `src/renderers/ShaderValidity_tests.blood` (1,835 lines, 9 tests +
>   negative controls): GLSL/WGSL validator that compiles/validates emitted shaders;
>   exposed the `saturate`/`uv`/loop-order bugs fixed in w156.
> - **w154** — 21 files / 100 tests / 807 asserts (TSL display type-only → emitted
>   GLSL, `traceLinear`, nodes tone mapping/bicubic/hemisphere, utils); exposed
>   `PixelationPassNode` addAssign + `traceLinear` loop bugs (fixed w155).
> - **w162** — 50 test files (examples/jsm objects, NURBS, geometries, 24 webgpu
>   descriptor round-trip tests, cameras/math `fromBufferAttribute`); no real bugs
>   exposed.
> - **w164** — 19 files / 42 new tests verifying the w159 TSL fixes +
>   `ReprojectedBeauty.reproject`; exposed 9 real bugs (curlNoise sign/imul, Discard
>   both-branch, TAAUtils condition/id, POM truncation, HHW step constants,
>   VolumetricLightingModel target identity/offsetNode) — fixed by w169.
>
> Latest per-area runs recorded in commit messages at/after HEAD (not a full sweep):
> w167 `ConditionalNode` 5/5, Denoise 17/17, TemporalReproject 17/17,
> `ShaderValidity` 9/9, QuadPass 24/24, glslc 0 errors; w168 exporters 55/55, utils
> 93/93, loaders 346/346; w169 70/70; w163 postprocessing 105/105, webgl 239/239,
> 147 more pass; w156 QuadPass + ShaderValidity 32/32, 222 more pass; w155 79/79 +
> 41/41; w158 478/478; w166 webgpu 239/239 (perf round 16, identical WGSL checksums).
> Recomputed block counts at `545372a`: nodes 552, tsl 480, postprocessing 105,
> webgpu 259, webgl 279, common 183, extras 132, utils 107, renderers (recursive)
> 976, jsm total 2,038 (the earlier w173-era recomputation said nodes 539, tsl 466,
> webgpu 239, common 169, extras 122, utils 93, renderers 873, jsm 1,992).
>
> **Weak spots**: no sweep v4 yet (the "all green" claim rests on sweep v3 + per-area
> runs in commit messages); the machine is a shared 8 GB Mac, so areas are tested in
> scratch copies one at a time; the recording GL stub / `MockWebGPUDevice` are the
> only backends exercised.

Fresh full sweep taken 2026-12-26 in a fresh scratch copy of the shared repo at
`07043cc` **with its working-tree changes** (dirty files at copy time:
`src/examples/jsm/tsl/display/DenoiseNode.blood`,
`src/examples/jsm/tsl/display/TemporalReprojectNode.blood`, `src/nodes/LightsNode.blood`,
`src/renderers/WebGLRendererPipeline.blood`, `src/renderers/WebGLRendererQuadPass_tests.blood`,
`src/renderers/gl/gl_stub.c`, plus docs). One `blood test <area> --format=compact` at a
time, each wrapped in `perl -e 'alarm 300; exec @ARGV'`; every area ran whole-directory
(no per-file batching except `jsm/utils`, see note), no timeouts, no refusals.
**1032 row-files / 891 distinct test files, 5136 picked / 5127 passed / 9 failed / 0 refused / 0 skipped**
(790 passes were cached from the parent-directory run in the same scratch;
`picked = passed + failed + refused`). No stray scratch/probe test files
(`Probe43_tests`, `Zprobe_tests`, `TmpGraph_tests`, `zz_probe_tests`) were present.

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 249 | 249 | 249 | 0 | 0 | 0 | 0 | |
| src/core | 14 | 108 | 108 | 108 | 0 | 0 | 0 | 0 | |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 | |
| src/cameras | 6 | 36 | 0 | 36 | 0 | 0 | 0 | 36 | cached from pre-sweep probe run |
| src/scenes | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 | |
| src/geometries | 22 | 89 | 89 | 89 | 0 | 0 | 0 | 0 | |
| src/materials | 39 | 115 | 115 | 115 | 0 | 0 | 0 | 0 | incl. nodes |
| src/materials/nodes | 20 | 77 | 0 | 77 | 0 | 0 | 0 | 77 | cached from materials run |
| src/textures | 17 | 60 | 60 | 60 | 0 | 0 | 0 | 0 | |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 | |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 | |
| src/extras | 26 | 119 | 119 | 119 | 0 | 0 | 0 | 0 | +9 vs v2 |
| src/helpers | 13 | 61 | 61 | 61 | 0 | 0 | 0 | 0 | +2 vs v2 |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 | |
| src/renderers | 139 | 843 | 843 | 839 | 4 | 0 | 0 | 0 | incl. subdirs; 4 failures, see below |
| src/renderers/webgl | 28 | 239 | 10 | 239 | 0 | 0 | 0 | 229 | +7 vs v2 |
| src/renderers/common | 51 | 167 | 20 | 167 | 0 | 0 | 0 | 147 | +6 vs v2 |
| src/renderers/webgpu | 37 | 233 | 7 | 230 | 3 | 0 | 0 | 226 | same 3 failures as renderers |
| src/renderers/webgpu/nodes | 5 | 76 | 1 | 75 | 1 | 0 | 0 | 75 | same WGSLNodeGraph failure |
| src/nodes | 158 | 521 | 521 | 521 | 0 | 0 | 0 | 0 | +8 vs v2 |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/curves | 5 | 26 | 26 | 26 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/environments | 3 | 8 | 8 | 8 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/exporters | 8 | 55 | 55 | 55 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/generators | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/geometries | 8 | 27 | 27 | 27 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lines | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/loaders | 57 | 346 | 346 | 346 | 0 | 0 | 0 | 0 | +37 vs v2 (VRML/GLTF etc.) |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/objects | 13 | 59 | 59 | 59 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/postprocessing | 25 | 84 | 84 | 83 | 1 | 0 | 0 | 0 | 1 failure, see below |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/shaders | 35 | 43 | 43 | 43 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/tsl | 73 | 408 | 408 | 408 | 0 | 0 | 0 | 0 | whole-dir 44 s; +6 vs v2 |
| src/examples/jsm/utils | 15 | 89 | 89 | 89 | 0 | 0 | 0 | 0 | whole-dir OOM-killed (rc 137); re-run in 3 batches of 5: 32+27+30 |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 | |
| **TOTAL** | **1032** | **5136** | **4346** | **5127** | **9** | **0** | **0** | **790** | 891 distinct test files |

Notes:
- `files` is the per-row sum (parent `src/renderers`, `src/materials` and
  `src/renderers/webgpu` rows include their subdirectories, whose rows are cached
  re-runs); distinct test files covered = **891** (895 `*_tests.blood` in tree minus
  the 3 top-level files not covered, as in v2: `src/Three_tests.blood`,
  `src/utils_tests.blood`, `src/examples/jsm/Addons_tests.blood`; `src/examples/jsm/libs`
  has no tests, `src/web` has no tests).
- `jsm/utils` was the only OOM kill (rc 137 immediately on whole-dir); the 3 batches of 5
  files all passed, so the row is complete with no retry losses. All other areas ran
  whole-directory under `alarm 300` with no timeouts.
- 9 failures = 5 distinct tests (the 4 `src/renderers` failures are the same tests
  re-listed in `webgpu` / `webgpu/nodes`).

### Remaining failures at `07043cc` (dirty tree) — 5 distinct tests

| area | test | location | detail |
|---|---|---|---|
| renderers | WebGLRenderer: compile compiles scene materials once and honours targetScene | src/renderers/WebGLRenderer_tests.blood:695 | `1 != 2` |
| renderers / webgpu | TSL node-material graph emits a single DFG_LUT texture binding (no duplicate WGSL declarations) | src/renderers/webgpu/WebGPUFrame_tsl_tests.blood:505 | `true != false` |
| renderers / webgpu / webgpu/nodes | WGSLNodeGraph gives distinct WGSL names to distinct texture nodes sharing a texture name | src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood:683 | `true != false` |
| renderers / webgpu | WebGPURenderer API surface: setAnimationLoop / host bridge / dispose delegate to common Renderer | src/renderers/webgpu/WebGPUBackend_tests.blood:1056 | `3 != 1` |
| examples/jsm/postprocessing | EffectComposer.setSize/setPixelRatio: writeBuffer and readBuffer follow renderTarget1/2 | src/examples/jsm/postprocessing/Postprocessing_tests.blood:1210 | `320 != 640` (setSize does not resize writeBuffer/readBuffer aliases) |

### Remaining refusals at `07043cc`: **0** (all previous view-escape / borrow refusals remain gone)

All 9 failed tests are in areas touched by the in-flight w132–w143 fix wave / new test
hardening; the tree was dirty at copy time, so these are snapshot results for the working
tree at `07043cc`, not a clean-commit verdict.

---

## Verified sweep v2 (w114, HEAD `3610f98`)

> **Read this first:** the 9 failed / 8 refused rows at `3610f98` below were transient
> w112-webgpunodes WIP regressions (all in `WGSLNodeGraph_tests` / the
> `WebGPUFrame` view-escape refusal). The WGSLNodeGraph follow-ups landed and the
> renderers subtree was re-checked at `cf82aa2`: renderers **772/772**, webgpu
> **201/201**, webgpu/nodes **55/55**, common **161/161**, webgl **232/232** — **0
> failed / 0 refused**. The tables below are kept as recorded for `3610f98`; see
> "Post-sweep re-check at `cf82aa2`" at the end of this section.
>
> **Current tree counts (HEAD `6aa7657` + working tree changes, AUDIT-38 refresh):**
> 2,015 `.blood` files (1,122 source + 893 test files), 394,497 lines (297,868 source +
> 96,629 tests), 4,265 `test "..."` blocks; webgpu **210** / webgpu/nodes **64** /
> webgl **232** test blocks. The `889 distinct test files` / `201` / `55` figures
> below are the historical `3610f98` sweep and `cf82aa2` re-check.

Fresh full sweep taken 2026-12-25 in a new scratch copy of shared HEAD `3610f98` (clean
tree), one `blood test <area>` at a time, each wrapped in `perl -e 'alarm 240; exec @ARGV'`,
`--format=compact`. Every area ran whole-directory (including `src/nodes`, `jsm/loaders`,
`jsm/tsl`, `src/renderers`) — no per-file batching, no timeouts, no OOMs except one
environmental kill on `jsm/webxr` (see note). **1029 row-files / 889 distinct test files,
4893 picked / 4876 passed / 9 failed / 8 refused / 0 skipped** (679 of the passes were
cached verdicts from earlier runs in the same scratch; `picked = passed + failed + refused`).

| area | files | picked | executed | passed | failed | refused | skipped | cached | notes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| src/math | 24 | 249 | 249 | 249 | 0 | 0 | 0 | 0 | |
| src/core | 14 | 108 | 108 | 108 | 0 | 0 | 0 | 0 | |
| src/objects | 14 | 103 | 103 | 103 | 0 | 0 | 0 | 0 | |
| src/cameras | 6 | 36 | 36 | 36 | 0 | 0 | 0 | 0 | |
| src/scenes | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/lights | 11 | 35 | 35 | 35 | 0 | 0 | 0 | 0 | |
| src/geometries | 22 | 89 | 89 | 89 | 0 | 0 | 0 | 0 | |
| src/materials | 39 | 115 | 115 | 115 | 0 | 0 | 0 | 0 | incl. nodes (77 cached) |
| src/materials/nodes | 20 | 77 | 0 | 77 | 0 | 0 | 0 | 77 | cached from materials run |
| src/textures | 17 | 60 | 60 | 60 | 0 | 0 | 0 | 0 | w103 fixes hold |
| src/animation | 8 | 86 | 86 | 86 | 0 | 0 | 0 | 0 | |
| src/loaders | 18 | 52 | 52 | 52 | 0 | 0 | 0 | 0 | |
| src/extras | 26 | 110 | 110 | 110 | 0 | 0 | 0 | 0 | |
| src/helpers | 13 | 59 | 59 | 59 | 0 | 0 | 0 | 0 | |
| src/audio | 5 | 24 | 24 | 24 | 0 | 0 | 0 | 0 | |
| src/renderers | 137 | 756 | 752 | 749 | 3 | 4 | 0 | 0 | incl. subdirs; w112 WIP regressions, see below |
| src/renderers/webgl | 28 | 232 | 3 | 232 | 0 | 0 | 0 | 229 | cached from renderers run |
| src/renderers/common | 50 | 161 | 15 | 160 | 0 | 1 | 0 | 145 | 1 refused: RendererPipeline test |
| src/renderers/webgpu | 37 | 191 | 4 | 185 | 3 | 3 | 0 | 184 | 3 failed + 3 refused (same root as above) |
| src/renderers/webgpu/nodes | 5 | 47 | 3 | 44 | 3 | 0 | 0 | 44 | WGSLNodeGraph_tests:69,97,131 |
| src/nodes | 158 | 513 | 513 | 513 | 0 | 0 | 0 | 0 | w103 ClippingNode/MaterialX refusals gone |
| src/examples/jsm/animation | 2 | 5 | 5 | 5 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/controls | 9 | 95 | 95 | 95 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/csm | 4 | 20 | 20 | 20 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/curves | 5 | 26 | 26 | 26 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/effects | 4 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/environments | 3 | 8 | 8 | 8 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/exporters | 8 | 55 | 55 | 55 | 0 | 0 | 0 | 0 | +1 file / +4 tests vs w99 |
| src/examples/jsm/generators | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/geometries | 8 | 27 | 27 | 27 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 12 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/helpers | 14 | 74 | 74 | 74 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/inspector | 15 | 135 | 135 | 135 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/interaction | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/interactive | 2 | 8 | 8 | 8 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lighting | 2 | 15 | 15 | 15 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lights | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/lines | 7 | 36 | 36 | 36 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/loaders | 57 | 309 | 309 | 309 | 0 | 0 | 0 | 0 | whole-dir 45 s; +16 tests vs w99 |
| src/examples/jsm/materials | 3 | 14 | 14 | 14 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/math | 11 | 39 | 39 | 39 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/misc | 17 | 63 | 63 | 63 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 22 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/objects | 13 | 59 | 59 | 59 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/physics | 3 | 10 | 10 | 10 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 3 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/postprocessing | 25 | 77 | 77 | 77 | 0 | 0 | 0 | 0 | w103 fixes hold |
| src/examples/jsm/renderers | 2 | 9 | 9 | 9 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/shaders | 35 | 41 | 41 | 41 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/textures | 1 | 2 | 2 | 2 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 24 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/tsl | 73 | 402 | 402 | 402 | 0 | 0 | 0 | 0 | whole-dir 96 s; +14 tests vs w99 |
| src/examples/jsm/utils | 15 | 88 | 88 | 88 | 0 | 0 | 0 | 0 | |
| src/examples/jsm/webxr | 14 | 30 | 30 | 30 | 0 | 0 | 0 | 0 | first attempt OOM-killed (rc 137); immediate retry 30/30 |
| **TOTAL** | **1029** | **4893** | **4206** | **4876** | **9** | **8** | **0** | **679** | 889 distinct test files |

Notes:
- `files` is the per-row sum, matching the w99 convention (`src/renderers` and
  `src/materials` rows include their subdirectories, whose rows are cached re-runs);
  the distinct number of test files covered is **889**. Not covered (as in w99):
  top-level `src/Three_tests.blood`, `src/utils_tests.blood`,
  `src/examples/jsm/Addons_tests.blood`, `src/examples/demo/SceneDemo_tests.blood`,
  and `src/examples/jsm/libs` (no tests there).
- `executed` is lower than `picked` because the parent-directory runs already executed
  the subdirectory tests and the subdirectory rows then re-listed them as `cached`.
- The shared repo moved several times while this sweep ran (`3610f98` → `cf82aa2` →
  `83e64ce`; w115-pmrem2, w117-bgequirect, and WGSLNodeGraph follow-ups landed). The
  numbers above are the consistent snapshot at `3610f98`.

### Remaining failures at `3610f98` (9)

All 9 are in the w112-webgpunodes WIP commit (`0d545b3`/`3610f98`), not in w103 areas:

| area | test | location | detail |
|---|---|---|---|
| renderers / webgpu / webgpu/nodes | WGSLNodeGraph traverses a real TSL material graph into WGSL | src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood:69 | assert failed |
| renderers / webgpu / webgpu/nodes | WGSLNodeGraph emits WGSL math/operator/var/assign flow from real nodes | src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood:97 | assert failed |
| renderers / webgpu / webgpu/nodes | WGSLNodeGraph reports unsupported node kinds | src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood:131 | assert `0 < 1` |

### Remaining refusals at `3610f98` (8 rows = 4 distinct tests, seen in renderers + subdirs)

| area | tests | file:line | reason |
|---|---:|---|---|
| renderers/common | 1 | src/renderers/webgpu/WebGPUFrame.blood:547:5 (view borrowed at :447:18) | `[access] rejected view_escapes`: `frameMaterialGraphFromNodeGraph` returns `out` while a view borrows it (`let allocs = graph.builder.bindingAllocations.clone()`); refused: `RendererPipeline backend fallbacks drive WebGPUBackend for a one-object frame` |
| renderers/webgpu | 3 | same | same; refused: `TSL material graph traverses real nodes and emits WGSL via buildCode`, `full WebGPU frame with live TSL node-graph material (mock device)`, `full WebGPU frame: Box + MeshBasicMaterial + MeshStandardMaterial + 2 lights` |

### Post-sweep re-check at `cf82aa2` (renderers subtree only)

After the WGSLNodeGraph follow-ups landed, the five renderers rows were re-run in the
same scratch re-synced to `cf82aa2` (clean tree):

| area | picked | passed | failed | refused | notes |
|---|---:|---:|---:|---:|---|
| src/renderers | 772 | 772 | 0 | 0 | whole-dir |
| src/renderers/webgpu | 201 | 201 | 0 | 0 | |
| src/renderers/webgpu/nodes | 55 | 55 | 0 | 0 | WGSLNodeGraph tests now pass |
| src/renderers/common | 161 | 161 | 0 | 0 | view_escapes refusal gone |
| src/renderers/webgl | 232 | 232 | 0 | 0 | |

So at `cf82aa2` the whole renderers subtree is **772/772 passed, 0 failed, 0 refused**;
all other rows above are from `3610f98` and unchanged by that delta. Shared HEAD was
already at `83e64ce` by the time this section was written.

---

Snapshot taken 2026-12-25 on shared HEAD `bc736b4bd459c188189910a9620f909a25e97365` (the two fixes below are now committed in `57aa3cc`), run in a fresh scratch copy, one `blood test` at a time, every run wrapped in `alarm`.

## Post-sweep updates (later HEADs, up to `70c5de0`)

The table below is the **w99 breadth sweep** and is kept as recorded; its per-area rows are
stale in a few places on later HEADs (see AUDIT-35 spot-checks at the end of this
section). Newer verified results, from landed commits and the audit ledger:

- **w92 / audit-33 fixes** (`57aa3cc`): `src/renderers/AUDIT33_tests.blood` 11/11,
  `WebGLRendererFramePath_tests.blood` 4/4, `WebGLRendererPipeline_tests.blood` 27/27.
- **audit-35** (independent re-run on `6c146cb`): `src/renderers` **703 picked / 702
  passed / 1 failed / 0 refused** (only `WGSLNodeBuilder` texture-dimension/gather
  record test fails); `src/nodes` **511 picked / 507 passed / 1 failed / 3 refused**
  (1 assert, the 3 `ClippingNode` refusals); `src/materials/nodes` 77/77; `src/core`
  108/108. The FramePath G5 (viewport restore) row below now passes; the two
  `PhysicalLightingModel` timeouts were not reproduced; the `PMREMNode` failure
  (`MaterialX_tests.blood:71`) is a stale test asserting the old stub behaviour now
  that `PMREMNode.setup` builds a graph.
- **w95 / w98 nodes** (`6d66c99`, `1c8ea77`): real IES/Projector/RectArea attenuation,
  `DynamicLightsNode.setupLightsNode`, `PMREMNode`, `PointShadow` filter,
  `ClippingNode`, `Hash`/`RangeNode`, `UVUtils` callback, `MeshPhysical` anisotropy,
  `LightsNode` routing; TSL lights / `CubeTexture.compare` / `UniformArray` / `Godrays`
  29/29; the 12 new w95 test files 59/59 (except the 3 `ClippingNode` refusals, which
  are a code defect: `ClippingNode` reads `NodeBuilder` fields that do not exist).
- **w102 denoise** (landed in `70c5de0`): `DenoiseNode` material graphs
  (temporal / prepare / filter / resolve + `setup`), `TemporalReprojectNode` and
  `ReprojectedBeautyNode` — **Denoise/Reproject 46/46**.
- **w104 webgpu** (`70c5de0`): binding-group sort, cube/image upload paths,
  attribute/uniform-buffer/bind-group managers, shader diagnostics, `createProgram`
  from WGSL `buildCode`, `Renderer` animation loop (+17 tests) — **webgpu 177/178**,
  **common 156/156**.
- **Pending at this docs refresh**: w103 (`sweepfix`), w105 (`a35fix` — audit-35 P0/P1
  fixes), w106 (`loaders3`); their results are not folded into the numbers above.

## Summary table (w99 sweep)

Two fixes applied during this pass (both landed in shared HEAD during the sweep):

- `src/renderers/WebGLRendererPipeline.blood:2769` — `let tr = bound` → `let tr = bound.clone()` (the earlier `mut tr` / `let tr = bound` forms were rejected: `cannot_mutate_immutable_borrow` / `BorrowedWrite`). This one line was refusing **every** test that imports the WebGL pipeline.

- `src/core/BufferGeometry.blood:113` (`BufferGeometry.dispose`) — `let d = g.dispatcher` → `let d = g.dispatcher.clone()`. The old form was a single library-level `live_view` refusal (`cannot mutate or move g while view d borrows it`) that refused **53 tests** across `helpers`, `objects`, `renderers/common`, `core`, and `examples/jsm/{helpers,effects,environments,generators,csm,utils,postprocessing}`. After the fix those areas are 0 refused / 0 failed.

## Summary table

| area | files | picked | passed | failed | refused | notes |
|---|---:|---:|---:|---:|---:|---|
| src/materials | 39 | 115 | 115 | 0 | 0 | incl. nodes (77 cached) |
| src/materials/nodes | 20 | 77 | 77 | 0 | 0 | re-verified at bc736b4 |
| src/textures | 17 | 60 | 58 | 1 | 1 | HTMLTexture_tests:42; TextureSource_tests:23 |
| src/animation | 8 | 86 | 86 | 0 | 0 |  |
| src/loaders | 18 | 52 | 52 | 0 | 0 |  |
| src/extras | 26 | 110 | 110 | 0 | 0 |  |
| src/helpers | 13 | 59 | 59 | 0 | 0 | after BufferGeometry.dispose fix (was 13 refused) |
| src/audio | 5 | 24 | 24 | 0 | 0 |  |
| src/objects | 14 | 103 | 103 | 0 | 0 | after fix (was 2 refused) |
| src/cameras | 6 | 36 | 36 | 0 | 0 |  |
| src/scenes | 3 | 14 | 14 | 0 | 0 |  |
| src/lights | 11 | 35 | 35 | 0 | 0 |  |
| src/geometries | 22 | 89 | 89 | 0 | 0 |  |
| src/core | 14 | 108 | 108 | 0 | 0 | after fix (was 1 refused) |
| src/math | 24 | 249 | 249 | 0 | 0 |  |
| src/renderers | 126 | 692 | 690 | 2 | 0 | 139 cached; w92 WIP edits present |
| src/renderers/webgl | 28 | 232 | 232 | 0 | 0 |  |
| src/renderers/common | 48 | 153 | 153 | 0 | 0 | after fix (was 3 refused) |
| src/renderers/webgpu | 31 | 157 | 157 | 0 | 0 |  |
| src/nodes | 158 | 511 | 505 | 3 | 3 | 1 assert + 2 timeouts; 3 ClippingNode refusals |
| src/examples/jsm/animation | 2 | 5 | 5 | 0 | 0 |  |
| src/examples/jsm/capabilities | 1 | 3 | 3 | 0 | 0 |  |
| src/examples/jsm/controls | 9 | 95 | 95 | 0 | 0 |  |
| src/examples/jsm/csm | 4 | 20 | 20 | 0 | 0 | after fix |
| src/examples/jsm/curves | 5 | 26 | 26 | 0 | 0 |  |
| src/examples/jsm/effects | 4 | 14 | 14 | 0 | 0 | after fix |
| src/examples/jsm/environments | 3 | 8 | 8 | 0 | 0 | after fix |
| src/examples/jsm/exporters | 7 | 51 | 51 | 0 | 0 |  |
| src/examples/jsm/generators | 7 | 36 | 36 | 0 | 0 | after fix |
| src/examples/jsm/geometries | 8 | 27 | 27 | 0 | 0 |  |
| src/examples/jsm/gpgpu | 3 | 12 | 12 | 0 | 0 |  |
| src/examples/jsm/helpers | 14 | 74 | 74 | 0 | 0 | after fix (was 17 refused) |
| src/examples/jsm/inspector | 15 | 135 | 135 | 0 | 0 |  |
| src/examples/jsm/interaction | 1 | 3 | 3 | 0 | 0 |  |
| src/examples/jsm/interactive | 2 | 8 | 8 | 0 | 0 |  |
| src/examples/jsm/lighting | 2 | 15 | 15 | 0 | 0 |  |
| src/examples/jsm/lights | 2 | 9 | 9 | 0 | 0 |  |
| src/examples/jsm/lines | 7 | 36 | 36 | 0 | 0 |  |
| src/examples/jsm/loaders | 57 | 293 | 293 | 0 | 0 | per-file batches of 5 (dir run OOM-killed) |
| src/examples/jsm/materials | 3 | 14 | 14 | 0 | 0 |  |
| src/examples/jsm/math | 11 | 39 | 39 | 0 | 0 |  |
| src/examples/jsm/misc | 17 | 63 | 63 | 0 | 0 |  |
| src/examples/jsm/modifiers | 4 | 22 | 22 | 0 | 0 |  |
| src/examples/jsm/objects | 13 | 59 | 59 | 0 | 0 |  |
| src/examples/jsm/offscreen | 1 | 3 | 3 | 0 | 0 |  |
| src/examples/jsm/physics | 3 | 10 | 10 | 0 | 0 |  |
| src/examples/jsm/pipelines | 1 | 3 | 3 | 0 | 0 |  |
| src/examples/jsm/postprocessing | 25 | 77 | 67 | 8 | 2 |  |
| src/examples/jsm/renderers | 2 | 9 | 9 | 0 | 0 |  |
| src/examples/jsm/shaders | 35 | 41 | 41 | 0 | 0 |  |
| src/examples/jsm/textures | 1 | 2 | 2 | 0 | 0 |  |
| src/examples/jsm/transpiler | 2 | 24 | 24 | 0 | 0 |  |
| src/examples/jsm/tsl | 73 | 388 | 373 | 2 | 13 | per-file batches of 5; 2 batches OOM-killed -> rerun single-file |
| src/examples/jsm/utils | 15 | 88 | 88 | 0 | 0 | after fix |
| src/examples/jsm/webxr | 14 | 30 | 23 | 4 | 3 |  |
| **TOTAL** | **1004** | **4704** | **4662** | **20** | **22** | |

Note: `src/materials` includes `src/materials/nodes` (77 tests); `src/renderers` includes its `webgl`/`common`/`webgpu` subdirs (cached from their own runs).

Skipped / not covered: `src/examples/jsm/libs` (per instructions); a whole-directory `blood test src/examples/jsm` run (timed out at 270 s — covered by the 35 per-family runs above); top-level `src/*_tests.blood` files (`Three_tests`, `utils_tests`).

## Remaining failures

| area | test | location | detail |
|---|---|---|---|
| textures | HTMLTexture to_copy, needsUpdate and dispose | src/textures/HTMLTexture_tests.blood:42 | assert `2 != 1` |
| renderers | WebGL frame path G5: viewport 800x600 is restored after the shadow pass | src/renderers/WebGLRendererFramePath_tests.blood:212 | assert `false != true` |
| renderers | WGSLNodeBuilder texture dimension and gather VarNode/ExpressionNode records | src/renderers/webgpu/nodes/WGSLNodeBuilder_tests.blood:1244 | assert failed |
| nodes | PMREMNode: readiness, texture update and updateBefore | src/nodes/MaterialX_tests.blood:71 | assert failed |
| nodes | PhysicalLightingModel: option paths — directRectArea with clearcoat | (timeout) | case timed out after 30000 ms |
| nodes | PhysicalLightingModel: transmission start fills the backdrop | (timeout) | case timed out after 30000 ms |
| examples/jsm/postprocessing | HalftonePass defaults | src/examples/jsm/postprocessing/HalftonePass_tests.blood:9 | assert failed |
| examples/jsm/postprocessing | OutlinePass defaults | src/examples/jsm/postprocessing/OutlinePass_tests.blood:6 | assert failed |
| examples/jsm/postprocessing | OutlinePass selection cache, visibility and camera near/far | src/examples/jsm/postprocessing/OutlinePass_tests.blood:32 | assert failed |
| examples/jsm/postprocessing | RenderTransitionPass defaults and setters | src/examples/jsm/postprocessing/RenderTransitionPass_tests.blood:12 | assert failed |
| examples/jsm/postprocessing | SSAARenderPass jitter offsets table | src/examples/jsm/postprocessing/SSAARenderPass_tests.blood:23 | assert `8 != 5` |
| examples/jsm/postprocessing | TexturePass new with opacity | src/examples/jsm/postprocessing/TexturePass_tests.blood:20 | assert failed |
| examples/jsm/postprocessing | UnrealBloomPass defaults | src/examples/jsm/postprocessing/UnrealBloomPass_tests.blood:19 | assert failed |
| examples/jsm/postprocessing | UnrealBloomPass new with explicit params and helpers | src/examples/jsm/postprocessing/UnrealBloomPass_tests.blood:40 | assert failed |
| examples/jsm/tsl | OutlineNode: setup builds the real edge / blur / composite graphs | src/examples/jsm/tsl/display/OutlineNode_tests.blood:59 | assert failed |
| examples/jsm/tsl | fsr1: setup builds EASU and RCAS graphs | src/examples/jsm/tsl/display/FSR1Node_tests.blood | case timed out after 30000 ms |
| examples/jsm/webxr | ARButton unsupported and session init | src/examples/jsm/webxr/ARButton_tests.blood:38 | assert failed |
| examples/jsm/webxr | OculusHandPointerModel constants and pointer state | src/examples/jsm/webxr/OculusHandPointerModel_tests.blood:15 | assert failed |
| examples/jsm/webxr | VRButton unsupported, granted and session options | src/examples/jsm/webxr/VRButton_tests.blood:29 | assert failed |
| examples/jsm/webxr | XREstimatedLight constants and SH packing | src/examples/jsm/webxr/XREstimatedLight_tests.blood:20 | assert `17664 != 15360` |

## Remaining refusals

| area | tests | file:line | reason |
|---|---:|---|---|
| textures | 1 | src/textures/TextureSource_tests.blood:23 | `[check] convention_mismatch`: `s.getSize(target)` needs `mut target` at the call site |
| nodes | 3 | src/nodes/ClippingNode_tests.blood:10,36,62 | `[check] unknown_field`: no `clipping_union_planes` field on `NodeBuilder` |
| examples/jsm/postprocessing | 2 | ClearPass_tests.blood:13, SSAARenderPass_tests.blood:32 | `[check] type_mismatch`: expected `f64`, found `u64` (`.to_f64()`) |
| examples/jsm/tsl | 2 | display/MotionBlur_tests.blood:37,52 | `[check] type_mismatch`: expected `three.nodes.Node`, found `three.nodes.TextureNode` |
| examples/jsm/tsl | 1 | display/TRAANode_tests.blood:64 | `[check] type_mismatch`: expected `Node`, found `TextureNode` |
| examples/jsm/tsl | 1 | display/SSRNode_tests.blood | `[check] type_mismatch`: expected `Node`, found `TextureNode` |
| examples/jsm/tsl | 4 | display/SSSNode_tests.blood:60 + 3 more | `[check] type_mismatch` (TextureNode vs Node) and `argument_arity_mismatch` (expected 16 arguments, got 0) |
| examples/jsm/tsl | 1 | shadows/TileShadowNode.blood:346 | `[check] argument_arity_mismatch`: expected 4 arguments, got 2 |
| examples/jsm/tsl | 4 | WebGLNodesHandler.blood:467,499,593 + 1 | `[access] live_view` (2) and `moved_read_param` (2) |
| examples/jsm/webxr | 1 | OculusHandPointerModel_tests.blood:41 | `[check] argument_arity_mismatch`: expected 4 arguments, got 2 |
| examples/jsm/webxr | 1 | XRHandMeshModel_tests.blood:6 | `[check] invalid_operator`: `str` has no `+` |
| examples/jsm/webxr | 1 | XRHandModelFactory_tests.blood:5 | `[check] trait_impl`: no impl of required trait for `HandProfileKind` |

## Materials/nodes verification (task 1 & 2)

- `src/materials/nodes/Line2NodeMaterial_tests.blood`, `MeshBasicNodeMaterial_tests.blood`, `MeshPhysicalNodeMaterial_tests.blood`: 10/10 picked tests pass; the three previously refused tests now compile and pass (the earlier use_after_move / `light_map` / `let c = MeshPhysicalNodeMaterial = ...` defects are no longer present in HEAD; the only blocker was the `WebGLRendererPipeline.blood` `replayTextureUnits` lowering refusal).

- `blood test src/materials/nodes`: **77 picked, 77 passed, 0 failed, 0 refused** (~13 s), re-verified on fresh scratch copy of `bc736b4`.


## Remaining after w103 (sweepfix)

All 20 failures and 22 refusals listed in the snapshot above were addressed in w103 (changes applied on top of `4c03be2`, not committed). Verified per-file in a fresh scratch copy with `blood test` (all listed files now pass, 0 failed / 0 refused):

- **Stale test expectations corrected against three.js r189dev** (no semantic weakening): `HalftonePass_tests` (rotateR/G/B = PI/12 ×1/×2/×3), `RenderTransitionPass_tests` (useTexture=1, threshold=0.1), `OutlinePass_tests` (needsSwap=false; cache keyed by mesh ids in a scene; visibility cache stores original `true`), `SSAARenderPass_tests` (jitter level 3 = 8, level 4 = 16; hex literal typed), `TexturePass_tests` (opacity uniform is written at render(), constructor keeps CopyShader default 1.0), `UnrealBloomPass_tests` (ShaderMaterial names are "", tint flatten = 3/entry), `ClearPass_tests` (hex literal typed), `HTMLTexture_tests` (Texture.copy bumps version 1→2), `TextureSource_tests` (`mut target`), `MaterialX_tests` (PMREMNode.setup returns Some(vec3)), `WGSLNodeBuilder_tests` (MSAA `textureDimensions( ms )` has no level arg), `MotionBlur/TRAA/SSR/SSSNode_tests` (pass `.node` Node to Node-typed args; `mbColor = ( mbColor +`), `TileShadowNode_tests` (no `int(` cast; check shadowCoord vec3), `ARButton/VRButton_tests` (secure-context message href → immersiveweb.dev; http: → https:), `OculusHandPointerModel_tests` (pinch/far state per reference; `setPositionVector3`), `XREstimatedLight_tests` (copies are data[4]/data[8]), `XRHandMeshModel_tests` (string interpolation).
- **Source fixes**: `NodeBuilder.blood` — added `clipping_union_planes`, `clipping_intersection_planes`, `clipping_hardware`, `clip_distance_count`, `camera_is_array_camera` (ClippingNode_tests now compile/pass). `PropertyNode.blood` — unnamed property passes `.None` (not `Some("")`) to `getVarFromNode`/`getVaryingFromNode` so `select()` emits a real `nodeVarN` target instead of `vec3(0.0)` const. `OutlineNode.blood` — edge-detection stack emits c1..c4 sample vars. `SSSNode.blood` — `Matrix4.new()` → `Matrix4.IDENTITY` (was 16-arg arity refusal). `SSRNode.blood` — `_copyMaterial = ssr_tex.node`. `FSR1Node.blood` — build_easu rewritten to stack + `addAssign` (mirrors three.js; eliminates exponential node cloning → no more timeout). `TileShadowNode.blood` — `vec4_4` → `vec4_w` (vec3,float), clone tileCoord. `WebGLNodesHandler.blood` — clone sceneContexts entry before mutation, clone owned params/strings, `pop() ?? fallback` for renderFrames/renderStack. `XRHandModelFactory.blood` — `@derive(Copy, Eq)` on `HandProfileKind`.
- **PhysicalLightingModel transmission / dispersion**: `PhysicalLightingModel.blood` — `getIBLVolumeRefraction` now emits its dispersion statements through one StackNode with `element(i).assign(...)` (as in three.js) instead of rebinding vars / repeated `addToStack` deep clones. `TextureBicubic.blood` — `textureBicubicLevel` takes the LOD sizes from a uv-stripped texture snapshot (`bicubic_texture_size`): the w104 `TextureSize` arm embeds its texture node, so keeping the full uv chain inside the size node made the bicubic weight/tap DAG explode when deep-cloned. Both PhysicalLightingModel timeout cases and `TextureBicubic_tests` pass (15/15 and 2/2).
- **Already green on current shared HEAD (no edit needed)**: `WebGLRendererFramePath_tests` (4/4 pass).
- Untouched (w102-owned): `DenoiseNode.blood`, `TemporalReprojectNode.blood`, `GTAONode.blood`, `SSGINode.blood`.

Remaining failures from the snapshot list: **none** in the files re-verified by w103. The only snapshot items not re-checked as a whole area are the unchanged areas; a full-package rerun is out of scope for this agent.
