# AUDIT-59 — w230-a57fix (c7037f4) + w238-geodispose (239b0a8)

Independent read-only audit. Scratch copy: `.../agents/audit-59` (deleted after report).
Reference: three.js dev `src/renderers/webgl/WebGLLights.js`, `WebGLUniforms.js`.
Probes lived only in the scratch tree (`src/renderers/Audit59Probe_tests.blood`), never in the repo.

## Verdict summary

| Area | Result |
|---|---|
| 1. WebGLLights.setup truncate(0)+push | **PASS for the fix itself** (lengths == layout for all arrays except `spotLightMatrix` quirk below; no growth; shrink works; version hash still bumps; valueVersion/payload cache live-updates verified through emitted GL uniforms). **One P1 pre-existing bug found in setupView** (sort/index mismatch, reproduced through `render()`). |
| 2. WebGLUniforms fixed-input array/mat uploads | **PASS for all types probed** (scalar/vec/mat/arrays, owned vs view, fixed mat3/mat4/mat2). **One P2 bug in V1fArray** (1-element F64Vec uploads nothing). |
| 2b. copyMaterialInto version restore | **P1 REGRESSION**: freezing the scratch material version also discards the *source* material's version, so `material.needsUpdate` / `setAlphaTest` crossing zero never recompiles the program any more. Reproduced; fix verified. |
| 3. WebGLGeometries.destroyGeometryById + removeByPrefix | **PASS** (only `<id>/` keys deleted, stale fingerprints + wireframe + index removed, memo invalidated, re-register re-uploads, no double delete). **P2 pre-existing**: double dispose / untracked dispose decrements `info.memory.geometries`; id-0 geometry keys (`geometryCacheKey` hash) are not matched by `"0/"`. |
| 4. Test suites (all requested) | **ALL PASS** (see table). |
| Benches (fullframe / render) | **PASS**, checksums unchanged, alloc/byte claims confirmed (before measured in scratch with pre-fix files). |

---

## P1-1 (REGRESSION from c7037f4) — copyMaterialInto drops source `material.version`

**Where:** `src/renderers/WebGLRendererPipeline.blood:672-681` (`copyMaterialInto`), gating at `:4083-4124` (`setProgram`: `if pv.hasVersion && material.version == pv.version { ... } else { mutNeedsProgramChange = true; setPropsVersion(mut p, material.id, material.version) }`).

**What happens:** `copyMaterialInto` saves the scratch material's old version, calls `to_copy(m)`, and restores the scratch version. `Material.to_copy` does not copy `version`, so the scratch material's version is a constant (0) forever, and `setProgram` records `pv.version = 0` for that material id. The real (registered) material's version is never seen by the draw path. Before c7037f4 the scratch version at least bumped when `alphaTest` crossed zero (the oscillation the commit wanted to remove); now *no* version change reaches `getProgram`.

**Reproduction (probe, renderer-level, passed before the fix, fails after):**
1. `MeshBasicMaterial` alphaTest 0, `registerMeshWithMaterialParams(mesh, materialParamsForBase(mat))`, `render()` → `p.programs.programs.len() == 1`.
2. `mat.setAlphaTest(0.5)` (version 0→1), re-register with updated params (`mp.alphaTest = 0.5`), `render()` → programs still `1` (expected 2: `USE_ALPHATEST` define / new cache key).
   - With the `c.version = v` line removed: passes (recompiles).
   - So this is a behavioural regression, not just a theoretical one. Same applies to any `material.needsUpdate()` (e.g. `defines`, `side`-driven params, etc.) once params are re-registered.

