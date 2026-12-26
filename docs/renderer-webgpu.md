# WebGPU backend (`three.renderers.webgpu`)

This document is the contract between the Blood port of
`three/src/renderers/webgpu/*.js` (three.js r189dev) and the host JS / native
glue that talks to real WebGPU. Blood cannot call `navigator.gpu` /
`GPUDevice` directly, so the WebGPU backend is split into:

1. **Ported, pure Blood** — constants, descriptors, format tables, WGSL parsing
   and WGSL code-generation tables. Fully tested (`blood test`).
2. **Backend surface + hook contract** — `WebGPUBackend` struct and methods with
   the three.js names; every device/queue/encoder operation is delegated to a
   `WebGPUDeviceOps` table of function pointers (`Option<fn(...) -> ...>`)
   installed by the glue.
3. **Hook-driven lifecycle + resource managers (implemented)** — the stateful
   pass/compute/copy/texture/render-target paths of `WebGPUBackend` and the
   device-facing methods of `webgpu/utils/*` are implemented against the
   `WebGPUDeviceOps` hooks (mock-device tested). `three.renderers.common` now
   exists (73 files incl. `RenderContext`, `RenderObject`, `BindGroup`,
   `Pipeline`, `Info`, `Renderer`, `Backend`), and `WebGPUBackend` consumes
   those record types. w104 (`70c5de0`) added binding-group sort, cube/image
   uploads, attribute/uniform-buffer/bind-group managers, shader diagnostics,
   `createProgramFromBuildCode` and the `Renderer` animation loop.
4. **Recording mock device + end-to-end frame (w109)** — `WebGPUMockDevice.blood`
   records every hook call + descriptor into the `u64` handle/token it returns
   (decoded by `mockdev_*Record` helpers), and `WebGPUFrame.blood` builds a real
   material graph → WGSL → shader modules → render pipeline → uniform buffers +
   writes → bind groups → geometry attributes for a `BoxGeometry` scene, then
   `Renderer.render()` drives `RendererPipeline` → `WebGPUBackend.beginRender` →
   `draw` → `finishRender` end to end (see "End-to-end frame" below).
5. **Live TSL node-graph traversal (w112)** — `nodes/WGSLNodeGraph.blood` walks real
   `three.nodes.Node` graphs (`ConstNode` / `UniformNode` / `OperatorNode` /
   `MathNode` / `TextureNode` / `Attribute` / `VaryingNode` / `VarNode` / `AssignNode` /
   `MaterialNode` / `MaterialReferenceNode` / `OutputStructNode` / `StackNode` ...),
   runs the Blood `NodeBuilder` setup/analyze bookkeeping (`assign_ids`, `NodeData`,
   `node_setup` lowering), emits WGSL expressions (using `NodeBuilder.backend = "wgsl"`
   for types/constants and the `MathNode`/`OperatorNode` WGSL method tables) and feeds
   the resulting `WGSLStageInput` records into `WGSLNodeBuilder.buildCode`.
   `WebGPUFrame.buildTSLMaterialGraph` wires a real TSL material graph
   (`texture(map).rgb() * materialColor() * vec3(1, 0.5, 0.25) + vNormal`) into the
   frame (`WebGPUSceneObject.use_tsl_graph`), now with texture bindings / layouts /
   bind groups / uploads end to end, flow control (conditional, loop, functions, code),
   structs / arrays / index / member, accessors / camera / a traversed standard-material
   lighting graph, multi-use caching, deterministic `const`s and a compute entry point
   (see "Remaining gaps"). The remaining work is the host-side real JS `wgpu_*` glue.
   Later waves: **w194** WGSL statement emission (assignment-as-expression
   eliminated; physical-all WGSL 169 KB → ~51 KB class), **w209** Phase C boxing
   (`Node` 768 → 360 B, `NodeKind` 488 → 80 B), **w227-varid** per-construction
   unique token for unnamed `VarNode` identity (audit-56 P1).

Unlike the WebGL2 contract in `docs/renderer-webgl.md` (an `extern service Gl`
lowering to `gl_*` FFI imports), the WebGPU contract uses **function-pointer
hooks**: it needs no `ffi` entry in `package.blood` and compiles with the
current package manifest. An `extern service` equivalent can be generated from
the same table later if Wasm FFI imports are preferred; the op list is the same.

## File map

| three.js source | Blood file | Status |
|---|---|---|
| `utils/WebGPUConstants.js` | `utils/WebGPUConstants.blood` | ported (all 24 constant groups flattened as `Type_Key`, plus `GPUShaderStage_*` and `gpu_feature_alias`) |
| `utils/WebGPUCapabilities.js` | `utils/WebGPUCapabilities.blood` | ported (`getMaxAnisotropy` = 16, uniform buffer limit mirrored from device) |
| `utils/WebGPUUtils.js` | `utils/WebGPUUtils.blood` | pure decision logic ported; backend data lookups stay on `WebGPUBackend`; `submit` is a hook |
| `utils/WebGPUTextureUtils.js` | `utils/WebGPUTextureUtils.blood` | format tables ported (`getFormat`, `getBytesPerTexel`, `getBlockData`, `getTypedArrayType`, address/filter/compare/dimension/flip maps); device-facing methods (`createTexture`, `createTextureView`, `destroyTextureGPU`, samplers, mipmaps) implemented hook-side — see below |
| `utils/WebGPUAttributeUtils.js` | `utils/WebGPUAttributeUtils.blood` | vertex-format tables + `getVertexFormat` ported; `createAttribute`/`updateAttribute`/`destroyAttribute` implemented hook-side — see below |
| `utils/WebGPUBindingUtils.js` | `utils/WebGPUBindingUtils.blood` | layout-entry decision helpers ported (`bufferBindingType`, `storageTextureAccess`, `storageTextureViewDimension`, `textureSampleType`, `textureViewDimension`, `samplerBindingType`); `createBindGroupLayout`/`createBindGroup` (cache + refcount) implemented hook-side — see below |
| `utils/WebGPUPipelineUtils.js` | `utils/WebGPUPipelineUtils.blood` | blend/stencil/depth/primitive mapping ported (`getBlendFactor`, `getBlendOperation`, `getBlendComponent`, `getBlending`, `getStencilCompare`, `getStencilOperation`, `getColorWriteMask`, `getDepthCompare`, `getPrimitiveState`, `getSampleCount`); `createRenderPipeline`/`createComputePipeline`/`createPipelineLayout` implemented hook-side — see below |
| `utils/WebGPUTexturePassUtils.js` | `utils/WebGPUTexturePassUtils.blood` | `MIPMAP_SHADER_SOURCE` WGSL + `FACE_MAT` ported; `getTransferPipeline`/flip/mipmap passes implemented hook-side — see below |
| `utils/WebGPUTimestampQueryPool.js` | `utils/WebGPUTimestampQueryPool.blood` | `getDuration` + index bookkeeping ported; query-set creation/resolve implemented hook-side — see below |
| `nodes/WGSLNodeFunction.js` | `nodes/WGSLNodeFunction.blood` | ported (hand-written parser replacing the two regexps; `wgsl_type_lib`, `parse_wgsl`, `try_new`, `getCode`) |
| `nodes/WGSLNodeParser.js` | `nodes/WGSLNodeParser.blood` | ported (`parseFunction` -> `WGSLNodeFunction`) |
| `nodes/WGSLNodeBuilder.js` | `nodes/WGSLNodeBuilder.blood` | ported (2,511 lines): all tables + pure template helpers (17 `wgslPolyfill` sources, `wgslMethods`, `wgslTypeLib`, reserved keywords, diagnostics, struct/vertex/fragment/compute code templates) **and** the stateful descriptor-driven node-graph walk (`getPropertyName`, `getDeclarationName`, `getUniformFromNode` + bind-group arrays, node-data caches, `sortBindingGroups`, `flowShaderNode`/`buildFunctionCode`, `getSignature`, `format`, texture-dimension/gather records, `buildCode`); its `WGSLNodeInfo`/`WGSLUniform`/`WGSLFunctionNode` records are now fed by the live traversal in `nodes/WGSLNodeGraph.blood` |
| `nodes/WGSLNodeGraph.js` (three.js `NodeBuilder.build`/`buildCode` glue) | `nodes/WGSLNodeGraph.blood` | live node-graph traversal: real `three.nodes.Node` roots → Blood `NodeBuilder` setup/analyze (`assign_ids`, `NodeData`, `node_setup`) → WGSL emission (const/uniform/attribute/varying/var/assign/texture/operator/math/join/split/convert/stack/output-struct) → `WGSLNodeBuilder.buildCode`; `buildWGSLNodeGraph` / `buildWGSLNodeGraphWithContext` / `buildWGSLMaterialGraph`; unsupported kinds recorded in `WGSLNodeGraph.unsupported` |
| `nodes/BasicNodeLibrary.js` | `nodes/BasicNodeLibrary.blood` | data tables ported (8 light-node registrations, 6 tone mappings) |
| `nodes/StandardNodeLibrary.js` | `nodes/StandardNodeLibrary.blood` | data tables ported (13 material registrations, 6 tone mappings) |
| `descriptors/*.js` (23 files) | `descriptors/*.blood` | all ported (`new`, `default`, `reset`, three.js defaults) |
| `WebGPURenderer.js` | `WebGPURenderer.blood` | ported (full parameters surface, `selectBackend`, webgl-fallback switch on init failure, `StandardNodeLibrary`, `init`) |
| `WebGPUBackend.js` | `WebGPUBackend.blood` | backend + `WebGPUDeviceOps` hook table + render/compute lifecycle, clear, copies, texture/render-target records (see below); `setCanvasTargets`, `resolveRenderObject`, `createProgramPairFromBuildCode`, `createUniformBindGroupLayout` / `createUniformBindGroup`, `writes` / `submits` recording logs |
| (tests only) | `WebGPUMockDevice.blood` | recording mock device: every hook encodes `(op, descriptor facts)` into the handle/token it returns; `mtok`/`htok` token helpers + `mockdev_*Record` decoders; `MockWebGPUDevice.new()` returns `{ adapter, device, ops }` |
| (three.js node graph bridge) | `WebGPUFrame.blood` | material graph (`MeshBasicMaterial` / `MeshStandardMaterial` + directional lights) → `WGSLNodeBuilder.getUniformFromNode` / `sortBindingGroups` / `buildCode` → programs, layouts, uniform buffers + writes, bind groups, pipeline, geometry attributes, `RendererPipeline` drawable registration; `buildTSLMaterialGraph` builds the same graph from a live TSL node graph (`WebGPUSceneObject.use_tsl_graph`) |

