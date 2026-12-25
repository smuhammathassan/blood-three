# AUDIT-47 — correctness audit of 9cad651 (w160-perf12 + w170-perf18)

Read-only audit. Scratch: `agents/audit-47` (current 383a10a) and `agents/audit-47-old` (9cad651^) for byte/behaviour diff probes.
All probes run with `blood test` in scratch; nothing in the shared repo was modified.

## Summary

| # | Severity | File | Issue |
|---|----------|------|-------|
| 1 | P1 | src/renderers/webgl/WebGLRenderLists.blood:270,314 | `sortDefault` quicksort is unstable; old `sort_by`/three.js `Array.sort` are stable. Confirmed with probe (ties reordered). |
| 2 | P1 | src/renderers/webgl/WebGLBindingStates.blood:265,528/548/570 | Fast-path tuple ignores `currentKey == ""`; after `releaseStatesOf*` the next draw reuses the deleted `BindingState`/VAO instead of creating a new one. |
| 3 | P1/P2 | src/examples/jsm/utils/BufferGeometryUtils.blood:813,923 | `mergeVertices` picks U16/U32 from `sourceCount` instead of merged `nextIndex`; output index type diverges from three.js when sourceCount > 65535 but merged <= 65535. Confirmed with probe. |
| 4 | P2 | src/examples/jsm/exporters/GLTFExporter.blood:337-345,928-929,950 | `GltfAccessor.min/max` fixed `[f64; 16]`: itemSize > 16 now traps (`bounds_check` at :950); old Vec path worked. Confirmed with probe. |
| 5 | P2 | src/examples/jsm/loaders/GLTFLoader.blood:1863 | `lightDef.get_view("spot") ?? return out` drops the spot light AND every remaining light when `spot` is missing (old: defaults, continue). |
| 6 | P2 (perf) | src/renderers/WebGLRendererPipeline.blood:2334-2336 | `renderObjects` path offset is recomputed as a prefix sum per item (`for k in 0..slot`), so the new path is still O(items*nodes), not O(items). |
| 7 | P2 (minor) | src/renderers/WebGLRendererPipeline.blood:2242 | `indexObjectPaths` maps duplicate ids to the LAST node; old `findObjectShallowById` returned the FIRST pre-order match (only matters if a user forces duplicate `Object3D.id`s). |

Everything else in the commit was verified equivalent (details below). EXR, GLTF normalized bytes, unwrapUVs, mergeVertices (normal), mergeGeometries were diffed byte-for-byte against 9cad651^ with identical hashes.

## 1. P1 — `WebGLRenderList.sortDefault` loses stability (three.js relies on stable sort)

`src/renderers/webgl/WebGLRenderLists.blood:270-317`: new in-place quicksort (`qsort_items`) with `cmp_item`.
The comparator itself is correct (matches `painterSortStable` / `reversePainterSortStable` field order, asc/desc, and matches old `sort_by` on random distinct-key data — probe 200 items passed). The problem is ties: `cmp_item` returns 0 for equal `(groupOrder, renderOrder, material_id, materialVariant, z, id)`, and the old code used `items.sort_by` (stable) as three.js `Array.prototype.sort` is stable. The new quicksort swaps equal elements.

Repro (probe `src/probe_audit47_tests.blood`): push 40 `RenderItem`s with identical sort keys (only `group.start = 0..39` differs), `list.sortDefault()`:
- opaque: expected `0 1 2 … 39`, got `0 21 22 … 39 9 1 2 … 8 10 19 11 …`
- transparent: same scrambling.
Real case: multi-group meshes whose groups share the same material (same object id, same material id, same z) — three.js preserves group push order; here draw order changes (visible with blending / depthWrite:false). Also reachable by any direct user of `WebGLRenderList`.

