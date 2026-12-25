# Port debt — JS/1:1 representation costs and the plan to remove them

The 1:1 port keeps the public three.js API and observable behaviour. Some of the
remaining cost is not rendering work but **JS-shaped internal representation**
carried over from three.js (reference graphs, f64 numbers, string-keyed maps,
tagged unions with inlined variants, closures, dynamic bags). This file tracks
that debt and the phases that remove it **behind the same API**.

Measured baseline (native CPU, GL stubbed): `renderObjects 100` = 55.5 µs /
74 allocs / 66 KB (steady state 24 allocs / 1.7 KB per call), per draw
`renderBufferDirectFull` = 656 ns (0 steady allocs), `projectObject+sort 1000`
= 94 µs, WGSL standard graph = 39.1 ms / 203 k allocs / 202 MB, cached WebGPU
frame = 27.7 allocs / 4.2 KB / ~2.6 µs. Full-frame real rasterization is not
measurable yet (GL is a recording stub).

## Phase A — f32 attribute storage (matches three.js typed arrays)
- `BufferAttribute.array` currently stores floats as `AttributeArray.F64(Vec<f64>)`;
  three.js geometry uses `Float32Array`. Every upload/hash converts f64→f32.
- Add `F32(Vec<f32>)` as the default for geometry generators (position, normal,
  uv, color, ...), keep F64 for explicit double attributes. `getX/getY/...`
  return f64 converted from f32; upload path emits f32 directly (no per-element
  conversion); `attributeFingerprint` hashes native f32 bits.
- Expected: ~2× less geometry memory, 2× SIMD lanes, no conversion on upload.
- Tests derived from three.js must assert f32-rounded values where three.js
  stores Float32Array; no weakening elsewhere.

## Phase B — real headless GL backend (`gl_egl.c`)
- `src/renderers/gl/gl_stub.c` only records calls. Add an EGL surfaceless +
  Mesa llvmpipe backend (dlopen `libEGL.so.1`/`libGL.so.1`, FBO render,
  `glReadPixels`, PNG/raw output, env fallback to the recording stub when EGL
  is absent so macOS tests keep working).
- Enables measuring real CPU rasterization on a PC / Contabo VPS and the
  llvmpipe tuning work (`LP_NUM_THREADS`, shader warm cache, frame sharding).

## Phase C — handles/ids + boxed NodeKind (remove value-copy storms)
- `Node` is a ~768 B value struct with a giant inlined `NodeKind`; graph
  construction is dominated by Node/NodeKind copies (203 k allocs / 202 MB per
  standard graph).
- Box large `NodeKind`/`NodeValue` variants and/or store nodes in arenas
  addressed by ids; registries keep ids instead of copies; `copyMaterial` per
  item replaced by an internal material-id draw path.
- Expected: several × on graph build, large memory drop.

## Phase D — numeric keys/enums on hot paths
- `WebGLBindingStates.states: Map<str, BindingState>` (key built by string
  interpolation on geometry switch, BindingState clone = 24 allocs/call):
  numeric-indexed state store, string map kept only for API compatibility.
- `attributeFingerprint`: version-keyed memo instead of hashing every
  attribute byte per draw.
- Uniform upload: numeric uniform ids / cached name→node resolution instead of
  string map lookups per uniform per draw.
- Draw descriptor cache keyed by `(material_id, program_index, geometry_id)`;
  `PropsView` 128 B return → borrow/out-param.
- WGSL structural keys: numeric/u64 keys (byte-identical emitted WGSL);
  interned enums for stage/type strings.

## Phase E — threading + server rendering
- Blood threads for world-matrix updates, projection/culling/sort, uniform
  packing, skinning/morph prep, animation, loaders; GL submit serial.
- Pipeline overlap with llvmpipe; frame-range sharding across VPS instances for
  offline video.

## Phase F — compiler runtime flags (free experiment)
- `blood build --release --lto=thin|full --pgo=generate|use` exist; benches
  currently use plain `--release`. Measure on render/nodes/webgpu benches.

## Rules
- Public API and observable behaviour stay 1:1; internal representation may
  change.
- Tests are strengthened by independent test agents; implementers never weaken
  tests. Every change verified in scratch, copied back, audited, checksums kept
  identical unless a documented fidelity fix changes them.
