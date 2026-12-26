# TSL node core (`src/nodes/*.blood`, namespace `three.nodes`)

Port of `three/src/nodes/tsl/TSLBase.js`, `tsl/TSLCore.js` and `three/src/nodes/core/*.js`
(45 files: 43 core + 2 tsl). The flat `src/nodes/` directory now holds 226 Blood source
files (those 45 core files plus the concrete node implementations that each own a
`NodeKind` arm); `src/renderers/webgpu/nodes/WGSLNodeGraph.blood` +
`WGSLNodeBuilder.blood` hold the WGSL backend. The three.js originals of the 45 core
files are ~12.6k lines of JS.

## Design

Blood has no inheritance, no closures in fields, no prototypes, no WeakMap and no
module-level mutable state. The port therefore uses:

- **`Node`** (`Node.blood`): one struct holding the state shared by every three.js
  `Node` subclass (`id`, `node_type: Option<str>`, `value: NodeValue`, `update_type`,
  `update_before_type`, `update_after_type`, `version`, `name`, `global`, `parents`,
  `assignable`) plus a tagged **`NodeKind`** enum payload.
- **`NodeKind`** has **63 variants** (`enum NodeKind` in `Node.blood`) and replaces the
  class hierarchy. Core variants: `Bare`, `Const`, `Temp`, `Input`, `Property`,
  `Parameter`, `Var`, `Assign`, `Array`, `Index`, `Attribute`, `OutputStruct`,
  `Bypass`, `Context`, `Varying`, `Uniform`, `UniformGroup`, `Struct`, `StructType`,
  `MRT`, `Stack`, `Isolate`, `Deferred`, `SubBuild`, `OverrideContext`,
  `Inspector`. Standalone node structs add: `Operator`, `Math`, `Conditional`,
  `Expression`, `Loop`, `Bitcast`, `PackFloat`, `UnpackFloat`,
  `Bitcount`, `Packed4x8Integer`, `ArrayElement`, `Member`, `Join`, `Split`, `Flip`,
  `Set`, `Convert`, `Range`, `Texture`, `Sample`, `PassTexture`,
  `PassMultipleTexture`, plus the renderer-facing arms: `Material`, `MaterialReference`,
  `BufferAttribute`, `Object3D`, `Shadow`, `UniformArray`, `TextureSize`, `Code`,
  `FunctionCall`, `Buffer`, `StorageBuffer`, `StorageTexture`, `PMREM`, `Environment`,
  `Lights`.
- **Phase C boxing (w209)**: the struct shrank `Node` **768 → 360 B** and `NodeKind`
  **488 → 80 B** by boxing the large arms:
  `MaterialReference.material: Option<std.Box<three.materials.Material>>`,
  `UniformArray { data: std.Box<UniformArrayData> }`,
  `FunctionCall { data: std.Box<FunctionCallData> }` (the flattened call metadata was
  ~184 B inline, 8 B boxed). Value copies of a `Node` stay cheap (WGSL standard graph
  bytes 116.7 → 63.2 MB, physical 147.8 → 69.1 MB, physical-all 302.3 → 154.5 MB).
- **`VarNode` identity token (w227)**: `NodeKind.Var` carries
  `token: u64`, allocated once per `var_node` construction via
  `std.sync.next_unique_id()` (`VarNode.blood`). Value copies of one `.toVar()` share
  the token, so `NodeBuilder.assign_ids` gives them one node id (mapped through
  `NodeBuilder.var_ids: Map<u64, u64>` token → id); distinct `toVar()` calls always get
  distinct tokens/ids even with identical initializers or subtrees. There is **no
  structural hash** of the initializer for identity.
- Each `src/nodes/<Name>.blood` file owns one variant: its constructor
  (`const_node`, `var_node`, ...), `*_generate`, `*_generate_node_type`, helpers, and
  registers its arm in the dispatch matches in `Node.blood`
  (`Node.generate`, `Node.generate_node_type`, `Node.is_cacheable`,
  `Node.type_name`, `Node.children`, `node_setup`).
- **`NodeBuilder`** (`NodeBuilder.blood`): single-pass GLSL-flavoured builder with
  `NodeData` keyed by `Node.id`, declaration lists (vars/consts/varyings/uniforms/
  attributes/structs/codes), flow code, type helpers, `generateConst`,
  `generateArray`, `generateStruct`, `format`.