Fix: make the sort stable — e.g. tie-break on original push index (store an `order` field on `RenderItem` set in `getNextRenderItem`/`push`, or sort `(item, index)` pairs), or keep `sort_by` for lists containing ties / revert to stable sort. Note NaN `z` behaves the same as old (`a.z != b.z` true, both `<` false → both return 1; non-antisymmetric in old and new), so NaN is not a regression.

## 2. P1 — `WebGLBindingStates.setupBorrowed` fast path stale after `releaseStatesOf*`

`src/renderers/webgl/WebGLBindingStates.blood:265`:
```
if geometry.id != 0u64 && s.currentKey != DEFAULT_BINDING_KEY && s.curGeometryId == geometry.id && ...
```
`releaseStatesOfGeometry` / `releaseStatesOfProgram` / `releaseStatesOfObject` (lines 528, 548, 570) delete the current state's VAO and set `s.currentKey = ""` (not `DEFAULT_BINDING_KEY = "#default"`). They do not touch `curGeometryId/curObjectId/curProgramId/curWireframe`.
Next draw with the same (geometry, object, program, wireframe) tuple: fast path sees `currentKey == "" != "#default"` and matching cur tuple → `mutNeedsSwitch = false`, so it skips the `needsSwitch` block. Old code computed `key` and took `needsSwitch = s.currentKey != key` → true → created a fresh VAO + `BindingState`. New code keeps using `currentState` (now `defaultState.clone()`, whose VAO was just deleted, and which is no longer in `s.states`). `needsUpdateInfo` then sees an empty attribute cache, writes attributes against the default/current stale state, and the key is never re-inserted into `states`.
Repro path: `geometries.onGeometryDispose` → `releaseStatesOfGeometry` while geometry is the current VAO (WebGLGeometries.blood:81), then render it again (e.g. re-add/re-render after dispose); or `releaseStatesOfProgram` / `releaseStatesOfObject`.
Fix: add `&& s.currentKey != ""` to the fast-path condition, or reset `curGeometryId = 0u64` (and the other `cur*` fields) in all three release functions and in `reset()`.

The rest of the BindingStates change is correct: key is a pure function of `(geometry.id, objectId, program.id, wireframe)` when `geometry.id != 0` (`geometryCacheKey` returns `"${geometry.id}"`), so the numeric tuple is collision-free and equal to the string key; `needsUpdateInfo` reading `s.currentState.attributes` directly is equivalent (state not mutated in the loop); moving `currentState` back into the map with `std.mem.take` + `to_owned` on load is equivalent to the old clones.

## 3. P1/P2 — `mergeVertices` picks index array type from `sourceCount`, not merged count

`src/examples/jsm/utils/BufferGeometryUtils.blood:813`: `let smallIndex = sourceCount <= 65535u64`, used at :923 to choose U16 vs U32.
three.js (and the old code at `if nextIndex > 65535`): Uint16 when the number of *merged* vertices `nextIndex <= 65535`, Uint32 otherwise. When `sourceCount > 65535` but merging collapses vertices below 65536, old/three.js emit a U16 index array; new always emits U32.
Repro (probe): indexed geometry with 70 000 vertices at only 100 distinct positions, `mergeVertices(g, 1e-4)` → new `index.array` is `.U32`; three.js/old is `.U16`. Output values are still valid (no truncation because U16 only used when `sourceCount <= 65535`, hence `merged <= 65534`), so this is an observable-type / memory / parity divergence rather than corruption.
Fix: choose after the loop from `nextIndex`; e.g. when `sourceCount > 65535`, push into `newIndices32` and at the end, if `nextIndex <= 65535`, convert to U16 (one pass) else use U32 as today.

## 4. P2 — `GLTFExporter` `min/max` fixed `[f64; 16]` traps for `itemSize > 16`

