# AUDIT-51 — independent read-only audit of the w182 / w184 / w185 / w187 / w188 fix wave

Scratch copy of the shared repo at `262a2dc` (w185); the shared repo moved on while this ran
(`7487447` w189, `d23bcb9`), so the wave was audited at `262a2dc`. Parent for WGSL diffs:
`git archive 108b09d^` (= `de04ab4`). Reference: `three` dev sparse checkout. Nothing in the shared
repo was edited; probes live only in scratch. `glslc` = `/opt/homebrew/bin/glslc`. One `blood`
at a time, tests under `alarm 240`.
Commit attribution: w185 = `262a2dc`; w187 = `95170af`; w184 = `108b09d`; w182 = `de04ab4`
(setProgram write-back) + `e454602` (BindingStates, duplicate-id first-wins, RenderList rank).
**w188 = `31b058a` only touches `bench/RESULTS.md` + `bench/render_cpu_bench.blood` — the
`key_cache_fp` fix is in `95170af`** (same commit as w187), as is `defaultGetRenderObject`.

## Verdict

| Item | Result | Notes |
|---|---|---|
| w185 smoothstep 5 sites (+Physical) | **PASS** | emitted GLSL/WGSL == three.js order at all 6 |
| w185 TAAU uniforms/count, near-far, sync_resolve | **PASS** | 10 (prev-depth) / 8 (motion) = 5/3 values + 5 samplers; updates reach quad shader |
| w185 history rebind in swap_targets | **PASS** | id 1795162369↔1795162368, size 640×360 follow swap; nmTex3 rebinds |
| w185 resolve GLSL | **PASS** | glslc desktop-450 + ES-310: 0 errors both branches; no `.x.x`; math unchanged |
| w185 remaining gaps | P2 ×5 | direct `.value` mutation stale; setSize-alone stale; dead const; reversed-depth; P2 #6-8 open |
| w184 LightsNode model restore | **PASS** | Basic/Descriptor fixed; Phong/Toon/ShadowMask unchanged; basic/standard/physical == parent |
| w184 WebGPUBackend re-insertion | **PASS** | all exits re-insert; no double insert; tests + code path audit |
| w184 iridescence statements | **PASS** | `irDI`/`irDCm` statements; `select( max( irDI … ) … )` matches three |
| w184 assignment-in-expression (broader) | **P1 open** | 98 inline assignments remain in physical-all WGSL; model_basic/descriptor invalid too |
| w184 preamble seeding / two models | P2 ×2 | `next_id` seed build-order dependent; `had_model` always true (dead else) |
| w187 MeshNormalNodeMaterial | **PASS** | GLSL == three ColorSpaceNode.setup (sRGBTransferEOTF, alpha=opacity) |
| w187 OutlineNode `.x()` | **P1 latent** | valid only while `_depthTextureUniform` has no value; with DepthFormat texture → `.x.x` again |
| w188 key_cache fingerprint/poison | **PASS + P2** | dup-id test OK; checksums match RESULTS; fingerprint depth-1 → residual collision (repro) |
| w188 type_cache / dup-id Const | P2 ×2 | `type_cache` unguarded; duplicate-id Const nodes emit zero |
| w188 defaultGetRenderObject first-match | **PASS** | `break` on first match; test added |
| w188 RESULTS.md checksum history | **PASS** | 732094510 → 732687750 (parent) → 732060960 (HEAD) reproduced |
| w182 sortDefault stability | **PASS** | rank tie-break; probes 0 mismatches (push/unshift, 3 buckets, re-sort, finish+reuse) |
| w182 BindingStates `currentKey==""` | **PASS** | release non-current/current/object/reset/double → fresh VAO |
| w182 duplicate object id first-wins | **PASS** | `indexObjectPaths` inserts first slot only |
| w182 setProgram write-back | **PASS** cached draws; **P2 pre-existing** | receiveShadow toggle kept; `material.version` bump wipes map inside `getProgram` |

