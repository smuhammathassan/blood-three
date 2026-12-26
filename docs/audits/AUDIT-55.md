# AUDIT-55 — independent read-only audit of w194-a51fix (`a09b51c`)

Scratch copy of the shared repo at `a09b51c` (`agents/audit-55/repo`); probes `bench/probe55*.blood`
only in scratch. Reference: three.js dev (`.../opencode/three`). Nothing in the shared repo was
edited; all `blood` runs one-at-a-time under `alarm 240` (bench `alarm 560`).

## Verdict

| # | Item | Result | Notes |
|---|---|---|---|
| 1 | WGSL assign-as-expression elimination | **PASS** (0/0) + **P1/P2** | 0 inline assigns, 0 assign-to-let in all 9 graphs; but unnamed `toVar()` targets are re-created per occurrence → wrong shader (P1 below) and `assign_cache` memoization is position-blind (P2) |
| 2 | Lighting stack semantics / numeric equivalence | **P1** | statement order + formulas match three.js except sheen energy compensation on `irradiance`/`diffuse`/`indirectSpecular` is computed and then **never used** |
| 3 | Outline / TAAU / key_cache / type_cache | **PASS** | depth sample single `.x`, near/far 0.1/2000 = PerspectiveCamera defaults; history refresh in new/setSize/swap; reversed-depth captured + carried; dead const gone; dup-id tests pass |
| 4 | w194 test changes | **PASS** | moved from "accumulator is AssignNode" to statement counts/targets/sources on `ctx.stmts`; at least as strict; one size bound 1500→1200 B (justified) |
| — | Tests (scratch) | **ALL PASS** | 30 files, 0 failed / 0 refused (table §4) |
| — | bench_webgpu checksums | **PASS** | basic 2302142040, standard 2193663210, physical 1462359560, physical all 730786740 (all reproduced); no perf regression (physical all 347 ms → 61 ms, standard 44.5 → 28.5 ms, allocs 1.42 M → 342 k) |

## 1. WGSL assignment-as-expression elimination

Probe `bench/probe55.blood` dumps VS+FS of `basic`, `standard`, `physical`, `physical_all`,
`model_basic`, `model_descriptor`, `model_phong`, `model_toon`, `model_shadowmask`
(`probe55_out.txt`, scanner `scan2.py`): **AIE=0, ATL=0, duplicate let=0** in every VS/FS
(`output.color =` and `varyings.X =` are statement-level member assigns — valid WGSL).
No use-before-declare / out-of-scope `let` in any of the 18 shaders (python scope scan).
Sizes: basic 769, standard 15511, physical 18248, physical_all **51344** B (matches w194's
"51 KB", was 169461 B).

### P1 — unnamed `VarNode` has no stable identity: lighting accumulator `mulAssign` is lost
`src/renderers/webgpu/nodes/WGSLNodeGraph.blood:1745-1787` (`graphBuildVar`) calls
`get_var_from_node(n, nm, …)` with `nm = None` for unnamed vars; `NodeBuilder.blood:990-1030`
mints a fresh `nodeVar${next_var}` per node **id**, and Blood `Node` values with `id == 0`
(`var_node` → `Node.new("")`, `VarNode.blood:14`) get a **different id per occurrence** when
`assign_ids` walks the root. Result: every occurrence of the same unnamed `toVar` emits
`nodeVarN = <initializer>` again and reads a different variable. Only `toVarName` vars are
stable (name-keyed by the `stage_vars` presence check).

Minimal repro (`probe55b.blood` cases A/B/C, emitted WGSL):
```
# B: irr = vec3(0.5).toVar(); stack[ assign(irr, irr*0.25), assign(t, t + irr*2) ]
directDiffuse = vec3<f32>( 0.0, 0.0, 0.0 );
nodeVar1 = vec3<f32>( 0.5, 0.5, 0.5 );
nodeVar2 = vec3<f32>( 0.5, 0.5, 0.5 );
nodeVar1 = ( nodeVar2 * vec3<f32>( 0.25 ) );      // dead: nodeVar1 never read again
nodeVar3 = vec3<f32>( 0.5, 0.5, 0.5 );            // fresh uncompensated copy
directDiffuse = ( directDiffuse + ( nodeVar3 * vec3<f32>( 2.0 ) ) );
```
three.js gives `directDiffuse += (0.5*0.25)*2 = 0.25`; port emits `0.5*2 = 1.0`.
Control C (same with `.toVarName("irrN")`) emits the correct
`irrN = vec3(0.5); irrN = irrN * 0.25; directDiffuseC = directDiffuseC + irrN * 2.0;`.

Impact in the real graph (`physical_all` FS, `probe55_out.txt`): `PhysicalLightingModel.blood:522,530-531`
(`mut_irradiance`), `:701,709-710` (`mut_diffuse`), `:732,737-738` (`mut_indirectSpecular`) are
unnamed `.toVar()`s. Emitted:
- `nodeVar2 = ( nodeVar3 * sheenEnergyComp );` then `directDiffuse += nodeVar4 * …` and
  `directSpecular += nodeVar5 * …` with `nodeVar4/5 = dotNL * lightColor0` (uncompensated);
