# AUDIT-56 — w209-nodebox (commit `2d7df7a`), independent read-only audit

Scratch copy of the shared repo at `2d7df7a` (`agents/audit-56`, deleted); parent comparison from
`git archive 299bb8d` in `agents/audit-56/parent`. Probes `bench/probe56*.blood` only in scratch.
Every `blood` run one-at-a-time via `export PATH="$HOME/.blood/bin:$PATH"`, tests `alarm 240`,
bench `alarm 300`. Nothing in the shared repo was edited.

## Verdict

| # | Item | Result |
|---|---|---|
| 1 | NodeKind boxing (sizes, Box semantics, arm fidelity, WGSL/GLSL parity) | **PASS** (1 doc nit, 1 P2 perf nit) |
| 2 | P1 unnamed VarNode identity via structural hash | **P1 — UNSOUND** (over-merges distinct vars; 4 collision classes reproduced) |
| 3 | P2 assign_cache removal | **PASS** |
| 4 | Checksums / WGSL validity / alloc+byte claims / tests | **PASS** (checksums + alloc/bytes reproduced; tests pass except 10 pre-existing materials/nodes failures also present on parent) |

## 1. NodeKind boxing — PASS

Size probe (`std.mem.size_of`, probe56):
`Node=360` (was 768), `NodeKind=80` (was 488), `FunctionCallData=176`, `UniformArrayData=104`,
`Option<Material>=432`, `Option<Box<Material>>=8`, `Material=424`. All size claims hold.
Nit: `src/nodes/Node.blood:61` comment says "~184 B inline"; measured 176 B.

Box semantics (probe56): `Box.clone()` / struct clone deep-copies (`b2.set()` does not touch `b1`;
Holder clone isolates the box); `.view()` is a read (iterating `d.parameters` / `d.v` leaves the box
intact); `.get()` returns an independent copy (`g1.a = "getmut"` leaves `b1.view().a == "orig"`).
No `.set()`/`.take()` on these three payloads anywhere in `src` (grep), so no shared-box mutation is
possible: every writer (`FunctionCallNode.sync_kind` :87, `UniformArrayNode.sync` :71,
`assign_ids` :584, `material_reference_node` :337) allocates a fresh `Box.new`. Every reader uses
`data.view()` (read-only) or `tsl_unbox_material_opt` (`.get()` copy). No aliasing/mutation bug.

Arm fidelity: all `.MaterialReference` / `.UniformArray` / `.FunctionCall` constructions and matches
across `src` were updated (grep); no stale 2/3/9-field matches remain (only AST transpiler
`FunctionCall { name, params }`, unrelated enum). `Node.generate_node_type` `.UniformArray` inlines
the exact body of `uniform_array_generate_node_type` (UniformArrayNode.blood:130). GLSL
`getUniforms` (GLSLNodeBuilder.blood:933) reads the same fields. `Node.children`,
`assign_ids`, `graphKeyAppend`, `graphCountUsage`, `graphBuildNodeInner`, `graphBuildMaterialReferenceNode`
map 1:1.

Perf nits (not correctness, **P2**):
- `src/nodes/MaterialReferenceNode.blood:337` does `tsl_box_material_opt(tsl_copy_material_opt(m))`
  → two deep Material copies + Box; `:346` `n.kind.clone()` deep-clones the Box, then
  `tsl_unbox_material_opt` `.get()` clones again. ~5 Material copies per `material_reference_generate`.
  Fix: `tsl_box_material_opt(material)` alone, and unbox via `data.view()` instead of `kind.clone()`.
- `src/renderers/webgpu/nodes/WGSLNodeGraph.blood:1373` `graphBuildFunctionCall(..., d.parameters.clone(),
  ... d.named_values.clone(), ...)` and `:1287` `d.value.clone()`: boxing turned formerly moved
  match fields into deep clones on every FunctionCall/UniformArray build (Vec<Node> clone deep-clones
  each Node incl. its Box). Fix: pass `data` (the Box) or read through the view inside the callee.

## 2. P1 unnamed VarNode identity — **P1 (correctness)**

Mechanism: `NodeBuilder.blood:85` `var_ids: Map<str,u64>`; `assign_ids` (:321-341) hashes unnamed
`.Var` nodes with `assign_ids_var_hash` (:165) and reuses an id per hash. Downstream
`get_var_from_node` keys `NodeData` by `node.id`, so equal hash ⇒ one `nodeVarN`, one initializer,
shared assign target.

