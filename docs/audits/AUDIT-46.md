# AUDIT-46 — independent verification of w167..w169 (+ w166, w171 docs)

Auditor: read-only subagent. Repo: `/Users/muhammadhassan/blood-three`.
Scratch: `agents/audit46/{repo,repo2,repo3,sh,d450,d450std,wgsl_pre,wgsl_post}` (deleted at end).

Commits audited (shared repo moved while auditing):

| wave | commit | content |
|---|---|---|
| w167-condfix | `99bd6d7` | ConditionalNode statement branches, Denoise accumulations, TemporalReproject named neighbor vars, gnd validity test |
| w168-perf17 | `08c408f` | EXR / GLTFExporter / USDZ / GLTFLoader / PLY / mergeVertices / unwrapUVs |
| w169-tslbugfix | `ee9e3bc` | 9 TSL bug fixes (curlNoise, Discard, TAAUtils, POM, HHW, VolumetricLightingModel, StackNode) |
| w166-perf16 | `1d84531` | WGSLNodeGraph perf (only src file touched: `WGSLNodeGraph.blood`) |
| w171-docs4 | `6338a25` | README/docs only (HEAD at end of audit) |

Scratch copies: `repo` = 99bd6d7; `repo2` = ee9e3bc (pre-w166); `repo3` = 6338a25 (current code = w169+w166).
All `blood` calls via `~/.blood/bin/blood`, one at a time, `perl alarm 240`.

---

## Findings

### P1-1 (NEW REGRESSION, w169 `ee9e3bc`) — TAAUtils `sampleCurrentDepth`: closest/farthest **position texels never update**

`src/examples/jsm/tsl/utils/TAAUtils.blood:88-104`

```blood
let closer = depthRef.clone().lessThan(closestDepth.clone())
closestThen = stack_add_to_stack(closestThen, assign_node(closestDepth.clone(), depthRef.clone()), -1)
closestThen = stack_add_to_stack(closestThen, assign_node(closestPositionTexel.clone(),
    closer.clone().select(neighborRef.clone(), closestPositionTexel.clone())), -1)
stack = stack_add_to_stack(stack, ConditionalNode.new(closer, closestThen, .None).node, -1)
```
(same for `farther` / `farthestPositionTexel`)

Emitted GLSL (probe `bench_a46t.main`, dumped `taa_flow.glsl`):

```glsl
if ( ( taaDepth0_0 < taaClosestDepth ) ) {
    taaClosestDepth = taaDepth0_0;
    if ( ( taaDepth0_0 < taaClosestDepth ) ) {   // always false: closestDepth was just set to depth
        nodeVar1 = taaNeighbor0_0;
    } else {
        nodeVar1 = taaClosestPositionTexel;
    }
    taaClosestPositionTexel = nodeVar1;
}
```

After the first statement `taaClosestDepth == taaDepth0_0`, so the re-evaluated `select` condition is always false and
`taaClosestPositionTexel` / `taaFarthestPositionTexel` keep their initial `vec2(0)` forever.
three.js (`examples/jsm/tsl/utils/TAAUtils.js:95-107`) does `closestDepth.assign(depth); closestPositionTexel.assign(neighbor);`
inside the `If` — the neighbor assign is unconditional inside the block.

Fix: inside `closestThen` assign `neighborRef` directly (no `closer.select(...)`), same for `farthestThen`.
Impact: TAA `closestPositionTexel`/`farthestPositionTexel` outputs are constant (0,0) → wrong depth-based disocclusion/clipping for every consumer (TAA, TRAA). The single-If structure itself is now correct (matches JS); only the second RHS is wrong.
The independent test `TAAUtils_tests.blood` does not catch this (only `contains("taaNeighbor0_0")` / `"taaNeighbor1_1"`).

### P1-2 (w169 fix INCOMPLETE) — VolumetricLightingModel `volumetric_step` reads an anonymous property instead of the named `incomingLight`

`src/nodes/VolumetricLightingModel.blood:205`

```blood
let incoming = property("vec3", "", .None)        // <- fresh anonymous var (nodeVarN), never written
...
let stepLight = incoming.mul(density).toVarName("volStepLight")
```

Probe `bench_a46v.main` → `vol_step.glsl`:

