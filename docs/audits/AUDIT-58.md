# AUDIT-58 — Texture.duplicate() / MaterialReferenceNode (w222, w225, w226, w228, w229)

Read-only audit on a fresh copy of shared HEAD `5da8f0e` (scratch `.../agents/audit-58`,
removed at end). Reference: three.js dev in `.../opencode/three`. Compiler only via
`~/.blood/bin/blood`; every run wrapped in `perl -e 'alarm N; exec @ARGV'`. No repo edits/commits.

**Verdict: PASS with 5 P2 notes (no P0/P1).** All 8 requested suites pass, every w226
bench checksum reproduces exactly, w228 test corrections match three.js source.

## 1. w226 Texture.duplicate() + 15 subtype duplicates — PASS (2 P2)

Field-by-field vs three.js `Texture.copy()`/`clone()` (`Texture.js:447-449, 506-555`):
clone = `new this.constructor().copy(this)`; copy copies name, source (aliased), mipmaps
slice, mapping, channel, wrapS/T, mag/minFilter, anisotropy, format, internalFormat, type,
normalized, offset/repeat/center, rotation, matrixAutoUpdate, matrix, generateMipmaps,
mipmapsAutoUpdate, premultiplyAlpha, flipY, unpackAlignment, colorSpace, renderTarget,
isRenderTargetTexture, isPMREMTexture, isArrayTexture, then `version++`. r189dev base
Texture has no `wrapR` (only Data3D/DataArray/CompressedArray subtypes; Blood matches,
subtypes carry `wrapR` and their `to_copy` copies it).

Blood `Texture.to_copy` (`src/textures/Texture.blood:204-248`) copies all of those plus
`compareFunction`, `pmremVersion`, `isCubeTexture`, `cubeImages`, and all subtype markers;
skips `id`, `uuid`, `updateRanges` (three.js also does not copy `updateRanges`; id/uuid
fresh). `duplicate()` = `Texture.default().to_copy(t)` → version 0→1 (`Texture.blood:322-326`).
Matches three.js for all fields (superset on the two P2 notes below).

Subtypes 15/15 present (DataTexture, CubeTexture, CompressedTexture,
CompressedArrayTexture, CompressedCubeTexture, CubeDepthTexture, DataArrayTexture,
Data3DTexture, DepthTexture, ExternalTexture, FramebufferTexture, HTMLTexture,
VideoTexture, VideoFrameTexture, CanvasTexture). Defaults reproduce three.js ctor effects:
- Canvas/HTML/Framebuffer ctor call `needsUpdate()` → default version 1 → duplicate **2**
  (matches three.js ctor bump + copy bump).
- VideoFrameTexture ctor does not bump (`VideoFrameTexture.js:30-45`) → duplicate **1**;
  `update()` no-op kept; `setFrame` bumps.
- Depth/Framebuffer `to_copy` replace `source` with fresh dims-only `TextureSource`
  (ref `DepthTexture.js:85`, `FramebufferTexture.js:88`); Depth/CubeDepth copy
  `compareFunction` (`DepthTexture.js:86`).
- CompressedArray/DataArray copy `wrapR` + `layerUpdates`; Data3D copies `wrapR`;
  CompressedTexture default keeps flipY=false, generateMipmaps=false.

**Source deep-copy (accepted, documented):** three.js aliases `this.source = source.source`
(`Texture.js:510`); Blood deep-copies (`TextureSource.blood:47-56`) keeping `source.version`.
Upload gate is `texture.version > 0 && cached != version` (`WebGLTextures.blood:1966-1986,
1999-2019`) with allocation on `props.sourceVersion is .None` (`:1583`), so a duplicate with
source.version 0 still uploads first use (verified by upload tests). Divergence: mutating the
original's source data does not affect the duplicate (and vice versa). Documented in
`Texture.blood:10-11,20-27`, `PORT_DEBT.md:371-385`, `VPS.md:313-326`. No internal code
relies on sharing.

