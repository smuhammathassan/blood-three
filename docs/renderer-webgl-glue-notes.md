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

No `src/` file and no `package.blood` was edited.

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
   glue, canvas)` supplies another argument list. **The entry name/signature
   is a guess** — nothing in the repo exports a wasm entry yet.
6. Returns `{ glue, instance, exports, gl, canvas, ctxHandle, entry, entryResult }`.

## `web/build.sh`

Runs, from a temp copy of `package.blood` + `src/`:

```
blood build <tmp> --target wasm32-unknown-unknown --emit cdylib --release -o out.wasm
```

The temp copy exists because the repo's `package.blood` links the native C stub
(`common: Link { c_sources: ["src/renderers/gl/gl_stub.c"] }`), which cannot be
linked for wasm and is owned by the integrator. The script rewrites that `Link`
to `ld_flags: ["--allow-undefined", "--export-memory"]` and widens `symbols` to
`["gl_*", "three_*", "blood_*"]` so `@export("three_…")` entry functions are
admitted (the compiler rejects an `@export` whose symbol is not listed).

Requirements / known blockers, all reported by the script with a message:

- `blood` on `PATH` or in `$HOME/.blood/bin`.
- `wasm-ld` on `PATH` or `$BLOOD_WASM_LD` (**not installed on this machine** —
  `which wasm-ld` fails and `BLOOD_WASM_LD` is empty).
- At least one `@export` function in `src/` — `blood build . --emit cdylib`
  fails with `no @export functions found in package '.' for --cdylib/--staticlib`
  until a wasm entry is added by whoever owns it.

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
  performs the `package.blood` rewrite and reaches `blood build`, which then
  fails on other agents' in-flux files (e.g. `src/examples/jsm/lights/…`
  parse/unbound errors) — nothing from `web/`.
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
  - the exported **entry name and signature** (candidates + `options.entry`).
- **No browser run.** `demo.html` was syntax-checked only; the glue was not
  executed against a real `WebGL2RenderingContext` (real WebGL argument
  validation, e.g. `compressedTex*` offset rules, `texImage2D` with `null`,
  `getParameter` array types, is untested on a driver).
- **No integration test** with the Blood renderer: the renderer port and the
  wasm entry that would call `Gl.*` do not exist/are in flux yet, and
  `package.blood` (integrator-owned) still links the C stub rather than the wasm
  `ld_flags`.

## Next steps for the integrator

1. Add a wasm entry (`@export("three_webgl_demo")` or pass `?entry=`) that
   builds `GlContext { handle }`, calls the renderer, returns.
2. Install `wasm-ld` (LLVM lld) / set `BLOOD_WASM_LD`, run `web/build.sh`,
   serve `web/` over HTTP, open `demo.html`.
3. If linking shows a different struct-return or ctx convention, the only code
   to touch is `isSret`/`writeStruct`/`activeInfo` and `gl_getShaderPrecisionFormat`
   in `web/gl_glue.js`.
