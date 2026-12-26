# WebGL2 glue notes (`web/gl_glue.js`, `web/demo.html`, `web/build.sh`)

Host side of the `three.gl.Gl` extern service (`src/renderers/gl/Gl.blood`).
The contract is `docs/renderer-webgl.md`; this file records what the glue
does and exactly what was (and was not) verified.

## Files

| File | Purpose |
|---|---|
| `web/gl_glue.js` | ES module. `createGlue()` → import object with all 173 `gl_*` functions over a `WebGL2RenderingContext`; `loadBloodThree(wasmUrl, canvas, options)` fetches + instantiates the Blood wasm and calls its exported entry. |
| `web/demo.html` | Canvas + module script. Self-checks the glue / WebGL2, then tries to load `./three.wasm` (override with `?wasm=…&entry=…`) and shows a graceful message when it is not built. |
| `web/build.sh` | Builds the package for `wasm32-unknown-unknown` (`--emit cdylib`) into `web/three.wasm`. |

At glue-landing time no `src/` file and no `package.blood` was edited. Since then
`src/web/WebDemo.blood` (wasm entry, `@export("three_webgl_demo")`) and the
`package.blood` `ffi` block (`caps: [.Stdio]`, `gl_*` symbols, native C link) have
landed; see "Current status" below.

> **Native builds no longer use this JS glue (Phase B, `gl_backend.c`).** The
> `gl_*` symbols are now served natively by `src/renderers/gl/gl_backend.c` — a
> dlopen EGL-surfaceless + GLES3/GL3.3 (Mesa llvmpipe) backend that falls back to
> the recording stub `gl_stub.c` when EGL is absent (see
> [renderer-webgl.md](renderer-webgl.md) "Phase B — native headless GL backend" and
> [PORT_DEBT.md](PORT_DEBT.md) Phase B). `web/gl_glue.js` remains the browser/wasm
> implementation of the same 173-op contract; it is **not** used by the native
> benches or tests (real frames come from `gl_backend.c`, tests force the recording
> stub). The wasm path is still blocked on `wasm-ld` / wasm32 clang, so the JS glue
> is still unexercised against a linked wasm module.

## `createGlue()` surface

- `glue.imports` — import object for `WebAssembly.instantiate`. The wasm import
  module name is not fixed by the contract (`env` for `wasm32-unknown-unknown`),
  so it is a `Proxy` that answers **any** module name with the same 173-function
  table (`glue.funcs`).
- `glue.funcs` — the `gl_*` table (173 functions, exact names from `Gl.blood`).
- `glue.createContext(canvas, attributes?) -> u64 handle` (`0n` if WebGL2 is
  unavailable); `getContext(handle)`, `getCanvas(handle)`, `destroyContext(handle)`,
  `registerElement(el) -> u64 handle` (WeakMap-cached; used for `texImage2DSource`,
  `texSubImage2DSource`, `texElementSubImage2D`, and `gl_canvas`).
- `glue.attachMemory(wasmMemory)` — must be called with `instance.exports.memory`
  before any import runs. `loadBloodThree` does this.
- Memory helpers (exported on the glue and usable by tests/entries): `readStr`,
  `readBytes`, `readF32`, `readI32`, `readU32`, `writeStr`, `writeBytes`, `writeI32`.
- Handle tables: one `Map<number, object>` for WebGL objects + DOM elements and
  a `WeakMap` for elements; `0n` ⇔ `null`; handles are monotonically increasing
  `BigInt`s starting at 1. `delete*` ops drop the handle from the table.
- Typed-array views are created fresh on **every** call (never cached), so a
  `memory.grow` between calls is always picked up; `attachMemory` can be called
  again with the same `WebAssembly.Memory` after growth (its `.buffer` is read
  lazily).

## ABI as implemented

- `ctx: GlContext` → first wasm arg, `BigInt` (one `u64` by value). Unknown
  handle throws `gl_glue: unknown GlContext handle …`.
- `i32`/`u32`/`f64` → `number`; `i64` → `BigInt` (`Number()` only where WebGL
  wants a JS number: buffer sizes/offsets, draw offsets, `vertexAttrib*Pointer`
  offsets, compressed-tex `srcOffset/srcLength`). Returns `i64`/`u64` → `BigInt`.