**Built-in `.clone()` gap / internal callers:** documented (`Texture.blood:20-27`, PORT_DEBT);
tests assert clone keeps version (`TextureDuplicate_tests.blood:20-42,580-600`). Every
Texture-typed `.clone()` in `src/` checked:
- `src/materials/*.blood`, `src/materials/nodes/*NodeMaterial.blood` to_copy: clone of same
  texture (same version+id → same GL texture) — correct.
- `PassNode.blood:200-220` fresh ids; `RenderTarget.blood` texture ids; `InstancedMesh.blood:163,324`
  and `BatchedMesh.blood:1287-1294` plain owned arrays — n/a.
- `ViewportTextureNode.blood:44,61,70,77,86,93,105,116`: clones `FramebufferTexture.default()`
  (version 1) → clone version 1 (>0 → uploads). Works (three.js would be 2; unobservable).
- `LightProbeGridHelperWebGL.blood:149` clone discarded (reads `.id`); `USDZExporter.blood:871`
  export-time clone; `WebGLMaterials.blood`/`WebGLRendererPipeline.blood`/`WebGLTextures.blood:304,352,1049,1581`
  pass-through/internal clones of already-versioned textures.
No site calls `.clone()` on a version-0 texture expecting upload semantics. No missed callers.

**P2-1** `src/textures/Texture.blood:236-237`: `to_copy` copies `pmremVersion`; three.js copy
does not (clone has 0). Repro: `t.pmremVersion=7; t.duplicate().pmremVersion == 7` (asserted in
`TextureDuplicate_tests.blood:137`). Low impact (properties keyed by id; duplicates share id 0).
Fix: document in header note (or leave).
**P2-2** `src/textures/Texture.blood:234`: base `to_copy` copies `compareFunction`; three.js
copies it only in `DepthTexture.copy`. Harmless (base default None; Depth/CubeDepth copy it
explicitly too). Fix: none needed; note if strict parity desired.

## 2. w225 MaterialReferenceNode.new fix + texture/cubeTexture + MaterialProps — PASS (3 P2)

- `materialReference()` → `MaterialReferenceNode.new` (`MaterialReferenceNode.blood:251-254`)
  now builds `material_reference_node` so `.node.kind == .MaterialReference { property,
  input_type, material }`, `type_name()=="MaterialReferenceNode"`, `is_cacheable()==false`
  (`Node.blood:163,271,324`) — matches three.js `isCacheable` false (`ReferenceNode.js:47-51`).
- `MaterialProps.from_standard` copies `envMap` (`:108`); `from_physical` inherits via
  `from_standard(m.standard)`; `texture()` resolves `"envMap"`/`"matcap"` (`:217-218`).
- `setup` (`:329-344`): `"texture"` → `uniformTexture(resolve_texture(b)).node` (mergeable=false);
  `"cubeTexture"` → `uniformCubeTexture(...).node` (mergeable=false, is_cube=true). Matches
  `ReferenceNode.setNodeType` (`ReferenceNode.js:79-110`). Scratch probe (removed): with
  props.envMap set, cubeTexture path → kind `.Texture{cube:true}`, builds
  `texture( cubeenv, uv ).xyz`; texture path → cube=false. PASS.
- Scalar path: `uniform_node(value, Some(inputType))`, name `material_<property>`, fallback
  material_props → material → default; tests assert exact values/names (`MaterialReferenceNode_tests.blood:3-47`).
- All `materialReference()` callers in src:
  - `MeshMatcapNodeMaterial.blood:55` matches three.js `:62` minus `.context({getUV:()=>uv})` →
    known matcapUV context gap (w231 in flight; noted `:10-13`, tests `:34-36,489-491`).
  - `NodeMaterial.blood:188` envMap — see P2-4.
  - `MaterialNode.blood:71` getCache (`:74-86`) matches `MaterialNode.js:67`.
  - `ToonLightingModel.blood:10-12` documented gap: gradientMap loses `.context({getUV,getTextureLevel})`.
  - No iridescence-thickness/dispersion/transmission/clearcoatNormal callers exist in Blood
    (`MaterialNode.blood:5-8`); three.js uses materialReference only at `NodeMaterial.js:798-800`
    (displacement — documented gap, `NodeMaterial.blood:47-49,303`), `:988` (envMap),
    `MeshMatcapNodeMaterial.js:62`, `ToonLightingModel.js:18`. No missed callers.

