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
3. **Not ported (documented)** — the stateful pass/binding/pipeline/texture
   managers that read `backend.get(obj)` records and the in-flight
   `three.renderers.common` types (`RenderContext`, `RenderObject`, `BindGroup`,
   `Pipeline`, `Info`, `Renderer`, `Backend`, …). Their behaviour is specified
   below so the glue (or a follow-up pass once `common` settles) can implement
   them without re-reading three.js.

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
| `utils/WebGPUTextureUtils.js` | `utils/WebGPUTextureUtils.blood` | format tables ported (`getFormat`, `getBytesPerTexel`, `getBlockData`, `getTypedArrayType`, address/filter/compare/dimension/flip maps); device-facing methods documented below |
| `utils/WebGPUAttributeUtils.js` | `utils/WebGPUAttributeUtils.blood` | vertex-format tables + `getVertexFormat` ported; buffer creation/update documented below |
| `utils/WebGPUBindingUtils.js` | `utils/WebGPUBindingUtils.blood` | layout-entry decision helpers ported (`bufferBindingType`, `storageTextureAccess`, `storageTextureViewDimension`, `textureSampleType`, `textureViewDimension`, `samplerBindingType`); bind group creation documented below |
| `utils/WebGPUPipelineUtils.js` | `utils/WebGPUPipelineUtils.blood` | blend/stencil/depth/primitive mapping ported (`getBlendFactor`, `getBlendOperation`, `getBlendComponent`, `getBlending`, `getStencilCompare`, `getStencilOperation`, `getColorWriteMask`, `getDepthCompare`, `getPrimitiveState`, `getSampleCount`); pipeline creation documented below |
| `utils/WebGPUTexturePassUtils.js` | `utils/WebGPUTexturePassUtils.blood` | `MIPMAP_SHADER_SOURCE` WGSL + `FACE_MAT` ported; pass creation/flip/mipmaps documented below |
| `utils/WebGPUTimestampQueryPool.js` | `utils/WebGPUTimestampQueryPool.blood` | `getDuration` + index bookkeeping ported; GPU query resolve documented below |
| `nodes/WGSLNodeFunction.js` | `nodes/WGSLNodeFunction.blood` | ported (hand-written parser replacing the two regexps; `wgsl_type_lib`, `parse_wgsl`, `try_new`, `getCode`) |
| `nodes/WGSLNodeParser.js` | `nodes/WGSLNodeParser.blood` | ported (`parseFunction` -> `WGSLNodeFunction`) |
| `nodes/WGSLNodeBuilder.js` | `nodes/WGSLNodeBuilder.blood` | all tables + pure template helpers ported (17 `wgslPolyfill` sources, `wgslMethods`, `wgslTypeLib`, reserved keywords, diagnostics, struct/vertex/fragment/compute code templates); stateful builder stubbed |
| `nodes/BasicNodeLibrary.js` | `nodes/BasicNodeLibrary.blood` | data tables ported (8 light-node registrations, 6 tone mappings) |
| `nodes/StandardNodeLibrary.js` | `nodes/StandardNodeLibrary.blood` | data tables ported (13 material registrations, 6 tone mappings) |
| `descriptors/*.js` (23 files) | `descriptors/*.blood` | all ported (`new`, `default`, `reset`, three.js defaults) |
| `WebGPURenderer.js` | `WebGPURenderer.blood` | ported (full parameters surface, `selectBackend`, webgl-fallback switch on init failure, `StandardNodeLibrary`, `init`) |
| `WebGPUBackend.js` | `WebGPUBackend.blood` | backend + `WebGPUDeviceOps` hook table + render/compute lifecycle, clear, copies, texture/render-target records (see below) |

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
| `createComputePipeline(device, descriptor) -> u64` | `device.createComputePipeline(GPUComputePipelineDescriptor)` |
| `createQuerySet(device, label, type, count) -> u64` | `device.createQuerySet({ label, type, count })` |
| `createCommandEncoder(device, label) -> u64` | `device.createCommandEncoder({ label })` |
| `finishEncoder(encoder) -> u64` | `encoder.finish()` -> `GPUCommandBuffer` |
| `queueSubmit(device, commandBuffer)` | `device.queue.submit([commandBuffer])` |
| `writeBuffer(device, buffer, bufferOffset, data: Vec<u8>)` | `device.queue.writeBuffer(buffer, bufferOffset, bytes)` |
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

## Not ported — behaviour the glue / follow-up pass must implement

These three.js methods depend on `backend.get(obj)` data records and the
in-flight `common` types. The pure decisions they contain are already ported
(see file map), so only the record plumbing and GPU calls remain.