- `u64` object handles → `BigInt` → `handles` lookup (`0n` → `null`).
- Slices are `(ptr, len)` with `len` = **element count**, `ptr` = byte offset:
  `[u8]`→`Uint8Array`, `[f32]`→`Float32Array`, `[i32]`→`Int32Array`,
  `[u32]`→`Uint32Array`. Input strings are decoded with `TextDecoder` (UTF-8,
  not NUL-terminated). Out `mut out: [u8]` buffers receive UTF-8 and the op
  returns `BigInt(bytes written)` (`0n` for `null`/empty/absent).
- Empty slices: `null` for `texImage2D/3D`, `texSubImage2D/3D` (allocates
  storage); an empty `Uint8Array(0)` for `bufferData`, `bufferSubData(Range)`,
  `compressedTex*` (WebGL rejects `null` there).
- Booleans (`colorMask`, `depthMask`, `vertexAttribPointer` normalized,
  `uniformMatrix*fv` transpose): `!== 0`.
- `getParameter`: `boolean → 1n/0n`, number → `BigInt(Math.trunc(v))`, anything
  else → `0n`. `getParameterInts`: array-like copied element-by-element into the
  `i32` out buffer (returns count); scalar written as one value.
  `getParameterString`: string → UTF-8 bytes (non-string → `0n`).
  `getProgramParameter` / `getShaderParameter`: `true/false → 1n/0n`.
- `getExtension` registers the extension object under a handle;
  `getExtensionEnum(ext, name)` reads `Number(extObj[name] ?? 0)`.
  `multiDraw*WEBGL`, `clipControlEXT`, `framebufferTexture2DMultisampleEXT`,
  `renderbufferStorageMultisampleEXT`, `getTranslatedShaderSource` call the
  extension object and are no-ops (or `0n`) when the method is missing.
- `texElementSubImage2D` forwards to `gl.texElementSubImage2D(...)` only if the
  context has it, else no-op.

### Struct returns (`PrecisionFormat`, `ActiveInfo`)

The doc left this as "return-area or packed BigInt". Wasm32 C ABI returns
structs larger than 8 bytes through a hidden leading **sret pointer** (the
callee writes into it and returns the pointer). The glue handles that, and the
multi-value-return alternative:

- If the first wasm argument is a `number` and the second is a `BigInt` (ctx),
  it is the sret form: `(retPtr, ctx, …)` → three `i32`s are written at
  `retPtr` (`PrecisionFormat`: `range_min, range_max, precision`;
  `ActiveInfo`: `size, kind, name_len`) and `retPtr` is returned.
- Otherwise (no hidden pointer) it returns a JS array `[a, b, c]`, which the
  WebAssembly JS API turns into the wasm multi-value return.

For `getActiveAttrib`/`getActiveUniform` the name is UTF-8-encoded and copied
into the out buffer (truncated to its capacity); `name_len` is the **full** byte
length of the name, even when truncated. A `null` info yields `{0, 0, 0}` and
leaves the name buffer untouched.

## `loadBloodThree(wasmUrl, canvas, options)`

1. `fetch(wasmUrl)` → `instantiateStreaming` with fallback to
   `instantiate(ArrayBuffer)` (wrong MIME type / `options.noStreaming`).
2. `glue.attachMemory(exports.memory)` — throws a clear error if the module
   does not export memory (build without `--export-memory`).
3. Calls `exports.__wasm_call_ctors()` if present.
4. `glue.createContext(canvas, options.contextAttributes)` → `ctxHandle`
   (throws if WebGL2 is unavailable).
5. Entry: `options.entry` if given, else the first of `three_webgl_demo`,
   `three_demo`, `three_main`, `blood_main`, `main` that is an exported
   function. Called as `entry(ctxHandle)` unless `options.entryArgs(ctxHandle,
   glue, canvas)` supplies another argument list. For `three_webgl_demo` the
   glue itself supplies default args `[ctxHandle, BigInt(canvas.width),
   BigInt(canvas.height)]` when no `entryArgs` is given (`gl_glue.js:717-723`).
   **The entry now exists:** `src/web/WebDemo.blood:85` exports
   `@export("three_webgl_demo")` with signature
   `(ctx_handle: u64, canvas_w: u64, canvas_h: u64)`; `web/demo.html:62-63`
   documents the same signature and can pass explicit `entryArgs`.
6. Returns `{ glue, instance, exports, gl, canvas, ctxHandle, entry, entryResult }`.