**P2-3** `MaterialReferenceNode.blood:308-320` (`resolve_texture`) and `:267-282` (`resolve_value`
explicit branch): explicit `m.material` is ignored for textures and non-base scalars. Probe:
`materialReference("map","texture", Some(sm.material)).setup(b)` builds
`texture( sampler2D, uv ).xyz`; `materialReference("roughness","float", Some(sm.material))`
resolves 1.0 (`MaterialProps.from_base` default) instead of sm.roughness. three.js uses
`this.material ?? state.material` and reads `reference[property]` (`ReferenceNode.js:145-175`).
No internal caller hits this (only opacity on base Material tested). Fix: in `resolve_texture`
read the slot from a material snapshot when `m.material` is Some; in explicit `resolve_value`
fall through to the snapshot when `material_property_value` is `.Null`.

**P2-4** `src/materials/nodes/NodeMaterial.blood:177-190`: `setup_environment` always requests
`'texture'`; comment "Blood Texture has no cube flag" is stale (`Texture.isCubeTexture` exists,
`Texture.blood:83`, copied by to_copy/duplicate). three.js `NodeMaterial.js:988` picks
`'cubeTexture'` when `envMap.isCubeTexture`. Repro: cube-flagged envMap → uniformTexture with
cube=false (sampler2D for a cube map). cubeTexture path itself works (probe). Impact limited to
node-material envMap (EnvironmentNode uses pmremTexture handles). Fix: branch on
`env_map.isCubeTexture`; update comment; add test.

**P2-5** `src/nodes/Node.blood:884` + `MaterialReferenceNode.blood:405-408`: wrapper
`get_node_type` returns `input_type` (`"texture"`/`"cubeTexture"`); three.js
`MaterialReferenceNode.generateNodeType` returns setup node's type (`vec4` for TextureNode,
`ReferenceNode.js:113-122`). Probe printed `wrapper=cubeTexture`. Low impact (`node_setup`,
`Node.blood:1109-1112`, replaces node before build). Fix: call setup in get_node_type or map
texture/cubeTexture → "vec4".

## 3. w228 test corrections vs three.js dev — PASS (strict, not weakened)

- `vec3(node)` single arg: `TSLCore.js:1048-1104` `ConvertType('vec3')` returns
  `new ConvertNode(node,'vec3').toAssignable()` for a Node arg (literals → ConstNode), not
  OperatorNode. Updated asserts (`MeshBasicNodeMaterial_tests.blood:77-87`,
  `NodeMaterials_tests.blood:156-166`) check ConvertNode, kind `.Convert{convertTo:"vec3",
  source: ConstNode}`, exact build `"vec3( 0.25 )"`/`"vec3( 0.5 )"`. Strict. (`vec3_n` →
  `fn_convert` → always ConvertNode, `TSLFunctions.blood:99-103,125`.)
- `setupLightMap`: `NodeMaterial.js:1002-1018` → lightMapNode → `IrradianceNode(vec3(lightMapNode))`,
  else `IrradianceNode(materialLightMap)` (no wrapper); `MeshBasicNodeMaterial.js:97-113` same
  with BasicLightMapNode. Blood `NodeMaterial.blood:197-206`, `MeshBasicNodeMaterial.blood:68-77`
  match. Test (`NodeMaterials_tests.blood:122-170`) asserts unbound is `.Material` scope "light",
  builds `vec3( 0.0, 0.0, 0.0 )` unbound and `texture( lm...material_lightMapIntensity` with props;
  `MaterialNode.blood:169-177` matches `MaterialNode.js:408-419`. Strict.
- Matcap tests (`MeshMatcapNodeMaterial_tests.blood:31-55`, `NodeMaterials_tests.blood:486-510`):
  exact kind `{property:"matcap", input_type:"texture"}`, exact `texture( matcap, uv ).xyz`
  with bound props; unbound case uses `contains("texture(") && contains("uv")` but is followed
  by exact equality. Not weakened.
- `MaterialReferenceNode_tests.blood` (6 tests): exact kind payload, names, uniform values,
  exact GLSL, Some/None branches; no `assert true`. Non-vacuous.