## 1. w185 (`262a2dc`)
### PASS — smoothstep (probe `probe51x.main`, emitted text)
| site | emitted | three.js |
|---|---|---|
| `FogNode.blood:20` | `smoothstep( 1.0, 10.0, ( - positionView.z ) )` | `Fog.js:44` |
| `ToonLightingModel.blood:27` | `smoothstep( ( 0.7 - ( fwidth(…) * vec2(0.5) ).x ), ( 0.7 + (…).x ), coord.x )` | `ToonLightingModel.js:26` |
| `PhysicalLightingModel.blood:223` | WGSL `mix( 1.0, IridescenceIOR, smoothstep( 0.0, 0.03, IridescenceThickness ) )` | `PhysicalLightingModel.js:222` |
| `DepthOfFieldNode.blood:144` | `smoothstep( 0.0, 1.0, abs( … ) )` | `DepthOfFieldNode.js:371` |
| `BloomNode.blood:139` | `smoothstep( 0.5, ( 0.5 + 0.1 ), dot( … ) )` | `BloomNode.js:17` |
| `CRT.blood:23` | `smoothstep( 1.0, ( 1.0 - ( 0.5 * 1.0 ) ), ( length( … ) * 2.0 ) )` | `Shape.js:27` (inverted) |

Remaining method-form sites checked against three and correct: `NodeMaterial.blood:473`
(`NodeMaterial.js:908`), `WoodNodeMaterial.blood:529`, `SpotLightDataNode.blood:271`,
`TAAUNode.blood:517`, `DenoiseNode.blood:1378`, `FXAANode.blood:233`, `SSRNode.blood:480`,
`SunShadowNode.blood:127`.
### PASS — TAAU uniforms / near-far / sync_resolve / history (probe `bench/probe51.blood`)
- mode 0: `uniforms=10` = `nodeUniform0..4` (jitter, cameraNearFar, 3 mat4) + 5 samplers; mode 1:
  `uniforms=8` = 3 values (+ previousCameraNearFar) + 5 samplers. Stable ids `taau_uniform(…, 9/10)`
  (`TAAUNode.blood:146,154`); no per-clone explosion.
- `_cameraNearFar` init `(0.1, 2000)` (`:154`, `:215`). `setViewOffset` → `nodeUniform0 = (0.0, -0.16666666666666669)`;
  `update_reprojection` → `nodeUniform1 = (2.0, 202.0)` + prev matrices; `swap_targets` →
  `nmTex3 TAAU / History id 1795162369 → 1795162368 size 640×360`. `sync_resolve` (`:302-307`)
  called from `setViewOffset:268`, `update_camera:295`, `update_reprojection`, `swap_targets:380`.
  `clearViewOffset` changes no uniform (same as three).
### PASS — resolve GLSL validity
`taau_mode0.raw` (282 429 B) / `taau_mode1.raw` (392 400 B): `grep -c '\.x\.x'` = 0 both;
`taaMaxTexel = ( vec2( float( textureSize( nmTex0, 0 ).x ), float( textureSize( nmTex0, 0 ).y ) ) - vec2( 1.0, 1.0 ) )`
(`TAAUtils.blood:70-72`). glslc `--target-env=opengl -fshader-stage=fragment`, `#version 450`
(boilerplate only: `varying→in`, `gl_FragColor→fragColor`, `layout(location)`): **0 errors** both.
`#version 310 es` + precision + same boilerplate: **0 errors** both (Vulkan target errors are only
uniform-block/binding boilerplate). Depth loads emit one `.x` (`texelFetch( nmTex0, ivec2( taaNeighbor0_0 ), int( 0 ) ).x`,
`texture( nmTex4, taauHistoryUV ).x`); projectionDepth / motion test / 9-tap / variance clip /
thin-feature lock / flicker reduction math identical to three — only `.r()` emission changed.
### `reprojection_depth_float` (`Reprojection.blood:288-303`)
Non-depth texture → `load.r()` → `.x` (unchanged). Depth texture: `is_depth` in
`TextureNode.generate`/`Node.generate .Texture` uses the same `format == DepthFormat || DepthStencilFormat`
test (`TextureNode.blood:63`, `Node.blood:974`), so the load already emits `….x` typed float; the
hack returns it as `node_type=float` without a second swizzle → same as three (where `.r` on a
float-typed depth node is a no-op). Sampling unchanged for both. Only requirement: `kind.value_format`
stays in sync with `value` (swapping `depthNode.value` to another format without `sync()` desyncs them).
### P2 — remaining gaps
1. **Direct `.value` mutation after setup is stale** until the next sync call. Probe: setting
   `_jitterOffset=(0.25,-0.25)`, `_cameraNearFar=(3,303)` then rebuilding still gives
   `nodeUniform0=(0,0)`, `nodeUniform1=(0.1,2000)`; values appeared only after `setViewOffset`.
   Fix idea: quad-shader builder reads `UniformNode.value` by id (graph nodes are by-value snapshots).
