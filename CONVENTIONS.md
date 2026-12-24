# Porting three.js to Blood — conventions

Source of truth: a three.js checkout (r188 / package version 0.188.0), `src/math/*.js`.
Clone it next to this repo: `git clone --depth 1 --filter=blob:none --sparse https://github.com/mrdoob/three.js.git three && cd three && git sparse-checkout set src`.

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
- Keep the doc comment: `/// Port of three/src/math/<File>.js (three.js r188).` plus a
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