## 4. w226 bench real-map changes — PASS (all checksums reproduce)

Scratch copy, Mesa 26.3.3 EGL llvmpipe:
- `bench_render_cpu_frame.main`: **22809252 / 22633316 / 71072807 / 70669021**; pixels_lit
  21205/21205/47892/47892; PPM MD5 `36f16980…/537ed6ae…/4b1c0cd3…/8a4648f4…` — exact match.
- `bench_raster.main` all 20 configs: 71072807, 22809252, 284376423, 70669021, 70663671,
  70666048, 71072807, 70943661, 55615197, 54915696, 55615055, 54915589, 66441159, 66441159,
  54513426, 54262855, 55199559, 55007056, 54844135, 54664068; pixels_lit 191530 (720p), 47890
  (physical sweep) — exact match to RESULTS.md Round 27.
- `bench_render_orbit.main`: frame 0/1/2 PPM MD5 `8a4648f4…/2df88ae9…/5ed90c55…` — exact match.
- `THREE_GL_STUB=1 bench_fullframe.main`: `0.435/-0.682/36.435/701.610/1671.870/1852.350`,
  calls/tris 1185/54544, 1313/60432 — unchanged.
- `make_texture` uses `duplicate()` in all four benches (`raster:141`, `render_cpu_frame:114`,
  `render_orbit:127`, `fullframe:85`). Remaining `.clone()` only alias an already-versioned (v1)
  texture into materials — correct.

## 5. w229 new tests + requested suites — PASS

`TextureDuplicate_tests.blood`: 17 tests (report says 15; 3 base + 12 subtype groups + 1 clone
doc; Video test covers VideoTexture+VideoFrame). Strict: exact versions (0/1/2), every copied
field, deep-copy independence by mutating duplicate then re-asserting original, Some/None
matches, no tautologies. Non-vacuous.
`TextureDuplicateUpload_tests.blood`: 4 tests vs `TexGl.Stub`; exact createTexture/texStorage2D/
texSubImage2D/bindTexture/deleteTexture counts, exact bytes, webglInit/version, version-0 clone
allocates nothing until needsUpdate(). Strict/non-vacuous.

| suite | result |
|---|---|
| `src/textures` | **77/77** |
| `src/renderers/webgl` | **248/248** |
| `src/renderers/gl` | **25/25** |
| GlEgl (`GlEgl_tests.blood`) | **23 passed, 10 refused** (pre-existing check errors: collada/usd/NodeLoader/WebGLPipeline/WebGPUBackend; unrelated) |
| `GlEglBackend_tests.blood` | **17/17** |
| `src/materials/nodes` | **77/77** |
| `src/materials` | **115/115** (38 executed + 77 cached) |
| `src/renderers/ShaderValidity_tests.blood` | **12/12** |
| `src/renderers/WebGLRendererQuadPass_tests.blood` | **24/24** |

(Bare names `GlEglBackend`/`ShaderValidity`/`QuadPass` are "unknown test target"; files are at
the paths above.)

## Issue summary
| id | sev | file:line | summary |
|---|---|---|---|
| 1 | P2 | `src/nodes/MaterialReferenceNode.blood:308-320, 267-282` | explicit material ignored for texture/non-base scalar references |
| 2 | P2 | `src/materials/nodes/NodeMaterial.blood:177-190` | envMap always `'texture'` (stale comment); cube envMap gets non-cube uniformTexture |
| 3 | P2 | `src/nodes/Node.blood:884` + `MaterialReferenceNode.blood:405-408` | wrapper get_node_type returns "texture"/"cubeTexture" not vec4 |
| 4 | P2 | `src/textures/Texture.blood:236-237, 234` | duplicate carries pmremVersion (three.js 0); base copies compareFunction (harmless) |
| 5 | P2 doc | `MeshMatcapNodeMaterial.blood:10-13`, `ToonLightingModel.blood:10-12`, `PORT_DEBT.md` | matcapUV/gradientMap `.context({getUV})` gap missing from PORT_DEBT (w231 in flight) |

No P0/P1. No source/test/doc edits. Scratch dir removed.