## `web/build.sh`

Runs, from a temp copy of `package.blood` + `src/`:

```
blood build <tmp> --target wasm32-unknown-unknown --emit cdylib --release -o out.wasm
```

The temp copy exists because the repo's `package.blood` links the native C backend
(`common: Link { c_sources: ["src/renderers/gl/gl_backend.c"] }`; it was
`gl_stub.c` before Phase B), which cannot be linked for wasm and is owned by the
integrator. The script rewrites that `Link`
to `ld_flags: ["--allow-undefined", "--export-memory"]` and widens `symbols` to
`["gl_*", "three_*", "blood_*"]` so `@export("three_…")` entry functions are
admitted (the compiler rejects an `@export` whose symbol is not listed).

Requirements / known blockers, all reported by the script with a message:

- `blood` on `PATH` or in `$HOME/.blood/bin`.
- `wasm-ld` on `PATH` or `$BLOOD_WASM_LD` (**not installed on this machine** —
  `which wasm-ld` fails and `BLOOD_WASM_LD` is empty).
- A wasm32-capable clang: the script checks `$BLOOD_CC` / `clang --print-targets`
  for `wasm32` and prints the Homebrew LLVM hint (`BLOOD_CC=… BLOOD_WASM_LD=…`)
  when the default `/usr/bin/clang` has no wasm32 backend.
- At least one `@export` function in `src/` — **now present**:
  `src/web/WebDemo.blood` exports `three_webgl_demo` (commit `197e994`), so the
  "no @export functions found" blocker is resolved; `web/build.sh` widens
  `symbols` to admit `three_*` before type-checking.

## What was verified

- `node --check web/gl_glue.js` → OK (Node v22).
- Symbol coverage: the 173 `= "gl_*"` names extracted from `Gl.blood` match
  `Object.keys(createGlue().funcs)` exactly (173/173, no missing, no extra, all
  functions).
- Mock runtime test (Node, temporary script, not committed): parsed all 173
  signatures from `Gl.blood`, built a fake `WebGL2RenderingContext` Proxy and a
  fake 64 KiB `WebAssembly.Memory`, and called **every** `gl_*` import once with
  correctly typed arguments (BigInt ctx/handles, `(ptr, len)` slices). All 173
  calls succeeded with the expected return types (`BigInt` for `i64`/`u64`,
  `number` for `i32`). Additionally asserted:
  - `createShader` → handle; `shaderSource` decodes UTF-8 from memory;
    `getShaderInfoLog` writes UTF-8 bytes and returns the byte count.
  - `getProgramParameter(true) → 1n`, `getShaderParameter(false) → 0n`.
  - `getShaderPrecisionFormat` and `getActiveUniform` in **sret form** write
    `[127,127,23]` and `[2,35676,13]` at the return pointer and return it;
    name written/truncated to the buffer, `name_len` = full length (13).
  - `uniformMatrix4fv` passes a 16-element `Float32Array` view and
    `transpose=false`; `uniform1ui` passes a plain JS number.
  - `bufferData` with an empty slice passes an empty `Uint8Array`;
    `texImage2D` with an empty slice passes `null`.
  - `getParameter` (bool/number/array/string), `getParameterInts` (4 values
    written), `getParameterString` (16 bytes), `getExtension` /
    `getExtensionEnum` / `multiDrawArraysWEBGL` / `clipControlEXT` /
    `getTranslatedShaderSource`.
  - Unknown ctx handle throws; swapping `memory.buffer` (simulated
    `memory.grow`) and re-attaching still decodes strings correctly (no stale
    views); `readStr/readBytes/readF32/readI32/readU32`; the imports `Proxy`
    resolves any module name to the same table.
- `sh -n web/build.sh` → OK; running it here stops at the `wasm-ld not found`
  guard (exit 1) as expected. With a dummy `wasm-ld` on `PATH` the script
  performs the `package.blood` rewrite and reaches `blood build` (at glue
  landing time this failed on other agents' in-flux files; the script now also
  checks `BLOOD_CC`/wasm32 target and prints LLVM hints — not re-verified since
  the tree settled).
- The module script inside `web/demo.html` was extracted and passed
  `node --check` (top-level `await`, valid ESM).
