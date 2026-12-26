# AUDIT-60 — matcap / context `get_uv_node` path (w231 GLSL + w237 WGSL + w236 tests)

Read-only audit on a fresh copy of shared HEAD `4e72a93` (w237 = `522ba5c`), scratch
`.../agents/audit-60` (removed at end). Reference three.js dev in `.../opencode/three`
(MatcapUV.js, MeshMatcapNodeMaterial.js, TextureNode.js, ContextNode.js, VaryingNode.js,
Normal.js fetched from GitHub). Compiler only via `~/.blood/bin/blood`; every run wrapped in
`perl -e 'alarm N; exec @ARGV'`. No repo src/tests/docs edits, no commits.

**Verdict: PASS on the requested w231/w236/w237 behaviour, with 2 P1 correctness findings
(WGSL) and 6 P2 notes. All suites pass; all 5 bench checksums reproduce.**

## 1. GLSL path (w231) — PASS (2 P2)

- `MatcapUV.blood:5-10` matches three.js `nodes/utils/MatcapUV.js` exactly:
  `x = normalize(vec3(pvd.z, 0, -pvd.x))`, `y = cross(pvd, x)`,
  `vec2(x·n, y·n)*0.495 + 0.5`. Emitted GLSL (pinned verbatim in
  `MeshMatcapNodeMaterial_tests.blood:88,101` and `NodeMaterials_tests.blood:533,549`):
  `texture( matcap, ( ( vec2( dot( normalize( vec3( positionViewDirection.z, 0.0, ( - positionViewDirection.x ) ) ), normalView ), dot( cross( positionViewDirection, normalize( vec3( positionViewDirection.z, 0.0, ( - positionViewDirection.x ) ) ) ), normalView ) ) * vec2( 0.495 ) ) + vec2( 0.5 ) ) ).xyz`.
  Same formula/structure as three.js (`texture( matcap, matcapUV )` with `matcapUV` toVar).
  Structural-only differences: Blood inlines `matcapUV` (three.js binds a `matcapUV` var via
  `.once(['NORMAL','VERTEX'])().toVar`), and `normalView` is the non-sub-build branch
  (`normalViewGeometry.toVarName("normalView")`); three.js's NORMAL/VERTEX branch additionally
  applies `negateOnBackSide` for double-sided materials, which Blood's `normalView`
  (`src/nodes/Normal.blood:36-41`) lacks in both branches (pre-existing, not w231).
- `TextureNode.blood:204-210` precedence is exactly explicit `uvNode` > `context.get_uv_node` >
  `uv(info.channel)`; matches three.js `TextureNode.js:441-449` for the non-`forceUVContext`,
  non-flipY, non-updateMatrix part. Channel is carried (`info.channel`), so context override
  also wins for `channel != 0` (three.js same).
- `ContextNode.blood:42-63` `merge_context` = JS spread (source `Some` wins), `with_get_uv`
  (`:120-124`) sets only `get_uv_node`; `context_generate` (`:143-165`) `add_context` →
  build child → `set_context(previous)`; `context_node(.None, …)` returns `""` (three.js
  `this.node.build` on null would throw; safer, fine). Restore verified: tests assert
  `get_uv_node.is_none()` after build (`TextureNode_tests.blood:109,117,123,128`;
  `MeshMatcapNodeMaterial_tests.blood:86,100,109`).
- `MeshMatcapNodeMaterial.blood:54-62`: `matcap` present → `context(materialReference("matcap","texture",.None), with_get_uv(matcapUV(...)))`;
  absent → `vec3( mix( 0.2, 0.8, matcapUV.y ) )` unchanged (exact string pinned at
  `MeshMatcapNodeMaterial_tests.blood:106`, `vec3( mix( 0.2, 0.8, ( … ).y ) )`).
  Matches three.js `MeshMatcapNodeMaterial.js:54-70`.
- P2 (doc): `MeshMatcapNodeMaterial.blood:10-13` explains the ContextNode port but the
  remaining semantic gap (three.js `getUV` is a closure `(textureNode, builder) => node`; Blood
  `get_uv_node` is a fixed Node, cannot depend on the texture node or builder) and
  `forceUVContext` are not recorded in `docs/PORT_DEBT.md` (grep: no matcap/getUV/forceUV
  entries). AUDIT-58 finding 5 asked for this.