## `WebGPUDeviceOps` — the hook table

`WebGPUBackend.ops` is a `WebGPUDeviceOps` struct of optional function
pointers. `0` is always `null`/failure. Handles are opaque `u64`s owned by the
glue (a `Map<u64, GPUObject>`); strings are Blood `str` (UTF-8, not
NUL-terminated — the glue decodes with `TextDecoder`); `Vec<u8>` is raw bytes
(`new Uint8Array(mem, ptr, len)`; re-create views after `memory.grow`).

| Hook | WebGPU call |
|---|---|
| `requestAdapter() -> u64` | `navigator.gpu.requestAdapter({ powerPreference, featureLevel: 'compatibility', xrCompatible })`; `0` when null |
| `requestDevice(adapter) -> u64` | `adapter.requestDevice({ requiredFeatures: [all supported features from gpuFeatureNames()], requiredLimits })` |
| `adapterHasFeature(adapter, name) -> bool` | `adapter.features.has(name)` |
| `deviceHasFeature(device, name) -> bool` | `device.features.has(name)` |
| `maxUniformBufferBindingSize(device) -> f64` | `device.limits.maxUniformBufferBindingSize` |
| `deviceDestroy(device)` | `device.destroy()` |
| `createBuffer(device, label, size, usage, mappedAtCreation) -> u64` | `device.createBuffer({ label, size, usage, mappedAtCreation })` |
| `createTexture(device, label, width, height, depthOrArrayLayers, mipLevelCount, sampleCount, dimension, format, usage, textureBindingViewDimension) -> u64` | `device.createTexture(GPUTextureDescriptor)` (`textureBindingViewDimension` is only set when non-empty) |
| `createTextureView(texture, label, format, dimension, usage, aspect, baseMipLevel, mipLevelCount, baseArrayLayer, arrayLayerCount, swizzle) -> u64` | `texture.createView(GPUTextureViewDescriptor)`; empty strings / `0` counts mean "unset" |
| `textureDestroy(texture)` | `texture.destroy()` |
| `bufferDestroy(buffer)` | `buffer.destroy()` |
| `createSampler(device, descriptor) -> u64` | `device.createSampler(...)`; `descriptor` is a glue-side handle built from `GPUSamplerDescriptor` fields |
| `createShaderModule(device, label, code) -> u64` | `device.createShaderModule({ label, code })` |
| `createBindGroupLayout(device, descriptor) -> u64` | `device.createBindGroupLayout({ entries })`; `descriptor` = glue handle to the entries array built from the layout decisions below |
| `createPipelineLayout(device, descriptor) -> u64` | `device.createPipelineLayout(GPUPipelineLayoutDescriptor)` |
| `createBindGroup(device, descriptor) -> u64` | `device.createBindGroup(GPUBindGroupDescriptor)` |
| `createRenderPipeline(device, descriptor) -> u64` | `device.createRenderPipeline(GPURenderPipelineDescriptor)` (async variant in three.js) |
| `buildVertexBufferLayoutDescriptor(locations, itemSizes, instanced) -> u64` | glue handle for the vertex-buffer layout array (`GPURenderPipelineDescriptor.vertex.buffers`) |
| `buildBindGroupLayoutDescriptor(groupIndex, bindings, visibilities) -> u64` | glue handle for a uniform-buffer `GPUBindGroupLayoutDescriptor` (used by `createUniformBindGroupLayout`) |
| `buildBindGroupDescriptor(groupIndex, buffers, bindingSizes) -> u64` | glue handle for a uniform-buffer `GPUBindGroupDescriptor` (used by `createUniformBindGroup`) |
| `createComputePipeline(device, descriptor) -> u64` | `device.createComputePipeline(GPUComputePipelineDescriptor)` |
| `createQuerySet(device, label, type, count) -> u64` | `device.createQuerySet({ label, type, count })` |
| `createCommandEncoder(device, label) -> u64` | `device.createCommandEncoder({ label })` |
| `finishEncoder(encoder) -> u64` | `encoder.finish()` -> `GPUCommandBuffer` |
| `queueSubmit(device, commandBuffer) -> u64` | `device.queue.submit([commandBuffer])`; returns a recording token (0 from real glue; the mock encodes the submitted command-buffer opcode + device). Appended to `WebGPUBackend.submits` |
| `writeBuffer(device, buffer, bufferOffset, data: Vec<u8>) -> u64` | `device.queue.writeBuffer(buffer, bufferOffset, bytes)`; returns a recording token (0 from real glue; the mock encodes `(byteLength, bufferSize)`). Appended to `WebGPUBackend.writes` by `WebGPUBackend.writeBuffer` |
| `writeTexture(device, texture, mipLevel, originZ, data, dataOffset, bytesPerRow, rowsPerImage, width, height) -> bool` | `device.queue.writeTexture({ texture, mipLevel, origin: { x: 0, y: 0, z: originZ } }, data, { offset: dataOffset, bytesPerRow, rowsPerImage }, { width, height })`; returns false when the data is empty |
| `copyExternalImageToTexture(device, source, texture, mipLevel, originZ, premultipliedAlpha, width, height) -> bool` | `device.queue.copyExternalImageToTexture({ source, origin: { x: 0, y: 0 }, flipY }, { texture, mipLevel, origin: { x: 0, y: 0, z: originZ }, premultipliedAlpha }, { width, height })` |
| `copyTextureToTexture(device, srcTexture, srcMipLevel, sx, sy, sz, dstTexture, dstMipLevel, dx, dy, dz, width, height, depthOrArrayLayers) -> bool` | `encoder.copyTextureToTexture(src, dst, extent)` (the glue creates/finishes a command encoder) |