Passes (as claimed): probe B now emits `nodeVar1 = vec3(0.5); nodeVar1 = nodeVar1 * 0.25;
t = t + nodeVar1 * 2.0;` (regression test passes); physical-all sheen: `nodeVar1` (irradiance L0),
`nodeVar2` (irradiance L1), `nodeVar3` (diffuse), `nodeVar4` (indirectSpecular) are distinct;
`nodeVar1 = nodeVar1 * vec3(1 - max(max(Sheen.x,Sheen.y),Sheen.z) * max(IBLSheenV, IBLSheenL))` is
then read by `directDiffuse`/`directSpecular`; `nodeVar3`→`indirectDiffuse`; `nodeVar4`→
`indirectSpecular`. Emitted sheen formulas match three.js `PhysicalLightingModel.js:297-311, 643-654,
830-842, 885-893` (IBLSheenBRDF coefficients a=-1.9362+1.0678r+0.4573r²-0.8469/(r+0.1),
b=-0.6014+0.5538r-0.4670r²-0.1255/(r+0.1), `1 - max(sheen)*albedo`) → numeric equivalence PASS for
the bench graphs. Parent had duplicate `irradiance` vars per light (4 instead of 2); HEAD emits 2.

But the hash is only used as an identity and **never verifies structural equality**; four distinct
collision classes merge genuinely different variables (three.js gives distinct VarNodes):

(a) Over-merge: two separate `toVar()` with equal initializer are merged even though they are
distinct variables. Repro (probe56, graph id 101):
`a = float(0.5).toVar(); b = float(0.5).toVar(); stack: assign(a, 1.0); output = b`
Emitted: `nodeVar1 = 0.5; nodeVar1 = 1.0; output.color = vec4(nodeVar1)` → 1.0; three.js gives
`b = 0.5`. Same with `output = c.add(d)` → `nodeVar1 + nodeVar1` (2.0 vs three 1.5).
This is the most likely real-world hit (two accumulators initialised to the same constant, one
assigned later). The bench graphs happen to have distinct initializers per unnamed var so are not
affected, but the fix is unsound in general.

(b) Depth ≥ 4 fallback ignores the subtree (`NodeBuilder.blood:184-186`: `if depth >= 4 { return
assign_ids_mix(h, n.id) }`, fresh nodes have `id == 0`). Repro (probe56h):
`rchain(10) = x.add(y.add(z.add(x.add(vec3(10))))).toVar()` vs `rchain(20)`; stack[v1, output=v2].
Emitted only `nodeVar1 = ... + vec3(10,10,10)`; `output = nodeVar1` → 10; three.js gives 20.

(c) `assign_ids_hash_f64` (`:137-139`) narrows f64→f32 before hashing. Repro (probe56, id 103):
`float(0.1).toVar()` and `float(0.1000000001).toVar()` merge → only `nodeVar1 = 0.1;` emitted;
three.js has two vars (0.1 and 0.1000000001).

(d) Unhandled arms fall back to `n.id` (`:314`, `_ => mix(h, n.id)`) = 0 for fresh nodes. Arms
not hashed: Texture, Sample, Isolate, BufferAttribute, Buffer, StorageBuffer, StorageTexture,
Parameter, Varying, Loop, Flip, Set, Context, MRT, OutputStruct, StructType, Deferred, SubBuild,
OverrideContext, Inspector, Shadow, Lights, PMREM, Environment, PassTexture(s), MaterialReference,
Temp/Input/Bare. Repro (probe56, id 104): `t1.node.toVar()` and `t2.node.toVar()` (two different
TextureNodes) merge → one `nodeVar1`, only the first initializer emitted. Also `.Code` (`:310`)
omits `includes`, `.Uniform` omits group.shared/order.

Suggested fix (choose one):
- Preferred: don't merge on content at all. Give the *same Node value* one id by identity, not
  structure: keep a per-build identity token on the VarNode created by `toVar()` (e.g. set a
  nonzero `n.id` in `var_node`/`Node.toVar` from a counter, or store `origin_id`), and have
  `assign_ids` propagate the origin id instead of hashing. Copies of one `toVar()` share the token;
  distinct `toVar()` calls never do.