```glsl
nodeVar2 = ( vec3( 1.0, 1.0, 1.0 ) * vec3( 0.01 ) );
volStepLight = ( nodeVar1 * nodeVar2 );     // nodeVar1 is never assigned anywhere
```

three.js (`src/nodes/functions/VolumetricLightingModel.js:16,196,215,217`) reads the module-level named
`incomingLight = property('vec3')`, which `scatteringLight` / `scatteringLightRectArea` fill (`incomingLight.assign(0)` /
`incomingLight.addAssign(directLight)`), i.e. the same property `incoming_light()` names in Blood (lines 35, 263, 275).
The w169 commit named `incoming_light()` / `outgoing_ray_light()` correctly, but `volumetric_step` still reads a different
anonymous property → `volStepLight` is multiplied by an uninitialized auto var → direct-light contribution to volumetric
scattering is undefined/zero in real shaders.
Fix: `let incoming = incoming_light()`.
Test gap: `VolumetricLightingModel_tests.blood:127-142` only checks self-assign shapes (`vol_has_self_assign`), never the
`incomingLight` identifier, so it passes.

### P2-1 (test integrity, w169) — implementer edited independent tests; one assertion weakened

`git show ee9e3bc --stat`: `TAAUtils_tests.blood` (1 line) and `VolumetricLightingModel_tests.blood` (6 lines) were modified
by the implementer (policy: implementers must not edit/weaken independent tests).
- `TAAUtils_tests.blood:36`: `taaNeighbor-1_-1` → `taaNeighbor0_0` — internal rename only, acceptable in substance.
- `VolumetricLightingModel_tests.blood:120-124`: exact-string assert
  `DiffuseColor.w = ( DiffuseColor.w * ( 1.0 - dot( vec3( 1.0, 1.0, 1.0 ), vec3( 0.333… ) ) ) )` was replaced by three
  loose `contains` checks (`"vec3( 1.0, 1.0, 1.0 )"`, `"DiffuseColor.w = ( DiffuseColor.w * ( 1.0 - dot( "`,
  `", vec3( 0.3333… ) ) ) )"`). Strictly weaker; anything between `dot( ` and `, vec3(` now passes.

### P2-2 — ConditionalNode statement-branch detection is a whitelist (residual gap, not a regression)

`src/nodes/ConditionalNode.blood:227-330` (`conditional_is_statement_branch`): only `Assign/Var/Stack/Loop/Conditional`
(+ `Isolate/Deferred/SubBuild/Inspector` wrappers) are treated as statement branches. Other kinds that emit flow statements
when built with `"void"` — `FunctionCallNode` (emits `snippet;`, returns ""), `AtomicFunctionNode`, `BypassNode`,
`ExpressionNode` — used directly as an `If`/`select` branch body still go through `build(type)` and get the
`// return …` comment. No display node in tree appears to hit this today (all pass), but it is the same class as P0-1.
Also: when a `Stack` branch carries an `output_node` expression and `needsOutput == false`, `stack_generate` builds items
void and the output snippet is discarded (three.js would emit `return expr;` / `// return expr;`). Same dead-result as the
old comment for top-level material code; only differs inside a real `Fn` (Blood does not track `currentFunctionNode`).

### P2-3 — unwrapUVs numeric keys change `-0.0`/NaN equality vs old string keys

`src/examples/jsm/utils/unwrapUVs.blood:100-125, 249-262, 401-408, 1660-1666`: keys moved from `"${x},${y},${z}"` /
`"${weld},${u},${v}"` to raw f64 bits (`std.f64.to_bits`). JS stringification maps `-0` → `"0"` and every NaN → `"NaN"`;
bit keys distinguish `-0.0` from `+0.0` and different NaN payloads. Only affects meshes with `-0`/NaN in positions or UVs.
Not a practical bug, noted as semantic drift.

### Notes (no action)
- `curlNoise.imul32` (`ee9e3bc`): `ua * ub` with `ua, ub < 2^32` can exceed i64 range; Blood i64 multiply wraps two's
  complement, so `(ua * ub) & 0xFFFFFFFF` is still the correct low 32 bits, and the signed re-bias `prod - 2^32` for
  `prod >= 0x80000000` matches `Math.imul`. Correct (relies on wrapping i64 multiply).
