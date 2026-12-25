# AUDIT-50 — Perf round 21 (w180, commit 4612504) vs parent b1cadcf

Independent read-only audit. Scratch copy of `blood-three` at 4612504 and a `git archive b1cadcf`
parent copy, both under `agents/audit-50*` (deleted after writing this report). All builds/tests run
one `blood` at a time via `$HOME/.blood/bin/blood`, tests/bench under `alarm 240`. Repo untouched
(`git status` clean).

> **Follow-up (w188-a50fix):** all three P2 findings in this report are fixed. `key_cache` now
> validates each entry with a cheap node fingerprint and poisons an id on mismatch; duplicate-id
> graphs emit both expressions again (new test in `WGSLNodeGraph_tests.blood`).
> `defaultGetRenderObject` breaks on the first matching object (new test in
> `RendererPipeline_wire_tests.blood`). `bench/RESULTS.md` Round 19/21 tables and notes now record
> the checksum history: `732094510` (Round 19) → `732687750` (after w181 `smoothstep` fix) →
> **`732060960`** (after w184 iridescence statement fix; current measured value, allocs 1 279 238,
> bytes 1 178 312 618, WGSL 169 461 B). The 732687750 figures in section 1 are the values at
> `4612504`/`b1cadcf`; they are superseded by the w184 value, not contradicted.

## Verdict

**No P0.** Round 21 is byte-equivalent on WGSL output and passes every bounded test. Two P2
correctness/latent issues (one in the new `key_cache` memo, one in `defaultGetRenderObject` order)
and one P2 documentation inaccuracy (the claimed "physical all" checksum does not reproduce — at
parent either).

| File | Verdict |
|---|---|
| `src/renderers/webgpu/nodes/WGSLNodeGraph.blood` | **PASS** (key text proven identical; key_cache P2 hazard) |
| `src/nodes/PMREMNode.blood` | PASS |
| `src/nodes/MemberNode.blood` | PASS |
| `src/nodes/BitcastNode.blood` | PASS |
| `src/renderers/common/ChainMap.blood` | PASS |
| `src/renderers/common/RenderLists.blood` | PASS |
| `src/renderers/common/RenderList.blood` | PASS |
| `src/renderers/common/RendererPipeline.blood` | PASS (P2: `defaultGetRenderObject` last-vs-first match) |
| `src/renderers/webgpu/WebGPUBackend.blood` | PASS |
| `bench/RESULTS.md` Round 21 table | **P2** stale "physical all" checksum |

## 1. WGSL byte-equivalence (checksums)

`blood run --release bench_webgpu.main` in scratch (current vs parent):

| case | 4612504 | b1cadcf | expected (RESULTS) |
|---|---:|---:|---:|
| basic textured | 2302142040 | 2302142040 | 2302142040 OK |
| standard 2 lights + DFG_LUT | 2193220830 | 2193220830 | 2193220830 OK |
| physical (anisotropy) | 1462186720 | 1462186720 | 1462186720 OK |
| **physical all** | **732687750** | **732687750** | **732094510 MISMATCH** |
| WebGPUFrame render (cached) | 1020 | 1020 | 1020 OK |

All other webgpu_bench checksums (buildTSLMaterialGraph 2302144080, standard frame 17823901515,
addWebGPUSceneObject 227250288, program creation 24928800, bind groups 9792000) also identical to
parent and to RESULTS. Alloc counts match the Round 21 table exactly (basic 603, standard 203009,
physical 223875, physical all 1284542, cached frame 27.66 allocs / 4188 bytes).