A minimal JS glue skeleton:

```js
export function createWebGPUGlue(imports) {
  const handles = new Map();           // u64 (BigInt) -> GPU object
  const descs = new Map();             // u64 -> descriptor object
  let next = 1n;
  const reg = (o) => { if (!o) return 0n; const id = next++; handles.set(id, o); return id; };
  const obj = (h) => (h === 0n ? null : handles.get(h) ?? null);
  const str = (mem, ptr, len) => new TextDecoder().decode(new Uint8Array(mem.buffer, ptr, len));
  const bytes = (mem, ptr, len) => new Uint8Array(mem.buffer, ptr, len).slice();

  return {
    wgpu_requestAdapter: () => reg(navigator.gpu && adapter),
    wgpu_requestDevice: (adapter) => reg(device),
    wgpu_deviceHasFeature: (device, ptr, len) => obj(device).features.has(str(mem, ptr, len)),
    wgpu_createTexture: (device, label, w, h, d, mips, samples, dim, format, usage, viewDim) => reg(obj(device).createTexture({
      label, size: { width: w, height: h, depthOrArrayLayers: d }, mipLevelCount: mips,
      sampleCount: samples, dimension: dim, format, usage: Number(usage),
      ...(viewDim ? { textureBindingViewDimension: viewDim } : {})
    })),
    wgpu_writeBuffer: (device, buffer, offset, ptr, len) => obj(device).queue.writeBuffer(obj(buffer), Number(offset), bytes(mem, ptr, len)),
    // ... one import per hook, following the table above
  };
}
```

In the current design these are installed into `WebGPUDeviceOps` by Blood code
that wraps each JS function as a `fn(...)` value (or by a small generated
`extern` shim if Wasm FFI imports are enabled in `package.blood`:
`ffi: .Some { value: Ffi { symbols: ["wgpu_*"] } }`).

## `WebGPUBackend` surface

`WebGPUBackend` fields mirror the three.js constructor: `isWebGPUBackend`,
`compatibilityMode`, `device`, `utils` (`WebGPUUtils`), `attributeUtils`,
`bindingUtils`, `capabilities`, `pipelineUtils`, `textureUtils`,
`occludedResolveCache`, `compatibilityTextureCompare` (`!isAndroid`),
`features`, `timestampQueryPool`, `renderer_id`, `ops`. Parameters modelled as
fields: `parameters_alpha`, `parameters_outputType`,
`parameters_reversedDepthBuffer`, `parameters_trackTimestamp`,
`parameters_context`.

Implemented methods:

- `WebGPUBackend.new(ops, isAndroid)` / `.default()`.
- `init(renderer_id) -> bool` — requests the adapter/device through the hooks,
  caches every `GPUFeatureName` from `gpuFeatureNames()` (20 names) via
  `deviceHasFeature`, sets `compatibilityMode = !hasFeature('core-features-and-limits')`,
  mirrors `maxUniformBufferBindingSize`. A pre-set `device` skips the requests.
  Returns `false` when no adapter/device exists (three.js throws
  `Unable to create WebGPU adapter.`).
- `setFeature(name, enabled)`, `hasFeature(name)` (map first, then
  `deviceHasFeature` hook), `hasCompatibility(name)`
  (`Compatibility_TEXTURE_COMPARE` -> `compatibilityTextureCompare`).
- `getCoordinateSystem()` -> `three.constants.WebGPUCoordinateSystem` (2001).
- `createNodeBuilder(object_id, renderer_id)` -> `WGSLNodeBuilder` shell.
- Device-op wrappers, returning `0`/`false` when the hook is unset:
  `createBuffer`, `createTexture`, `createTextureView`, `destroyTexture`,
  `destroyBuffer`, `createSampler`, `createShaderModule`, `createBindGroupLayout`,
  `createBindGroup`, `createPipelineLayout`, `createRenderPipeline`,
  `createComputePipeline`, `createQuerySet`, `createCommandEncoder`,
  `finishEncoder`, `submit(encoder)`, `writeBuffer`, `writeTexture`,
  `copyExternalImageToTexture`, `copyTextureToTexture`.
- `dispose()` — calls `deviceDestroy`, clears `features` /
  `occludedResolveCache`, disposes the texture-utils sampler cache, drops the
  timestamp pool.

Lifecycle methods (hook-driven, real):
- Records: `textures: Map<texture id, WebGPUTextureData>`, `renderTargets`,
  `renderContexts: Map<renderContext.id, WebGPURenderContextData>` (encoder,
  currentPass, descriptor, `currentSets`, `trace`), `computeGroups`.
- `beginRender(rc: common.RenderContext) -> u64` — builds the pass descriptor via
  `_getRenderPassDescriptor` (views from the texture records or the canvas
  `canvas_texture`/`depth_buffer` handles; clear/load/store ops from
  `rc.clearColor/clearDepth/clearStencil`), calls `createCommandEncoder` +
  `beginRenderPass`, then `updateViewport`/`updateScissor`.
- `finishRender(rc) -> bool` — `endRenderPass`, `finishEncoder`, `queueSubmit`,
  resets the per-context sets.
- `draw(ro: WebGPURenderObject, info: common.Info) -> u64` + `_draw` — resolved
  GPU-side fields (pipeline, bind groups, vertex/index buffers, draw params,
  indirect buffer/offset, stencil/blend state); caches pipeline/bind groups/
  buffers in `currentSets`, issues `setPipeline` / `setBindGroup` /
  `setVertexBuffer` / `setIndexBuffer` / `setStencilReference` /
  `setBlendConstant` / `draw` / `drawIndexed` / `drawIndirect` /
  `drawIndexedIndirect` and updates `Info.update(kind, count, instances)`.
- `setPipeline(ctx, pass, pipeline)`, `setBindings(ctx, pass, [u64])`,
  `setViewport` / `setScissorRect`.
- `beginCompute(id)`, `compute(id, bindings, pipeline, x, y, z, indirect)`,
  `finishCompute(id)` — `beginComputePass` / `setPipeline` / `setBindGroup` /
  `dispatchWorkgroups` / `dispatchWorkgroupsIndirect` / `endComputePass` +
  `finishEncoder` + `queueSubmit`.
- `clear(color, depth, stencil, Option<RenderContext>, clearColor, clearDepth,
  clearStencil)` — empty render pass with clear/load ops, submitted.
- `copyFramebufferToTexture(texture_id, rc, rectangle)` (ends the active pass,
  encodes the copy, resumes the pass with `load` ops or submits a new encoder),
  `copyTextureToTextureRegion(src_id, dst_id, ...)` (id form; the handle form
  `copyTextureToTexture` stays), `copyTextureToBuffer(texture_id, x, y, w, h,
  face) -> Vec<u8>` (256-byte row padding stripped).