`src/examples/jsm/exporters/GLTFExporter.blood:337-345` (`GltfAccessor.min/max: [f64; 16]`, `minLen/maxLen`), written in `gltf_process_accessor_range` (:950-951 etc.) and `gltf_process_accessor_f64`/`_u16`.
Repro (probe): `GLTFPrimitive.positions` = `BufferAttribute(.F64(34 values), 17, false)` → `blood trap: bounds_check ... gltf_process_accessor_range at GLTFExporter.blood:950: index 16 out of bounds for len 16`. Old code used `Vec::filled(itemSize, …)` and exported it (as type "SCALAR"). All in-spec glTF itemSizes (1,2,3,4,9,16) fit, so this is a custom-attribute edge case only.
Fix: guard `itemSize <= 16` for the fixed arrays and keep a Vec fallback (or return `.None`/throw a clear error) for `itemSize > 16`; or size the arrays to the max supported 16 and reject earlier.

Everything else in GLTFExporter is equivalent: `gltf_norm_v` matches old `getX` (`_denormalize`) → `attr_normalize` chain for F64/U8/I8/U16/I16 (verified by hashing exported JSON for normalized U8/U16/I8/I16/F64 attributes against 9cad651^: identical, 1325830164). Fast path only fires when `mutStride == byteStride` (no padding) and `itemSize <= 4`. `minLen/maxLen` correct in all constructors (sequential = 1, others = itemSize).

## 5. P2 — `GLTFLoader.gl_load_lights`: missing `spot` object aborts all remaining lights

`src/examples/jsm/loaders/GLTFLoader.blood:1863`: `let spotDef = lightDef.get_view("spot") ?? return out`.
Old code: `let spotDef = lightDef.get("spot") ?? Null`, inner=0.0, outer=PI/4, and the light was still pushed; loop continued. New code returns from `gl_load_lights` entirely, dropping this light and every light after it. (three.js would throw a TypeError on `spotDef.innerConeAngle`, so neither is "three-exact", but this is a regression vs the previous port and silently loses unrelated lights.)
Fix: `let spotDef = lightDef.get_view("spot")`; if `.None`, use defaults `inner = 0.0`, `outer = PI/4` (or skip only this light with `continue`), never `return out`.

Other GLTFLoader view changes are safe: all values stored are cloned (`as_str`/`as_f64`/`as_u64`/`gl_f64_view` produce owned data, `color.setRGB` copies), views only live within the function, `gl_get_f64_v` is identical to `JsonValue.get_f64` (both use `as_f64() ?? fallback`), `gl_parse_variant_mappings`/`gl_node_is_joint`/`gl_compute_bounds`/`gl_build_primitive_geometry` are equivalent to the old `get`/`gl_arr_at` forms.

## 6. P2 (perf) — `renderObjects` still O(items × nodes) for path offsets