- P2 (pre-existing, wider than w231): Blood never applies `getTransformedUV`/`textureMatrix`
  nor `setupUV`/flipY for implicit-UV textures (`TextureNode.blood:204-212` builds
  `uv(channel)` / `get_uv_node` directly; `getTransformedUV` at `:254-256` is unused; no
  `flipY` in `TextureNode.blood` or `WGSLNodeGraph.blood`). three.js applies
  `getTransformedUV` when `updateMatrix` (`uvNode === null`) — i.e. also to the context UV —
  and `setupUV` flipY to every UV. So a `texture.matrix`/`flipY` is silently ignored in both
  backends. Repro: set `tex.matrix`/`offset` and build `texture(tex, None)`; GLSL is
  `texture( map, uv )`. Fix: in `texture_node_generate_fields` and `graphBuildTexture`, when
  `uvNode.is_none()` wrap the chosen uv in `getTransformedUV`, and port `setupUV` flipY.

## 2. WGSL path (w237) — PASS on the core items, 2 P1 + 2 P2

Verified by probes (scratch `PROBE_audit60_tests.blood`, deleted):
- **PASS** `graphBuildTexture` (`WGSLNodeGraph.blood:1912-1919`): explicit uv > context
  `get_uv_node` > `uv(channel)`; matcap fragment emits
  `textureSample( matcap, matcap_sampler, <matcapUV expr> )` — never `v_uv`; matcapUV uses
  `positionViewDirection` (= `normalize( v_positionViewDirection )`) and
  `normalViewGeometry` (`v_normalViewGeometry`), `vec2<f32>( 0.495 )`, `vec2<f32>( 0.5 )`,
  `cross( positionViewDirection, … )`; no `uv,` fallback; no `varyings.` in the fragment
  shader (no assignment-in-expression); declarations (VaryingsStruct fields
  `v_positionViewDirection : vec3<f32>`, `v_normalViewGeometry : vec3<f32>`) present.
  No-matcap branch WGSL: `0.2`/`0.8` mix, no `textureSample` (PROBE H).
- **PASS** `graphCountUsageChildren` `.Context` (`:832-839`) traverses child + `get_uv_node`;
  `graphKeyAppend` `.Context` (`:716-722`) includes child + `get_uv_node`; top-level
  `buildWGSLNodeGraphWithContext` (`:2915-2926`) and `buildWGSLComputeGraphWithContext`
  (`:3004-3012`) assign ids and count usage for `context.get_uv_node` (PROBE I top-level
  fragment: `textureSample( matcap … vec2<f32>( 0.125, 0.25 ) )`; PROBE F compute: same).
- **PASS** two ContextNodes with different `get_uv_node` in one graph: distinct texture nodes
  (PROBE A) and the **same** Texture node object under two ContextNodes (PROBE B) both emit
  both UV expressions (2 `textureSample( matcap`), no cache collision — the `ctx_sensitive`
  gate at `:1207-1210` works for the Texture node itself. Same ContextNode twice (PROBE C) OK.
  Distinct operators over the same Texture (PROBE L) OK.
- **P1 — cache gate does not cover cacheable ancestors of a context-sensitive Texture.**
  `WGSLNodeGraph.blood:1207-1210` only disables caching when the node itself is
  `.Texture{uvNode:None}` under `context.get_uv_node.is_some()`. A cacheable Operator/Math/
  Convert node above that Texture is keyed structurally (`graphKeyAppend` ignores the active
  context) and gets `let nodeN = …` from the first context; the second context reuses it.
  Repro (PROBE K, fails at assert of `vec2<f32>( 0.375, 0.5 )`):
  ```
  t = texture(matcap, None); two = t.mul(vec4(2,2,2,2))
  c1 = context(two, get_uv=(0.125,0.25)); c2 = context(two, get_uv=(0.375,0.5))
  frag = vec4( (c1+c2).xyz, 1 )
  ```
  → only `0.125, 0.25` is emitted; `c2` silently samples with `c1`'s UV. three.js has no
  structural expression cache and rebuilds `TextureNode.setup` per context, so both UVs emit.
  Matcap itself is unaffected (ContextNode wraps `MaterialReferenceNode`, not cacheable), but
  `context( expr, {getUV} )` over any expression containing a texture is wrong.
  Fix: in `graphBuildContextNode` (`:2641-2656`), when the merged context has
  `get_uv_node.is_some()` and it differs from `old`, build the child with
  `g.no_cache_depth += 1` (restore after) — or add a context epoch/UV-node key to the
  `expr_cache` key.