### Render pass (`WebGPUBackend.beginRender` / `finishRender` / `draw`)

- `beginRender(renderContext)`: reads `backend.get(renderContext)`, builds the
  render pass descriptor via `utils.getCurrentColorFormat(s)` and
  `utils.getCurrentDepthStencilFormat`, resolves MSAA / depth-stencil views
  (`textureUtils.getColorBuffer`, `getDepthBuffer`, external XR textures),
  applies `clearValue`s from `renderContext.clearColorValue` (linear→output
  color space), creates the `GPURenderPassEncoder`
  (`commandEncoder.beginRenderPass(descriptor)`), sets viewport/scissor
  (`updateViewport`/`updateScissor`), binds pipeline + bind groups per render
  object and calls `passEncoder.draw/drawIndexed/drawIndirect/...`. Render
  bundles are used for array-camera layers. Timestamp writes come from
  `WebGPUTimestampQueryPool` when `trackTimestamp` is on.
- `draw(renderObject, info)`: obtains the pipeline via `pipelineUtils`, the bind
  groups via `bindingUtils`, vertex buffers via `attributeUtils.getVertexBufferLayout`,
  index format via `utils.getStripIndexFormat`, and issues the draw call; updates
  `info.update(...)` counters.
- `finishRender(renderContext)`: `passEncoder.end()`, resolves occlusion queries
  (`resolveOccludedAsync`), submits the command buffer through `submit(device, command)`.

### Compute (`beginCompute` / `compute` / `finishCompute`)

`compute(computeGroup, computeNode, bindings, pipeline, dispatchSize)`:
`beginComputePass`, `setPipeline`, `setBindGroup`, `dispatchWorkgroups` or
`dispatchWorkgroupsIndirect` with the indirect buffer from the compute node.

### Resource managers

- `WebGPUAttributeUtils`: `createAttribute(attribute, usage)` maps
  `AttributeType_VERTEX/INDEX/STORAGE/INDIRECT` to `GPUBufferUsage` flags, creates
  a buffer through `createBuffer`, uploads initial data with `writeBuffer`, and
  records `{ buffer, type, format, bytesPerElement, elementSize, vertexBuffer }`
  in `backend.get(attribute)`; `_getVertexFormat` is the ported
  `getVertexFormat`; `updateAttribute` re-uploads changed ranges
  (`updateRanges`, 4-byte-aligned writes = `writeBufferAligned` semantics:
  aligned body + zero-padded 4-byte tail); `getVertexBufferLayout` sorts
  attributes by shader location and emits `GPUVertexBufferLayout`
  (`arrayStride = BufferUtils.getStride`, `stepMode = 'instance'` for instanced
  buffers, `attributes: [{ shaderLocation, offset, format }]`);
  `getArrayBufferAsync` copies the buffer into a `MAP_READ` buffer and returns
  a typed array (`getTypedArrayType`).
- `WebGPUBindingUtils`: `_createLayoutEntries(bindGroup)` assigns
  `binding = index`, `visibility = binding.visibility`, then the ported helpers
  choose `buffer.type`, `storageTexture.{format,access,viewDimension}`,
  `texture.{sampleType,viewDimension,multisampled}`,
  `sampler.type`. `createBindingsLayout` caches by
  `hashString(JSON.stringify(entries))` with a refcount (`BindGroupLayout`);
  `createBindings` caches `GPUBindGroup`s per `cacheKey`/`version` and updates
  on version change; `updateBinding` rebuilds one entry's resource
  (buffer binding or texture view from `textureUtils`); `deleteBindGroupData`
  releases the layout refcount and destroys cached groups.
- `WebGPUPipelineUtils`: `createRenderPipeline(renderObject, promises)` builds
  `GPURenderPipelineDescriptor` from `_getPrimitiveState` (ported),
  `_getBlending` (ported, becomes `fragment.targets[0].blend`),
  `_getColorWriteMask`, `_getDepthCompare`, `_getStencilCompare` /
  `_getStencilOperation` (ported), `multisample.count =
  utils.getSampleCountRenderContext`, `vertex.buffers =
  attributeUtils.getVertexBufferLayout`, `fragment.targets[i].format =
  utils.getCurrentColorFormats[i]`, `layout = 'auto'`; shader modules are
  `createShaderModule` from `WGSLNodeBuilder` output. `createComputePipeline`
  mirrors it with `compute.entryPoint = 'main'` and `layout = 'auto'`.