- **`NodeValue`** (`NodeUtils.blood`): enum modelling raw JS values (Null/Bool/F64/Str/
  Vector2/3/4/Color/Matrix3/Matrix4). `src/math/Matrix2.blood` exists (with tests); only
  the `Matrix2` variant of `NodeValue` is still absent (`NodeUtils.blood:6`).
  **Round 28 (Phase C part 2)**: `NodeValue.Mat3(std.Box<Matrix3>)` and
  `NodeValue.Mat4(std.Box<Matrix4>)` are now boxed (`NodeValue.mat3(m)` / `.mat4(m)`
  constructors; `.view()` / `.get()` readers), alongside boxed
  `NodeData.output_node: Option<std.Box<Node>>` (`NodeBuilder.blood`), cutting WGSL
  build bytes a further 25–39% (physical-all 154.5 → 102.3 MB). `Node.update_type` /
  `update_before_type` / `update_after_type` stay `str` to preserve the public
  `NodeUpdateType.*` string API.
- **General TSL CSE & node fidelity (Round 28)**:
  - `NodeBuilder.optimize_tsl_cse(root)` hoists repeated pure subexpressions into
    named `cse_N` `VarNode`s inside a `Stack` without reassociation, respecting
    `Loop`/`Context`/`Assign`/`Var` boundaries.
  - `TextureNode.sync()` sets non-`vec4` `node_type` (`DepthFormat` → `float`,
    `IntType` → `ivec4`, `UnsignedIntType` → `uvec4`).
  - `NodeContext` gained `get_texture_level_node` + `force_uv_context` (`with_get_texture_level`,
    `with_force_uv_context`), `UVUtils.replaceDefaultUVNode`, `MaterialProps.gradientMap` +
    `materialReferenceWithProps`, and `ToonLightingModel.getGradientIrradiance` now
    routes `gradientMap` through `ContextNode(get_uv, get_texture_level(0.0))` in both
    GLSL and WGSL.

## WGSL statement emission (w194)

The WGSL backend (`src/renderers/webgpu/nodes/WGSLNodeGraph.blood`) treats assignments
as statements, never expressions (WGSL has no assignment-as-expression):

- **`graphBuildAssign`** emits `<target> = <source>` as its own flow line even when the
  `AssignNode` is built in expression context; the expression then evaluates to the
  target. Assignments are not cached (`AssignNode` is not cacheable in three.js), so
  each occurrence emits a statement. Reordered split targets (`v.zy = rhs`) are stored
  in a temporary and assigned component by component. Assignment targets are built
  with `no_cache_depth` raised so they stay references, never a cached `let`.
- **`assign_cache` was removed** (audit-55 P2 / audit-56): memoization was position-blind
  (if/loop bodies) and aliased duplicate ids; duplicate statements are value-identical
  to three.js.
- **LightingContext stack semantics** (`LightingContextNode.blood`): the lighting
  subset of three.js' `builder.context` is an explicit `LightingContext` struct with
  a `stmts: Vec<Node>` stack. `lighting_assign` / `lighting_add_assign` /
  `lighting_mul_assign` (and the model stages) push one `AssignNode` per accumulator
  update onto `stmts` and return the accumulator variable, so later reads reference
  the variable instead of nesting an assignment expression. `LightsNode` wraps the
  final output in a `Stack` carrying those statements; `lighting_ensure_var` promotes a
  non-variable target to a `toVar()` first.
- **`key_cache` / `type_cache` duplicate-id guards** (`WGSLNodeGraph.blood`):
  `key_cache` stores the generated snippet per node id together with the node's
  structural key; a mismatch poisons the entry (`key_cache[id] = ""`). `type_cache`
  keeps a parallel `type_cache_key` map and only trusts a cached type while the key
  matches, so two different nodes sharing an id can never alias.
- **`Texture.duplicate()`** (`src/textures/Texture.blood`, w226) is the port of three.js
  `clone()`: a shallow copy that takes a fresh id and marks itself for upload
  (`version > 0`). `TextureNode`/WGSL graph key texture uniforms by texture id
  (`texture_identity_uniforms`), so duplicated textures get their own binding pair
  while a stable non-zero id (e.g. the DFG LUT) shares one.

