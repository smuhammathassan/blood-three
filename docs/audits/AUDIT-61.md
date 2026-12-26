# AUDIT-61 — fix wave w246/w248/w249/w250-w251/w243-w247 (independent read-only audit)

Repo: `/Users/muhammadhassan/blood-three` @ `7115f6b` (w255-docs7, includes w246 `1cef156`, w248 `0dca39d`, w251 `b1ee756`, w243 `f6f67a9`).
Scratch copy: `.../agents/audit-61` (fresh rsync of HEAD, no `.git`); compiler `$HOME/.blood/bin/blood`; every run wrapped in `perl -e 'alarm 240|300; exec @ARGV'`, one command at a time.
Verdict: **source fixes are correct; HEAD test tree is RED in `src/renderers/webgpu/nodes` (89/92) and `WebGLRendererPmrem_tests` (15/17).** One real (minor) code defect introduced by w246 (duplicate vertex varying assignments). No P0.

## 1. Test results (scratch copy, HEAD `7115f6b`)

| area | picked | passed | failed | refused | note |
|---|---|---|---|---|---|
| src/renderers/webgl | 294 | 294 | 0 | 0 | PASS (33 cached) |
| WebGLRendererPipeline_tests | 41 | 41 | 0 | 0 | PASS (incl. 3 new w248 probes) |
| src/renderers/common | 183 | 183 | 0 | 0 | PASS |
| webgl/WebGLLights_tests | 13 | 13 | 0 | 0 | PASS (+2 new) |
| webgl/WebGLUniforms_tests | 20 | 20 | 0 | 0 | PASS (+1 new) |
| webgl/WebGLGeometries_tests | 16 | 16 | 0 | 0 | PASS (+1 new) |
| WebGLRendererPmrem_tests | 17 | 15 | **2** | 0 | **FAIL** — stale tests, see §5 |
| src/renderers/webgpu/nodes | 92 | 89 | **3** | 0 | **FAIL** — stale w237 tests broken by w246, see §1.1 |
| WGSLNodeBuilder_tests / _graph_tests | 29 / 5 | 29 / 5 | 0 | 0 | PASS |
| src/nodes | 555 | 555 | 0 | 0 | PASS |
| materials/nodes | 78 | 78 | 0 | 0 | PASS |
| src/materials | 116 | 116 | 0 | 0 | PASS |
| src/textures | 77 | 77 | 0 | 0 | PASS |
| generators/city (dir) | 29 | 29 | 0 | 0 | PASS (VehicleAndPeople 6/6, F32Contract 10/10, Skyscraper 6/6, StreetFurniture 7/7) |
| CityGenerator_tests | 6 | 6 | 0 | 0 | PASS |
| Tree / Forest / Terrain | 4 / 3 / 4 | all | 0 | 0 | PASS → generators total 46/46 |
| environments | 8 | 8 | 0 | 0 | PASS (RoomEnvironment exact f32) |
| ShaderValidity_tests | 12 | 12 | 0 | 0 | PASS |
| WebGLRendererQuadPass_tests | 24 | 24 | 0 | 0 | PASS |

`bench_webgpu` (release, scratch): all checksums match — basic `2302142040`, standard `2190910860`, physical `1461277740`, physical-all `730560930`, frame render `1020` (basic 173 µs/790 allocs/op; standard 19.1 ms; physical 21.7 ms; physical-all 52.6 ms). **PASS** (perf/alloc of w246 auto-flow: no checksum change; the extra fragment-root walk shows only as part of the 790 allocs/op basic figure, no baseline in this audit).

## 2. Findings