- `initTexture(texture_id, WebGPUTextureDesc) -> u64` (createTexture +
  createTextureView + cached default sampler), `initRenderTarget(id, w, h,
  samples, color_ids, color_descs, depth_id, Option<desc>)`, `updateTexture`,
  `destroyTextureById`, `updateSize`, `destroyCanvasTarget`, `dispose`.

The pass/encoder hooks in `WebGPUDeviceOps` return a `u64` token (`0` from real
glue). The backend appends every returned token to the active context's `trace`;
tests install a recording mock device whose hooks return encoded call tokens
(`tok(op, a, b)`) and assert the exact encoder -> pass -> pipeline -> bind groups
-> buffers -> draw -> end -> finish sequence (`WebGPUBackend_tests.blood`).

Utility device-facing methods made real: `WebGPUPipelineUtils.createRenderPipeline`
/ `createComputePipeline` / `createPipelineLayout` / `createBundleEncoder`;
`WebGPUBindingUtils.createBindGroupLayout` (cache + refcount) / `createBindGroup`
/ `createBindGroupIndex` / `deleteBindGroupData` / `dispose`;
`WebGPUAttributeUtils.createAttribute` (createBuffer + writeBuffer) /
`updateAttribute` / `destroyAttribute`; `WebGPUTextureUtils.createTexture` /
`createTextureView` / `destroyTextureGPU` / `createSampler` / `updateSampler` /
`createDefaultSampler` / `destroySampler` (sampler cache + refcounts);
`WebGPUUtils.submitCommand` / `submitEncoder`.

## End-to-end frame (w109)

`WebGPUFrame.blood` + the common pipeline hooks drive a complete frame with no real GPU:

```blood
let dev = three.renderers.webgpu.MockWebGPUDevice.new()
let r = three.renderers.common.Renderer.new(RendererParameters { antialias: false })
r.outputColorSpace = "srgb-linear"          // otherwise the output-quad pass renders a 2nd context
let p = three.renderers.common.RendererPipeline.default()
r.init(mut p)
p.attachWebGPUBackend(WebGPUBackend.new(dev.ops, false), r.backend_id)   // init: adapter/device/features
p.webgpuBackend.setCanvasTargets(640u32, 480u32, "bgra8unorm", "depth24plus") // canvas color + depth views
let box = three.geometries.BoxGeometry.new(1.0, 1.0, 1.0, 1.0, 1.0, 1.0)
let basic = three.renderers.webgpu.addWebGPUSceneObject(mut p, basicObj, box.geometry, lights.clone(), 3u64)
let standard = three.renderers.webgpu.addWebGPUSceneObject(mut p, standardObj, box2.geometry, lights, 3u64)
let _ = r.render(mut p, 7u64, 3u64)         // -> RendererPipeline._renderScene -> WebGPUBackend
```

What runs, in order:

1. **Material graph → WGSL** (`buildMaterialGraph`): resolves the material + the
   scene's `WebGPUDirectionalLight`s into `WGSLNodeInfo` uniform nodes and calls
   `WGSLNodeBuilder.getUniformFromNode` for the `object` (and `frame`) shared
   uniform groups, `sortBindingGroups` (object = group 0, frame = group 1), sets
   attributes (`position`; + `normal` for standard) and interpolated `vNormal`
   varying, and returns `WGSLStageInput` records. `buildCode` emits
   `vertexShader` / `fragmentShader` (`@vertex` / `@fragment`, `objectStruct` /
   `frameStruct` uniform bindings, `OutputStruct` fragment output).
2. **Shader programs** — `WebGPUBackend.createProgramPairFromBuildCode` runs
   `buildCode` once and calls `createProgramFromBuilder` for both stages;
   `createShaderModule` receives the generated WGSL.
3. **Bind group layouts / uniform buffers / writes / bind groups** —
   `createUniformBindGroupLayout` (cache key from `layoutEntriesKey`),
   `createUniformBuffer` + `WebGPUBackend.writeBuffer` (logged in
   `backend.writes`), `createUniformBindGroup` (cache key + version).
4. **Render pipeline** — `createRenderPipelineForObject` with the resolved input
   (bind group layouts, vertex/fragment modules, vertex-buffer layout handle,
   `bgra8unorm` target, `depth24plus` depth, `triangle-list`, `back` cull, CCW
   front face, sample count 1).
5. **Geometry** — `createAttribute` (position/normal float32 bytes from the real
   `BoxGeometry` attribute arrays) and `createIndexAttribute` (uint16/uint32 index
   bytes), `registerDrawable` + `registerWebGPUDrawable` + project item.
6. **Frame** — `Renderer.render` → `RendererPipeline._renderScene`:
   - `backend_begin_render` (hook absent, `p.hasWebGPU`) → `WebGPUBackend.beginRender(rc)`
     → `createRenderPassDescriptor` (color/depth views, load/store ops, clear
     colour from `rc.clearColorValue`), `createCommandEncoder`, `beginRenderPass`,
     `setViewport` / `setScissorRect` when the viewport/scissor differ from full screen.
   - per render object: default `backend_draw` → `WebGPUBackend.resolveRenderObject`
     (live pipeline handle, bind group handles, vertex/index buffer handles from
     the backend records) → `WebGPUBackend.draw` → `setPipeline`, `setBindGroup`,
     `setIndexBuffer`, `setVertexBuffer`, `drawIndexed`, `info.update`.
   - `backend_finish_render` → `WebGPUBackend.finishRender(rc)` → `endRenderPass`,
     `finishEncoder`, `queueSubmit` (logged in `backend.submits`).
   - `Renderer.setWebGPUBackend(mut r, mut p, move b)` is the one-call convenience
     for `p.attachWebGPUBackend` + `backend_id` sync.
   - note: backend records are keyed by `RenderContext.id`, not the contexts-array
     index; `backend_draw` receives the resolved `RenderContext.id`.

## Remaining gaps (updated at HEAD `18a47c9`; WGSL round 3 w120, w151, w147, w194, w209, w227, w231/w237 matcap context, w241 tests, w243 audit-58 P2s, w246 audit-60 P1s, w248 audit-59, w256 WGSL context/varying tests, w259 vertex varying dedupe; docs refresh round 8; full sweep v6 clean at `18a47c9` — webgpu 272/272, webgpu/nodes 99/99, 0 failed / 0 refused)