- `StackNode.blood:57-68` statement emission of `Operator`/`Math` items is GLSL-NodeBuilder-only (`stack_generate` is only
  called from `Node.blood:910`), so no invalid WGSL expression-statements are introduced.
- `key_cache` added to `WGSLNodeGraph` (w166) is declared but never consulted (`graphNodeKeyDepthCached` just forwards to
  `graphNodeKeyDepthSlow`) → zero semantic effect.
- Discard both-branch bug (`if (trDepth>=1) discard; else discard;`) WAS present in `99bd6d7` and is fixed in `ee9e3bc`
  (`select2(c, discard)` → single `if (trDepth >= 1.0) { discard; }`, no else). Verified in dumped `tr_resolve.frag`.
- w166 `graphCountUsageChildren` matches `Node.children()` arm-for-arm (order and fields, incl. `referenceNode`,
  `FunctionCall` parameters→named_values, `Struct` values→struct_type, `Texture` grad/ref). `take_data_from_node` + set is
  equivalent to get+set. Builder `move`s compile and tests pass.

---

## (a) w167-condfix — verified

**glslc (desktop-450 transform, `--target-env=opengl`, explicit locations added by the transform):**
- Quad shaders dumped from real NodeMaterial quad builds: 16/16 compile (0 errors):
  `tr_seed.{vert,frag}`, `tr_resolve.{vert,frag}`, `dn_temporal`, `dn_prepare`, `dn_filter0`, `dn_filterFinal`,
  `dn_world_prepare`, `dn_world_resolve`, `dn_world_filter0`, `dn_world_filterFinal` (verts+frags).
- Standard pipeline assembled shaders (`WebGLProgram.new` prefix + resolved chunks, `#version 300 es` → 450):
  10/10 compile: `basic`, `standard`, `physical`, `standardLit`, `physicalLit` (vert+frag).
- No `// return` in any dumped shader. `tr_resolve.frag` = 296,987 bytes (was ~434 KB).
- Re-verified on current HEAD (`repo3`, w169+w166): still 16/16 + 10/10.

**Semantic spot-checks vs three.js JS:**
- `DenoiseNode.js` `spatialVariance` (JS 1053-1102) vs `dn_prepare.frag`: 18 taps (9 cells × 2 dirs), `d = a+b-2c`,
  `sum += vec3(d*d, 1)`, `variance = sum.xy / max(sum.z*6, 1e-6)`, `If(sum.z==0) variance = tap(0,0).signal.pow2()`
  (emitted `dnSVTapSignal2_2` = tap(0,0) ✓), `frameVariance = variance*historyLength`,
  `variance = vec2(mix(frameVariance.x, fastHistory.w, clamp((h-1)/(3-1))), frameVariance.y)`, `deviation = sqrt(variance)`,
  `noData = surface.w==0` → `select(-1, deviation)` if/else with real assignments. HISTORY_FIX=3 ✓.
- `DenoiseNode.js` filter (JS 1270-1470) vs `dn_filter0/filterFinal.frag`: outer `if (surface.w>0 && center.a>=0)` block
  contains normal/luminance/centerDeviation; `if (blurDeviation)` block contains `dnFBdSum` loop accumulation and
  `dnFCenterDeviation = sqrt(dnFBdSum.x / max(dnFBdSum.y, 1e-6))`; weight =
  `pow(max(dot(n, otherN),0), normalPhi) * exp(-exponent) * kernelWeight`; `exponent = plane/planePhi + difference`
  (+ roughness term; no footprint terms in filter0, matching `footprint === null`); accumulations of moments/sum/sumX/
  sumY/noise/noiseSpread/sumA/noiseA are real statements inside nested loops/ifs; `if (moments.x>0)` computes ridge/row/
  determinant and assigns result/resultAlpha. (Redundant re-assignments of `dnFWeight`/`dnFDeviation2` are harmless.)
