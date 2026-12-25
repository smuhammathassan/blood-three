# Porting three.js to Blood — conventions

Source of truth: a three.js checkout (**r189dev** / package version `0.189.0-dev`, `REVISION = "189dev"`), `src/math/*.js`.
Clone it next to this repo: `git clone --depth 1 --filter=blob:none --sparse https://github.com/mrdoob/three.js.git three && cd three && git sparse-checkout set src examples/jsm`
(both `src` and `examples/jsm` are needed: the addon port and `tools/coverage.sh` read `examples/jsm`; the checkout used for the current docs snapshot is `0fe7e6b`).

Every ported file mirrors one three.js file: `src/math/Vector3.blood` ports
`three/src/math/Vector3.js`. The doc comment at the top names the source file.

## Blood facts (v0.0.22) — verified, do not rediscover

- Run the compiler: `export PATH="$HOME/.blood/bin:$PATH"`.
- Files live in `src/math/`, `namespace three.math`.
  Tests live in `src/math/<Name>_tests.blood`, also `namespace three.math`
  (same namespace so types resolve bare), with `test "..." { ... }` blocks.
- Numbers: use `f64` everywhere (three.js numbers are doubles). `std.f64.sqrt(x)`,
  `.abs()`, `std.f64.sin(x)`, `std.f64.cos(x)`, `std.f64.atan2(y, x)`, `std.f64.acos(x)`,
  `std.f64.asin(x)`, `std.f64.exp(x)`, `std.f64.log2(x)`, `std.f64.pow(a, b)`,
  `std.f64.floor/ceil/round`, `std.f64.is_nan()`, `std.f64.hypot(a, b)`,
  `std.f64.signum()`, `std.f64.clamp(x, lo, hi)`, `std.f64.PI`, `std.f64.EPSILON`,
  `std.f64.INF`, `std.f64.NAN`. Check `blood show --sig std.f64.X` if unsure.
- `self` is a reserved word. Name the receiver after the type, e.g.
  `pub fn Vector3.add(mut v: Vector3, w: Vector3)` — called as `a.add(b)`.
- `let` bindings are mutable (`let i: u64 = 0; i += 1`). No `let mut`.
- Mutating methods take `mut v: T` as first param and return nothing.
  Pure methods take `v: T` (borrow) and return the result.
  three.js methods that `return this` become mutating `()` methods.
- `@derive(Copy)` on every math struct/enum (they are small value types).
  Do NOT write a `clone` method: `.clone()` is built in for `Copy` types.
- Constructor: `pub fn Vector3.new(x: f64, y: f64, z: f64) -> Vector3 { Vector3 { x, y, z } }`.
  Struct fields need defaults (`pub x: f64 = 0.0`) or explicit initializers.
- Constants on a type: `pub const Vector3.ZERO: Vector3 = Vector3 { x: 0.0, y: 0.0, z: 0.0 }`.
  (Associated const syntax `Type.NAME` works; see `pkg/math/vec.blood`.)
- Methods: `pub fn Vector3.dot(v: Vector3, w: Vector3) -> f64 { ... }`.
  Call methods with dot syntax: `v.dot(w)`. Functions in the same namespace resolve bare.
- `for i in 0..n { ... }` iterates u64 range. `while cond { ... }`.
- Comparisons: `==`, `!=`, `<`, `<=`, `>`, `>=`. `&&`, `||`, `!`.
- String compare with `==` works. `str` is an owned string; string literal coerces.
- `match x { .A => ..., .B { .. } => ... }` for enums; `if x == .A { }`.
- No `as` casts: `x.to_u64()`, `x.to_i64()`, `x.to_f64()`.
- No `?:`; use `if cond { a } else { b }` as an expression.
- `return x` is allowed anywhere. Last expression of a block is the value.
- Arrays/slices: `[f64]` is a slice (mutable when param is `mut arr: [f64]`);
  `[f64; 4]` is a fixed array; `Vec<f64>` is heap. Index with `arr[i]`.
  Prefer fixed arrays `[f64; 16]` for matrix `elements` (Copy).
- Integer helpers: `u64`; `std.u64.MAX`. `std.u32` etc. exist.
- No `/* */` comments, only `//` and `///`. One statement per line.
- Generic/closure features exist but math needs none of them.

## API translation rules (keep three.js names)