**P2 — `bench/RESULTS.md:2493` (and `:2506`, `:2522` "all checksums identical")**: "physical all"
is documented as `732094510 (same)`. That value is from round 19 (`ddabab7:bench/RESULTS.md:2278`,
before the w181 `smoothstep` arg-order fix in `src/nodes/TSLCompat.blood`, the only nodes/renderers
src change between `ddabab7` and `b1cadcf`). Actual checksum at both `b1cadcf` and `4612504` is
`732687750`. Round 21 did not change it: I dumped vertex+fragment WGSL for basic/standard/physical/
physical-all from both trees (226 232 bytes each) and `cmp` reports **byte-identical**. Fix: update
the Round 21 table cell (and round 19's "new" claim) to 732687750, or note it as a w181 delta.

## 2. Bounded tests (scratch, one file per `blood test`; multi-target syntax is refused)

| target | result |
|---|---|
| `src/renderers/webgpu/nodes` | 76/76 |
| `src/renderers/webgpu/utils` | 29/29 (nodes+utils = 105) |
| `src/renderers/webgpu/descriptors` | 65/65 |
| `WebGPUFrame_tests` / `WebGPUFrame_tsl_tests` / `WebGPUMockDevice_tests` | 4 + 10 + 4 = 18/18 |
| `WebGPUBackend_tests` / `WebGPUBackend_upload_tests` | 39 + 12 = 51/51 |
| RendererPipeline / _wire / _webgpu / Renderer / RenderLists / RenderList / ChainMap / StandardDrawingPipeline | 12+5+3+13+2+7+4+3 = 49/49 |
| PMREMNode / BitcastNode / RangeNode / ArrayElementNode | 1+4+5+4 = 14/14 |

All green; matches the Round 21 claim. Note `blood test A B C` returns `refused … unknown test
target`; only a single path per invocation works.

## 3. Per-file findings

### WGSLNodeGraph.blood — key builder: PASS (proven)

Wrote a scratch probe test (`Probe50Key_tests.blood`) with the **old** `graphNodeKeyDepthSlow` +
`graphValueKey` copied verbatim from `b1cadcf` and a `pub` wrapper around the new `graphKeyAppend`,
then asserted `old(n) == new(n)` for every arm: Const (typed/untyped), Parameter, Attribute, Index,
Object3D, Material, MaterialReference, Operator, Math (b/c Some/None), Convert, Array, Join
(Some/None), Split, Flip, Set, Bitcast, PackFloat, UnpackFloat, Bitcount, Code, FunctionCall
(params+named), TextureSize, Conditional (Some/None), Varying, Var, Member, ArrayElement, Property,
BufferAttribute (Some/None type, instanced true/false), UniformArray, Buffer, StorageBuffer, StorageTexture,
PMREM, Environment, Lights (2 entries), Shadow (`Some(55)`, and `None`/`-1i64`), Range
(`3735928559u32`), depth>2 cutoff (`id:<id>`), Bare→hash fallback, Uniform named/unnamed, Texture
(with level/uv/bias). **1/1 passed** — text is byte-identical, including bool and i64/u64/u32/f64
formatting. `graphValueKey` and the `graphNodeKeyDepthCached`/`Slow` split are unchanged.

**P2 — `WGSLNodeGraph.blood:721-731` (key_cache by id)**: `key_cache` is per `WGSLNodeGraph`
instance, and `WGSLNodeGraph.new()` is only called in `buildWGSLNodeGraphWithContext:2821` /
`buildWGSLComputeGraphWithContext:2899`, so there is **no cross-build staleness and no sharing
between two NodeBuilders**. Within one build, however, the cache assumes `node.id` is a function of
structure. Blood `Node.clone()` is a value clone that **copies `id`**, and `NodeBuilder.assign_ids`
preserves non-zero ids (`NodeBuilder.blood:113-121`), so two different nodes with the same non-zero
id can legally reach the graph (e.g. `let b = a.clone(); b.kind = …` after `with_id`/`assign_ids`).
Old code recomputed the key and kept both expressions; new code collides them.
Repro (scratch `bench/probe50b.blood`, both trees): `x = float(0.5)`, `a = x.add(x); a.id = 500`,
`b = x.mul(x); b.id = 500`, `frag = a.add(a).add(b).add(b)`.
Parent fragment shader: `let node500 = ( 0.5 + 0.5 ); let node500 = ( 0.5 * 0.5 );` (both values, then
duplicate let name — pre-existing under duplicate ids). Current: only `let node500 = ( 0.5 + 0.5 );` —
the `0.5 * 0.5` expression is silently dropped and both terms read `node500`, i.e. wrong shader.
Not hit by normal builds (user nodes keep `id == 0`; `assign_ids` works on clones) nor by any test.
Suggested fix: poison the entry on mismatch instead of returning blindly — in `graphNodeKeyCached`,
if a cached key exists recompute and compare, and on difference store `""` (treated as "no cache")
or key the cache by `(id, kind discriminant + first structural field)`; alternatively have
`Node.clone()`/`with_id` reset `id` to 0. Lowest-cost: treat `""` as poisoned and recompute.

**take_data_from_node (`:1105, :1121, :1131`) — PASS**: `take_data_from_node` (`NodeBuilder.blood:392`)
is `remove`; each take is followed by `set_data_from_node` with no intervening builder/graph call
(only local field mutation or `out.clone()`), so no data is observable as missing. Same take/set
pattern is already used by `increase_usage` and `node_setup`. Analyze (`graphCountUsage:748`) also
re-inserts immediately. No later setup/analysis/countUsage reader sees a hole.

**graphBaseNode wrappers removed — PASS**: `PMREMNode.setup_fields` is a field-for-field copy of
the old body (`setup` delegates); `RangeNode.setup_fields` already existed and ignores `node`;
`MemberNode.generate_node_type_fields` is identical to `generateNodeType` over `graphBaseNode(n)`
(same `node_type` precedence, same `"float"` fallback; only difference is one extra pure
`getMemberType` lookup in the missing-member branch); `bitcast_generate_node_type_fields` matches
`BitcastNode.generateNodeType`; `ArrayElementNode.generate_node_type_fields` already existed.
Dropped `.clone()`s at `OutputStruct`/`Stack`/`Array`/`Struct`/`FunctionCall`/`gradNode`/`Member`/
`Bitcast`/`ArrayElement`/`TextureSize` call sites only remove copies — all are read via value
parameters or field matches, no read-after-move (compiles; all 105 node tests pass; WGSL identical).

### PMREMNode.blood / MemberNode.blood / BitcastNode.blood — PASS

Borrowed-field helpers are exact equivalents of the removed wrapper structs (see above). New
helpers take `Node` by value and clone only where the old code cloned (`uvNode`/`levelNode`). No
change to `MemberNode.generate_fields` / `MemberNode.generate` / `BitcastNode.generate`.

### ChainMap.blood — PASS

`chainMapKey` builds the same `"<len>:<id0>,<id1>,…"` text (`push_u64` decimal == old `"${u64}"`),
capacity `24 + 8n` is only a hint. `ChainMap_tests` 4/4 pass (includes `chainMapKey([3,4]) == "2:3,4"`).

### RenderLists.blood — PASS

`get`: key built once; existing branch updates `frameId` in place via `with_value_mut` and returns
`get_str(k)` clone; new branch inserts once. Probe (`Probe50RL_tests`, scratch): after `update(6)`,
`get` returns `frameId == 6`, the stored entry's `frameId` is also 6 (with_value_mut writes through),
and `activeLists[key].frameId == 6`. Returned list is a copy (mutating it without `put` does not
change the cache). `put_move` stores an owned list; only caller is `_renderScene:1895`, where
`renderList` is dead afterwards. Prune path (`update`) unchanged and still uses `lists.set(chain, cleared)`.

### RenderList.blood — PASS

`begin()`/`clear()` now `.clear()` the existing Vecs instead of allocating. Nothing can hold a view
across the mutation: the Blood borrow checker rejects `let v = l.opaque; l.begin()` (`live_view`
error), and every other holder (`renderList.opaque.clone()`, `cloneRenderList`, `lightsToSet`) is an
explicit clone. `RenderList_tests` 7/7 pass.

### RendererPipeline.blood — PASS (one P2)

- `_renderObjects`/`_renderTransparents` `[RenderItem]` slices: callers (`_renderScene:1879,1882`,
  `_renderBundle:2164,2167`, compile path) pass fields of a list that is not mutated during the
  render; `_renderObjects` only reads items. Probe: 3 consecutive `_renderScene` calls with a
  double-pass transparent list keep `opaque == 2`, `transparent == 2`, `transparentDoublePass == 1`,
  `backSidePassItems == 1`, `frontSidePassItems == 2`, `info.calls == 3`; opaque order stays sorted.
- `projectDefault(move list)`: `None` branch is the old `projectFromList` without the clone (list is
  an owned local from `renderLists.get`); `Some` branch unchanged.
- `put_move` at `:1895`: nothing after it reads `renderList` (only `r.info.finishRender`,
  `inspector.finishRender`, `sceneOnAfterRender` hook with ids). A second pass / next frame calls
  `renderLists.get` which returns a fresh clone of the stored list; cached-frame bench (200 frames)
  checksum 1020 == parent. Nested `_renderScene` only comes from `_renderOutputLayers` with a quad
  scene request (different key); no shadow pass re-enters `_renderScene`.
- `ClippingContext.updateGlobal` in place: identical to clone→update→assign; no re-entrancy change.
- `buildDrawRequest` / `backend_draw` `get_view`/`with_value_mut`: reads only, results copied into
  `BuiltDrawRequest`/`DrawQueryRecord`; `resolveRenderObject` gets a borrowed `d` where it used to
  get a clone of the same value.
- **P2 — `RendererPipeline.blood:964-1003` (`defaultGetRenderObject`)**: old code returned the
  **first** entry whose `object_id`+`material_id` matched (iterating a snapshot of `keys`); new code
  loops all keys and keeps the **last** match (`found = id` overwrites). If two registered render
  objects share `object_id`+`material_id` (allowed — keyed by `render_object_id`), the selected
  object and its updated `camera_id/group_id/clippingContext_id` silently change. Fix: `if ro… {
  found = id; break }` (or `if found == 0u64 { found = id }`).

### WebGPUBackend.blood — PASS

`drawInto` takes `data` by value; the only early returns (`pass == 0`, `pipeline_error`) are
**before** `std.mem.take`, and there is no return between take and `std.mem.replace`; the taken
struct is replaced at `:2457-2461` and written back with `setRenderContextData(context_id, move data)`.
`@derive(std.Default)` on `WebGPURenderContextSets` (4 fields: u64, Vec, u64, Vec) is valid; the
default value is only ever used as the placeholder left behind after `take` and as the dropped
`_old` of `replace`. Array-camera path (`draw:2489-2509`) clones `bundleSets[idx]`, mutates, writes
back, then `drawInto` takes it again — unchanged semantics, still correct. Covered by existing
tests: cached repeat draw (51/51 incl. "draw issues … (cached on repeat)"), bundle begin/finish,
array-camera layers, occlusion queries — all pass.

## 4. Coverage gaps checked with probes (scratch only, deleted)

1. `Probe50Key_tests.blood` — old vs new key text for every `NodeKind` arm: PASS.
2. `Probe50RL_tests.blood` — `RenderLists.get` frameId in-place update across frames + `put_move`
   round-trip; `_renderScene` 3× with double-pass transparent list: PASS.
3. `probe50.blood` — WGSL dump of 4 material graphs current vs parent: byte-identical.
4. `probe50b.blood` — duplicate-id key collision: current drops an expression (P2 above).

Not covered by existing tests (and still untested in the repo): a second render of the *same*
scene/camera asserting list contents after the render (only `info.calls == 2` and
`activeLists.len() == 1` are asserted in `Renderer_tests.blood:263-270`), and a duplicate-node-id
graph. Recommend adding the former as a regression test and either fixing or documenting the latter.