`src/renderers/WebGLRendererPipeline.blood:2334-2336`: for each item `for k in 0..slot { pathOff += objLengths[k] }`. `slot` is the DFS pre-order index, so this is a linear scan over all earlier nodes per item. The tree search is gone (cheaper constant) but the advertised O(nodes) index walk is undone by this O(items·nodes) sum. Fix: store a prefix `offsets: Vec<u64>` alongside `lengths` in `indexObjectPaths` (or store `paths.len()` before pushing each node's path) and index it directly.

## 7. P2 (minor) — duplicate object ids in `renderObjects` index

`indexObjectPaths` (:2242) does `map.insert(o.id, slot)` in pre-order, so a duplicated id resolves to the LAST occurrence; old `findObjectShallowById` returned the FIRST pre-order match. Only reachable if a user forces duplicate `Object3D.id`s. Fix if desired: only insert when absent.

## Verified PASS (no issues found)

- **WebGLRendererPipeline.blood (w160)** — `projectObject`: the borrowed `objectsById.get_view` reads match `flagsOf(po)` (`material_id/geometry_id/is*`, bounding sphere); the inline `geometryUploadFrame.lookup(geoId) != Some(frame)` guard is exactly the no-op branch of `updateObjectGeometryById` (:2112-2145) for non-instanced objects, and instanced meshes still always call it; `geoSphere` lookup now only when sorting; `children.get_view` recursion equivalent. `sortRenderList` in-place is equivalent. `renderObjects` DFS paths: `resolveObjectPath` indexes match `indexObjectPaths` layout; `copyObjectForRender` copies every field the draw path reads (verified: setProgram/getProgram/renderObjectDraw/renderBufferDirectFull only touch `id, matrixWorld, modelViewMatrix, normalMatrix, receiveShadow, layers, onBefore/AfterRender, isCamera/isLight`, all copied; everything else comes from the registry by id). `setProgram`: `PropsView` fields match the old `props` reads (`outputColorSpaceEq` ≡ `props.outputColorSpace != colorSpace`); `setPropsVersion` ≡ old upsert; `mutNeedFullProps` covers every branch that reads/writes `mutProps` (`mutPropsDirty` reloads after `getProgram`, `mutRefreshMaterial`, `receiveShadow` diff, `pv.needsLights`); `mutMPi` cached before `getProgram` is safe because `getProgram` never mutates `materialParamsById`/`materialParamsIndexById`; `upsertProps` skipped only when nothing was written. `replayTextureUnits` early return is equivalent (empty bindings did nothing but set `textureUnits = next_unit`); `TextureUnits` has only `next_unit`+`bindings`, so in-place reset is exact.
- **webgl/WebGLAttributes.blood** — `mix_mod` math is exact: `x = h*131+b < 2^39`, `(x & 0xffffffff) + 5*(x>>32) ≡ x (mod 2^32-5)` since `2^32 ≡ 5`, max `y < 2^32+655`, one subtraction suffices; byte order and `f32.to_bits(f64.to_f32(v))` conversion match `attributeArrayBytes` for every `AttributeArray` variant. Fingerprint identical.
- **webgl/WebGLUniforms.blood** — `uploadNode`: every leaf path clears `node.cache` before `setValue` (old cleared at parent/top before recursion), structured children are moved out/back without losing cache-clearing at leaves, missing values skip without caching effects; GL recording sequence unchanged. `setValue` structured branch in-place is equivalent. M2 always uses `flatten(v.nums,…)`: every `.Mat2` input is built by `UniformInput.mat2(Vec)`/`from_uniform` (no fixed Mat2 producer exists), so `nums` is always populated. `from_uniform_view` had no remaining callers.
- **webgl/WebGLMaterials.blood** — `setUniform` remove→mutate→insert with moved value is semantically identical (no aliasing since value is moved).
- **Nodes** — `NodeBuilder.add_line_flow_code`/`add_flow_code` rope (`std.mem.replace(mut flow, "")` take + in-place `push`) reproduces old string concatenation byte-for-byte including the `;`-suffix / `;\n` rules. `LoopNode.generate_fields`/`build_header_fields` ≡ `generate`/`build_header`; `BitcastNode`, `PackFloatNode`, `UnpackFloatNode`, `Packed4x8IntegerNode` `generate_fields` ≡ old `generate` (type/inputType tables match `generateNodeType`/`getInputType`); `BitcountNode.generate_fields` ≡ `MathNode.generate_with_backend(..., "glsl")` (only difference: passes the real node id so `output_node` is honoured, matching MathNode/three.js).
- **EXRExporter.blood (w170)** — byte-identical output vs 9cad651^: probe hashed full `EXRExporter.parse` outputs over dims {2x2, 16x3, 32x16, 16x16, 8x16, 64x16, 128x16} × {runs, random, mixed} × {none, RLE, ZIPS, ZIP} and got identical combined hashes on old and new (4204489187 for the first set; 2659802565 for the 128x16/64x16 ZIP set, which includes the `n == 16384` sparse boundary; blocks > 16384 use the unchanged dense path). Sparse tables: key `(h+1)<<14 | pos` cannot collide with empty (h+1>=1), `pos < 16384` fits 14 bits (`n <= 16384`), table load <= 0.5 (cap >= 2n, capped at 32768 only when n <= 16384) so probing terminates; `prev.push` index == position because positions with `p+3 <= n` are pushed strictly in increasing order; `clear`+`prev.clear` between blocks and cap changes are safe. RLE/ZIP-into-`Bytes` with `truncate(payloadStart)` and `put_u32_le(sizePos, …)` reproduces the old header/raw fallback layout.
- **BufferGeometryUtils.blood** — `mergeGeometriesOpt` positional fast paths: `positional` compares ordered key lists so `gAttrs[a]`/`gMorphs[ma]` match geometry-0 names; non-positional falls back to map lookup; per-geometry pass-2 checks `ckeys[ai] == attrNames0[ai]` before using `cvals[ai]`; position scans handle last-key/absent correctly; mergeGeometries probe (same-order and reordered attribute geometries, groups) hashes identical old vs new (3155701254). `mergeVertices` attribute values identical old vs new (probe 657810697); only the index type issue #3.
- **unwrapUVs.blood** — `ensure`+`with_value_mut` idioms are the repo-standard map-index API; overlap `UwCellKey{x,y}` is i64 so `-0/+0` unify (old string keys split them; behaviour is at least as correct, NaN `.to_i64()` is pre-existing), `seen.clear()` per triangle equivalent, `cells.values_view()[cidx]` valid because no insertion occurs between `ensure` and `with_value_mut`; `uw_growCharts` indexing `neighbors` directly while `faces` grows is safe (neighbors of `faces[i]` are not mutated); `uw_parameterize` moves `uv` only into `candidate` and `uv` is not used afterwards. unwrapUVs probe (grid 7×7 curved, default + normal mode, UVs + faceCharts + texelsPerUnit) hash identical old vs new (1192804587).
- **PLYLoader.blood** — `trim` returns a view but `split_ws` clones tokens and `ply_make_property` clones all stored strings (`values[i].clone()` → owned); `mut_rest` is cloned before storage (`objInfo`/`comment`); scratch `scalars/listMain/listAlt/listTex` are cleared per record/element exactly as before.
- **USDZExporter.blood** — `usd_replace_newlines` with `usd_pad(out, indent)` + `"\t"` ≡ old `"\n${usd_pad_str(indent)}\t"`; `usd_node_to_string_v` view recursion ≡ clone recursion; `push_js_num` ≡ `js_num`; `addPropertyBuilder` stores `b.to_str()` exactly like `addProperty(str)`.

## Test results (scratch, current 383a10a)

- `blood test src/renderers/webgl/WebGLRenderLists_tests.blood` — 12/12 passed
- `WebGLRendererPipeline_tests` 33/33, `WebGLRendererFramePath_tests` 5/5, `WebGLRendererGaps_tests` 9/9, `AUDIT33_tests` 15/15, `WebGLBindingStates_tests` 9/9, `WebGLUniforms_tests` 14/14, `WebGLAttributes_tests` 6/6, `WebGLMaterials_tests` 11/11
- `blood test src/examples/jsm/exporters` — 55/55 passed
- `blood test src/examples/jsm/utils` — 93/93 passed
- `blood test src/examples/jsm/loaders` — 346/346 passed
- `blood test src/nodes` — 539 picked, 538 passed, 1 failed (`Schlick_to_F0 builds a Node`, pre-existing)
- `blood test src/materials/nodes` — 77 picked, 76 passed, 1 failed (MeshPhysicalNodeMaterial anisotropy, pre-existing)

Probes (all in scratch, removed with it): `probe_audit47_tests.blood` (sort stability, mergeVertices index type, GLTF itemSize 17), `probe_exr_tests.blood`, `probe_gltf_tests.blood`, `probe_utils_tests.blood` (run in both current and 9cad651^ scratch).
