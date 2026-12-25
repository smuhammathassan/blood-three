# AUDIT-48 — Perf round 19 (w172, ddabab7) vs parent 42f6ea9

Read-only audit. Scratch: `.../agents/audit-48` (current ddabab7) + `.../agents/audit-48/parent`
(`git archive 42f6ea9`). Probes: `bench/audit48_probe.blood`, `audit48_frame.blood`,
`audit48_irid.blood`, `audit48_basic.blood`; outputs in `out/` (parent) and `out-cur/` (current).

## Verdicts per file

| File | Verdict |
|---|---|
| `src/nodes/PhysicalLightingModel.blood` | PASS with P2 notes (math equivalent; preamble = module-scope `var<private>`, fixed names) |
| `src/nodes/LightsNode.blood` | **P1** — `ctx.model` dropped for `.Basic` / `.Descriptor` / rect-area non-Physical arms; move/borrow otherwise correct |
| `src/renderers/webgpu/nodes/WGSLNodeGraph.blood` | PASS (no read-after-move, builder mutations preserved; 48 clone removals equivalent) |
| `src/renderers/webgpu/WebGPUBackend.blood` | **P2 x2** — take-without-putback early-return paths (drawInto, finishRender) |
| `src/renderers/common/RendererPipeline.blood` | PASS |
| `bench/webgpu_bench.blood` | PASS as a build/memory bench; new checksum covers invalid WGSL (see P2-3) |

## P1-1 — `LightsNode.blood`: `.Basic` lighting-model graphs silently run the Physical model
`setup_direct_light` now moves `ctx.model` out and sets `ctx.model = .None` (L288-289) before
`match move model`. The `.Some(.Basic(_)) => {}` arm (L316) never puts it back; `.Some(.Descriptor(_))`
(L317) does not either. Same in `setup_direct_rect_area_light` (L351 `.Descriptor`, L354 `Some(_)` for
Basic/Toon/ShadowMask). Then `lights_graph_from_entries_with_model` reads the emptied `ctx.model`
(L806) and its `.None` fallback (L810) substitutes `PhysicalLightingModel.new_default()` for the
indirect + finish stages. Parent used `ctx.model.clone()`, so `ctx.model` stayed `.Basic`/`.Descriptor`.

Repro (done): `audit48_basic.blood` builds `lights_graph_from_entries_with_model(2 lights, .Basic(BasicLightingModel.new()), nb)` and dumps WGSL.
- parent `basicmodel_fs.wgsl`: 1955 B, Basic no-op indirect/finish.
- current `basicmodel_fs.wgsl`: 5256 B — emits `irradiance`, `radiance`, `nodeVar1 = ... DFG_LUT ... BRDF ...`
  physical indirect/finish and extra varyings (`v_normalViewGeometry`, `v_positionViewDirection`).
- `.Phong` and `.Toon` are byte-identical parent vs current (they restore `ctx.model`).

Fix: restore the model in every arm, e.g. `.Some(.Basic(m)) => { ctx.model = .Some(.Basic(m)) }`,
`.Some(.Descriptor(m)) => { ctx.model = .Some(.Descriptor(m)); if ctx.lighting_model.is_some() { … } }`,
and in rect-area `.Some(m) => { ctx.model = .Some(m); if … }`. Alternatively only use the
`PhysicalLightingModel.new_default()` fallback when `model` was `.None` before the light loop
(track `let had_model = ctx.model.is_some()`), never when a light stage consumed it.
(`LightsNode.setup` non-snapshot path is unaffected because it passes `m0`, not `ctx.model`.)

## P2-2 — `PhysicalLightingModel.blood` / iridescence: emitted WGSL is not valid WGSL (pre-existing, newly exercised)
The new all-features graph builds, but the emitted fragment shader contains assignment expressions:
`out-cur/physical_all_fs.wgsl:234`:
`iridescenceFresnelDielectric = select( max( nodeVar1 = ( nodeVar2 + ( nodeVar3 = ( nodeVar4 * irDR123sqrt ) * ( … ) ) ) ) = ( … ) …`
WGSL has no assignment-as-expression (`a = b` is a statement only). Cause: `I = I.addAssign(Cm.mul(Sm))`
inside the unrolled `m=1..2` loop (PhysicalLightingModel.blood:270-276) and `C0.toVar()` / `Cm.toVar()`
are inlined into the final `select(...)` (L279) instead of being emitted as statements.
This is **not introduced by w172**: the parent tree emits the same shape for a standalone
`evalIridescence` graph (probe `audit48_irid.blood`: parent `out/irid_fs.wgsl:14` and current
`out-cur/irid_fs.wgsl` both contain `output.color = vec4<f32>( select( max( nodeVar1 = ( nodeVar2 + …`).
But w172's new bench case (`physical_all_graph`, checksum 732094510) now reports a passing checksum
for a shader that a real WebGPU device would reject at `createShaderModule`. Treat the new
checksum as "graph construction only", not as WGSL validity. Fix (follow-up): materialize `I`/`Cm`
updates as flow statements (as three.js does with `toVar`/`addAssign` statements) and reference
the var in the final `select`.