- **P1 — matcap fragment graph is not a working pipeline unless the vertex root emits the
  matcap varyings** (the noted probe observation is real). PROBE D (plain clip vertex root,
  `buildWGSLNodeGraphWithContext(clip, vec4(matcapColor,1), ctx)`): vertex `main` assigns only
  `varyings.builtinClipSpace`; `varyings.v_positionViewDirection` / `v_normalViewGeometry` are
  declared in `VaryingsStruct` but never written. WGSL is *valid* (`var<private> varyings` is
  zero-initialised, `return varyings` is fine — no validation error), but the fragment reads
  zeros → `normalize(vec3(0))`/NaN matcapUV → broken matcap. PROBE E (vertex root references
  `positionViewDirection(nb)` + `normalView(nb)`): both `varyings.v_* = …` assignments are
  emitted and the fragment samples `matcap` with matcapUV. three.js does this automatically:
  `VaryingNode.setup` calls `builder.flowNodeFromShaderStage(VERTEX, …)` (`VaryingNode.js:171,
  190`). Blood's `graphBuildVarying` (`WGSLNodeGraph.blood:1742-1764`) emits the vertex
  assignment only when the varying is built in the vertex stage, and no production WGSL frame
  builder constructs a matcap vertex root (`WebGPUFrame.blood` has only `buildTSLMaterialGraph`,
  `buildTSLNodeMaterialGraph`, standard lighting; `setup_variants` has no non-test call site in
  `src/renderers/webgpu`). Other materials are unaffected because their frame builders put the
  varyings in `vertex_root` explicitly (`vNormal` at `WebGPUFrame.blood:424,584,641`), which is
  exactly what matcap lacks. Fix options: (a) in `graphBuildVarying`, when `g.stage ==
  "fragment"` and the child is a vertex-computable expression, record the varying node and
  emit its vertex assignment after the vertex stage (three.js semantics), or (b) require/add a
  matcap frame vertex root that includes `positionViewDirection` + `normalView` and document it.
  Add a full-graph test asserting `varyings.v_positionViewDirection = ` / `v_normalViewGeometry = `
  in the vertex shader.
- **P2 — no committed WGSL tests for w237.** `grep get_uv_node|matcapUV|Matcap` over
  `src/renderers/**/*_tests.blood` finds nothing (only my scratch probe). The w237 commit
  message cites a "WGSL probe" that is not in the tree; the only regression guard is the
  bench checksums. Fix: port PROBE A/B/I/G (two contexts, same-node reuse, top-level context,
  matcap fragment tokens) into `WGSLNodeGraph_tests.blood`.
- **P2 — `graphKeyAppend` `.Context` arm (`:716-722`) ignores every context field except
  child + `get_uv_node`** (`material`, `material_props`, `uniform_flow`, `node_name`, `assign`,
  `shader_stage`, `override_nodes`, `get_uv_callback`). Pre-w237 it ignored `get_uv_node` too,
  so this is an improvement, and ContextNode is not itself cacheable
  (`graphCacheableKind` `:1044-1061`), so it only matters when an ancestor caches an expression
  containing a ContextNode whose child reads `material_props` (e.g. `materialColor()` inside a
  context override). Low risk; document or hash the remaining fields.

## 3. w236 tests — PASS (strict; 3 minor gaps)

- `TextureNode_tests.blood:85-127`: exact-string assertions (not `.contains`) pin
  `texture( map, uv )`, `texture( map1, uv1 )` (channel 1), context substitution, explicit-UV
  precedence, scope restore, rebuild on the same builder, nested inner-overrides-outer, and
  plain ContextNode default. Non-vacuous. Gaps: no explicit-UV-wins case *inside* a ContextNode
  scope, no direct `merge_context` assertion for `get_uv_node` (only via `add_context`).
- `MeshMatcapNodeMaterial_tests.blood:9-115` + `NodeMaterials_tests.blood:500-552`: unwrap the
  ContextNode, assert `get_uv_node` is `OperatorNode`/vec2, child is `MaterialReferenceNode`
  with `property=="matcap"`, `input_type=="texture"`; assert `materialReference.setup` yields a
  `TextureNode`; pin the exact emitted GLSL for unbound (`sampler2D`) and bound (`matcap`)
  forms and the unchanged fallback string; assert restore. Strong.
- `ContextNode_tests.blood:4-44`: merge/precedence, flow data, build/restore, `set_name`,
  null child. Does not exercise `get_uv_node` (covered in TextureNode tests). OK.
- Minor P2: `NodeMaterials_tests.blood:507-513` calls `setup_variants(b)` with a builder whose
  `shader_stage` is still the default (`""`), then builds with separate fragment builders;
  `matcapUV`'s `positionViewDirection` is created from `b` at creation time, so
  `setup_variants` is only correct when the caller passes a fragment-stage builder (three.js
  always does). No production caller exists; note it in the doc comment.

