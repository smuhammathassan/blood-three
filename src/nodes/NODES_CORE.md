# TSL node core (`src/nodes/*.blood`, namespace `three.nodes`)

Port of `three/src/nodes/tsl/TSLBase.js`, `tsl/TSLCore.js` and `three/src/nodes/core/*.js`
(45 files: 43 core + 2 tsl; 4,674 lines of Blood in the flat `src/nodes/` directory;
the three.js originals are 43 core/tsl files, ~12.6k lines of JS).

## Design

Blood has no inheritance, no closures in fields, no prototypes, no WeakMap and no
module-level mutable state. The port therefore uses:

- **`Node`** (`Node.blood`): one struct holding the state shared by every three.js
  `Node` subclass (`id`, `node_type`, `value: NodeValue`, `update_type`,
  `update_before_type`, `update_after_type`, `version`, `name`, `global`, `parents`,
  `assignable`) plus a tagged **`NodeKind`** enum payload.
- **`NodeKind`** has **48 variants** (`enum NodeKind` in `Node.blood`) and replaces the
  class hierarchy. Core variants: `Bare`, `Const`, `Temp`, `Input`, `Property`,
  `Parameter`, `Var`, `Assign`, `Array`, `Index`, `Attribute`, `OutputStruct`,
  `Bypass`, `Context`, `Varying`, `Uniform`, `UniformGroup`, `Struct`, `StructType`,
  `MRT`, `Stack`, `Isolate`, `Deferred`, `SubBuild`, `OverrideContext`, `Inspector`.
  Standalone node structs add: `Operator`, `Math`, `Conditional`, `Expression`,
  `Loop`, `Bitcast`, `PackFloat`, `UnpackFloat`, `Bitcount`, `Packed4x8Integer`,
  `ArrayElement`, `Member`, `Join`, `Split`, `Flip`, `Set`, `Convert`, `Range`,
  `Texture`, `Sample`, `PassTexture`, `PassMultipleTexture`.
- Each `src/nodes/<Name>.blood` file owns one variant: its constructor
  (`const_node`, `var_node`, ...), `*_generate`, `*_generate_node_type`, helpers, and
  registers its arm in the dispatch matches in `Node.blood`
  (`Node.generate`, `Node.generate_node_type`, `Node.is_cacheable`,
  `Node.type_name`, `Node.children`).
- **`NodeBuilder`** (`NodeBuilder.blood`): single-pass GLSL-flavoured builder with
  `NodeData` keyed by `Node.id`, declaration lists (vars/consts/varyings/uniforms/
  attributes/structs/codes), flow code, type helpers, `generateConst`,
  `generateArray`, `generateStruct`, `format`.
- **`NodeValue`** (`NodeUtils.blood`): enum modelling raw JS values (float/bool/str/
  Vector2/3/4/Color/Matrix3/4). `src/math/Matrix2.blood` exists (with tests); only
  the `Matrix2` variant of `NodeValue` is still absent (`NodeUtils.blood:6`).

## Conventions / caveats for callers

- `Node.new(node_type)` takes a `str`; `""` means JS `null`.
- `id` defaults to `0` (no global counter). The builder assigns fresh ids to id-less
  nodes on entry (`NodeBuilder.assign_ids`). **Per-node builder data is keyed by id**:
  build the same node twice via a stored value without an id and it is treated as a
  fresh node each time (new `nodeVarN` / `nodeUniformN` names). Use
  `Node.with_id(n, id)` for a stable identity across builds.
- Mutating builder methods take `mut builder`; call sites must write `mut b`.
  Query helpers (`format`, `generateConst`, `getTypeLength`, `getComponentType`,
  `isVector`, `getTypeFromLengthComp`, `getStructTypeNode`, ...) borrow.
- Output `""` stands for JS `null`; `"void"` is void.
- No closures: `onUpdate`/`onReference`, `StackNode.If/Else/Case/Loop` builders,
  `nodeProxy`/`nodeImmutable`/`Fn` chaining are omitted (see gaps below).

## Files ported (core 43/43 + tsl 2/2 = 45)