- `nodeVar11 = ( nodeVar12 * sheenEnergyComp );` then `indirectDiffuse += nodeVar13` (fresh);
- `nodeVar14 = ( nodeVar15 * sheenEnergyComp );` then `indirectSpecular += nodeVar16` (fresh).
So for any Physical material with **sheen** the sheen energy compensation
(`PhysicalLightingModel.js:654,842,893`) is dropped from all four reflected-light terms →
silently brighter than three.js. Before w194 the WGSL was invalid (nested assigns), so this was
masked; it is a live numeric divergence now and no test/checksum catches it.
Fix (small): in `graphBuildVar`, when `n.name == ""` derive a deterministic name from the
node's structural key (`"nodeVar" + graphNodeKeyCached(n)` hash) and pass it as `nm`; the
existing `stage_vars`/`present` check then reuses one var + one initializer for all
occurrences. (Or make the three lighting temporaries named vars, but the graph-level fix also
covers any other unnamed `.toVar()` used as an assign target, e.g. probe55c K.)

### P2 — `assign_cache` memoization is position-blind (and duplicate-id aliasing)
`WGSLNodeGraph.blood:99, 1799-1806, 1842, 1852`: keyed by `n.id` only, never invalidated
inside a stage. With a non-zero id (clones preserve ids; `Node.new` ids are non-zero too)
a second build of the same `AssignNode` returns the cached target **without re-emitting**
`target = source;`:
- `probe55c` H (`s.id=777`, stack: `mut=2; s; mut=9; s`): emits `mut=2; acc=mut; mut=9;`
  — second `acc = mut` dropped → `acc` is 2, three.js gives 9.
- `probe55c` I (same `s` in loop body and after loop): `lx = lx + 1.0` inside loop emitted,
  the post-loop occurrence emits nothing → `lx` 4, three.js gives 5.
- J (same `s` in both `select` branches) is fine (statement hoisted once, both branches read target).
- Two *different* `AssignNode`s sharing an id: the second one's statement is dropped entirely.
Three.js builds `AssignNode` on every occurrence (it is not cacheable), so duplicates are
harmless there. Fix: drop `assign_cache` (duplicate statements are value-identical to three), or
scope it to the target-position chain only (clear it when a non-Assign source is built).
Note: with id-0 nodes (the common case) assign_cache never hits because assign_ids gives each
occurrence a distinct id, which is why tests/probes with fresh nodes do not show H/I.

### PASS — key_cache / type_cache duplicate-id guard
`WGSLNodeGraph.blood:740-766`: full depth-0 key text is recomputed on every hit and compared;
mismatch poisons `key_cache[id]=""` (stays poisoned; `.Some(_)` never re-inserts); `None`-only
insert keeps it. `graphNodeType` (`:1105-1130`) now guards `type_cache` with
`type_cache_key` (full key) — dup-id vec3/float repro fixed (tests `WGSLNodeGraph_tests:910-920`
+ my probe). Cost: `graphNodeType` builds a full key on every query, but bench shows a net
speed-up from the smaller WGSL (physical all 347→61 ms, standard 44.5→28.5 ms, allocs 1.42 M→342 k),
so **no perf regression**; if `graphNodeType` becomes hot on big graphs, cache the key string
in a `key_str_cache` to avoid rebuilding it per type query.

## 2. Lighting stack (`LightingContextNode` + models)

