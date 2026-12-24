# three.blood

A Blood port of [three.js](https://github.com/mrdoob/three.js) (r188, package version 0.188.0).

Blood is a pre-alpha systems language (see https://github.com/anomalyco/blood); this
project ports three.js module by module, keeping three.js's class names, method names
(camelCase) and formulas. `f64` is used everywhere because three.js numbers are IEEE-754
doubles.

## Status

**Milestone 1 — `src/math` — ported (223 tests). Milestone 2 — `src/core` — in progress.**

| three.js file | Blood file |
|---|---|
| `MathUtils.js` | `src/math/MathUtils.blood` |
| `Vector2.js`, `Vector3.js`, `Vector4.js` | `src/math/Vector2.blood`, `Vector3.blood`, `Vector4.blood` |
| `Euler.js`, `Quaternion.js` | `src/math/Euler.blood`, `Quaternion.blood` |
| `Matrix3.js`, `Matrix4.js` | `src/math/Matrix3.blood`, `Matrix4.blood` |
| `Box2.js`, `Box3.js`, `Sphere.js`, `Plane.js` | `src/math/Box2.blood`, `Box3.blood`, `Sphere.blood`, `Plane.blood` |
| `Ray.js`, `Line3.js`, `Triangle.js`, `Frustum.js` | `src/math/Ray.blood`, `Line3.blood`, `Triangle.blood`, `Frustum.blood` |
| `Spherical.js`, `Cylindrical.js`, `SphericalHarmonics3.js` | `src/math/Spherical.blood`, `Cylindrical.blood`, `SphericalHarmonics3.blood` |
| `Color.js`, `ColorManagement.js` | `src/math/Color.blood`, `ColorManagement.blood` |
| `Interpolant.js`, `interpolants/*` | `src/math/Interpolant.blood` (Discrete, Linear, Cubic, QuaternionLinear, Bezier) |
| `FrustumArray.js` | not started |

Known deviations from three.js r188 in this module (all documented in each file's
port notes):

- `copy()` is `to_copy()`; `clone()` is Blood's built-in for `Copy` types.
- Out-parameter methods (`getCenter`, `clampPoint`, `toArray`, …) mutate the target and
  require `mut target` at the call site.
- Random methods take a `std.rand.Rng` instead of using global `Math.random`.
- `Euler.order` is a `str`; `Euler` is therefore not `Copy` (it has `to_copy`).
- `ColorManagement` fixes the working color space to linear-sRGB (no registry);
  `Color.copy` is `Color.copyFrom`.
- `BufferAttribute` / object / camera dependent methods are deferred to the layers that
  define those types (`fromBufferAttribute`, `project`, `unproject`, `expandByObject`,
  `setFromObject`, `toJSON`/`fromJSON`).

After the math module, the port order mirrors three.js's own dependency layers:

1. `src/core` — `BufferAttribute`, `BufferGeometry`, `EventDispatcher`, `Layers`, `Raycaster` …
2. `src/objects`, `src/cameras`, `src/scenes`, `src/lights` — the scene graph
3. `src/geometries`, `src/materials`, `src/textures` — data + shading descriptions
4. `src/renderers` — WebGL renderer (WebAssembly target with FFI to WebGL2) and/or a
   native renderer on Blood's `pkg/gpu`
5. `src/animation`, `src/loaders`, `src/extras` — animation system, loaders, curves

## Build and test

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test                # run every test in the package
blood check               # type / ownership / effects check
blood lint                # lint
```

Requires Blood 0.0.22 (`blood --version`) and Clang 16+.

## Conventions

See [CONVENTIONS.md](CONVENTIONS.md): how three.js JS maps onto Blood (mutating methods
take `mut` receivers, `.clone()` is built in, constructors are `T.new(...)`, random
methods take a `std.rand.Rng`, and so on).

## Source layout

- `src/math/` — one `.blood` file per three.js math file, plus `*_tests.blood` siblings.
- `CONVENTIONS.md` — porting rules used for every file.
- `package.blood` — Blood package manifest (`name: "three"`, `src: "src"`).