- `blood build . --target wasm32-unknown-unknown --emit cdylib` on a temp copy
  was exercised directly: without an `@export` it reports `no @export functions
  found …`; with a dummy `@export("three_webgl_demo")` it first complained
  `ffi.symbols does not admit C symbol three_webgl_demo` (hence the widened
  `symbols` in `build.sh`), then proceeded to type-checking.

## What could NOT be verified

- **No real wasm build, no wasm-ld.** `wasm-ld` is not installed on this
  machine (`BLOOD_WASM_LD` unset), so no `.wasm` was produced and the glue was
  never run against a real Blood-compiled wasm module. In particular these
  ABI assumptions are taken from the wasm32 C ABI / `blood guide ffi` and the
  doc, not observed from a linked binary:
  - that `ctx: GlContext` (single `u64` field, `move`) arrives as one `BigInt`;
  - that `PrecisionFormat`/`ActiveInfo` come back via a hidden sret pointer
    (the glue also accepts the multi-value array form);
  - the wasm **import module name** (handled generically with a `Proxy`);
  - the exported **entry signature** (the name `three_webgl_demo` and its
    `(ctx_handle, canvas_w, canvas_h)` params are now fixed in
    `src/web/WebDemo.blood:85`, but they have not been observed in a linked
    binary; `options.entry`/`options.entryArgs` still override).
- **No browser run.** `demo.html` was syntax-checked only; the glue was not
  executed against a real `WebGL2RenderingContext` (real WebGL argument
  validation, e.g. `compressedTex*` offset rules, `texImage2D` with `null`,
  `getParameter` array types, is untested on a driver).
- **No integration test** with the Blood renderer: the renderer port and the
  wasm entry (`src/web/WebDemo.blood`) now exist, but no wasm binary has been
  linked, and `package.blood` still links the native C stub for native builds
  (`web/build.sh` rewrites the `ffi` block to `ld_flags` in a temp copy for the
  wasm build).

## Current status (docs refresh round 8, HEAD `18a47c9`, 2026-12-26; full sweep v6 clean at `18a47c9` — 0 failed / 0 refused, all 23 EGL tests fresh pass)

- Done: the wasm entry exists (`src/web/WebDemo.blood`, `@export("three_webgl_demo")`),
  `package.blood` carries the `ffi` block + `caps: [.Stdio]`, and the 173/173
  glue coverage still holds (`web/gl_glue.js` is 730 lines).
- **Native backend is real now:** `package.blood` links `src/renderers/gl/gl_backend.c`
  (generated `gl_egl_*.c/.inc/.h`, `tools/gen_gl_egl_backend.py`) instead of
  `gl_stub.c`; EGL surfaceless + GLES3/GL3.3 on Mesa llvmpipe renders real frames,
  with the recording stub as the fallback when EGL is absent (`THREE_GL_STUB=1` /
  `THREE_GL_BACKEND=stub` force it; `gl_rec_reset` always forces it for tests).
  `GlEgl.blood` exposes the native helpers; `GlEgl_tests` 6/6 + `GlEglBackend_tests`
  17/17 run on real EGL (fresh pass in sweep v6 at `18a47c9`); real CPU frames
  measured in Rounds 23–27; VPS runner
  `tools/render_vps.sh` + [VPS.md](VPS.md). So the JS glue path is superseded for
  native builds — it is only the browser/wasm implementation.
- Still open: `wasm-ld` / wasm32 clang not installed; no real `.wasm` built or
  browser-tested; `web/build.sh` prints LLVM hints (`BLOOD_CC`, `BLOOD_WASM_LD`) and
  its old "other agents' in-flux files" build failure has not been re-verified;
  desktop GL 3.3 fallback path and an actual Linux VPS run are untested (macOS +
  Homebrew Mesa 26.3.3 verified only).

## Next steps for the integrator

1. ~~Add a wasm entry~~ — **done** (`src/web/WebDemo.blood`,
   `@export("three_webgl_demo")` taking `(ctx_handle, canvas_w, canvas_h)`).
2. Install `wasm-ld` (LLVM lld) / wasm32 clang and set `BLOOD_WASM_LD` /
   `BLOOD_CC`, run `web/build.sh`, serve `web/` over HTTP, open `demo.html`.
3. If linking shows a different struct-return or ctx convention, the only code
   to touch is `isSret`/`writeStruct`/`activeInfo` and `gl_getShaderPrecisionFormat`
   in `web/gl_glue.js`.