PASS — `LightingContext.stmts` (`LightingContextNode.blood:82-128`): `lighting_assign/add_assign/
mul_assign` push `AssignNode(var, var ± value)` and return the variable; `lighting_ensure_var`
promotes non-lvalues via `toVar()` (only `alpha_target = diffuse_color().a()` in practice).
`LightsNode.blood:782-869` order = start → per-light setup (direct / ambient irradiance) →
`lighting_model_indirect` once → `totalDiffuse` → `totalSpecular` → `outgoingLight` → `finish`;
`lighting_model_attach_preamble` puts physical preamble then `stmts` in construction order into
one `Stack` whose output is `outgoingLight` — identical to three's `LightsNode.js:386-430` +
`LightingModel.js:31-39`. Emitted physical_all statement sequence matches three
(sheenSpecularDirect, clearcoatSpecularDirect, directDiffuse, directSpecular per light; irradiance
init + ambient add once; sheenSpecularIndirect, totalScatteringDielectric, indirectDiffuse;
clearcoatSpecularIndirect/clearcoatRadiance/radiance/indirectSpecular; clearcoat & indirectSpecular
AO multiplies; totalDiffuse/totalSpecular/outgoingLight; clearcoat then sheen finish; `output.color`
reads `outgoingLight`). Audit-51 replay bugs fixed: `irradiance = irradiance + render.lightColor2`
1× (was 9×), `indirectSpecular +=` 1×, Phong `directDiffuse +=` 1× per light, basic indirect 4
statements once. Irridescence unrolled 2 iterations (`k=1,2`) legitimate (three's `Loop(2)`).
**P1 numeric divergence**: the unnamed-var bug of §1 (sheen compensation lost).
GLSL path: `AssignNode.blood` / `GLSLNodeBuilder.blood` untouched; LightingModels (19),
NodeMaterialBuild (6), NodeMaterial* (41) pass.

## 3. Outline / TAAU

PASS — `OutlineNode.blood:74-78` `_cameraNear=0.1`, `_cameraFar=2000.0` = `PerspectiveCamera`
defaults (three uses `reference('near','float',camera)`; port has no camera object — a camera with
non-default near/far still gets 0.1/2000, documented limitation, unchanged from three's default).
`:200-203,253-272` `outline_depth_sample`: depth-format sample typed float → single `.x`
(no `.x.x`), plain/valueless sample → `.r()` → `.x`. Tests cover both (7/7).
`TAAUNode.blood:182,188-201` `taau_refresh_history_texture` called from `new:237`, `setSize:255`,
`swap_targets:384`; id = `textures[0]`, size follows RT, sync() called. `:396-397` captures
`builder.reversed_depth_buffer`, `:319` restores it on `sync_resolve`'s fresh builder;
`sampleCurrentDepth(..., reversedDepthBuffer, builder)` matches `TAAUtils.js:92`. Dead
`TAAU_HISTORY_NODE_ID` removed (0 references in `src/`). Tests TAAU 17/17, TAAUtils 9/9,
Reprojection 7/7.

## 4. Tests (scratch, one blood at a time, `alarm 240`)

| target | result | | target | result |
|---|---|---|---|---|
| LightingModels | 19/19 | | NodeMaterialBuild / NodeMaterials | 6/6, 21/21 |
| LightsGraph / LightsNode | 11/11, 15/15 | | MeshPhysical/Standard/Basic/Phong/Toon/Shadow | 4,3,3,2,2,2 |
| AmbientLight / HemisphereLight | 1/1, 3/3 | | WGSLNodeGraph / WGSLNodeBuilder / _graph | 34/34, 29/29, 41/41 |
| LightingModel | 1/1 | | WebGPUBackend (+upload) | 41+12 = 53 |
| AssignNode / StackNode / ConditionalNode | 6/6, 1/1, 9/9 | | WebGPUFrame / _tsl | 4/4, 10/10 |
| TSLCompat / NodeBuilder / Node | 14/14, 18/18, 5/5 | | ShaderValidity / QuadPass | 12/12, 24/24 |
| Outline / TAAU / TAAUtils / Reprojection | 7/7, 17/17, 9/9, 7/7 | | | |

Test strictness (item 4): `LightingModels_tests` / `LightsGraph_tests` / `LightsNode_tests` /
`AmbientLightNode_tests` / `HemisphereLightNode_tests` replaced "accumulator is AssignNode" with
`ctx.irradiance.type_name() == "VarNode"`, `ctx.stmts.len() == N`, and per-statement
target name + source operator checks (e.g. `direct_adds == 2`, `spec_adds == 3`,
`stmts.len() >= 7` for physical). Strictly stronger. `NodeMaterialBuild_tests` now checks
`fragment_flow` contains the two accumulator statements (previously only `fragment_code` had
`directDiffuse`/`EmissiveColor`). Only relaxation: LightsGraph basic size bound 1500→1200 B
(actual 1882 B; the Physical-fallback discriminator is still > 1200). ShaderValidity adds 3 tests
incl. a WGSL validator negative/positive control and exact per-light statement counts — it does
**not** assert the sheen compensation term, so the P1 above passes it.

### P2 — `bench/RESULTS.md` checksums stale
`bench/RESULTS.md:2519-2524` still says current physical-all = 732060960, standard 2193220830,
physical 1462186720 ("unchanged throughout"). w194 changed them to 730786740 / 2193663210 /
1462359560 (reproduced here). RESULTS.md was not updated by `a09b51c`.

## 5. Suggested fixes (priority order)
1. **P1** `graphBuildVar` (`WGSLNodeGraph.blood:1745`): stable name for unnamed `VarNode`s
   (hash of `graphNodeKeyCached(n)`), or name the three physical temporaries. Add a ShaderValidity
   assertion that `nodeVar*` produced by `sheenEnergyComp` is read by `directDiffuse`/`indirectSpecular`.
2. **P2** `assign_cache` (`WGSLNodeGraph.blood:99,1799-1852`): remove, or clear at each
   StackNode item / non-assign source; add probe55c H/I as unit tests.
3. **P2** update `bench/RESULTS.md` checksum table for w194.
