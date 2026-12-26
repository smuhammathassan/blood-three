# AUDIT-57 — w213-perf23C (perf round 23C), independent read-only audit

Repo `/Users/muhammadhassan/blood-three` @ `7bdf134` (scratch copy byte-identical to that commit for
all `src/renderers/**` touched files; sha1 of `WebGLRendererPipeline.blood` = `4c16…c5cc`, same as
`git show 7bdf134:`). Scratch: `…/T/opencode/agents/audit-57` (deleted after this report). All `blood`
runs one-at-a-time under `perl alarm 240/300`, PATH `$HOME/.blood/bin` only.

## Verdict summary

| # | Item | Verdict |
|---|---|---|
| 1 | renderPipeline/renderScene in-place list, scratch material, views | PASS (no P0/P1); P2: scratch `version` drift on alphaTest |
| 2 | light payload `valueVersion` | P1 (pre-existing, exposed by the new fast path): `WebGLLights.setup` appends, so the fast path never fires with lights and light values go stale |
| 3 | WebGLUniforms views / full_name cache / sentinels | **P1 (new)**: view upload path corrupts array + mat2 uniforms; full_name cache OK; sentinels OK |
| 4 | `geometryAttributeKeyCached` in WebGLGeometries.update | PASS; P2 note: content mutation without `version` bump is now stale |
| 5 | bench / checksums / tests | PASS (all claims reproduced) |

## 1. Findings

### P1-NEW — uniform upload view path zeroes/truncates array-of-scalar/vec2/vec3/vec4 and mat2 uniforms
Files: `src/renderers/webgl/WebGLUniforms.blood`
- `uploadUniformView` `:1684-1717` turns `.F64Vec` of flat length 1/2/3/4/9/16 into **fixed** inputs
  (`f64`, `vec2_fixed`, `vec3_fixed`, `vec4_fixed`, `mat3_fixed`, `mat4_fixed`) → `v.nums` is empty,
  `v.has_fixed = true`.
- `applySetterView` (`:772`) never looks at `v.fixed` for pure-array setters:
  `:964-966` `.V1fArray => uniform1fv(addr, flatten_v_to_f32(v.nums, 1, 1))` (only **one** float, and
  `:683-693 flatten_v_to_f32` reads `v.nums` only → fixed payload becomes `[0.0]`),
  `:967-975` `.V2fArray/.V3fArray/.V4fArray => flatten_v_to_f32(v.nums, n.size, k)` → zeros for fixed,
  `:991` `_ =>` falls back to owned `applySetter`, whose `.M2` (`:1133-1134`) and `.M2Array`
  (`:1287-1288`) use `flatten(v.nums, …)` → zeros for fixed.
- Old path (`UniformInput.from_uniform` → `UniformInput.vec(xs.clone())`, owned `applySetter`
  `:1275-1290`, `:1133`) uploaded all elements correctly; `V1fArray` also lost `n.size` here.
- Repro (scratch probe `PROBE57_tests.blood`, ShaderMaterial uniforms through `registerMeshShader` +
  `renderPipeline`, stub GL record `gl_rec_uniform_value`):
  - PASS controls: `float uScalar=0.25`, `vec3`, `mat3`, `mat4`, `int arr[3]`, `vec2 arr[3]` (len 6).
  - FAIL: `uniform float uArr[3]` `[.11,.22,.33]` (len 3 → fixed → zeros), `uniform float uBig[6]`
    (len 6 → nums → only 1 value uploaded), `uniform vec2 uV2[2]` (len 4 → fixed → zeros),
    `uniform vec3 uA3[3]` (len 9 → mat3_fixed → zeros), `uniform vec4 uA4[4]` (len 16 → mat4_fixed →
    zeros), `uniform mat2 uM2` `[1,2,3,4]` (len 4 → vec4_fixed → zeros).
  - Rule: any `uniform float x[N]` N≥2 is wrong; vec2 arr[2], vec3 arr[3], vec4 arr[4], mat2, mat2 arr are wrong.
- Fix: in `applySetterView` handle `v.has_fixed` for `.V1fArray/.V2fArray/.V3fArray/.V4fArray/.M2/.M2Array`
  (e.g. `if v.has_fixed { applySetter(mut n, move ctx, uniformInputOwnedFromView(v), mut textures); return }`
  and `.V1fArray => uniform1fv(…, flatten_v_to_f32(v.nums, max(n.size,1), 1))`). Add unit tests for
  `uniform float a[3]`, `float a[6]`, `vec2 b[2]`, `mat2` through `uploadNode` (none exist today:
  `WebGLUniforms_tests.blood` has no `uploadNode`/`applySetterView` test).
- Not a regression: `.V1f` now uploads `xs[0]` for a 1-element array (old path uploaded 0.0) — matches three.js.