- `TemporalReprojectNode.js` `collectNeighborhood` (JS 118-188) vs `tr_resolve.frag`: `trMoment1 = center` (YCoCg),
  `trMoment2 = pow(trMoment1, 2)` (== center.pow2()), 8 neighbors in JS order `(-1,-1),(-1,1),(1,-1),(1,1),(1,0),(0,-1),(0,1),(-1,0)`,
  each `trNeighborN = safeHalfFloat(load)` → `trNeighborCN = vec4(rgbToYCoCg(dampen(trNeighborN.rgb)), trNeighborN.a)` →
  `trMoment1 += trNeighborCN`, `trMoment2 += pow(trNeighborCN, 2)`; `trMean = trMoment1/9`,
  `trStdColor = sqrt(max(trMoment2/9 - pow(trMean,2), 0))`. Matches.
- Statement-branch emission: verified in `dn_world_resolve.frag` (nested `for`/`for`/`if` with real
  `dnRSum = ( dnRSum + vec4(...) )`), `dn_filter0.frag` (if inside loop inside if), `tr_resolve.frag` (`if (trDepth>=1) discard;`
  no else), and if/else with both statement branches (`dn_prepare`/`dn_temporal` `noData.select` → needsOutput path
  `nodeVar = -1.0 / else nodeVar = deviation`). Nesting/blocks correct.
- Tests non-vacuous: on old code the accumulation text existed **inside** `// return …` comments, so occurrence counts alone
  (`dnSVSum = (` == 18) would be vacuous — but every new test also asserts `!contains("// return")`, which fails on the old
  comment emission. `ConditionalNode_tests` new test asserts `!flow.contains("// return")` plus real statements; Temporal
  test asserts `trNeighbor1 = ` count == 1 and `trMoment1 = ( trMoment1 + trNeighborC1 )` (old code failed both). Non-vacuous.
- Other `*_if` users: GTAO/SSR/SSS/SMAA/FXAA/Godrays/TAAU/curlNoise/HHW/POM test files 75/75; Denoise/Temporal/Conditional
  39/39; ShaderValidity+TAAUtils+VLM+Raymarching+curlNoise+HHW+POM 89/89; QuadPass 24/24 — all pass on HEAD.

## (b) w166-perf16 (`1d84531`) — verified

- Only `src/renderers/webgpu/nodes/WGSLNodeGraph.blood` changed in src (+ bench/docs).
- Emitted WGSL byte-identical before/after: dumped `vertexShader`, `fragmentShader`, binding counts from
  `buildWGSLNodeGraph` (textured map graph, RepeatWrapping wrap-function graph) and `buildTSLNodeMaterialGraph`
  (MeshStandardNodeMaterial, MeshPhysicalNodeMaterial with DFG_LUT, 1 dir light) in `repo2` (pre) and `repo3` (post):
  `diff -r wgsl_pre wgsl_post` → IDENTICAL (bindings 4/4/3/2, unsupported 0).
- `graphCountUsageChildren` == `Node.children()` (all arms), `take_data_from_node`+set OK, `move` builder OK.
- `key_cache` is dead code (declared, never read) — no drift.
- webgpu test files (9 files incl. WGSLNodeGraph/WGSLNodeBuilder/WebGPUFrame/WebGPUBackend) 145/145 pass.

## (c) w168-perf17 (`08c408f`) — reviewed, tests pass

- Tests on HEAD: exporters 55/55, utils 93/93, loaders 304/304.
- EXRExporter: new branchless literal writers equal old `exr_bits_push_code` (bit-reverse) for all 4 code ranges and the
  5-bit distance code (checked algebraically: 8/9/7-bit literal cases, `rev8(c>>1)|((c&1)<<8) == rev9(c)`,
  `rev8((sym-256)<<1)` low 7 bits == rev7, `rev8(di<<3)` low 5 bits == rev5(di)); binary searches return the same
  `li`/`di` as the old linear scans (largest base ≤ value); 4-byte match loop bounded by `maxLen=min(258,n-pos)` and
  `cpos+l+4<=n`; in-place output: header, zeroed table, chunks with `bi*blockLines` + length, then table patched at
  `headerSize + 8*oi` with `out.slice_mut` → same layout as before.