**Suggested fix (verified in scratch, probe passes and caching stays stable):**
```blood
pub fn copyMaterialInto(mut c: three.materials.Material, m: three.materials.Material) {
    c.id = m.id
    if c.type != m.type { c.type = m.type.clone() }
    c.to_copy(m)
    c.version = m.version      // propagate source version instead of restoring scratch's
}
```
`m.version` only changes when the user bumps it (to_copy's `setAlphaTest` side bump is overwritten), so the scratch version is stable for unchanged materials and tracks legitimate source changes.

---

## P1-2 (pre-existing, in audited area) — WebGLLights.setupView indexes by unsorted light order

**Where:** `src/renderers/webgl/WebGLLights.blood:461-463` (`setup` sorts its `lights` parameter copy), `:657-703` (`setupView` walks `lights` in given order and writes `state.directional[directionalLength]`, `state.spot[...]`, …); callers `src/renderers/WebGLRendererPipeline.blood:6886-6920` build `mutInputs` from `renderStates.lightsArray` (traversal order) for both `setup` and `setupView`.

**What happens:** `setup` fills `state.directional` in *sorted* order (shadow casters first, then mapped); `setupView` writes view-space `direction`/`position` into the same arrays using the *unsorted* `lightsArray` order. Colors/positions from `setup` and directions from `setupView` belong to different lights whenever the sort is non-trivial (e.g. a non-shadow directional light traversed before a shadow-casting one). Same for `spot`/`rectArea`/`point`/`hemi` when the order changes.

**Reproduction (probe through `render()`):** register directional A (red, pos (5,0,0), `castShadow=false`) first, directional B (blue, pos (0,5,0), `castShadow=true`) second; standard box mesh; render. Result: `state.directional[0]` is blue, `[1]` is red, but emitted `directionalLights[0].direction = (1,0,0)` (A's) and `directionalLights[1].direction = (0,1,0)` (B's). Expected slot 0 → (0,1,0), slot 1 → (1,0,0).

**Suggested fix:** in `WebGLRenderer.setupLightsView` sort `mutInputs` with `WebGLLights.shadowCastingAndTexturingLightsFirst` before `lights.setupView(...)` (or persist the sorted order in the render state and use it in both calls). Also add a multi-light `setup`+`setupView` test to `WebGLLights_tests.blood`.

---

## P2-1 — V1fArray: 1-element `F64Vec` uploads nothing (`uploadUniformView` collapses it to scalar `.F64`)

**Where:** `src/renderers/webgl/WebGLUniforms.blood:1723-1724` (`if n == 1u64 { UniformInput.f64(xs[0]) }`), `:985-993` and `:1302-1310` (`.V1fArray` branches only special-case `has_fixed && nums.len()==0`, else `to_f32(v.nums)`).

**What happens:** a material/core uniform value `F64Vec([x])` targeting a pure-array uniform (`uniform float w[1]`, GL reports `w[0]` size 1 → `V1fArray`) becomes `UniformInput.f64(x)` (nums empty, no fixed) → `to_f32(empty)` → `uniform1fv(addr, [])` → no value uploaded (stub records count 0, `gl_rec_uniform_value("w[0]",0) == -1`). Same for `uniform float w[3]` with a 1-element value (uploads nothing instead of 1 value). three.js `setValueV1fArray` passes the array through (`uniform1fv(addr, [x])`). Fixed payloads (vec2/vec3/vec4 → float[2/3/N]) work correctly (probed).

**Suggested fix:** in both `.V1fArray` branches handle scalar: `if v.nums.len() > 0 { to_f32(v.nums) } else if v.kind == .F64 { /* one float v.f */ } else { flatten_v_to_f32(v, array_blocks(n), 1) }`; or in `uploadUniformView` keep `n == 1` as `UniformInput.vec([xs[0]])` when the target is a pure array (simpler: add a fixed-1 constructor / keep `nums` for len 1).

**Other P2 notes (Uniforms):**
- `array_blocks` (`:709-714`) returns `1` when `size == 0`. Real active uniforms always have `size >= 1`, so only synthetic nodes hit it; for a size-0 `vec2` array with 4 flat values Blood now uploads 2 values where three.js uploads 4. Informational.
- `flatten_v_to_f32` pads with zeros when `nums` is shorter than `size*blockSize` (three.js uploads only the supplied flat length; GL leaves the tail untouched). Pre-existing behaviour for `n.size>0`; no OOB (fixed reads clamp at 16).
- Everything else probed passes: `setValue` vs `setValueView` for f/i/ui/bool, vec2/3/4, mat2/3/4 (fixed + owned), float[3], vec2[2], vec4[4], mat2[2], mat4[2], int[3], uint[3], bool[3], structured `lights[0/1]` fields, sampler arrays untouched.

---

## P2-2 — destroyGeometryById memory counter: double dispose / untracked dispose undercounts

**Where:** `src/renderers/webgl/WebGLGeometries.blood:87-89` (`if info.memory.geometries > 0 { info.memory.geometries -= 1 }` unconditional on the geometry actually being tracked; pre-existing, not from 239b0a8).

**Reproduction (probe):** track geo31 and geo32 (`memory.geometries == 2`), `onGeometryDispose(geo31)` → 1, `onGeometryDispose(geo31)` again → 0 (expected 1). Same for `destroyGeometry`/`destroyGeometryById` on an id never passed to `get()`.
**Suggested fix:** only decrement (and only insert into `geometryAttributes`/`geometryHasIndex`) when `g.geometries.contains(geometryId)`; make `destroyGeometryById` a no-op when the id is not tracked.

**id-0 limitation (as documented):** `geometryCacheKey` (`WebGLAttributes.blood:144-160`) keys id-0 geometries by a content hash `"<h>/..."`, while `destroyGeometryById(0)` removes `"0/#index"`, `"0/<name>"` and prefix `"0/"` → id-0 geometry buffers are never freed by dispose. In the renderer path `upsertGeometry` assigns `GEOMETRY_SYNTHETIC_ID_BASE|h` as `geo.id`, so this only bites direct `WebGLGeometries`/`WebGLAttributes` users. Note in docs or key by `geometryCacheKey` consistently.

**Verified good (probe):** after `update` (fp0), version bump + `update` (fp1, stale fp0 key remains), index key, wireframe key → `onGeometryDispose` leaves `attrs.buffers.len() == 0`, `geoFpMemo` empty, maps/order/wireframeAttributes cleared, VAO states released; re-`get` + `update` re-creates the buffer and memory counter returns to 1. `removeByPrefix` (`WebGLAttributes.blood:601-615`) matches only `"<id>/"` (object keys are `"o<id>/"`, so no cross-deletion), snapshot keys, removes each key once; the later `attributes.remove(wireframeKey)` is a harmless no-op (no double delete).

---

## P2-3 — applyShadowMapTextureToLights write-back is wiped by setup's truncate(0) for shadow lights not registered as LightInput

**Where:** `src/renderers/WebGLRendererPipeline.blood:6525-6561` (grows `lights.state.*ShadowMap`/`Shadow`/`Matrix` for a shadow light "not registered as a LightInput"), `WebGLLights.blood:469-483` (truncate(0) every setup).
**Behaviour change:** in `renderPipeline` the shadow pass runs before `setupLights`, so any entry appended for a light absent from `lightsArray` is dropped again by `setup` in the same frame. For registered lights this is fine (renderShadowMap syncs `LightInput.shadow`; verified by probe that shadowBias/-NormalBias/radius/mapSize reach emitted uniforms and survive frame-to-frame changes and light removal). For shadow-only registrations (`registerShadowLight` without `registerLight`) the shadow-map sampler no longer reaches the main pass at all (previously it leaked in as a stale trailing entry — itself wrong). Note in docs, or have `setup` retain entries for shadow-only lights.

## P2-4 — `state.spotLightMatrix.len()` can exceed the layout count when some spots have neither shadow nor map

**Where:** `WebGLLights.blood:532` (push per spot) + `:625-627` (truncate to `numSpotShadows + numSpotMaps - numSpotLightShadowsWithMaps` only inside the hash-change branch).
Probe: spots [shadow+map, plain] → 1st setup len 1 (hash changed), 2nd setup len 2 (hash unchanged). This mirrors three.js (`state.spotLightMatrix[spotLength] = ...` grows the array on the second frame too), so not a port regression, but it contradicts the commit's "length equals layout count" invariant; `fillLightSnapshot`/`buildLightPayload` then include the extra identity matrix. Harmless for GL (upload beyond declared `mat4[N]` is ignored). Optional fix: truncate `spotLightMatrix` to `spotMatrices` on every setup.

---

## 1. WebGLLights.setup — details verified

- All 15 arrays truncated at `:469-483`; loop pushes; hash block `:601-641` unchanged (copies `l.state.hash` before mutating — `LightHash` is Copy, so comparisons use the previous layout). `numSpotLightShadowsWithMaps` can only change when `numSpotShadows`/`numSpotMaps` change, both in the hash.
- Probe: 2 point shadows + 1 spot shadow+map + hemi + rectArea → after 2nd setup lengths stable (point 2/2/2/2, spot 1/1/1/1/1, hemi 1, rectArea 1), `valueVersion` strictly increases each setup; removing to a single non-shadow point shrinks every shadow/spot/hemi/rectArea array to 0; `setupView` after shrink works.
- `valueVersion` (`:642`, `:705`, and `applyShadowMapTextureToLights:6561`): `ensureLightPayload` (`:3599-3625`) snapshot includes version, ambient, all light struct fields, shadow structs (incl. mapSize, point near/far), matrices, spotLightMap, shadow-map ids; probes through `render()` confirmed emitted uniforms update on color/intensity/position/distance/decay/angle/penumbra changes and shadow bias/normalBias/radius changes, and shrink on removal.
- No other consumer reads `lights.state.*` lengths (`WebGLMaterials/Programs/ShadowMap/RenderStates` have zero references); pipeline consumers (`lightCountsOf:2947`, `fillLightSnapshot:3355`, `buildLightPayload:3454`, `spUploadShadowMaps:4246`) are consistent with the new exact lengths.
- Minor: `rectAreaLTC1/2` are not cleared when rectArea count drops to 0 (same as three.js).

## 4. Tests run (scratch copy, `blood test <path>`, alarm 240)

| suite | picked/passed | suite | picked/passed |
|---|---|---|---|
| src/renderers/webgl (dir) | 279/279 | WebGLPrograms | 16/16 |
| Pipeline | 36/36 | WebGLUniforms | 18/18 |
| AUDIT33 | 15/15 | WebGLAttributes | 6/6 |
| FramePath | 5/5 | WebGLMaterials | 11/11 |
| Gaps | 9/9 | WebGLRenderLists | 15/15 |
| QuadPass | 24/24 | WebGLBindingStates | 11/11 |
| ShadowGpu | 3/3 | WebGLState | 18/18 |
| TargetShadow | 2/2 | WebGLLights | 9/9 |
| ShadowMap | 20/20 | WebGLGeometries | 11/11 |
| Pmrem | 17/17 | ShaderValidity | 12/12 |
| renderers/common (dir) | 183/183 | src/lights | 35/35 |
| src/objects | 103/103 | src/scenes | 14/14 |

No failures/refusals. (WebGLLights 9, ShadowMap 20, Uniforms 18 as counted in this tree.)

## 4b. Benches (scratch copy, `sh bench/run.sh fullframe` / `render`, alarm 300)

fullframe (after fix): checksums `0.435 / -0.682 / 36.435 / 701.610 / 1671.870 / 1852.350` (identical to docs/RESULTS).
- shadows off: allocs/frame **961**, bytes/frame **1,026,696** (≈1.03 MB)
- shadows on: allocs/frame **1797**, bytes/frame **1,159,248** (≈1.16 MB)
Pre-fix files restored from `c7037f4^` into scratch: off **1222 allocs / 1,248,496 B**, on **4150 allocs / 2,064,440 B**, same checksums. (Commit's 1196 / 4124 vs measured 1222 / 4150 — same delta, small run-to-run/env difference; direction and magnitudes confirmed.)
render_bench: `projectObject 100` 0.420 allocs/op checksum 100.000; `projectObject 1000` 4.350 checksum 1000.000; `renderObjects 100` 55.720 checksum 600.000; `renderBufferDirectFull` 1.360 checksum 100.000 — checksums match, all lower than the round-4 numbers in RESULTS.md.

## Files/lines referenced
- src/renderers/WebGLRendererPipeline.blood:672-681, 4083-4124, 6525-6561, 6886-6920
- src/renderers/webgl/WebGLLights.blood:446-643, 647-706
- src/renderers/webgl/WebGLUniforms.blood:709-714, 985-993, 1302-1310, 1715-1750
- src/renderers/webgl/WebGLGeometries.blood:54-90
- src/renderers/webgl/WebGLAttributes.blood:144-160, 344-350, 601-615