- three.js `new Vector3(x, y, z)` → `Vector3.new(x, y, z)`.
  Also provide `Vector3.zero()` / `Vector3.one()` / `Vector3.splat(s)` helpers
  where three.js has defaults; `.new` always takes every argument.
- three.js `v.set(x, y, z)` (mutates, returns this) → `pub fn Vector3.set(mut v: Vector3, x: f64, y: f64, z: f64)`.
- three.js `v.add(w)` (mutates) → `pub fn Vector3.add(mut v: Vector3, w: Vector3)`.
- three.js `v.length()` → `pub fn Vector3.length(v: Vector3) -> f64`.
- three.js `v.clone()` → built-in `.clone()`, do not define.
- three.js `a.equals(b)` → `pub fn Vector3.equals(a: Vector3, b: Vector3) -> bool`.
- three.js `static` methods → associated functions `Matrix4.lookAt(eye, target, up)`? No:
  in three.js `Matrix4.lookAt` is an instance method `m.lookAt(eye, target, up)`. Keep as
  instance method with `mut m: Matrix4` when it mutates `m`.
- three.js `set(...)` that takes an array (e.g. `Matrix4.set(n11..n44)`) → take the 16
  f64 arguments in the same row-major order as three.js. Also offer `set_from_array(arr: [f64])`
  where the JS source accepts an array (`fromArray`).
- `toArray(array, offset)` → `pub fn Vector3.toArray(v: Vector3, mut arr: [f64], offset: u64)`.
- `fromArray(array, offset)` → `pub fn Vector3.fromArray(mut v: Vector3, arr: [f64], offset: u64)`.
- three.js optional params with defaults (e.g. `lerp(v, alpha)`, `applyMatrix4(m, w = 1)`):
  Blood has no default args; give the full-arg form the three.js name, and add a
  short overload with a suffix when useful (e.g. `applyMatrix4(v, m)` for w = 1).
- three.js `random()` / `randomDirection()`: accept `mut rng: std.rand.Rng`
  (use `rng.unit()` → f64 in [0,1); see `std/rand.blood`) and name it
  `random(mut v: Vector3, mut rng: std.rand.Rng)`.
- No `isVector3` / `isMatrix4` boolean flags — the Blood type is the type.
- Skip `toJSON` / `fromJSON` / `*_json` unless trivial.
- three.js setters that take an optional `update` flag or an out-param can be simplified
  to return values instead; note the deviation in a `// port note:` comment.
- JS getters/setters on classes (e.g. Euler's `order` proxy on Quaternion, Color's
  `r/g/b`) are plain public fields in Blood.
- Keep the doc comment: `/// Port of three/src/math/<File>.js (three.js r189dev).` plus a
  one-line description.

## Numeric care

- Copy formulas literally from the three.js source, including the order of operations
  and the `1 - x` forms; JS and Blood `f64` arithmetic match IEEE-754.
- Preserve epsilon values exactly (`1e-6`, `Number.EPSILON` → `std.f64.EPSILON`).
- `Math.round(x)` in JS rounds half toward +infinity; `std.f64.round` may round ties
  away from zero or to even — for `Math.round` use `std.f64.floor(x + 0.5)`.
- `%` on f64 is the same remainder as JS. `euclideanModulo` formula copies directly.
- `Math.pow(2, n)` → `std.f64.pow(2.0, n)` or `std.f64.exp2(n)`.

## Verification (required before you report done)

Work in your own scratch copy so parallel agents never share a compiler store:

```sh
export PATH="$HOME/.blood/bin:$PATH"
scratch=$(mktemp -d)
cp -R . "$scratch/three"
# copy ONLY your own files into "$scratch/three/src/math/" (overwrite), then:
cd "$scratch/three" && blood test src/math/<YourFile>_tests.blood 2>&1 | tail -20
```

Other agents' files may be missing or in flux in the shared directory; do not edit
files that are not yours, and do not "fix" another agent's file. If a cross-file symbol
you need is not written yet, assume the contract in this document (same names as
three.js) and note it in your report.

Every file you write must have at least a few tests covering the main methods,
ported from three.js's `test/unit/src/math/<File>.tests.js` where practical.

## Wave 2: `src/core` conventions

- Namespace: `namespace three.core` for every file in `src/core/`; tests stay in the
  same namespace, `src/core/<Name>_tests.blood`.