### P1-1 — HEAD test suite is red: 3 `WGSLNodeGraph_tests` (w237-wgsluv) fail after w246 auto-flow
- Files/lines: `src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood:966` (`@binding( 1 ) @group( 0 ) var matcap_sampler`), `:1033` (`bindingAllocations.len() == 3` → got 4), `:1064` (`textureSample( matcap, matcap_sampler, vec2<f32>( node`).
- Repro: `blood test src/renderers/webgpu/nodes/WGSLNodeGraph_tests.blood` → 37/40; whole dir 89/92.
- Cause (not a source bug, stale expectations): with auto-flow the vertex stage now builds `positionView` → registers the `render` group (order 0) before the `object` group (order 1) is sorted, so the matcap texture (group `object`) is now correctly `@group( 1 ) @binding( 1/2 )` and vertex has 2 group bindings → `bindingAllocations.len() == 4` (was 3 when vertex only had `object`). `:1064` fails because inside a `get_uv_node` scope `no_cache_depth > 0` disables the cache **lookup** too, so `sharedA` is re-expanded (`vec2<f32>( ( 2.0 + 1.0 ), ( 2.0 + 1.0 ) )`) instead of reusing `let node18` (correct value, WGSL valid).
- Fix: update the 3 tests (`@group( 1 )`, 4 allocations; and either accept re-expansion or see P2-3). These were not updated in w246 (no WGSL tests were added by w246 at all, see P2-2).

### P2-1 — w246 auto-flow emits duplicate vertex varying assignments (`graphBuildVarying` re-enters for already-assigned varyings)
- Files/lines: `src/renderers/webgpu/nodes/WGSLNodeGraph.blood:1745-1767` (`graphBuildVarying` never checks `vertex_assigned_varyings`), `:1805-1829` (`graphAutoFlowFragmentVaryings` checks only the top-level collected varying).
- Repro (scratch probe, MeshMatcapNodeMaterial graph, `graphTestClip()` vertex root): vertex `main` contains
  `varyings.positionLocal = position;` **×3** and `varyings.v_clipSpace = ( render.cameraProjectionMatrix * vec4<f32>( varyings.positionLocal, 1.0 ) );` **×2**.
  Auto-flow builds `v_positionViewDirection` → child `positionView` → builds the `v_clipSpace` Varying node again → its child builds `positionLocal` again.
- Impact: redundant vertex ALU (clip-space transform done twice), no semantic change for pure varying children (WGSL is valid; ShaderValidity 12/12 passes), but a varying whose child contains a `Var`/`Assign` side effect would execute twice. three.js assigns each varying once.
- Fix: in `graphBuildVarying`, vertex branch: `if g.vertex_assigned_varyings.contains(v.var.name) { return g.builder.format(property, type_name, output) }` before building the child (and insert into the map before the recursive `graphBuildNode` so re-entry is cut).

### P2-2 — w246 has no committed regression tests
- `git show 1cef156 --stat` touches only `src/nodes/NodeBuilder.blood` and `src/renderers/webgpu/nodes/WGSLNodeGraph.blood` (plus docs/tests for w248). PROBE K, nested-context override, auto-flow and hand-pinned identity are untested in-repo; the only coverage is `bench_webgpu` checksums.
- Verified manually in scratch (probes, all correct):
  - PROBE K (`two = texture(matcap,None).mul(2)`, `c1=context(two,uvA)`, `c2=context(two,uvB)`, `c1+c2`): emits `textureSample( matcap, matcap_sampler, vec2<f32>( 0.25, 0.75 ) ) * 2.0 + textureSample( matcap_1, matcap_1_sampler, vec2<f32>( 0.125, 0.875 ) ) * 2.0` — **both UVs emitted, no cache collision** (note: the same Texture node under two contexts gets two uniform pairs `matcap`/`matcap_1`; pre-existing assign_ids-per-occurrence behaviour, not a w246 regression).
  - Nested contexts `context(context(tex, uvB), uvA)` → samples `uvB` (inner overrides outer). ✔
  - Cacheable ancestor: `shared = plain + context(tex, uvA)`; `shared*shared` → `let node9 = node10 + textureSample(matcap_1,…,uvA); output = node9*node9` — ancestor above the context-sensitive texture is let-bound with the right sample. ✔
  - `no_cache_depth` increment/decrement in `graphBuildContextNode` (`:2724/:2729`) is symmetric; the child build has no early return. ✔