## P2-3 — `WebGPUBackend.blood`: `drawInto` early returns drop the taken render-context record
`draw`/`_draw` take the record out of `b.renderContexts` (L2469, L2483) and `move data` into
`drawInto`. `drawInto` has two early returns before any `setRenderContextData`:
L2336 `if pass == 0 { return 0 }`, L2337 `if ro.pipeline_error { return 0 }`. On those paths the
owned record (encoder, descriptor, currentPass, trace, bundle vectors) is dropped.
Reachable: `draw` array-camera branch (L2486-2506) passes `pass = data.bundleEncoders[idx]`; if the
bundle encoder handle is 0 (`createRenderBundleEncoder` op absent/failed in
`_createArrayCameraBundleEncoders` L1768-1780 pushes whatever `createBundleEncoderForContext` returns),
`drawInto` returns at L2336 and the whole context record is lost; `finishRender` then takes a fresh
empty record (`encoder == 0`) and never ends/submits the frame. (`pipeline_error` is pre-checked by
both callers, so L2337 is only latent.)
Fix: put the record back before returning, e.g.
`if pass == 0 || ro.pipeline_error { b.setRenderContextData(context_id, move data); return 0 }`.

## P2-4 — `WebGPUBackend.blood`: `finishRender` drops the record when neither re-insert branch runs
`finishRender` takes `data` at L2147 and only re-inserts it inside
`_isRenderCameraDepthArray && encoder != 0` (L2176) or `else if data.currentPass != 0` (L2260).
If both are false (e.g. `beginRenderPass` hook returned 0 / pass creation failed so
`currentPass == 0` while `encoder != 0`), `data` is never put back. The occlusion-resolve block
then does `getRenderContextData` (L2276) → fresh empty record (encoder=0), pushes tokens into it and
sets it; the final `take` (L2297) sees `encoder == 0` → `finishEncoder`/`queueSubmit` never run
and the original trace is lost. (Parent used `get`, so the map entry survived.)
Fix: add an `else { b.setRenderContextData(rc.id, move data) }` after L2261 (or re-insert before the
occlusion block unconditionally).

## P2-5 — `PhysicalLightingModel.blood` / `LightsNode.blood`: fixed preamble variable names collide if two iridescence models share a shader
Preamble statements are emitted as module-scope `var<private> irDotNV / irDCosTheta1 / … / iridescenceF0Metallic`
(`out-cur/physical_all_fs.wgsl:33-91`, assigned in `main` at 208-262). Names come from literal
`toVarName("irDotNV")`, `evalIridescenceNamed(..., "irD"/"irM")` and the 5-arg `evalIridescence`
always uses prefix `"ir"` (PhysicalLightingModel.blood:209, 214, 418-441; LightsNode.blood:827-843).
If one fragment graph contains two iridescence lighting graphs (e.g. two lights graphs added
together, or two materials with iridescence in one shader), WGSL gets duplicate `var<private>`
declarations → module compile error. Pre-w172 all terms were inlined (no names), so this collision
is new. Fix: derive the prefix from the model/node id (or a builder-unique counter, like `nodeVarN`)
instead of fixed strings.

## Checked and PASS

1. **WGSL byte-identity (existing graphs)** — `audit48_probe.blood` built basic / standard (2 lights +
   DFG_LUT) / physical (anisotropy) / TSL / TSL-standard graphs on both trees:
   all 10 shader dumps (`out/` vs `out-cur/`) `cmp`-identical. Frame probe (`audit48_frame.blood`,
   3 renders): `submits` tokens, `info.render` counters, per-context encoder/pass/sets identical.
   `bench/webgpu_bench.blood` ran in scratch (bounded 260 s): checksums match RESULTS.md Round 19
   (2302142040, 2193220830, 1462186720, 732094510, 2302144080, 17823901515, 1020), allocs/bytes match.
2. **Iridescence math** — standalone `evalIridescence` probe (real dotNV graph): parent 78 682 B (10x
   inlined) vs current 7 842 B; term-by-term identical formulas and evaluation order
   (`irIor = mix(1.0, 1.3, smoothstep(0,0.03,t))`, `R12 = pow((ior-1)/(ior+1),2)*(1-exp2(...)) + 1*exp2(...)`,
   `R123 = clamp(vec3(R12)*R23, 1e-5, 0.9999)`, `Rs = vec3(pow(1-R12,2))*R23/(1-R123)`,
   `OPD = ior*t*cosTheta2*2`, `phi`, unrolled m=1,2 terms, final `select(..., 1.0, cosTheta2Sq < 0.0)`).
   Binding shared terms once is value-identical (same f32 results, no reassociation). In the full
   model each preamble statement is emitted exactly once, in order, before its uses, only in the
   fragment stage; `var<private>` is per-invocation in WGSL so no cross-invocation aliasing.