- `WebGPUTextureUtils`: `createTexture(texture, options)` computes dimension
  (`getDimension`), format (`getFormat` with `info.transfer` from
  `ColorManagement.getTransfer(texture.colorSpace)` and
  `textureFormatsTier1 = hasFeature('texture-formats-tier1')`), samples
  (`WebGPUUtils.getTextureSampleData`), usage flags
  (`TEXTURE_BINDING | COPY_DST | COPY_SRC`, plus `STORAGE_BINDING`,
  `RENDER_ATTACHMENT` unless compressed or `rgb9e5ufloat`; transient
  attachments when supported), creates the texture (`createTexture` hook) and
  optional MSAA texture(s); `updateTexture` uploads via `writeTexture` /
  `copyExternalImageToTexture` (flipY via the pass utils);
  `_copyBufferToTexture` uses `bytesPerRow = width * getBytesPerTexel(format)`;
  `_copyCompressedBufferToTexture` uses `getBlockData`; `generateMipmaps` runs
  `WebGPUTexturePassUtils`; `getColorBuffer`/`getDepthBuffer` manage the
  canvas-target textures; `updateSampler` builds `GPUSamplerDescriptor` from
  `convertAddressMode` / `convertFilterMode` / `convertMipmapFilterMode`,
  `getCompareFunction`, and caches by
  `min-mag-wrapS-wrapT-wrapR-anisotropy-isDepth-compare` key with refcounts.
- `WebGPUTexturePassUtils`: creates the two samplers (`minFilter: 'linear'` /
  `'nearest'`), the flip / no-flip uniform buffers (`[1]` / empty),
  `createShaderModule({ label: 'mipmap', code: MIPMAP_SHADER_SOURCE })`, and
  caches transfer pipelines per `format + textureBindingViewDimension` (default
  `'2d-array'`); `flipY` and `generateMipmaps` render fullscreen triangles into
  texture views (mip chains, array layers, cube faces via `FACE_MAT`).
- `WebGPUTimestampQueryPool`: creates the `GPUQuerySet` (`type: 'timestamp'`,
  `count: maxQueries`), resolve buffer (`QUERY_RESOLVE | COPY_SRC`) and result
  buffer (`COPY_DST | MAP_READ`), each `maxQueries * 8` bytes;
  `allocateQueries` rotates query sets when `currentQueryIndex + 2 > maxQueries`
  (`needsNewQuerySet` / `advanceQueryIndex` ported); `_resolveQueries` encodes
  `resolveQuerySet` + `copyBufferToBuffer`, submits via `submit`, maps the
  result buffer and fills `timer.begin/finish`; `getDuration` is ported.

### Renderer wiring (`WebGPURenderer`)

`WebGPURenderer.new(parameters, ops)` picks `backendKind = "WebGPUBackend"`
(or `"WebGLBackend"` with `forceWebGL`), sets `fallbackEnabled = !forceWebGL`,
builds `StandardNodeLibrary.new()` and constructs `backendInstance` for the
WebGPU path. `init()` calls `WebGPUBackend.init(renderer_id)` and stamps the
backend id into the sub-utils. The common `Renderer` lifecycle (pipeline
caches, animation loop, output color space) lives in
`three.renderers.common.Renderer`, which is not part of this port.

## Testing without a GPU

Tests never need a device: pure tables are asserted directly, and
`WebGPUBackend_tests.blood` installs fake hook functions
(`fakeRequestAdapter`, `fakeRequestDevice`, `fakeDeviceHasFeature`, …) into
`WebGPUDeviceOps` to exercise `init`, feature caching, the op wrappers and
`dispose`.

The shared repo currently has in-flight files in other directories, so the
scratch verification uses a minimal package containing only `src/constants.blood`,
`src/math/`, `src/renderers/webgpu/`, the three `src/nodes` files this port
depends on (`NodeFunction`, `NodeFunctionInput`, `NodeParser`, `constants`),
and a `three.utils.reversedDepthFunc` stub:

```sh
export PATH="$HOME/.blood/bin:$PATH"
mini=/tmp/wgpu-mini; rm -rf "$mini"; mkdir -p "$mini/src/renderers/webgpu" "$mini/src/nodes"
cp package.blood "$mini/"; cp src/constants.blood "$mini/src/"
cp -R src/math "$mini/src/"; cp -R src/renderers/webgpu/. "$mini/src/renderers/webgpu/"
cp src/nodes/NodeFunction.blood src/nodes/NodeFunctionInput.blood src/nodes/NodeParser.blood src/nodes/constants.blood "$mini/src/nodes/"
cd "$mini" && blood test src/renderers/webgpu/WebGPUBackend_tests.blood
```

(Scratch-only tweaks: `NodeFunction.get_code` drops the in-flight `NodeBuilder`
param; `src/utils.blood` is replaced by a `reversedDepthFunc` stub.)