- If a hash must stay: (1) drop the `depth>=4` early return (or return a "distinct" sentinel when
  any node past depth 4 has `id==0`), (2) hash f64 bit patterns (`std.f64.to_bits`) not f32,
  (3) hash every payload field / every arm (return a fresh-id sentinel for opaque arms instead of
  `n.id`), (4) include a per-`toVar()` call token so identical-initializer distinct vars never
  collide. Note `key_s = "${mut_key}"` (`:333`) also allocates a string per unnamed var; use
  `Map<u64,u64>`.

## 3. P2 assign_cache removal — PASS

`assign_cache` field, its reset in `graphBeginStage`, and both lookups/inserts in
`graphBuildAssign` are gone (`WGSLNodeGraph.blood:1790-1841`); every `AssignNode` occurrence emits
`target = source;` and evaluates to the target. Regression test covers H (`acc = 2.0; acc = 9.0;
acc = 2.0;`), post-loop increment (I) and two distinct AssignNodes sharing id 888 (both emit) and
passes. Loops/branches: emit inside the branch body that builds it (same as three.js, which does not
cache AssignNode); `graphLine` always goes to the current flow buffer, so no hoisting out of
if/loop. No remaining `assign_cache` references in `src`. WGSL scans below show 0
assignment-in-expression and 0 assign-to-`let`.

## 4. Checksums, WGSL validity, memory claims, tests — PASS

bench_webgpu (scratch, `alarm 300`, exit 0) reproduced every claim:
- checksums: basic 2302142040, standard 2193542970, physical 1461007060, physical_all 731343420,
  frame 1020 ✓ (probe wgsl_sum: 2257002 / 73118099 / 73050353 / 73134342; ×1020/×30/×20/×10).
- allocs/bytes: standard 130366 allocs / 63.32 MB (claim 130k / 63.3); physical 146546 / 69.27 MB
  (claim 147.8k→69.3 MB bytes ✓, allocs ~0.9 % below claim — sampling noise); all 302063 /
  154.77 MB (claim 302k / 154.8) ✓.
- parent 299bb8d wgsl_sum: basic 2257002 (identical), standard 73122107 (FS 15511), physical
  73117978 (18248), all 73078674 (51344) = audit-55 w194 values.

WGSL validity (python scan of VS+FS of basic/standard/physical/physical_all): 0
assignment-in-expression, 0 assign-to-`let`, 0 duplicate let/var declarations, 0 use-before-declare,
0 assignment to undeclared names. HEAD FS sizes: basic 769, standard 14611, physical 17393,
physical_all 43330; `unsupported=0` everywhere.

Boxing did not change WGSL: parent-vs-HEAD diff is 0 lines for basic VS/FS and all VS; standard FS
13, physical FS 12, physical_all FS 45 lines after normalising `nodeVarN`/`nodeN` names — all are
removed duplicate unnamed-var declarations/initializers (P1) or added `let` CSE hoists from shifted
ids, value-equivalent.

Tests (scratch, one at a time, `alarm 240`):
| target | result |
|---|---|
| src/nodes | 550 passed / 0 failed |
| src/materials/nodes | 67/77, **10 failed — pre-existing** (identical 67/77 on parent 299bb8d; e.g. `.MaterialReference` arm vs `materialReference().node` being `.Bare`, sheenRoughness clamp; untouched by w209) |
| src/renderers/webgpu/nodes | 82/82 (incl. 3 new WGSLAssignRegression tests) |
| WebGPUBackend_tests + WebGPUBackend_upload_tests | 41 + 12 = 53/53 |
| WebGPUFrame_tests + WebGPUFrame_tsl_tests | 4 + 10 = 14/14 |
| ShaderValidity_tests | 12/12 |
| WebGLRendererQuadPass_tests | 24/24 |
| src/renderers/common | 170/170 |
| src/renderers/webgl-fallback/nodes | 13/13 |

## Issues summary

- **P1** `src/nodes/NodeBuilder.blood:165-175,184-186,314,137-139,333` — structural hash is used as
  VarNode identity without equality check; over-merges distinct `toVar()` (repros a–d above).
  Fix: identity token per `toVar()` call (preferred), or make the hash collision-free for the
  cases listed (drop depth cut-off, f64 bits, all arms, call token, `Map<u64,u64>`).
- **P2** `src/nodes/MaterialReferenceNode.blood:337,346` redundant double Material clone/box;
  `src/renderers/webgpu/nodes/WGSLNodeGraph.blood:1287,1373` extra deep clones of boxed payloads
  introduced by `data.view()`; `Node.blood:61` comment "~184 B" → 176 B.
- No P0.