tsl: `TSLBase`, `TSLCore` (pure part) · core: `constants`, `NodeUtils`, `StackTrace`,
`NodeError`, `NodeCache`, `NodeFrame`, `NodeParser`, `NodeCode`, `NodeAttribute`,
`NodeVar`, `NodeVarying`, `NodeUniform`, `NodeFunctionInput`, `NodeFunction`,
`Node`, `NodeBuilder`, `ConstNode`, `InputNode`, `TempNode`, `PropertyNode`,
`ParameterNode`, `VarNode`, `AssignNode`, `ArrayNode`, `IndexNode`, `AttributeNode`,
`OutputStructNode`, `BypassNode`, `ContextNode`, `VaryingNode`, `UniformNode`,
`UniformGroupNode`, `StructTypeNode`, `StructNode`, `MRTNode`, `StackNode`,
`IsolateNode`, `DeferredNode`, `SubBuildNode`, `OverrideContextNode`, `InspectorNode`,
`LightingModel`.

## Known gaps / deviations

- **TSLCore**: method chaining (`NodeChaining`, swizzle accessors, `addMethodChaining`),
  `nodeProxy`, `nodeImmutable`, `Fn`/`If`/`Loop`/`Switch`, `element()`, `assign()`
  chaining are not portable (no prototypes / dynamic dispatch). Only the pure parts
  (`parse_swizzle`, `parse_swizzle_and_sort`, `get_const_node_type`, `get_const_node`,
  `node_object`, `node_array`) are ported.
- **NodeBuilder**: `build_node` now runs per-node `setup` (`NodeBuilder.blood:11-14,
  477-493`; `node_setup` dispatch for Math/Conditional/Range/Bitcount/Packed4x8/
  Sample) and tracks usage counts, but `analyze`/`generate` are still collapsed into
  one pass. No function-node layer, layout inputs, sub-build layers, binding groups,
  renderer/material/geometry backends, texture/cube-texture hooks, `resolveNode`,
  `isDeterministic` for math/operator nodes, `addCode`, `registerDeclaration`
  renaming, `getCacheFromNode` (IsolateNode does not isolate).
- **Node graph assembly**: `TextureNode.generate` exists (`TextureNode.blood:216`),
  `NodeMaterial.build` exists (`NodeMaterial.blood:410`, vertex/fragment graph +
  GLSL result), `LightsNode.setup`/`setup_light_node` exist (`LightsNode.blood:366,
  542`), but `build_node` does not invoke `LightsNode`'s `setup` override
  (`LightsNode.blood:535`) — light graphs are not wired in. `ShadowNode` builds the real
  sampling graph (`shadow_graph_build`, `.Shadow` NodeKind arm) and `ShadowFilterNode`'s
  Basic/PCF/VSM filters are real node graphs; renderer-owned shadow map / VSM blur
  targets stay handles.
  `TSLCore` is ~15%; closures/StackNode builders are omitted (see above).
- **Node**: no `onUpdate`/`onFrameUpdate`/`onRenderUpdate`/`onObjectUpdate`/
  `onReference` closures; `update*` bodies abstract; `serialize`/`deserialize`/`toJSON`
  skipped; `getCacheKey` hashes type name + child keys + custom key (no property names,
  no cache field); `dispose()` no-op (no EventDispatcher on Node).
- **StackNode**: `If`/`ElseIf`/`Else`/`Switch`/`Case`/`Default`/`Loop` omitted (closures).
- **AssignNode**: split-assign path omitted (SplitNode is outside core).
- **MRTNode**: blend modes are `str` names, clear colors plain structs (no BlendMode/
  Color4 from the renderer layer).
- **OverrideContextNode**: overrides are a plain `Vec<Node>` (no map/callback).
- **InspectorNode / DeferredNode / UniformNode**: no callbacks/`addDeferredMethod`.
- **NodeContext**: plain struct with `Option` fields (not a JS Proxy); no
  `setupModelViewProjection` (belongs to accessors).
- **LightingModel**: descriptor only (GLSL hook closures cannot be stored).
- **NodeCache**: keyed by node id; parent stored as id.
- **NodeFrame**: update maps keyed by node id; update bodies are abstract in core.
- `NodeUniform.value`/`groupNode` getters are `get_value()` helpers; node reference is
  also stored by id.
- Out of scope (other dirs, not in these 43 files): `FunctionCallNode`, `ExpressionNode`,
  `CodeNode`, `MemberNode`, `MethodNode`, `SwitchNode`, `BufferAttributeNode`.