The former "Not ported" list (`beginRender`/`finishRender`/`draw`, compute, and the
attribute/binding/pipeline/texture/pass/timestamp managers) is implemented in
hook-driven form (see "Lifecycle methods" and "Utility device-facing methods made
real"). w104 (`70c5de0`) landed binding-group sort, cube/image upload paths, the
attribute / uniform-buffer / bind-group managers, shader diagnostics,
`createProgramFromBuildCode` and the `Renderer` animation loop. w109 added the
recording mock device, the material graph → `buildCode` bridge, the
`Renderer`/`RendererPipeline` → `WebGPUBackend` frame wiring, canvas target
setup, descriptor-builder hooks and the `writes` / `submits` recording logs.
Verified in scratch after w109: **src/renderers/webgpu 184/184**, **common 159/159**
(plus `WebGLRendererFramePath_tests` 4/4 and `WebGLRendererPipeline_tests` 27/27).
Verified sweep v2 re-check at `cf82aa2`: **webgpu 201/201**, **webgpu/nodes 55/55**,
**common 161/161**, **renderers 772/772** — 0 failed / 0 refused. The live traversal
landed in w112/w116 (`nodes/WGSLNodeGraph.blood`); the former
`WebGPUFrame.blood:547` `view_escapes` refusal is fixed. **Sweep v3 (w145, `07043cc`
dirty tree)**: webgpu 233 blocks / nodes 76 blocks / common 167 blocks; the 3
WebGPU-area failures at that snapshot (DFG_LUT single binding, distinct WGSL texture
names, `WebGPURenderer` API surface) were **all fixed**: DFG_LUT stable texture id +
WGSL texture identity dedupe (single binding) and suffixed colliding texture names by
**w151 `wgslreapply`** (`WGSLNodeGraph` 31/31, `WebGPUFrame_tsl` 10/10,
`WGSLNodeBuilder` 29/29, `WebGPUBackend` 39/39), and the API surface by **w147
`webgpufix`** (landed: `setAnimationLoop` / `setAnimationLoopHost` / `dispose`
delegate to the embedded common `Renderer`; the animation-loop test expectation was
corrected to frame 3; `WGSLNodeGraph` O(n²) clone removal cut its test from 75 s to
1.5 s). **Sweep v4 (w173, `3c106ec`)** was clean for the WebGPU area; current blocks
at `18a47c9`: webgpu **272** blocks (w241 added 6, w256 added 7), webgpu/nodes **99**
(99/99 at w256/w259; 92/92 at w241; 86/86 at w236/w237 and w246; the earlier "76"
was stale), common **183** (183/183 at w223). Sweep v5 at `f034115` covered webgpu
259/259 and webgpu/nodes 86/86; **sweep v6 at `18a47c9` is clean** (webgpu
**272/272**, webgpu/nodes **99/99**, 0 failed / 0 refused). **Perf rounds 16 / 19 / 21**
(`bench/webgpu_bench.blood`, w166 / w180 / w180-perf21):
- Round 16 (w166): `NodeBuilder` clone removal from the traversal hot path,
  `graphCountUsage` rewrite and a top-level structural key cache cut the
  `WGSLNodeGraph` standard graph 413 ms → 74.5 ms, physical 514 ms → 94 ms, bytes
  3.69 GB → 420 MB, basic 253 µs → 168 µs (only `WGSLNodeGraph.blood` changed).
- Round 19 (w180): `evalIridescenceNamed` named-variable preamble in
  `PhysicalLightingModel`/`LightsNode` (the all-features graph previously OOM'd
  >4 GB: iridescence 12 M allocs / 12 GB → ~64 k / ~70 MB), all 48
  `g.builder.clone()` sites removed, `WebGPUBackend`/`Renderer._renderScene` take
  render contexts in place; standard 74.5 → 44.5 ms / 202 MB, physical-all completes
  in ~0.35 s (1.42 M allocs / 1.2 GB).
- Round 21 (w180-perf21): `graphNodeKeyDepthSlow` appends into one pre-sized buffer
  (`key_cache` used), remaining `graphBaseNode` wrappers removed, `RenderList`/
  `RendererPipeline`/`WebGPUBackend` in-place lists and views; cached frame render
  **54.9 → 27.66 allocs/frame**, 6 203 → 4 188 bytes/frame, 9.4 → ~2.5–2.8 µs.
The post-v3 TSL fixes (w159 discarded assigns, w167 `ConditionalNode` statement
branches + real Denoise accumulations, w169 `curlNoise`/`Discard`/`TAAUtils`/POM/HHW/
`VolumetricLightingModel`/`StackNode` statement `Operator`/`Math`) also affect the
node graphs the traversal walks. **w194** (audit-51) eliminated
assignment-as-expression in WGSL (statement emission, lighting-model stack
semantics; physical-all WGSL 169 KB → ~51 KB class); **w209** boxed `NodeKind`
(Phase C); **w227-varid** fixed audit-56 P1 (unnamed `VarNode` identity via
`std.sync.next_unique_id()` token, `var_ids` keyed by token, structural hash
removed). **w237-wgsluv** fixed the WGSL matcap context path (below). Audits 46–61
landed (reports in [audits/](audits/); AUDIT-58 = PASS, 5 P2 fixed by w243/w247;
AUDIT-59 fixed by w248-a59fix; AUDIT-60 = PASS on w231/w236/w237 with 2 P1 + 6 P2,
P1s fixed by w246-a60fix (`1cef156`); AUDIT-61 = PASS core, findings resolved by
w256-testwgslctx / w258-pmremfix / w259-vclipfix, remaining minor P2-3/4/5 notes).

### w231/w236/w237 — matcap `get_uv_node` context in GLSL and WGSL

- **GLSL (w231-matcapuv)**: `NodeContext.get_uv_node` + `with_get_uv`
  (`src/nodes/ContextNode.blood`); `MeshMatcapNodeMaterial.setup_variants` wraps
  `materialReference('matcap','texture')` in a `ContextNode(context(get_uv_node =
  matcapUV(...)))` matching three.js `MeshMatcapNodeMaterial.js:62`; `TextureNode`
  uv fallback order is **explicit `uvNode` > `builder.context.get_uv_node` >
  `uv(channel)`** (`TextureNode.blood:203-210`).
- **WGSL (w237-wgsluv, `WGSLNodeGraph.blood`)**: `graphBuildTexture` consults
  `nodeBuilder.context.get_uv_node` when the texture node has no explicit `uvNode`;
  the `graphCountUsageChildren` and `graphKeyAppend` `.Context` arms include
  `get_uv_node` (usage count + structural key); the texture cache gate is
  context-sensitive — a `Texture { uvNode: None }` with a set
  `context.get_uv_node` is never bound/cached across contexts (`:1205-1208`); the
  top-level `buildWGSLNodeGraphWithContext` / `buildWGSLComputeGraphWithContext`
  thread the context id and count `get_uv_node` usage (`:2905-2922, 2996-3009`).
  The WGSL probe emits `textureSample(matcap, ..., matcapUV formula)` (was `uv`).
  WGSL checksums unchanged (basic 2302142040, standard 2190910860, physical
  1461277740, physical-all 730560930, cached frame 1020); `WGSLNodeBuilder` 29/29.
- **Tests (w236/w241)**: `src/materials/nodes` 77/77 at w236 (78 blocks now),
  `TextureNode_tests` **9/9**, `src/renderers/webgpu/nodes` **86/86** at w236/w237
  (the earlier "76" was stale) and **92/92** at w241 (6 new independent WGSL
  matcap/context tests in `WGSLNodeGraph_tests`: exact matcapUV `textureSample` not
  `v_uv`, fallback gradient, context materialReference, `get_uv_node` usage/
  let-binding, distinct context keys/no cache collisions, no leak to explicit
  uvNode/outside/plain; mutation sanity breaks 5/6).
- **AUDIT-60 (report at `186e979`) — PASS on w231/w236/w237, 2 P1 + 6 P2 (WGSL);
  P1s fixed by w246-a60fix (`1cef156`)**: P1-1 the context-sensitive cache gate only
  covered the Texture node itself, so a cacheable Operator/Math/Convert ancestor of
  a context-sensitive Texture was reused across contexts (`context(expr, getUV)` over
  an expression containing a texture sampled the first context's UV) ->
  `graphBuildContextNode` bumps `no_cache_depth` when `get_uv_node` differs (both
  UVs emit); P1-2 the matcap fragment graph needed the vertex root to emit
  `v_positionViewDirection` / `v_normalViewGeometry` varyings (no production matcap
  frame vertex root) -> `VaryingNode` auto-flows to the vertex stage for plain-clip
  roots, so the matcap full graph assigns both; `NodeBuilder.assign_ids` assigns ids
  to context `get_uv_node`. Checksums unchanged; webgpu/nodes 86/86, nodes 553/553
  reported. P2s still open: `graphKeyAppend` `.Context` ignores context fields other
  than child + `get_uv_node`; no `getTransformedUV`/`flipY` for implicit-UV textures;
  `forceUVContext`; `UVUtils.replaceDefaultUV`.
- **Remaining gaps**: `UVUtils.replaceDefaultUV` legacy callback is not ported as a
  callback; three.js `forceUVContext` is **not ported** (only `TextureNode` /
  matcap consumes `context.get_uv_node`); gradientMap (`ToonLightingModel`)
  `.context({getUV, getTextureLevel})` is unmodelled (envMap cube path fixed by
  w243); `getTransformedUV`/`flipY` for implicit-UV textures (audit-60 P2).

### Current WGSL checksums / allocs / bytes (`bench_webgpu`, measured at `545372a`; unchanged through `18a47c9`)

Full history table: `bench/RESULTS.md` Round 27 addendum. Basic has been
`2302142040` and the cached frame `1020` at every step; standard / physical /
physical-all moved through Round 19 → w181/w184 → w194 → w209 → w227
(`2190910860 / 1461277740 / 730560930` current).

| benchmark | checksum | allocs/op | bytes/op | median ns/op |
|---|---:|---:|---:|---:|
| WGSLNodeGraph+buildCode basic textured | **2302142040** | 784 | 313 272 | 200 523 |
| WGSLNodeGraph+buildCode standard 2 lights + DFG_LUT | **2190910860** | 124 275 | 63 213 176 | 18 847 250 |
| WGSLNodeGraph+buildCode physical (anisotropy, 2 lights) | **1461277740** | 139 661 | 69 136 376 | 21 595 375 |
| WGSLNodeGraph+buildCode physical all (cc+sheen+irid+aniso, 2 lights) | **730560930** | 284 530 | 154 527 248 | 44 607 500 |
| WebGPUFrame render (draw token sequence, cached) | **1020** | 28.51 | 3 979 | 2 403 |

Before Phase C boxing (Round 16) the same graphs were: standard 1.41 M allocs /
3.69 GB, physical 1.67 M / 4.76 GB, physical-all OOM (>4 GB); Round 19 brought them
to 218 k / 202 MB, 242 k / 221 MB, 1.42 M / 1.2 GB; Round 25 (w194) 134 k / 117 MB,
150 k / 148 MB, 342 k / 302 MB; w209+w227 the values above. Descriptor assembly /
program creation rows are in the Round 27 addendum (`assembleRenderPipelineDescriptor`
2.00 allocs / 840 B / 105 ns; `createProgramFromBuildCode` 44.01 / 7 650 B / 10.2 µs).

What actually remains:

- **Real JS `wgpu_*` glue (host-side) / real GPU driver validation** — the
  browser-side implementation of the `WebGPUDeviceOps` hook table (the skeleton above
  is illustrative only; no `wgpu_*` import layer or wasm build exists yet). Default
  hooks are `.None`. The mock device defines the exact descriptor facts each hook must
  encode; nothing has been validated against a real GPU driver yet.
- **Live TSL node-graph traversal — implemented for the core + extended node sets; what remains**:
  `nodes/WGSLNodeGraph.blood` walks real `three.nodes.Node` graphs: assigns ids,
  counts structural usages (folded analyze pass), runs `three.nodes.node_setup`,
  emits WGSL and fills `WGSLStageInput` for `WGSLNodeBuilder.buildCode`. Supported
  kinds now include:
  - core expressions: `Const`, `Expression`, `Operator`, `Math` (WGSL method table +
    polyfills), `Split`, `Join`, `Convert`, `Uniform`, `Material` / `MaterialReference`,
    `Attribute`, `Varying`, `Var` (`var`/`let`/`const`), `Assign`, `Stack`, transparent
    wrappers (`SubBuild`/`Isolate`/`Deferred`/`Inspector`/`Sample`);
  - **textures end to end**: `TextureNode` sample / level / bias / compare / gather /
    gatherCompare / grad / load / offset / depth chains, texture property output,
    `TextureSizeNode` (`textureDimensions`), cube / 3D / array flags from the stored
    `Texture`; `WGSLNodeBuilder.getUniforms` records every binding in
    `bindingAllocations`, and `WebGPUFrame` builds texture-aware bind group layouts
    (buffer + sampler + texture entries), bind groups, GPU textures/views/samplers and
    uploads the `TextureNode`'s `Texture` bytes via `queue.writeTexture` (recorded in
    `WebGPUBackend.textureWrites`);
  - **flow control / functions**: `ConditionalNode` (`select`), `LoopNode` (nested
    WGSL `for` / `while` with body flow), `FunctionNode` / `FunctionCallNode` (parsed
    with `WGSLNodeFunction`, emitted once as a WGSL function declaration before the
    entry points, positional + named parameters), `CodeNode` raw WGSL snippets,
    `BypassNode`, `ContextNode` (merged `NodeContext`), `MRTNode` (via
    `OutputStructNode`);
  - **data nodes**: `StructTypeNode` / `StructNode` / `MemberNode` (WGSL `struct`
    definitions), `ArrayNode` / `ArrayElementNode` (`array< T, N >( ... )[ i ]`),
    `IndexNode` (vertex/compute builtins, fragment synthesized varying), `FlipNode` /
    `SetNode`, `BitcastNode` / `PackFloatNode` / `UnpackFloatNode` / `BitcountNode`,
    `PropertyNode` (module-scope var/varying + placeholder), `Object3DNode`
    (`modelWorldMatrix`, `objectPosition`, ... in the object group);
  - **buffer / storage nodes**: `BufferAttributeNode` (vertex `@location` inputs,
    instanced flag, fragment synthesized varying, layout facts recorded in
    `WGSLNodeGraph.buffer_attributes`), `UniformArrayNode` / `BufferNode` (padded
    uniform-buffer bindings returning `name.value`, values in `buffer_values`),
    `StorageBufferNode` (`var<storage, ...>` array or storage-struct binding),
    `StorageTextureNode` (`texture_storage_2d<format, access>` + `textureStore(...)`
    flow or `textureLoad(...)`), and `ParameterNode`;
  - **lighting / environment**: `ShadowNode` (`shadow_graph_build`: shadow coord,
    PCF/basic/VSM depth filters, frustum `select`, render-group shadow uniforms),
    `PMREMNode` (cube `textureSampleLevel` with `materialEnvRotation` / mip level),
    `EnvironmentNode` (`radiance += ...` / `irradiance += ...` from PMREM radiance +
    irradiance contexts), `LightsNode` (`.Lights` snapshot -> real
    `lights_graph_from_entries` running `PhysicalLightingModel` / `Phong` / `Toon` /
    `Basic` `start` / `direct` / `indirect` / `finish`; directional / ambient /
    hemisphere / point, optional shadow multiply), normal-map and bump-map setup
    graphs, and the physical option subgraphs (clearcoat, anisotropy, iridescence
    sensitivity, sheen BRDF);
  - **accessors / materials**: camera accessors (`Camera.blood`) lower to render-group
    uniforms; `buildTSLStandardMaterialGraph` builds a `MeshStandardMaterial` graph
    through the traversal (object group + frame group + Lambert sum over directional
    lights + `vNormal` varying) and is wired via `WebGPUSceneObject.use_tsl_graph`
    with `material == "MeshStandardMaterial"`; `buildTSLNodeMaterialGraph` builds a
    `MeshStandardNodeMaterial` / `MeshPhysicalNodeMaterial` through the real
    lighting-model family and `addWebGPUSceneObject` routes those two material names
    through it;
  - **caching / consts**: repeated cacheable subexpressions (depth-limited structural
    node key, per-stage usage counts, re-entrancy guard) are bound once to
    `let node<id>`; named uniforms key by name/group/value so cloned subgraphs
    deduplicate; deterministic read-only `VarNode`s emit module-scope `const name = ...;`;
  - **compute**: `buildWGSLComputeGraph` / `buildWGSLComputeGraphWithContext` traverse
    a compute root and emit `@compute` via `buildCode( isMaterial: false, ... )`.
  Remaining gaps in the traversal (still recorded in `WGSLNodeGraph.unsupported`):
  - **Flow / functions**: `OverrideContextNode` traverses its `flow_node` with the
    shader-stage context override, but the JS `Map` of target-node -> replacement
    callbacks is stored only as a plain `Vec<Node>` (no target keys); `SampleNode`
    closures and `LoopNode` JS-style body callbacks cannot be stored (a `body` node is
    emitted instead); `FunctionNode` / `CodeNode` includes resolve bare polyfill names
    through `WGSLNodeBuilder.include`, parse full `fn ...` includes with
    `WGSLNodeFunction`, and emit raw declarations once;
  - **Performance**: the full sheen + iridescence physical model now builds in
    ~0.35 s (Round 19 named preamble; was OOM >4 GB), and w194 removed
    assignment-as-expression re-expansion; remaining structural ideas are
    `Mat3`/`Mat4` boxing inside `NodeValue` (136 B) and update-type strings (120 B),
    plus a draw descriptor cache (Phase D);
  - **Correctness leftovers (audits 48/50/51)**: two iridescence models in one
    shader collide on fixed preamble variable names (audit-48 P2-5; prefix is not
    derived from model/node id); duplicate-id `Const` nodes emit zero
    (`graphBuildNodeImpl` is keyed by node id, audit-51 P2); `key_cache`
    fingerprint depth-1 can collide on duplicate ids (w188 poison mitigates);
  - **Clones (audit-56 P2)**: `MaterialReferenceNode` / `graphBuildFunctionCall`
    extra Material/`Node` clones after boxing (correctness unaffected);
  - **Context overrides (w231/w237, audit-58/60)**: matcapUV `get_uv_node` closed in
    GLSL and WGSL; `forceUVContext` not ported; gradientMap context unmodelled
    (envMap cube path fixed by w243); `UVUtils.replaceDefaultUV` legacy callback not
    ported; `getTransformedUV`/`flipY` for implicit-UV textures; AUDIT-60 P1s (cache
    gate ancestors, matcap vertex-root varyings) fixed by w246-a60fix;
  - **Material graph bridging**: `WebGPUFrame.buildMaterialGraph` (the descriptor
    path used when `use_tsl_graph == false` for `MeshBasicMaterial` /
    `MeshStandardMaterial`) is kept for the hand-built descriptor output asserted by
    `WebGPUFrame_tests`; the traversed path is used for `use_tsl_graph == true` and
    for the `MeshStandardNodeMaterial` / `MeshPhysicalNodeMaterial` names.
- **Async pipeline creation** — the `createRenderPipelineAsync` /
  `createComputePipelineAsync` hooks are called when `asyncMode == true`
  (`createRenderPipelineForObject(..., asyncMode)`), but they return a handle
  synchronously; there are no promises / `_compilationPromises` resolution. The
  frame builder uses the synchronous path.
- **Host-side resource caching per render object** — three.js creates programs,
  bind groups and pipelines lazily inside `Nodes`/`Bindings`/`Pipelines` update hooks;
  the Blood frame path builds them explicitly (`addWebGPUSceneObject`) and caches
  nothing across calls. Re-running the builder re-creates resources (the backend
  itself caches uniform buffers, bind groups by cache key + version, and the
  bind-group layout cache).
- **Audit-38 WGSL fixes** — `WGSLNodeBuilder.buildCode` now emits the module-scope
  polyfill includes and generated `tsl_coord_*` wrap functions (unfilterable textures
  no longer reference undefined `tsl_coord_...` declarations); `SetNode` places target
  components at their named positions (`'y'`, `'z'`, `'yz'`, ...); `graphBuildAssign`
  wires `assign_target_needs_split_assign` (temp var + per-component assignment for
  reordered WGSL swizzle targets like `v.zy = rhs`); variadic `OperatorNode.rest`
  operands fold as grouped factors (`pow4`); texture formats use
  `color_space_transfer(texture.colorSpace)` so sRGB textures bind as
  `*-srgb`; `WebGPUFrame` derives `mip_levels` from `texture.mipmaps` and uploads each
  cube face / array layer with `originZ`; the mock bind-group-entries record keeps a
  16-bit first buffer size.
- **Details that stay simpler than three.js** — array-camera render bundles and
  occlusion/timestamp resolve are present in hook form but untested against real
  device behaviour; external XR texture views, transient-attachment selection,
  `canvasTarget.domElement.getContext('webgpu')` (glue-side) and full texture-usage /
  MSAA decisions in `WebGPUTextureUtils` stay simplified. Backend records are plain
  maps keyed by id (no `WeakMap` `backend.get`), and the exact three.js descriptor
  fields are built only where the hook table accepts them. `Renderer.setWebGPUBackend`
  takes the pipeline explicitly because Blood cannot `std.mem.replace` a struct
  containing function-pointer fields out of `Renderer`.
- **AUDIT-38 WGSL / WebGPU gaps — fixed** (kept for the record; w120/w122/w143):
  - unfilterable texture paths emit the `tsl_coord_*` wrap function declarations
    (`wrapFunctions` are written into the shader; `buildCode` emits the generated
    helpers) — fixed in w120;
  - `SetNode` places target components at their named positions (`y`/`z`/`yz`/`xz`)
    — fixed in w120;
  - WebGPU texture format uses `color_space_transfer(texture.colorSpace)` so sRGB
    textures bind as `*-srgb` (same for storage textures) — fixed in w120;
  - texture upload derives `mip_levels` from `texture.mipmaps` and writes every cube
    face / array layer with `originZ` — fixed in w120;
  - cube render target `depthBuffer = false` in the equirect path remains a
    documented WebGL-side deviation (no visual effect; see
    [renderer-webgl.md](renderer-webgl.md)).
- **AUDIT-43 / 44 / 45 (WebGL quad-pass shader validity)** — not a WebGPU area, but
  listed here because the same generated-shader tests live in the WebGPU frame
  suites: **all fixed** — w148 (`b.vars` declarations, Stack-wrapped `OutputStruct`
  → MRT), w153 (Temporal 2-output MRT resolve, Denoise formats, MSAA resolve), w156
  (audit-44: `saturate`→`clamp`, `uv`→`vUv`, `b.vars` dedupe, loop header order, gnd
  order, Denoise tap ids, `tr_uniform` 1,289→20 uniforms; glslc 0 errors), w167
  (audit-45: `ConditionalNode` statement branches emitted as real statements, real
  Denoise accumulations, resolve 434→297 KB); details in
  [renderer-webgl.md](renderer-webgl.md). Audits 46–61 landed (see
  [audits/](audits/); AUDIT-58 P2s fixed by w243/w247, AUDIT-59 fixed by
  w248-a59fix, AUDIT-60 P1s fixed by w246-a60fix, AUDIT-61 = PASS core with
  findings resolved by w256/w258/w259).
- **Known failing test** — none in the WebGPU area: the last sweep-v3 failure
  (`WebGPURenderer API surface`, `WebGPUBackend_tests.blood`, `3 != 1` frame counter
  after one tick) was fixed by **w147 `webgpufix`**; `WebGPURenderer.blood` has
  `setAnimationLoop`/`getAnimationLoop`/`setAnimationLoopHost`/`dispose` delegating
  to the embedded common renderer, and the animation-loop test now expects frame 3.
  w151 re-applied the DFG_LUT / distinct-texture-name fixes. Sweep v4 (w173) was
  clean for this area; sweep v6 at `18a47c9` is clean for the whole suite (webgpu
  272/272, webgpu/nodes 99/99). w227-varid added 4 audit-56
  regression tests (`WGSLAssignRegression_tests` 7 blocks); webgpu 259/259,
  webgpu/nodes **86** (86/86 at w236/w237; the older "76" was stale), common
  183/183. w237-wgsluv kept all WGSL checksums unchanged.
- **PMREM / equirect background / background blur** — landed on the WebGL renderer
  pipeline (`src/extras/PMREMGenerator.blood`, `BackgroundBlurGenerator.blood`,
  `WebGLRendererPipeline.backgroundBlurEntries` / `backgroundCubeEntries`, w111/w115/
  w117). The WebGPU/common side keeps descriptors (`common/extras/*`,
  `CubeMaterial`) — TSL fragment graphs for the node-based generators are not
  reconstructed; BackgroundBlur edge cases (DataTexture/VideoTexture sources, PMREM
  backgrounds, rotation/blurriness cache interplay) are documented in
  [renderer-webgl.md](renderer-webgl.md).

## Renderer wiring (`WebGPURenderer`)

**Round 28 updates (Sweep v7 clean — webgpu 276/276, webgpu/nodes 103/103, common 188/188):**
- **Render bundles wired end-to-end**: `Renderer._renderBundle` now falls back to
  `WebGPUBackend.{beginBundle, finishBundle, addBundleByContextId}` when hooks are
  absent and `p.hasWebGPU == true`, and `RendererPipeline.{registerBundleRef,
  projectBundles}` lets `Renderer.render()` record a `GPURenderBundle` on Frame 1
  and replay it via `executeBundles` with zero re-recorded draws on cached frames
  (rebuilding on `bundleGroupVersion` bump).
- **Cached WebGPU frame fast path**: `RenderContexts` default-canvas fast cache,
  `RenderLists.take`/`put_move` swap, `Lighting` `pop()` + in-place `setLights`,
  `WebGPUBackend.{beginRenderView, finishRenderView, drawDrawable}` + zero-alloc
  single-canvas pass descriptor + `resetWebGPUSets` capacity reuse cut
  `WebGPUFrame render (cached)` **3.42 → 1.25 µs** (1.12 µs `--lto=thin`), allocs
  **27.7 → 5.78** (−79%), bytes **3 361 → 1 659 B** (−51%), checksum `1020` unchanged.
- **WGSL/Nodes (Phase C part 2 + AUDIT-61 P2-3/4/5)**: boxed `NodeValue.Mat3`/`Mat4`
  and `NodeData.output_node`, context-scoped `expr_cache` + per-context usage counting,
  iterative `graphCollectVaryingNodes` with depth cap 200, `.Property { varying: true }`
  vertex tracking, `get_texture_level_node`/`force_uv_context`/`ToonLightingModel`
  `gradientMap` support, and `NodeBuilder.optimize_tsl_cse` cut WGSL build times
  **2.0–2.7×** and bytes **25–39%** with all WGSL checksums unchanged.
- **Remaining blocker for real GPU-driven execution**: Blood-side APIs for indirect
  draws (`drawIndirect`/`drawIndexedIndirect`/`dispatchWorkgroupsIndirect`), render
  bundles, and merged dirty-range buffer updates (`updateAttribute`) are ported, but
  real GPU execution / GPU frustum culling / persistent mapped GPU buffers remain
  blocked on a native WebGPU C FFI (`wgpu-native` / Dawn) or browser JS `wgpu_*` host
  bridge (currently mock-device only).

`WebGPURenderer.new(parameters, ops)` picks `backendKind = "WebGPUBackend"`
(or `"WebGLBackend"` with `forceWebGL`), sets `fallbackEnabled = !forceWebGL`,
builds `StandardNodeLibrary.new()` and constructs `backendInstance` for the
WebGPU path. `init()` calls `WebGPUBackend.init(renderer_id)` and stamps the
backend id into the sub-utils. The common `Renderer` lifecycle (pipeline
caches, animation loop, output color space) lives in
`src/renderers/common/Renderer.blood`: `Renderer.init()` initializes the backend
and configures the pipeline, `Renderer.render()`/`renderScene()` delegate to
`pipelineRender()` (and `WebGLBackend.draw` is called when a WebGL backend is
attached, or `WebGPUBackend.beginRender` / `draw` / `finishRender` when
`RendererPipeline.attachWebGPUBackend` / `Renderer.setWebGPUBackend` installed a
WebGPU backend). With the recording mock device the full frame is exercised end
to end; a real device still needs the host JS `wgpu_*` glue implementing the
hook table.

## Testing without a GPU

Tests never need a device: pure tables are asserted directly, and
`WebGPUBackend_tests.blood` installs fake hook functions
(`fakeRequestAdapter`, `fakeRequestDevice`, `fakeDeviceHasFeature`, …) into
`WebGPUDeviceOps` to exercise `init`, feature caching, the op wrappers and
`dispose`.

`WebGPUMockDevice.blood` is the shared **recording mock device**: Blood has no
mutable globals, so the mock is stateless and encodes each call + descriptor
facts into the `u64` handle/token it returns:

- `mtok(op, a, b)` (8-bit op + two 28-bit args) for command/pass/queue tokens;
  `htok(op, payload)` (8-bit op + 56-bit payload) for resource handles.
- `MockWebGPUDevice.new()` returns `{ adapter: 55, device: 77, ops }` with every
  `WebGPUDeviceOps` slot installed.
- `mockdev_shaderModuleRecord(handle)` → `{ valid, flags, code_len, label_kind,
  label_len }` where `flags` records WGSL content facts (`MOCK_WGSL_NON_EMPTY`,
  `MOCK_WGSL_VERTEX`, `MOCK_WGSL_FRAGMENT`, `MOCK_WGSL_MAIN`, `MOCK_WGSL_STRUCT`,
  `MOCK_WGSL_GROUP`, `MOCK_WGSL_BINDING`, `MOCK_WGSL_VAR_UNIFORM`,
  `MOCK_WGSL_OUTPUT_STRUCT`, `MOCK_WGSL_LOCATION`, `MOCK_WGSL_RETURN_VARYINGS`,
  `MOCK_WGSL_SIGNATURE`).
- `mockdev_pipelineRecord(handle)` → targets, sample count, topology, cull mode,
  front face, depth/color format ids, depth/stencil/module/label/vertex-buffer
  flags.
- `mockdev_passRecord(handle)` → color count, color/depth view presence, depth/
  stencil enabled, clear/load/store flags, quantized clear RGBA + depth.
- `mockdev_bufferRecord`, `mockdev_bindGroupRecord`,
  `mockdev_bindGroupLayoutRecord`, `mockdev_vertexLayoutRecord`,
  `mockdev_textureRecord`, `mockdev_writeRecord` decode the remaining handles.
- Backend-owned logs: `WebGPUBackend.writes` (every `writeBuffer` hook token),
  `WebGPUBackend.submits` (every `queueSubmit` hook token) and
  `WebGPURenderContextData.trace` (command encoder → render pass → pipeline/bind
  group/buffer/draw → end → finish sequence).

Test files added in w109: `WebGPUMockDevice_tests.blood` (mock encoding /
decoding), `WebGPUFrame_tests.blood` (material graph → WGSL and the full
Box + MeshBasicMaterial + MeshStandardMaterial + 2-light frame through
`Renderer.render`, plus `Renderer.setWebGPUBackend`) and
`common/RendererPipeline_webgpu_tests.blood` (attach / drawable / fallback paths).

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test src/renderers/webgpu
blood test src/renderers/common
```