- Constants from `three/src/constants.js` live in `src/constants.blood`
  (`namespace three.constants`): `three.constants.StaticDrawUsage`,
  `three.constants.TrianglesDrawMode`, `three.constants.FrontSide`, … JS object
  constants are flattened (`three.constants.MOUSE_LEFT`, `TOUCH_ROTATE`, …).
  Use them instead of magic numbers.
- `BufferAttribute` arrays: three.js takes a TypedArray (`Float32Array`, `Uint16Array`,
  `Uint32Array`, `Int8Array`, …). In Blood use `Vec<f64>` for Float32 arrays,
  `Vec<u32>` for Uint32 arrays and `Vec<u16>` for Uint16 arrays, with a small
  `pub enum AttributeArray { F64(Vec<f64>), U32(Vec<u32>), U16(Vec<u16>), U8(Vec<u8>), I8(Vec<i8>), I16(Vec<i16>), I32(Vec<i32>) }`
  (or an equivalent typed enum) owned by the attribute. `getX/getY/getZ/getW` return
  `f64`; `setX/...` take `f64`. `normalized`, `usage`, `count`, `itemSize`, `name`
  stay as in three.js. `updateRanges: Vec<{start: u64, count: u64}>`.
  `toJSON`/`fromJSON` are skipped.
- `BufferGeometry.index` is `Option<BufferAttribute>`, `attributes` is
  `std.Map<str, BufferAttribute>` (interleaved attributes are a separate map or an
  enum — document the choice), `morphAttributes` is
  `std.Map<str, Vec<BufferAttribute>>`, `groups: Vec<GeometryGroup>` where
  `GeometryGroup { start: u64, count: u64, materialIndex: Option<u64> }`,
  `drawRange { start: u64, count: u64 }`, `boundingBox: Option<Box3>`,
  `boundingSphere: Option<Sphere>`, `userData` is skipped (no dynamic values).
- `EventDispatcher`: three.js stores closures; Blood closures are second-class and
  cannot be stored in fields. Store function pointers (`fn(Event)` or
  `fn(Event) -> ()`) keyed by event type, where `pub struct Event { pub kind: str }`.
  Document the deviation (listeners cannot capture local state; attach context through
  the event or a struct the callback receives).