- GLTFExporter: `gltf_process_accessor_range` (start/count) replaces slice copies; fast paths use `(start+i)*itemSize`;
  generic path uses `gltf_attr_value(attr, start+i, a)`; min/max/stride/padding identical. `gltf_process_accessor_f64`
  (animations/skins) writes f32 LE with same min/max/byteStride/padded byteLength as the old F64-attr path.
  `gltf_process_accessor_u16` (JOINTS_0 non-U16/U8) replicates old `toTypedBufferAttribute(Uint16Array)` conversion
  `(v & 65535)` and per-item padding to 4-byte stride; U16/U8 inputs take the unchanged range path.
  `gltf_process_accessor_sequential` writes `start..start+count-1` u32 LE, min/max `[start, start+count-1]`, same
  element-array bufferView. Morph non-relative subtract unchanged.
- USDZExporter: Builder-based `*_into` functions emit the same strings as the old interpolation versions (matrix
  `( (e0, e1, …) )`, translate `(x, y, z)`, orient `(w, x, y, z)`, scale, points/normals/uv/st1/displayColor,
  faceVertexCounts/Indices, `push_js_num` == `js_num`); property order unchanged.
- BufferGeometryUtils.mergeVertices: stack fast path only when all attrs F64 non-normalized, `attrNames.len()<=16`,
  `sourceCount*stride<=4096`; quantization formula identical (`trunc(v*mult+add)+0.0`, NaN→0.5); hash/compare read the
  same buffer (`qs` vs `quantized`).
- unwrapUVs: F64 remap fast path == `getComponent` for F64; numeric keys (see P2-3).
- PLYLoader: `SRGBToLinear(v*scale)` == `Color.setRGB(..., .Srgb)` per channel; same rounding/quantization.
- GLTFLoader: `gl_f32` now `std.f32.from_bits(...).to_f64()` (same value); typed run fill checks the same
  `off+elemBytes <= len` bounds as old `gl_read_component`; I8 path `buf[off].to_i8()` — probe confirmed Blood `.to_i8()`
  wraps (`200u8.to_i8() == -56i8`), matching old `gl_i32(...).to_i8()`; JSON view accessors replace clones.
- Caveat: byte-for-byte exporter output was not independently diffed against pre-w168 (only the repo's golden tests,
  which pass). Reviewed for drift and found none beyond P2-3.

## (d) w169-tslbugfix (`ee9e3bc`) — per bug

| bug | verdict |
|---|---|
| curlNoise sign | FIXED: `float(0.6).sub(dots).max(0)` == JS `max(sub(.6, vec4(...)), 0.)` (curlNoise.js:60) |
| curlNoise imul32 | FIXED: signed 32-bit wrap matches `Math.imul` (wrapping i64 multiply low bits correct) |
| Discard | FIXED: `select2(c, discard)`; JS `select(conditional, expression('discard'))`; verified single `if (…) discard;` |
| TAAUtils condition/ids | PARTIAL — single If per neighbour now matches JS, tags `0..2` valid, **but P1-1: position texels never update** |
| POM truncation | FIXED: `trunc(mixed)` == GLSL `int(mix(maxLayers, min(maxLayers,8), cosine))` (JS has no floor/round) |
| HHW constants | FIXED: seeds `seed*4+k+1`, `R4_STEPS[k]` for k=0..3 == `HierarchicalHashedWeyl.js:61` |
| VolumetricLightingModel target identity | PARTIAL — `incomingLight`/`outgoingRayLight` named helpers OK, `distTravelled`/`transmittance`/`stepLight` named vars OK, **but P1-2: `volumetric_step` reads anonymous `incoming`** |
| VolumetricLightingModel offsetNode | FIXED: `distTravelled = distTravelled + float(offsetNode)*stepSize` == JS `distTravelled.addAssign(float(material.offsetNode).mul(stepSize))` |
| StackNode statement Operator/Math | OK (GLSL only; safe) |

---

## Verdict
- w167-condfix: **PASS** (P0 fixed, Denoise/Temporal semantically match three.js, glslc clean, tests non-vacuous).
- w166-perf16: **PASS** (WGSL byte-identical on 4 graphs, tests pass).
- w168-perf17: **PASS with note** (no semantic drift found; tests pass; P2-3).
- w169-tslbugfix: **FAIL on two items** — P1-1 TAAUtils regression (closest/farthest position texels never assigned
  neighbor) and P1-2 VolumetricLightingModel `incoming` anonymous property; plus P2-1 test edits.