### P1-PRE (amplified by item 2) — `WebGLLights.setup` appends to `state.*` instead of index-assign
File: `src/renderers/webgl/WebGLLights.blood` `:487-489, 492, 503, 520-521, 531, 549-550, 554, 562`
(`l.state.directional.push(u)` …), truncate only inside the layout-hash branch `:583-621`.
three.js (`WebGLLights.js:334` `state.directional[directionalLength] = uniforms`) assigns by index.
Effects (probes `PROBE57B_tests.blood` P57B-1, `PROBE57C_tests.blood` P57C-1):
- `setup()` twice with the same layout (1 directional light, intensity 1.0 → 2.0): `state.directional.len()`
  becomes 2 (assert `== 1` fails at P57C-1:25) and `state.directional[0].color.r` stays 0.2 (P57B-1:53).
  `setupView` writes index 0 (direction/position) only, so color/intensity/distance/decay/coneCos/
  shadow bias/radius of the first N entries are frozen at the first frame after a layout change.
  Emitted `directionalLights[0].color` stays 0.2 after the intensity change (never reaches 0.4).
- Arrays grow by one full light set per `setup()` call (per frame) → unbounded memory.
- `ensureLightPayload` (`WebGLRendererPipeline.blood:3594-3617`) `valueVersion` fast return (`:3597`)
  **never fires while any light exists**: `fillLightSnapshot` length grows every frame → `mutChanged`
  always true → payload rebuilt every frame with ever-larger arrays. The fullframe bench scene has
  5 lights, so its alloc/byte numbers include that rebuild (measured 1196/4124 still match the claim).
- Fix: in `setup()` assign by index (helper: `if i < v.len() { v[i] = u } else { v.push(u) }`) for
  directional/spot/rectArea/point/hemi and the shadow/map/matrix vectors; or `truncate(0)` all of them
  at the top of `setup()`. Add a `WebGLLights_tests` case: setup twice, assert lengths unchanged and
  values updated. (`valueVersion` bump sites themselves are correct: `setup` `:622`, `setupView` `:685`,
  `applyShadowMapTextureToLights` `WebGLRendererPipeline.blood:6556`; those are the only writers of
  `lights.state.*` in `src/`; `p.lights` is never replaced after construction.)

### P2 — scratch material `version` drifts when `alphaTest` toggles (perf regression)
Files: `WebGLRendererPipeline.blood:672-676` (`copyMaterialInto`), `src/materials/Material.blood:122-176`
(`to_copy` ends with `m.setAlphaTest(source.alphaTest)`), `Material.blood:178-181` (setAlphaTest bumps
`version` on crossing zero). `to_copy` does not copy `version`, so the scratch keeps its old version;
interleaving an `alphaTest>0` material with a `alphaTest==0` material bumps `scratch.version` on every
draw → `pv.version` never matches (`:4078`) → `mutNeedsProgramChange = true` → `getProgram` + full props
copy per draw (`:4110-4112`). Fresh `copyMaterial` had stable version 0/1 → cache hits.
Fix: `let v = c.version; c.to_copy(m); c.version = v` (or `c.version = 0`) in `copyMaterialInto`.
(Field completeness vs `copyMaterial` is otherwise identical: id, type, all `to_copy` fields; uuid/
dispatcher/version are not copied by either.)

### P2 (note) — geometry memo trusts `version`
`WebGLAttributes.blood:225-347` (`fingerprintFor` memo keyed on version/itemSize/count/normalized/
gpuType/arrayKind/arrayLen) + `WebGLGeometries.blood:144`. Mutating an attribute array in place
without bumping `version` now keeps the old key → old GL buffer (before, the content hash produced a
new key/buffer). This matches three.js (`needsUpdate` required) and re-registration invalidates the
memo (`WebGLRendererPipeline.blood:968`); version bump + new data re-uploads (probe P57B-4 passes,
`kind==20` upload seen). Suggest a one-line doc/test asserting "in-place mutation without version bump
is not observed".

## 2. Item 1 — verified OK (static + probes)
- `renderPipeline` `:7368-7375`: `init()`/`finish()` on the stored list in place = clone+init/assign.
  `renderListStack.push(listIdx)` (`:7371`) happens before projectObject/shadow/background/renderScene,
  so a re-entrant `render()` (onBeforeRender hook, PMREM pass, cube face) gets `renderCallDepth = L+1`
  → a different index (`WebGLRenderLists.get` only appends, never reuses indices). `renderScene`
  `:4666-4695` takes the list, has no early return/panic path after the take, and puts it back at the
  same index; the registry slot is a default empty list only while renderObjects runs — readers of
  `p.renderLists.items[currentRenderList]` (`pipelineHasEnvConsumer`, `pipelineEnvMapSourcesFor`
  `:4875-4960`) are only called from `renderBackground` (before renderScene / inside transmission pass
  before renderScene), not during renderObjects.