2. **`setSize` alone leaves the history descriptor stale** (`TAAUNode.blood:245-248`): after
   `setup()`+`setSize(640,360)` without swap, `_historyTextureNode.value` is still `1.0x1.0`
   (RT is 640×360) → `kernelScale` uses `textureSize(nmTex3)=1` (0.0156 vs 1.99). `swap_targets`
   fixes it; three's live `_historyRenderTarget.texture` has no such window. Fix: refresh the
   histTex descriptor (at least width/height) in `setSize`.
3. **`TAAU_HISTORY_NODE_ID` (`:85`, `:229`) is dead** — never read in `src`; comment ("lets the
   quad-shader builder re-read its live texture value") is misleading (`sync_resolve` rebuilds instead).
4. **Reversed depth**: `TAAUNode.setup:394` passes `reversedDepthBuffer=false` to
   `sampleCurrentDepth` while three reads `builder.renderer.reversedDepthBuffer` (`TAAUtils.js:92`)
   — pre-existing since w178. And `sync_resolve:303` rebuilds with a fresh `NodeBuilder` (default
   `reversed_depth_buffer=false`), so the motion branch (`Reprojection.blood:352`) loses the caller
   builder's flag after the first sync. Fix: copy `reversed_depth_buffer` from the setup builder.
5. AUDIT-49 P2 #6/#7/#8 still open: `TAAUNode.new` cannot derive ortho/snapshot camera;
   `needs_restart:335-360` skips `needsHistoryReset` for non-`.Texture`/id-0 depth nodes;
   `dispose:536-541` does not dispose the two materials or `_reprojection`; RT textures carry ids
   (`0x6B000100/101`) not names; `projectionDepth(…, false)` hard-codes log-depth off.

## 2. w184 (`108b09d`)
### PASS — LightsNode model restore (`LightsNode.blood:316-375`)
WGSL fragment sizes/hashes, parent `de04ab4` → HEAD (`bench/probe51wgsl.blood`):
| graph | parent | HEAD | verdict |
|---|---|---|---|
| basic | 769 B hf=3196468076 | same | byte-identical |
| standard (Physical default, 2 dir + ambient + DFG) | 20879 B hf=2989365041 | same | byte-identical |
| physical (anisotropy) | 24837 B hf=1794127202 | same | byte-identical |
| physical all | 175071 B sum 73268775 | 169461 B sum 73206096 | changed only by iridescence |
| model_basic | 5375 B (fell back to Physical) | 2074 B | fixed |
| model_phong | 7399 B hf=158824448 | same | unchanged |
| model_toon | 4213 B hf=2019849697 | hf=690947561 | only w185 Toon smoothstep fix |
| model_shadowmask | 1266 B hf=3744678121 | same | unchanged |
| model_descriptor | 5375 B (Physical) | 1208 B | fixed |

`had_model` (`:782`) is always true (set right after `ctx.model = .Some(model.clone())`), so the
`else` Physical-default branch (`:838`) is dead code — harmless.
### PASS — iridescence statements (`PhysicalLightingModel.blood:268-285, 421-460`)
Emitted physical-all WGSL: `irDI = ( vec3<f32>( irDR12 ) + irDRs );`, `irDCm = ( irDRs - vec3<f32>( irDT121 ) );`,
then `irDCm = ( irDCm * irDR123sqrt );` / `irDI = ( irDI + ( irDCm * … ) );` as statements (lines
202-207); `iridescenceFresnelDielectric = select( max( irDI, vec3<f32>( 0.0, 0.0, 0.0 ) ), vec3<f32>( 1.0, 1.0, 1.0 ), ( irDCosTheta2Sq < 0.0 ) );`
— matches three. No assignment expressions left inside the iridescence terms.
### P1 (open, w184 "broader gap") — assignment-in-expression in emitted WGSL
`physical_all` fragment has **98 inline assignments** (regex `ident = ` with non-empty prefix):
9× `irradiance = ( irradiance + render.lightColor2 ) * …` inside `nodeVar7/8/25/26/43/44/61/62 = …`
(lines 250-251, 279-280, 303-304, 321-322) and **89** on the final
`output.color = vec4<f32>( ( outgoingLight = ( totalDiffuse = ( directDiffuse + indirectDiffuse = …`
line (line 344: outgoingLight 4, totalDiffuse 4, totalSpecular 4, directDiffuse 8, indirectDiffuse 4,
directSpecular 8, indirectSpecular 8, clearcoatSpecularDirect/Indirect 4+4, sheenSpecularDirect/Indirect 2+2 …).
WGSL has no assignment-as-expression → the all-features shader (and `model_basic`, `model_descriptor`,
probe output) is not valid WGSL. Source: `LightsNode.blood:844-846` (`l.totalDiffuseNode.assign(...)`,
`totalSpecularNode.assign`, `outgoingLightNode.assign` inlined as expression nodes) and
`addAssign`-style accumulations in the lighting models / light nodes. Fix: emit these assigns through
a `StackNode` (as done for iridescence), final `finish` expression as output.
### PASS — WebGPUBackend drawInto/finishRender re-insertion (`WebGPUBackend.blood:2259-2266, 2341-2361, 2481-2489`)
`drawInto` exits: `pass == 0` → re-insert; `ro.pipeline_error` → re-insert; normal end → re-insert
(`:2486`). Callers `_draw` (`:2479-2492`) / `draw` (`:2497-2564`): after `take`, every path either
re-inserts (`currentPass == 0`) or passes `move data` to `drawInto` (array-camera: `mut d` copy →
one insert); `pipeline_error` returns before `take`. No double insert. `finishRender`
(`:2147-2330`): array-camera branch re-inserts before `_finishArrayCameraBundleEncoders`;
`currentPass != 0` re-inserts after `endRenderPass`; new `else` re-inserts when `encoder != 0 &&
currentPass == 0`; occlusion resolve (`:2268-2300`) and `take` at `:2303` see the restored record.
w184 tests cover array-camera bundle-0 and non-array currentPass-0.
### P2 — iridescence preamble seeding (`PhysicalLightingModel.blood:432`)
`base = "ir"` iff `builder.next_id <= 1` else `"ir${next_id}_"`. In the real WGSL graph
(`WGSLNodeGraph.blood:2546`) `assign_ids` already ran → `next_id > 1` → names `ir<N>_DotNV …`;
deterministic per graph but dependent on how many ids were assigned before the Lights node (same
material built in another order → different names → different WGSL text). Two models both built
with next_id 1 get prefix `ir`: probe `C3` → `var<private>` 86, **0 duplicates** (vars deduped by
name), preamble statements emitted twice value-identically; only wrong if the two models have
different iridescence inputs (second overwrites shared names).

## 3. w187 (`95170af`)
### PASS — MeshNormalNodeMaterial (`MeshNormalNodeMaterial.blood:42-48`)
`cs.setup(builder)` returns the real converted node; emitted fragment:
`vec4( mix( pow( ( ( vec4( ( ( normalView * vec3( 0.5 ) ) + vec3( 0.5 ) ), material_opacity ).xyz * vec3( 0.9478672986 ) ) + vec3( 0.0521327014 ) ), vec3( 2.4 ) ), ( … * vec3( 0.0773993808 ) ), vec3( lessThanEqual( …, vec3( 0.04045 ) ) ) ), ( … ).w )`
= three's `colorSpaceToWorking( vec4( packNormalToRGB( normalView ), opacityNode ), SRGBColorSpace )`
with `ColorSpaceNode.setup` (source SRGB → working linear-sRGB → `vec4( sRGBTransferEOTF( rgb ), a )`)
— matches `MeshNormalNodeMaterial.js:55-63` / `ColorSpaceNode.js:85-121`; node type `vec4`. Minor:
`normalView` re-emitted 4×, flow re-assigns `normalViewGeometry`/`normalView` 4× (valid, cosmetic);
`ColorManagement.enabled === false` early-out not modelled (documented, pre-existing).
### P1 (latent) — OutlineNode prepareMask `.x()` double-swizzle (`OutlineNode.blood:197-198`)
three passes the depth sample node itself (float-typed for a depth texture → `texture( T, uv ).x`
once). Port does `sample(...).node.x()`. Probes:
- default `_depthTextureUniform` (`value = None`, `:82`): `viewZ = ( ( 0.0 * 0.0 ) / ( ( ( 0.0 - 0.0 ) * texture( sampler2D, ( gl_FragCoord / nodeUniform0 ) ).x ) - 0.0 ) );` → valid, no `.x.x`.
- with `_depthTextureUniform = texture( DepthFormat texture )` (as three builds it):
  `… * texture( OutlineDepth, ( gl_FragCoord / nodeUniform0 ) ).x.x …` → **invalid GLSL** (scalar
  swizzle, same class as AUDIT-49 #3). Fix: `reprojection_depth_float`-style guard
  (`is_depth ? node : node.x()`) or pass the sample node directly like three.
Pre-existing: `_cameraNear`/`_cameraFar` default to valueless `Node.new("float")` (`:74-75`) → emit
`0.0` → un-set OutlineNode emits `0.0/0.0` (NaN depth test); three passes `this.camera` to
`depthToViewZ` (ortho / log-depth). Rest of `setup()` (visibleEdge/edgeStrength/hiddenEdge …)
unchanged by `95170af` (diff is exactly those two lines).

## 4. w188 (`31b058a` / `95170af`) — WGSLNodeGraph key_cache
### PASS — duplicate-id test, normal graphs, checksums
`WGSLNodeGraph.blood:729-765`: fingerprint = `hash_string(graphKeyAppend(n, depth=1))`; mismatch
poisons `key_cache[id]=""`; `None`-only insert keeps poisoned ids poisoned. Dup-id unit test
(`WGSLNodeGraph_tests.blood:586-621`) passes. Probe: basic/standard/physical byte-identical
parent↔HEAD; physical_all differs only by iridescence. Checksums (`wgsl_sum`, bench prints
`5.1*iters*val`): basic 2 257 002×1020 = **2302142040**; standard 73 107 361×30 = **2193220830**;
physical 73 109 336×20 = **1462186720**; physical all 73 206 096×10 = **732060960**; parent
physical-all 73 268 775×10 = **732687750**. RESULTS.md history (732094510 → 732687750 → 732060960)
is correct. Frame 1020 inferred from the byte-identical standard graph (bench not re-run).
`defaultGetRenderObject` (`RendererPipeline.blood:972-975`): `break` on first match ✓, test added.
### P2 — fingerprint is depth-1: collision repro (`WGSLNodeGraph.blood:729-731`)
Probe `C1e`: `z1 = 0.5+0.5`, `w1 = 0.7+0.7` both `id=5`; `a = (z1*z1)+(z1*z1)`, `b = (w1*w1)+(w1*w1)`
both `id=500`; `a+b` emits `let node21 = ( node5 * node5 ); let node500 = ( node21 + node21 ); output.color = vec4<f32>( ( node500 + node500 ) );`
— the 0.7 branch is dropped (`contains 0.7 = false`); control with distinct ids emits both.
Fix: on a duplicate-id (fingerprint mismatch) or always for duplicate ids, fall back to the full
`graphNodeKeyDepthCached(…, 0)` (what poisoning already does on later calls) and/or compare full keys.
### P2 — `type_cache` has the same duplicate-id hazard (`WGSLNodeGraph.blood:1106-1116`)
`graphNodeType` caches by `n.id`, no fingerprint. Probe `C2b`/`C2d`: vec3 node id 701 then float
node id 701 → the float const emits as `vec3<f32>( 0.5 )` (type taken from the other node); output
stayed type-correct only because `format` fell back. Fix: same fingerprint/poison guard or key by (id, kind tag).
### P2 — duplicate-id Const nodes emit zero (probe `C1d`)
`x = float(0.5); x.id = 7; y = float(0.7); y.id = 7; x+x+y+y` → `( vec4<f32>( 0.0, 0.0, 0.0, 0.0 ).x + … ) + ( … )`
(both consts lost their value; a single const with id 701 is fine). Root cause is NodeData/`node_setup`
keyed by node id in `graphBuildNodeImpl:1131-1159`, not `key_cache` — duplicate ids are still not
generally safe after w188.

## 5. w182 (`de04ab4` + `e454602`)
### PASS — sortDefault (`WebGLRenderLists.blood:25-45, 147-231, 245-280, 337-343`)
`cmp_item` adds `rank` as final tie-break; `push` sets `rank = bucket.len()`, `prepend` (unshift)
sets 0 and increments the rest. Probe `E1`: 60 items/bucket with mixed push/unshift and full ties
(same object/material/z): `order_mismatches=0` opaque/transparent/transmissive; second `sortDefault`
idempotent; `finish()`+push and unshift-after-sort keep stability. Custom `sort()` comparators unchanged.
### PASS — BindingStates release (`WebGLBindingStates.blood:265, 272`)
Probe `F1`: release non-current → current untouched, redraw fast path (0 new `vertexAttribPointer`);
release current → `currentKey=""`, redraw fresh VAO (20483≠20482), no `""` key in `states`;
`releaseStatesOfObject(1,false)` (all non-instanced incl. current) → fresh VAO 20484; `reset()` →
default key; double release → fresh.
### PASS — duplicate object id first-wins (`WebGLRendererPipeline.blood:2321`)
`if !map.contains(o.id) { map.insert(o.id, slot) }` — matches `findObjectShallowById`; test added.
### PASS — setProgram write-back for cached draws (`:3751, 3772, 3796, 1723-1736`)
Probe `G1`: MeshBasic + `receiveShadow=true`: map len 25 → 25 → 25 (has `opacity` = 0.5); toggle
off/on → 25 kept, `receiveShadow` updated; control receiveShadow=false → 25 → 25.
### P2 (pre-existing, not a w182 regression) — `material.version` bump wipes the uniform map
Probe `G1` step 4: same material id, `opacity = 0.9` + `Material.needsUpdate`, program cacheKey
unchanged → registered uniform map len **0**; a following camera-change refresh rebuilds only 2
entries from stale registered MaterialParams (`opacity_uniform=0.5`). Cause: `WebGLRenderer.getProgram`
(`:2840`, `:3040-3065`) starts from `propsMeta(p, material.id)` (no uniforms), fills
`mutProps.uniforms` only when it compiles, then `p.upsertProps(mutProps)` overwrites the bag. Same
code at parent `de04ab4`/`67bbad8` → predates w182; `carryUniforms` neither fixes nor worsens it.
Fix: keep the existing uniform map when the cacheKey is unchanged (or take/put around compile).

## 6. Tests run (scratch, one `blood` at a time, `alarm 240`)
All green, 0 failed / 0 refused (individual files; directory targets spawn one compile per file and
were too slow under shared compile contention, so key files were run one by one):

| target | result |
|---|---|
| `src/renderers/webgl` (whole dir, first invocation) | 244/244 |
| WebGLBindingStates / WebGLRenderLists / WebGLMaterials | 11 / 15 / 11 |
| WebGLRendererPipeline_tests | 35/35 |
| common/RendererPipeline / RendererPipeline_wire | 12 / 6 |
| TAAUNode / Reprojection / TAAUtils | 14 / 7 / 9 |
| BloomNode / CRT / DepthOfFieldNode / OutlineNode | 11 / 8 / 9 / 5 |
| FogNode / LightingModels / LightsGraph / LightsNode | 2 / 19 / 11 / 15 |
| MeshNormalNodeMaterial / NodeMaterials | 2 / 21 |
| webgpu/nodes: WGSLNodeGraph / WGSLNodeBuilder | 32 / 29 |
| WebGPUBackend / WebGPUBackend_upload | 41 / 12 (53) |
| ShaderValidity / WebGLRendererQuadPass / WebGPUFrame_tsl | 9 / 24 / 10 |

Not run: remaining files of `src/renderers/common` (39 files) and `src/examples/jsm/tsl/display`
(49 files) — no w182..w188 change touches them beyond the files above; `bench_webgpu.main` itself
was not run (checksums derived from the same `wgsl_sum` inputs; frame 1020 inferred).

## 7. Scratch artifacts (deleted after writing this report)
`agents/audit-51/`: `repo/` (262a2dc copy + probes `src/probe51x.blood`, `bench/probe51.blood`, `bench/probe51wgsl.blood`), `parent/` (de04ab4 archive + `bench/probe51wgsl.blood`), `taau_mode{0,1}.raw`, `taau_mode{0,1}_450.frag`, `taau_mode{0,1}_310es.frag`, `physall_{head,parent}.wgsl`, `basicmodel_{head,parent}.wgsl`, `probe51_out.txt`, `probe51gl_out.txt`, `wgsl_{head,parent}.txt`, `tests_log.txt`.
