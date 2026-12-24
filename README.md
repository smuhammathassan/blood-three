# three.blood

A Blood port of [three.js](https://github.com/mrdoob/three.js) (r188, package version 0.188.0).

Blood is a pre-alpha systems language (see https://github.com/anomalyco/blood); this
project ports three.js module by module, keeping three.js's class names, method names
(camelCase) and formulas. `f64` is used everywhere because three.js numbers are IEEE-754
doubles.

## Status

**Milestone 1 — `src/math` (in progress).** Ported / being ported:

| three.js file | Blood file | Status |
|---|---|---|
| `MathUtils.js` | `src/math/MathUtils.blood` | ported |
| `Vector3.js` | `src/math/Vector3.blood` | ported |
| `Vector2.js` | `src/math/Vector2.blood` | in progress |
| `Vector4.js` | `src/math/Vector4.blood` | in progress |
| `Quaternion.js` | `src/math/Quaternion.blood` | in progress |
| `Euler.js` | `src/math/Euler.blood` | in progress |
| `Matrix3.js` | `src/math/Matrix3.blood` | in progress |
| `Matrix4.js` | `src/math/Matrix4.blood` | in progress |
| `Box2.js`, `Box3.js` | `src/math/Box2.blood`, `Box3.blood` | in progress |
| `Sphere.js`, `Plane.js` | `src/math/Sphere.blood`, `Plane.blood` | in progress |
| `Ray.js`, `Line3.js` | `src/math/Ray.blood`, `Line3.blood` | in progress |
| `Triangle.js`, `Frustum.js` | `src/math/Triangle.blood`, `Frustum.blood` | in progress |
| `Spherical.js`, `Cylindrical.js` | `src/math/Spherical.blood`, `Cylindrical.blood` | in progress |
| `SphericalHarmonics3.js` | `src/math/SphericalHarmonics3.blood` | in progress |
| `Color.js`, `ColorManagement.js` | `src/math/Color.blood`, `ColorManagement.blood` | in progress |
| `Interpolant.js`, `interpolants/*` | — | not started (needs `BufferAttribute`) |
| `FrustumArray.js` | — | not started |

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