## 4. Remaining gaps (all P2 unless stated)

- `replaceDefaultUV` (`UVUtils.blood:36-46`): stores only `get_uv_callback: Option<u64>`; no
  consumer in `TextureNode.blood` or `WGSLNodeGraph.blood` reads `get_uv_callback` (grep: only
  ContextNode, UVUtils, UVUtils_tests). So `replaceDefaultUV(cb, node)` is inert; use
  `with_get_uv(node)` instead. Documented in UVUtils header; not in PORT_DEBT.
- `forceUVContext`: not in `NodeContext`; `TextureNode.blood:204-210` and
  `WGSLNodeGraph.blood:1912-1919` always prefer an explicit `uvNode` (three.js:
  `TextureNode.js:441` overrides explicit UV when `forceUVContext === true`).
  `BasicEnvironmentNode.force_uv_context` (`BasicEnvironmentNode.blood:23,48`) is stored but
  never applied. Env-map rotation UV (`materialEnvRotation * (uvNode || getDefaultUV())`,
  a per-texture-node callback) is outside the fixed-Node `get_uv_node` model and lives in
  `EnvironmentNode`'s `RadianceContext`; matcap does not need it.
- `getTextureLevel` / `getTextureGradient` context callbacks: absent (PMREMNode.blood:16
  documents this).
- `Normal.js:117,154` `.context({ getUV: null, getTextureLevel: null })` reset cannot be
  expressed: `merge_context` (`ContextNode.blood:52`) only lets a `Some` source override, so a
  nested context cannot clear an inherited `get_uv_node`/`get_uv_callback`. Blood's Normal
  does not use these contexts today, so no live bug; add `with_clear_get_uv` if needed.
- `gradientMap` (`ToonLightingModel.blood:17-27`): reference uses
  `materialReference('gradientMap','texture').context({getUV:()=>coord, getTextureLevel:()=>float(0)})`;
  Blood uses `texture(.None, Some(coord)).level(0)` — UV and level are equivalent, but it
  bypasses `materialReference`, so `material.gradientMap` is never resolved (placeholder
  sampler). Pre-existing, documented at `:10-12`; not a get_uv_node consumer that needs
  migrating.
- WGSL compute with context `get_uv_node`: works (top-level PROBE F, in-graph via
  `graphBuildContextNode`). No gap.
- `docs/PORT_DEBT.md`: add entries for matcap `getUV` closure → `get_uv_node` port note,
  `replaceDefaultUV` callback inert, `forceUVContext`/`getTextureLevel`/`getTextureGradient`
  missing, and the texture-matrix/flipY omission (section 1 P2).

## 5. Tests run (scratch copy, all via `~/.blood/bin/blood`)

| Suite | Result |
|---|---|
| `src/materials/nodes` | 77/77 |
| `src/materials` | 115 passed (66 executed, 49 cached) |
| `src/nodes/ContextNode_tests.blood` | 2/2 |
| `src/nodes/TextureNode_tests.blood` | 9/9 |
| `src/nodes/MaterialReferenceNode_tests.blood` | 6/6 |
| `src/nodes/MatcapUV_tests.blood` | 2/2 |
| `src/renderers/webgpu/nodes` | 86/86 |
| `WGSLNodeBuilder_tests.blood` | 29/29 (cached) |
| `WGSLNodeGraph_tests.blood` | 34/34 |
| `WGSLAssignRegression_tests.blood` | 7/7 |
| `WebGPUBackend_tests.blood` + `WebGPUBackend_upload_tests.blood` | 41/41 + 12/12 (=53) |
| `WebGPUBackend_descriptors_tests.blood` | 8/8 |
| `WebGPUFrame_tests.blood` / `WebGPUFrame_tsl_tests.blood` | 4/4 / 10/10 |
| `src/renderers/ShaderValidity_tests.blood` | 12/12 |
| `src/renderers/WebGLRendererQuadPass_tests.blood` | 24/24 |
| `src/textures` | 77/77 |
| `bench_webgpu.main` (release, alarm 300) | basic 2302142040, standard 2190910860, physical 1461277740, physical-all 730560930, frame 1020 — all exact |

Scratch probes (not committed): A two contexts/distinct textures PASS; B same Texture node
under two contexts PASS; C same ContextNode twice PASS; D plain-vertex matcap graph FAIL
(vertex missing varying assignments — expected, P1); E vertex root with matcap varyings PASS;
F compute top-level context PASS; G matcap fragment tokens PASS; H fallback PASS; I top-level
fragment context PASS; K cacheable operator above context-sensitive Texture FAIL (P1);
L distinct operators PASS.