## Conventions / caveats for callers

- `Node.new(node_type)` takes a `str`; `""` means JS `null`.
- `id` defaults to `0` (no global counter). The builder assigns fresh ids to id-less
  nodes on entry (`NodeBuilder.assign_ids`). **Per-node builder data is keyed by id**:
  build the same node twice via a stored value without an id and it is treated as a
  fresh node each time (new `nodeVarN` / `nodeUniformN` names). Use
  `Node.with_id(n, id)` for a stable identity across builds. `VarNode`s are the
  exception: their identity is the `token`, not `id`.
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
- **NodeBuilder**: `build_node` runs per-node `setup` once per node id (`NodeData.
  initialized`, dispatched by `node_setup` -> Math/Conditional/Range/Bitcount/
  Packed4x8Integer/Sample setup; a setup that returns an output node replaces the node)
  and tracks usage counts, but `analyze`/`generate` are still collapsed into one pass.
  No function-node layer, layout inputs, sub-build layers, binding groups,
  renderer/material/geometry backends, `resolveNode`, `isDeterministic` (`isDeterministic`)
  for math/operator nodes, `addCode`, `registerDeclaration` renaming, `getCacheFromNode`
  (IsolateNode does not isolate).
- **Node graph assembly**: `TextureNode.generate` exists, `NodeMaterial.build` exists
  (vertex/fragment graph + GLSL result), `LightsNode.setup`/`setup_light_node` exist and
  are invoked through `NodeMaterial.build`; `ShadowNode` builds the real sampling graph
  (`.Shadow` NodeKind arm) and `ShadowFilterNode`'s Basic/PCF/VSM filters are real node
  graphs; renderer-owned shadow map / VSM blur targets stay handles. `TSLCore` is ~15%;
  closures/StackNode builders are omitted (see above).
- **Node**: no `onUpdate`/`onFrameUpdate`/`onRenderUpdate`/`onObjectUpdate`/
  `onReference` closures; `update*` bodies abstract; `serialize`/`deserialize`/`toJSON`
  skipped; `getCacheKey` hashes type name + child keys + custom key (no property names,
  no cache field); `dispose()` no-op (no EventDispatcher on Node).
- **StackNode**: `If`/`ElseIf`/`Else`/`Switch`/`Case`/`Default`/`Loop` omitted (closures);
  statement `Operator`/`Math` items and `ConditionalNode` statement branches are emitted
  (w167/w169), and lighting accumulators use the `LightingContext.stmts` stack.
- **AssignNode**: split-assign is implemented (`assign_needs_split_assign` /
  `assign_target_needs_split_assign`, w132); WGSL emits it statement-by-statement.
- **MRTNode**: blend modes are `str` names, clear colors plain structs (no BlendMode/
  Color4 from the renderer layer).
- **OverrideContextNode**: overrides are a plain `Vec<Node>` (no map/callback).
- **InspectorNode / DeferredNode / UniformNode**: no callbacks/`addDeferredMethod`.
- **NodeContext**: plain struct with `Option` fields (not a JS Proxy); no
  `setupModelViewProjection` (belongs to accessors).
- **LightingModel**: descriptor only (GLSL hook closures cannot be stored);
  `LightingContext.model` carries the concrete `LightingModelInstance`.
- **NodeCache**: keyed by node id; parent stored as id.
- **NodeFrame**: update maps keyed by node id; update bodies are abstract in core.
- `NodeUniform.value`/`groupNode` getters are `get_value()` helpers; node reference is
  also stored by id.
- Out of scope of the 45 core files (ported in other files): `FunctionCallNode`,
  `ExpressionNode`, `CodeNode`, `MemberNode`, `MethodNode`, `SwitchNode`,
  `BufferAttributeNode`, `MaterialReferenceNode`, `UniformArrayNode`.

## Remaining ideas (Phase C debt)

- Box `Mat3`/`Mat4` inside `NodeValue` (136 B).
- Replace `update_type` / `update_before_type` / `update_after_type` strings with an
  update-type enum.
- Broader `StackNode` statement emission / closure builders (`TSLCore`, `StackNode`).