- `Object3D`: no inheritance in Blood. `Object3D` owns an `EventDispatcher` (field
  `dispatcher` or forwarded methods `addEventListener`/`dispatchEvent`/…), and its
  children are `Vec<Object3D>`. `parent: Option<Box<Object3D>>` is not workable in a
  value type; use `parent: Option<u64>` (the parent's `id`) and document it, or
  `parent_id: Option<u64>`. Keep all transforms (`position`, `rotation`, `quaternion`,
  `scale`, `matrix`, `matrixWorld`, `modelViewMatrix`, `normalMatrix`,
  `matrixAutoUpdate`, `matrixWorldAutoUpdate`, `matrixWorldNeedsUpdate`, `visible`,
  `castShadow`, `receiveShadow`, `frustumCulled`, `renderOrder`, `name`, `type`,
  `up`, `userData` skipped, `layers`, `quaternion`/`rotation` sync via the same
  `_onChange` logic as three.js: `rotation` change updates `quaternion`, `quaternion`
  change updates `rotation` — in Blood write explicit `setRotationFromEuler`-style
  helpers plus a `syncQuaternionFromEuler`/`syncEulerFromQuaternion` call where
  three.js relies on the callback). `id` is `u64` defaulting to 0 (no module-level
  mutable counter); `uuid` is a `str` generated with `MathUtils.generateUUID`-style
  helper or left empty — document it.
  For raycasting, give `Object3D` a field
  `pub raycast_fn: Option<fn(Object3D, Raycaster, mut Vec<Intersection>)> = .None`
  (a function pointer, since Blood has no virtual methods) and a
  `raycast(object, raycaster, mut intersects)` method that calls it when present.
  Coordinate the exact `Intersection` struct with `Raycaster.blood`
  (`distance: f64`, `point: Vector3`, `object_id: u64`, `uv: Option<Vector2>`).
- `Raycaster`: `intersectObject` / `intersectObjects` walk children recursively when
  `recursive` is true, check `object.layers.test(raycaster.layers)`, call
  `object.raycast(...)` (the hook above), and sort by `distance` ascending.
- `Clock` / `Timer` need `std.time` / `std.perf.now_ns()` (`needs { std.sys.Clock }`
  only if three.js reads the wall clock; use `std.time.millis()` or
  `std.perf.now_ns() / 1_000_000` — check `blood show --sig std.time.*` and
  `blood guide std`). Prefer `std.perf.now_ns()` (no capability needed) for elapsed
  time. Document the choice.
- `RenderTarget`: plain data struct (width, height, depth, scissor, viewport, texture,
  options struct with the three.js defaults). Texture is a `three.textures.Texture`
  in three.js — that layer does not exist yet, so store a placeholder
  `texture: Option<str>`/generic id, or define a minimal `RenderTarget` without the
  texture and document it. Keep all scalar options (`samples`, `depthBuffer`,
  `stencilBuffer`, `resolveDepthBuffer`, `generateMipmaps`, `multiview`, …) with the
  three.js defaults.
- No `isX` flags, no `toJSON`/`fromJSON`, no `dispose()` side effects (keep `dispose()`
  as a method that dispatches the `'dispose'` event where three.js does).
- Update `README.md` status table only if you finish a whole file (optional; the
  integrator does it).

## Wave 3/4: `objects`, `cameras`, `scenes`, `lights`, `geometries`, `materials`, `textures`

- Namespaces per directory: `three.objects`, `three.cameras`, `three.scenes`,
  `three.lights`, `three.geometries`, `three.materials`, `three.textures`,
  `three.animation`, `three.loaders`, `three.extras`, `three.helpers`,
  `three.audio`, `three.renderers`. Tests stay in the same namespace as the file,
  `src/<dir>/<Name>_tests.blood`.
- Blood has no `use` imports: write cross-namespace names in full
  (`three.math.Vector3`, `three.core.Object3D`, `three.constants.FrontSide`, …).
- Blood has no class inheritance. A three.js subclass of `Object3D` (Mesh, Line,
  LineSegments, LineLoop, Points, Sprite, Group, LOD, Camera, Light, Scene, …) is a
  struct with an embedded `pub object: three.core.Object3D` field (its base object),
  plus its own fields. Provide `new(...)` constructors that fill `object.type` with the
  three.js type string (e.g. `"Mesh"`), and forward the common Object3D methods you
  need as thin wrappers (`position()`, `add(...)`, `updateMatrixWorld()`, …) or let
  callers use `mesh.object`. Document the choice in the file header.
  Geometry-aware raycasting is a method on the subtype taking the subtype by value
  (`pub fn Mesh.raycast(mesh: Mesh, raycaster: Raycaster, mut intersects: Vec<Intersection>)`)
  because the `Object3D.raycast_fn` hook only receives the base object.
- `three.core.BufferAttribute` wraps `array: AttributeArray` where
  `AttributeArray` is `three.core.AttributeArray`? No: it is `three.core.AttributeArray`
  with variants `.F64(Vec<f64>)`, `.U32(Vec<u32>)`, `.U16(Vec<u16>)`, `.U8(Vec<u8>)`,
  `.I8(Vec<i8>)`, `.I16(Vec<i16>)`, `.I32(Vec<i32>)`. Build attributes with
  `three.core.BufferAttribute.new(.F64(values), item_size, false)`.
- `three.core.BufferGeometry` (being written in parallel by another agent) has:
  `BufferGeometry.new()`/`default()`, `setAttribute(name: str, move attribute: BufferAttribute)`,
  `getAttribute(name) -> Option<BufferAttribute>`, `deleteAttribute(name)`,
  `index: Option<BufferAttribute>`, `setIndex(index: BufferAttribute)`,
  `attributes: std.Map<str, BufferAttribute>`, `groups: Vec<GeometryGroup>`,
  `drawRange`, `boundingBox`, `boundingSphere`, `computeBoundingBox()`,
  `computeBoundingSphere()`, `computeVertexNormals()`, `setFromPoints(points)`,
  `addGroup(start, count, materialIndex)`, `clearGroups()`. If the real method names
  differ, use the real ones when you verify.
- `three.textures.Texture`: a texture is an owned value (no shared references in
  Blood). Materials store texture slots as `Option<three.textures.Texture>` (owned);
  document that a texture assigned to a material is cloned/moved into the slot rather
  than aliased, unlike three.js.
- `three.materials.Material` is the base struct (id, uuid, name, type, blending, side,
  transparent, opacity, alphaHash, alphaTest, depthFunc, depthTest, depthWrite,
  stencilWrite, …, visible, toneMapped, userData skipped, version, needsUpdate(),
  setValues? skipped, dispose(), to_copy()). Each material subtype is a struct that
  embeds `pub material: three.materials.Material` plus its own fields (color:
  `three.math.Color`, map: `Option<three.textures.Texture>`, roughness, metalness,
  emissive: `Color`, emissiveIntensity, normalMap, normalScale: Vector2, …) following
  three.js's exact field list and defaults.
- `three.lights.Light` embeds `object: three.core.Object3D` + `color: Color`,
  `intensity: f64`; subtypes add their fields (`groundColor`, `distance`, `decay`,
  `angle`, `penumbra`, `width`, `height`, `power`, `shadow`, …).
  `LightShadow` is a plain struct; `DirectionalLightShadow` etc. wrap it.
- `three.cameras.Camera` embeds `object: Object3D` + `matrixWorldInverse`,
  `projectionMatrix`, `projectionMatrixInverse`; `PerspectiveCamera` adds fov, zoom,
  near, far, focus, aspect, view, filmGauge, filmOffset and `updateProjectionMatrix()`,
  `setViewOffset`, `clearViewOffset`, `getEffectiveFOV`, `getFilmWidth`,
  `getFilmHeight`; `OrthographicCamera` adds left/right/top/bottom/near/far/zoom and
  `updateProjectionMatrix()`. `ArrayCamera`, `CubeCamera`, `StereoCamera` follow.
- `three.scenes.Scene` embeds `object: Object3D` plus `background: Option<Color>`,
  `environment: Option<three.textures.Texture>`, `fog: Option<Fog>` (a small enum
  `SceneFog { Fog(Fog), FogExp2(FogExp2) }` is fine), `overrideMaterial:
  Option<three.materials.Material>`, `backgroundBlurriness`, `backgroundIntensity`,
  `backgroundRotation: Euler`, `environmentIntensity`, `environmentRotation: Euler`.
  `Fog` / `FogExp2` are plain data structs (`color: Color`, `near`, `far` / `density`).
- Geometry constructors follow three.js defaults exactly (BoxGeometry(width=1,
  height=1, depth=1, widthSegments=1, heightSegments=1, depthSegments=1), …) — full
  argument list on `new`, plus a `default()` for the no-argument JS constructor.
- No `isX` flags, no `toJSON`/`fromJSON`, no DOM/Image/WebGL types: loader- and
  renderer-specific fields become opaque ids / `Option<...>` with a port note.

## Wave 5: `src/renderers/shaders` (GLSL chunk strings)

- Namespace `three.shaders` for every file in `src/renderers/shaders/`.
- `ShaderChunk.blood`: one `pub const <chunk_name>: str = r#"..."#` per
  `src/renderers/shaders/ShaderChunk/<chunk_name>.glsl.js` file, holding the exact
  GLSL template string (including `#include <...>` lines and `${...}` JS template
  placeholders are kept verbatim — they are plain text, not Blood interpolation).
  Use a raw string delimiter that cannot collide with the GLSL (`r##"..."##`).
  Also expose `pub fn get(name: str) -> Option<str>`-style lookup only if cheap.
- `ShaderLib.blood`: `pub struct ShaderDef { pub name: str, pub vertexShader: str,
  pub fragmentShader: str }` (uniforms live in `UniformsLib.blood`), and one
  `pub fn ShaderLib.<libName>() -> ShaderDef` per entry in
  `src/renderers/shaders/ShaderLib/*.glsl.js`, whose vertex/fragment strings are
  assembled by `push`-ing the `ShaderChunk` constants in the same order as the JS
  file (resolve `#include <name>` by replacing it with the chunk text; keep other
  text verbatim). Helper `priv fn include(...)`.
- `UniformsLib.blood`: `pub fn UniformsLib.common() -> std.Map<str, three.core.Uniform>`
  etc. (one function per entry in UniformsLib.js; values are `UniformValue` variants:
  `.F64`, `.I64`, `.F64Vec(Vec<f64>)`, `.I64Vec(Vec<i64>)`, `.Bool`, `.Str`).
  Color values become `.F64Vec([r,g,b])`.
- `UniformsUtils.blood`: `cloneUniforms` (clone a uniforms map), `mergeUniforms`.
- `DFGLUTData.blood`: the DFG LUT data table as a `pub const` array.