- transmission pass `:7408-7421` clones buckets only when transmissive is non-empty (equivalent);
  `renderTransmissionPass` passes moved `Vec`s into `renderObjects(view …)`.
- scratch material `:2584-2629`: swap-in/out, `drawMaterialInUse` guards nested draws (copyMaterial
  fallback), flag cleared and scratch restored after the draw; double-pass transparent copies via
  `copyMaterial` (owned) — probe P57B-3: 3 draws (2 for DoubleSide transparent + 1) and
  `drawMaterialInUse == false` after render. `renderObjectDraw`/`renderBufferDirectFull`/`setProgram`/
  `spRefreshMaterial`/`spShaderUniformsNeedUpdate`/`WebGLState.setMaterial` only read the view; all
  write-backs (`receiveShadow`, `mutProps`, shader uniforms) go through the pipeline registry keyed by
  `material.id`, which the scratch carries. `getProgram(material)` still takes an owned copy (cold path).

## 3. Item 3 — full_name cache / sentinels verified OK
- `nodeFullName` `:1629-1642`: cache keyed by `full_prefix == prefix`; node `id` is immutable after
  parse (no `.id =` on nodes), nodes are per-program (`take/putUniformsAt` move the same program's
  seq), nested structs pass `prefix` from the parent's id → cached value cannot be wrong for another
  program. `uploadNode` `:1644-1677` passes `full.clone()` as child prefix (no aliasing).
- Sentinels `:77-81` `0xE000000000000001..05`: distinct from `DFG_LUT_TEXTURE_ID 0xDF60…` and from
  real ids (u64 from 1; unreachable). Unregistered sentinel → `resolveMaterialTextureRef` None →
  `replayTextureUnits` `:3924-3927` `bindTexture(target, 0)`. Tests updated (`WebGLUniforms_tests`
  14/14).

## 4. Item 5 — benches & tests (scratch, bounded)
- `bench_fullframe.main`: checksums `0.435 / -0.682 / 36.435 / 701.610 / 1671.870 / 1852.350` —
  identical. Full frame off: allocs 1196, bytes 1,246,816 (1.25 MB), calls 1185, tris 54544.
  On: allocs 4124, bytes 2,062,696 (2.06 MB), calls 1313, tris 60432. All claims match.
- `bench_render.main`: checksums 100 / 1000 / 600 / 100; projectObject+sort 100 = 0.42 allocs/op,
  renderObjects(100) = 55.7 allocs/op.
- `THREE_GL_STUB=1 BENCH_RASTER_SET=merged bench_raster.main`: merged 640x360 off steady median
  0.037 ms (min 0.034), on 0.051 ms (min 0.049) — consistent with the ~0.044 ms claim under load.
- Tests (one `blood test` at a time, `alarm 240`): Pipeline 36/36, Renderer 16/16, AUDIT33 15/15,
  FramePath 5/5, Gaps 9/9, QuadPass 24/24, ShadowGpu 3/3, TargetShadow 2/2, ShadowMap 17/17,
  Pmrem 17/17, Programs 16/16, Uniforms 14/14, Attributes 6/6, Materials 11/11, RenderLists 15/15,
  BindingStates 11/11, State 8/8, Lights 9/9, Geometries 5/5, ShaderValidity 12/12 — all pass.
  Dirs: `src/renderers/webgl` 244/244, `src/renderers/common` 183/183 (scratch copy also carried
  later-committed common tests; the w213 tree count was 170). Tests are green **because none of them
  drives `uploadNode`/`applySetterView` with array/mat2 uniforms** (P1-NEW passes all of them).

## 5. Suggested fixes (priority order)
1. **P1-NEW** `WebGLUniforms.blood:964-991`: make `applySetterView` array setters honour `v.has_fixed`
   (delegate to owned `applySetter`, or `f_at_v`), and `V1fArray` use `max(n.size,1)` blocks; add
   upload-path unit tests (`uniform float a[3]`, `float a[6]`, `vec2 b[2]`, `mat2`).
2. **P1-PRE** `WebGLLights.blood:487-562`: index-assign (or truncate(0) first) instead of `push` in
   `setup()`; test setup-twice length/value stability; then the `valueVersion` fast path in
   `ensureLightPayload` actually engages for lit scenes.
3. **P2** `WebGLRendererPipeline.blood:672-676`: preserve/zero `c.version` around `to_copy` in
   `copyMaterialInto`.
4. **P2** document/test that `geometryAttributeKeyCached` requires a `version` bump for in-place edits.