3. **LightsNode dispatch / borrow semantics** — `setup_direct_light`/`rect_area` move `ctx.model`
   out and back for Physical/Phong/Toon/ShadowMask (only Basic/Descriptor/rect-area `_` arms are
   wrong, P1-1). `lighting_model_start/indirect` `move` + return updated instance; `finish` borrows
   the model (so `attach_preamble(m1, …)` after `finish(m1, …)` is legal); `finish` move of
   `context.outgoing_light` + clone-back equals parent's clone + clone. `lights_graph_from_entries_with_model`
   uses the post-direct `ctx.model` (correct for Physical, unlike `setup()`'s pre-existing `m0` use).
4. **WGSLNodeGraph.blood** — every `move g.builder` is paired with `g.builder = move wb` before any
   further `g.*` use; reads of `g.stage` while `g.builder` is moved are of a different field (allowed,
   compiles). Mutating calls (`getUniformFromNode`, `include`, `generateTexture*`,
   `generateStorageTextureLoad/Store`, `enableSubGroups`, `sortBindingGroups`, `buildCode`) keep
   their builder mutations exactly as the old clone-and-assign did; read-only calls (`format`,
   `getType`, `getTypeFromLength`, `getDataFromNode`, `generateArrayDeclaration`, `generateTextureSize`
   — non-mut receiver) are safe on the borrowed builder. `generate_node_type_fields` helpers read only
   `node.node_type` (preserved by `graphBaseNode`), so the removed `OperatorNode/MathNode/Split/Join/
   ConditionalNode` wrappers are equivalent. `graphBuildSplit` now uses `components.len()` where the
   old code used `getVectorLength()` (max index+1); for every valid component string the two produce
   the same `mut_type`/snippet (`format(s, ft, "")` and `format(s, ft, "vec3")` both return `s` when
   `ft` already matches); only invalid components (e.g. `"z"` on a vec2) differ. No cached-key
   invalidation issue found (keys are node-id based, builder map is the same object).
5. **WebGPUBackend take semantics** — only consumers of `renderContexts` are in `WebGPUBackend.blood`
   (no Renderer/backend code reads it after `finishRender`; `copyFramebufferToTexture` uses
   get→set, not take; `updateViewport/updateScissor` take→set within the same call;
   `beginRender` re-inserts in all normal paths incl. array-camera at L2110; `draw`/`_draw`/`drawInto`
   re-insert on the normal paths). `.clear()` on `renderBundles/bundleEncoders/bundleSets/
   arrayCameraRenderStages` is safe: Blood `Vec` is uniquely owned (no CoW), and every record copy is
   a deep clone, so no alias observes the clear. No P0 drop of data needed by a later pass found;
   only the P2-3/P2-4 paths above.
6. **RendererPipeline._renderScene** — in-place field mutation is alias-safe (Blood value types);
   no borrowed reference is held across `_renderContexts.get`/`push` (index re-read each time).
   Nested renders get a different context index because `RenderContexts.get` keys include
   `callDepth` (`RendererPipeline` L1679/L1682; `RenderContexts.blood:61`), so re-entrancy cannot
   clobber the outer context; old code's clone-mutate-assign wrote the same values at the same points
   (each block wrote back before the next block read). `backend_begin_render/finish_render` only read
   `rc` (hooks take the index only). `renderLists.put(..., renderList)` borrows and clones inside
   `RenderLists.put` (`RenderLists.blood:57-59`), and `renderList` is not used after L1877 — the removed
   outer `.clone()` is safe. Multi-renderer/backend sharing: each `Renderer` owns its `RenderContexts`;
   per-backend data lives in `WebGPUBackend.renderContexts` keyed by `rc.id`, unchanged.

## Tests run (scratch, bounded `perl -e 'alarm 240; exec @ARGV' blood test …`)
- `src/renderers/webgpu/nodes` 76/76, `src/renderers/webgpu/utils` 29/29, `src/renderers/webgpu/descriptors` 65/65
- `WebGPUBackend_tests`, `WebGPUBackend_upload_tests`, `WebGPUFrame_tests`, `WebGPUFrame_tsl_tests`, `WebGPUMockDevice_tests`: 69/69
- `LightingModels_tests`, `LightsGraph_tests`, `LightsNode_tests`: 40/40
- `blood run --release bench_webgpu.main`: all checksums identical to RESULTS.md Round 19.
(No test covers a `.Basic`/`.Descriptor` model through `lights_graph_from_entries_with_model`, and
no test validates the emitted WGSL with a WGSL parser — both gaps let P1-1 and P2-2 pass CI.)