- Fix: port the probes into `WGSLNodeGraph_tests.blood` (and assert the vertex flow has each `varyings.X =` once).

### P2-3 — `no_cache_depth` disables cache lookup as well as let-binding (perf + stale test at `:1064`)
- `WGSLNodeGraph.blood:1214`: `g.no_cache_depth == 0` gates both lookup and insertion. Inside a context scope every repeated subexpression is re-expanded, including context-independent ones already bound outside. Disabling lookup is what keeps `sharedAnc` cached outside from leaking into a scope (verified: `plain.add(tex)` cached with `v_uv` then reused inside a context would be wrong), so it is safe; the cost is the lost reuse in w237's `:1064`.
- Also `NodeBuilder.assign_ids` gives each Context's `get_uv_node` a fresh id, so a nested context with the *same* UV node has `merged.id != old.id` → `uv_changed = true` (conservative `no_cache_depth += 1`). Harmless.
- Fix (optional): put the active `get_uv_node.id` into the cache key instead of suppressing lookup; then the w237 test passes unchanged. Otherwise update the test.

### P2-4 — `graphCollectVaryingNodes` recursion is unguarded
- `WGSLNodeGraph.blood:1773-1793`: recurses over `n.children()` without a depth cap (unlike `graphBuildNode`'s `rec_depth > 200`). Very deep fragment chains (thousands of nodes) could overflow. Also it runs on every plain-clip build (one `visited` Map alloc). Low risk; suggest a depth parameter/limit.

### P2-5 — plain-clip detection only sees `graphBuildVarying`
- `vertex_assigned_varyings` is filled only at `WGSLNodeGraph.blood:1766`; varyings declared/assigned through `graphBuildProperty` (`.Property { varying: true }`, `:2248-2282`) in the vertex root are not recorded. A vertex root that pins varyings via Property/Assign is classified plain-clip → auto-flow runs and a fragment `Varying` node with the same varying name would emit a second `varyings.X = …` after the pinned one. Not hit by bench/test graphs (standard/physical roots use `Varying` nodes → recorded → auto-flow skipped, checksums identical). Suggest also recording in `graphBuildProperty` when `g.stage == "vertex"`.

## 3. w248-a59fix (audit-59) — PASS
- `copyMaterial` / `copyMaterialInto` (`src/renderers/WebGLRendererPipeline.blood:664-688`): `c.version = m.version` after `to_copy`. Verified by `WebGLRendererPipeline_tests` (41/41): alphaTest 0→0.5 → 2 programs, `needsUpdate()+side` → 3 programs, unchanged → steady; alternating alphaTest 0.5/0.0 with source version 0 keeps scratch version 0, 2 programs, equal steady allocs (no drift). ✔
- `WebGLLights.setupView` (`src/renderers/webgl/WebGLLights.blood:648-704`): clones `lights` and sorts with the same `shadowCastingAndTexturingLightsFirst` as `setup` (`:461`); caller `setupLightsView` (`WebGLRendererPipeline.blood:6921-6936`) builds inputs from `st.lightsArray` in the same traversal order as `setupLights` (`:6905-6916`), so both sorts produce the identical permutation (deterministic for equal keys). Signature unchanged; only callers are the two pipeline sites. Cost: 1 Vec clone/frame. Tests: directional both orders, point and spot sorted slots (Lights 13/13). ✔
- `V1fArray` (`src/renderers/webgl/WebGLUniforms.blood:985-997, 1308-1317`): `nums.len() > 0` → `uniform1fv(nums)`; else `.F64` → 1-element `[v.f]`; else fixed flatten. Ordering is safe: `.F64` only comes from `UniformInput.f64` (never `has_fixed`), fixed vectors are `.F64Vec`. Test `V1fArray 1-element float array via upload / setValueView / setValue` (w1[0], w3[0..2]) passes (Uniforms 20/20). ✔
- `destroyGeometryById` (`WebGLGeometries.blood:62, 91`): `wasTracked = g.geometries.contains(id)` before removal; decrement only when tracked; double dispose / untracked id keep `memory.geometries` (Geometries 16/16). ✔
- `applyShadowMapTextureToLights` ordering note added (`WebGLRendererPipeline.blood:6531-6538`); accurate w.r.t. `setup`'s truncate+refill. ✔

## 4. w249-cityfix + w250/w251 — PASS
- City sources: `CityGeneratorUtils.part` partId and `CarGenerator.carPanel` pos/uv, `SkyscraperGenerator.buildArchReveals`/`bakeGroups` now use `BufferAttribute.from_f64` (F32 storage); instanced `paintColor` (Car) and `personSeed` (Person) use `.F32`; Person pants `uv` `.F32`. Remaining `.F64` occurrences in city files are only `?? default` fallbacks for missing attributes. `AttributeArray.get_f64` reads F32 transparently in `bakeGroups`. `mergeGeometriesDefault` succeeds (F32Contract 10/10, VehicleAndPeople 6/6, Skyscraper 6/6, StreetFurniture 7/7, CityGenerator 6/6). ✔
- RoomEnvironment: source unchanged since `8933211`; only `RoomEnvironment_tests.blood` updated (w251) to exact f32 values from `Float32Array` `instanceMatrix` roundtrip (count 6, itemSize 16, box0/box5 pos/scale, raw matrix elements e0/e2/e8/e10/e12) with 1e-12 tolerance. environments 8/8. ✔

## 5. w243/w247 MaterialReference/Texture — PASS (2 stale Pmrem tests at HEAD)
- `MaterialReferenceNode.node_type` (`src/nodes/MaterialReferenceNode.blood:338-350`) + `Node.generate_node_type` (`src/nodes/Node.blood:889-892`) + `recorded_type` returns `.None` for `.MaterialReference` (`Node.blood:761`): returns the setup node type (`vec4` for texture/cubeTexture via `uniformTexture`/`uniformCubeTexture`, input type otherwise). Explicit material → `resolve_texture` returns `.None` (`:315-318`), no context fallback. `setup_environment` uses `t.isCubeTexture` → `cubeTexture` (`src/materials/nodes/NodeMaterial.blood:186-196`). Tests: nodes 555/555, materials/nodes 78/78. Remaining gap (known/noted, not a regression): `ToonLightingModel` gradientMap path and `TextureNode` type being always `vec4` in WGSL.
- `Texture.to_copy` (`src/textures/Texture.blood:235-237`) sets `pmremVersion = 0`. Matches three.js r189dev `Texture.copy()` (verified in reference `src/textures/Texture.js:506-620`: `pmremVersion` is not copied; only the `needsPMREMUpdate` setter increments it). Original keeps its version (textures 77/77, `TextureDuplicate_tests` updated).
- **Pmrem current state (w254 in flight):** `WebGLRendererPmrem_tests.blood:326` (`entry1.pmremVersion == 1` → entry now 0 because the cloned env texture no longer carries `pmremVersion`) and `:574` (`backgroundBlurGenerations == 4` → 3). 15/17. These are stale expectations of the old copy-carries-version behaviour, consistent with three.js; no source change needed for them.

## 6. Suggested follow-ups (priority order)
1. Update the 3 stale `WGSLNodeGraph_tests` (`@group(1)`, 4 bindings, `:1064`) → webgpu/nodes back to 92/92 (P1-1).
2. Fix duplicate vertex varying emission in `graphBuildVarying` (P2-1) and add w246 probes as tests (P2-2).
3. Optional: context-aware cache key to restore let reuse inside scopes (P2-3); record Property varyings in `vertex_assigned_varyings` (P2-5); depth-guard `graphCollectVaryingNodes` (P2-4).
4. Land w254 for the 2 stale Pmrem tests (§5).
