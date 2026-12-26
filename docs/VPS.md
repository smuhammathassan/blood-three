# Headless VPS batch rendering (Phase E) — Ubuntu runbook

The port renders **without a GPU or a display** through the real EGL backend:
`WebGLRenderer.render()` into an offscreen `WebGLRenderTarget` on Mesa
**llvmpipe** (software rasterizer), read back with `readRenderTargetPixels`
and written to disk as binary PPM. `tools/render_vps.sh` drives the
`bench/render_orbit_bench.blood` animation (300-mesh PBR scene, orbiting
camera) frame by frame and can split the frame range across several VPS
instances. Nothing in this path needs X11, Wayland, EGL device nodes or a GPU.

Related reading: `docs/renderer-webgl.md` Phase B (backend selection, semantics,
limitations), `bench/RESULTS.md` Round 23 (full-frame characterization),
Round 24 (orbit batch bench + sharding measurements), Round 25, and Round 28
(after DrawDescriptor/orchestration optimizations: front-end 0.20–0.27 ms = **~5–6 %**
of a real 300-mesh frame, llvmpipe raster **~94–95 %**).

```
   render_vps.sh ──► blood build --release bench_render_orbit.main -o build/render_orbit (once)
        │
        └─► build/render_orbit  (env: THREE_GL_BACKEND=egl GALLIUM_DRIVER=llvmpipe
                                 LP_NUM_THREADS=$(nproc) MESA_SHADER_CACHE_DIR=...)
                │  gl_backend.c: dlopen libEGL.so.1 → EGL_PLATFORM_SURFACELESS_MESA
                │                → GLES 3.2 context on llvmpipe
                ├─ WebGLRenderer.render(scene, orbiting camera) ──► WebGLRenderTarget (RGBA8)
                ├─ readRenderTargetPixels(...)          (forces llvmpipe to finish the frame)
                └─ three_gl_write_ppm → <out>/three_orbit_<iiii>.ppm
```

## 1. Install (Contabo-class Ubuntu 22.04 / 24.04 VPS)

Sizing: any x86_64 VPS with **2+ vCPU, 1 GB RAM** renders; **4–8 vCPU, 4 GB**
is the sweet spot for this scene (see §5). Disk: ~100 MB repo + frames
(691 KB per 640x360 frame, 6.2 MB per 1080p frame).

### 1.1 Mesa / EGL runtime

```sh
sudo apt-get update
sudo apt-get install -y libegl1 libegl-mesa0 libgl1 libgl1-mesa-dri libgles2 ffmpeg
# verify the libraries the backend dlopens (libEGL.so.1 + libGLESv2.so.2 preferred, libGL.so.1 fallback):
ldconfig -p | grep -E 'libEGL\.so\.1|libGLESv2\.so\.2|libGL\.so\.1'
```

- `libegl1` + `libegl-mesa0`: glvnd `libEGL.so.1` and Mesa's EGL vendor
  (surfaceless platform + llvmpipe). `libgl1-mesa-dri` carries the llvmpipe
  Gallium driver, `libgles2` the `libGLESv2.so.2` entry library.
- No `xvfb`, no `libgl1-mesa-glx`, no kernel headers and no `build-essential`
  are needed to **run** the binary: `gl_backend.c` is compiled into the
  executable and resolves every EGL/GL entry point with `dlopen`/`dlsym` at
  runtime. (`build-essential` is only needed if you build the Blood toolchain
  itself on the VPS.)
- Check: `ldconfig -p | grep -i egl` must list `libEGL.so.1`; if
  `libegl-mesa0` is named differently on your release, `apt-cache search
  libegl-mesa` shows it.

### 1.2 Get the renderer onto the VPS

Two options — both end with an executable at `build/render_orbit` in the repo
root (or any path passed via `--bin`):

**A. Prebuilt binary (no compiler on the VPS).** On a Linux x86_64 machine
with the same repo checkout:

```sh
blood build --release bench_render_orbit.main -o build/render_orbit   # ~2.4 MB release binary
scp build/render_orbit vps:~/blood-three/build/render_orbit
```

Copy `tools/render_vps.sh` too (it is the only script needed). The script uses
`build/render_orbit` as-is when it is newer than `bench/render_orbit_bench.blood`.

**B. Build on the VPS with the Blood compiler.** Install the Blood toolchain so
that `blood` is on `PATH` (`~/.blood/bin/blood`; `render_vps.sh` adds
`$HOME/.blood/bin` to `PATH` itself). Then copy/checkout the repo and run the
script once with `--rebuild` (or just run it: a missing `build/render_orbit` is
built automatically with `blood build --release bench_render_orbit.main -o
build/render_orbit`; ~60 s on a busy shared 8-core box, release build). The
Blood compiler only needs a C linker (`build-essential` / `clang`) to link the
binary.

```sh
git clone <repo> ~/blood-three && cd ~/blood-three
tools/render_vps.sh --out frames --frames 120 --encode
```

### 1.3 The helper script (`tools/render_vps.sh`)

```sh
tools/render_vps.sh [--out DIR] [--frames N | --start S --end E --step K]
                    [--shard I/K] [--period N] [--width W] [--height H]
                    [--shadows 0|1] [--threads N] [--bin PATH] [--rebuild]
                    [--stub] [--encode | --ffmpeg] [-h]
```

It is self-contained (`bash`, `date`, `perl` optional), does `bash -n`-clean
syntax, detects macOS vs Linux, sets the env below, builds the binary if
needed, runs it, checks that every expected PPM exists and non-empty, and
optionally encodes with ffmpeg.

Behaviour notes:

- **Relative paths resolve against the caller's cwd**, not the repo root: a
  relative `--out DIR`, `--bin PATH` (or relative `OUT_DIR` / `BENCH_ORBIT_DIR` /
  `RENDER_ORBIT_BIN` values) are resolved against the directory you run the
  script from, so `cd /data && ~/blood-three/tools/render_vps.sh --out frames`
  writes `/data/frames`. The printed ffmpeg command shows the absolute path.
- **`--bin PATH` never builds.** If the file is missing or not executable the
  script fails immediately (`rc=2`, `--bin binary not found or not executable`)
  without invoking `blood`, even if `--rebuild` is also given or the bench
  source is newer. Without `--bin`, the default `build/render_orbit` is built
  when missing, stale vs `bench/render_orbit_bench.blood`, or `--rebuild`.
- **`--ffmpeg` validates and prints first.** After argument/shard/numeric
  validation it prints the ffmpeg command and exits 0 — nothing is built,
  rendered, or written (no output directory is created).
- **Stub mode** is `--stub` *or* `THREE_GL_BACKEND=stub` in the environment
  (the script then skips the Mesa warning, output verification and PPM
  creation, and exits 0 once the binary exits 0). If EGL is simply missing
  and you did not ask for the stub, the binary falls back to the stub, exits 0
  and writes no frames; the script then reports missing frame files (`rc=2`)
  — check the `backend:` line / install Mesa. (That implicit EGL→stub fallback
  ending in `rc=2` is a known residual, AUDIT-54 P3: only an explicit
  `--stub` / `THREE_GL_BACKEND=stub` is treated as stub by the script.)
- **Stale frames are cleaned before rendering.** Just before the run the
  script deletes `<out>/three_orbit_<iiii>.ppm` for exactly the frames this run
  will write (`[start, end)` stride `step`); other frames already in `<out>`
  (e.g. other shards gathered into one directory) are left alone. A failed
  write can therefore never be masked by an old file.
- **`--encode` encodes only this run's frames.** The expected frames are
  staged as symlinks in a temp directory and passed to ffmpeg, so leftover
  `three_orbit_*.ppm` files in `<out>` (older runs, other shards, 4-digit
  gaps) are never included in the video. The printed `--ffmpeg` command is the
  plain glob form for manual use (clean the directory first if it has
  leftovers). The `--encode` log line prints that plain glob command even
  though the executed ffmpeg uses the staged symlink directory (cosmetic,
  AUDIT-54 P3).
- **Exit codes.** The script exits 0 on success/stub, 2 on its own errors
  (bad arguments, missing binary, binary non-zero, missing frames) and passes
  the binary's failure through as `rc=2` with `render binary exited with
  status N`. The bench binaries themselves return 1 on fatal render errors
  (readback failure, empty frame range, PPM write failure) and 0 on success
  including stub mode. Residual (AUDIT-54 P3): in stub mode
  `render_orbit_bench` returns 0 even for an empty frame range (it still
  prints `error: empty frame range`; the real-EGL path returns 1).

| flag | env equivalent | default | meaning |
|---|---|---|---|
| `--out DIR` | `OUT_DIR` / `BENCH_ORBIT_DIR` | `frames` (relative to cwd) | PPM output directory (`three_orbit_<iiii>.ppm`) |
| `--frames N` | `FRAME_END` (or `BENCH_ORBIT_FRAMES`) | `120` | exclusive end frame (= total frames when `--start` is 0) |
| `--start S` | `FRAME_START` | `0` | first absolute frame index |
| `--end E` | `FRAME_END` | — | exclusive end frame index |
| `--step K` | `FRAME_STEP` | `1` | frame stride (absolute indices `S, S+K, … < E`) |
| `--shard I/K` | — | — | convenience: `start=I, step=K` (frame `i` with `i % K == I`) |
| `--period N` | `BENCH_ORBIT_PERIOD` | `120` | frames per full camera orbit (5 s at 24 fps) |
| `--width W` / `--height H` | `BENCH_ORBIT_W` / `BENCH_ORBIT_H` | `640` / `360` | render size |
| `--shadows 0\|1` | `BENCH_ORBIT_SHADOWS` | `1` | 512x512 PCF key-light shadow pass |
| `--threads N` | `LP_NUM_THREADS` | `$(nproc)` | llvmpipe worker threads (cap at 8; 2–4 capture most of it) |
| `--bin PATH` | `RENDER_ORBIT_BIN` | `build/render_orbit` | use this prebuilt binary as-is, never build; error (`rc=2`) if missing/not executable |
| `--rebuild` | `REBUILD=1` | off | force `blood build` even if the binary is current (ignored with `--bin`) |
| `--lto off\|thin\|full` | `RENDER_ORBIT_LTO` | `off` | LTO mode passed to `blood build --release` (`thin` gives ~3–9% on real EGL frames and ~7–30% on WGSL) |
| `--stub` | `THREE_GL_STUB=1` | off | front-end only smoke test (no rasterization, no PPMs, exit 0); `THREE_GL_BACKEND=stub` in the env has the same effect |
| `--encode` | `FPS` (24) | off | run ffmpeg after rendering → `<out>.mp4`; encodes only `[start, end)` stride `step` (stale PPMs in `<out>` excluded) |
| `--ffmpeg` | — | — | validate args, print the ffmpeg command and exit 0 — before any build/render/write |

### 1.4 Environment table

| env | value set by the script | notes |
|---|---|---|
| `THREE_GL_BACKEND` | `egl` | `egl` = try EGL, fall back to stub if it fails (reason in the `backend`/`stub backend unavailable` lines); `stub` = force stub — `render_vps.sh` treats env `THREE_GL_BACKEND=stub` exactly like `--stub` (no PPM check, exit 0); unset/`auto` = EGL when `libEGL` loads |
| `GALLIUM_DRIVER` | `llvmpipe` | the only software driver on a GPU-less VPS; `THREE_GL_DRIVER=llvmpipe` makes the backend export it itself |
| `LP_NUM_THREADS` | `$(nproc)` | llvmpipe raster worker threads. Round 23/24: 1→8 gives ~1.5–2.3x frame_total; Round 25 (after 23B): 1.8–2.2x (front-end is now only ~0.6–1.0 ms serial, the cap is llvmpipe per-frame setup); 2–4 already capture most of it. **Cap at 8**; don't run more render processes than vCPUs |
| `MESA_SHADER_CACHE_DIR` | `$HOME/.cache/mesa_shader_cache` | keep Mesa's disk shader cache **ON**. Warm cache: first frame 10–15x faster (Round 23: 588/951 ms cold → 40/88 ms warm; Round 24 orbit: 786 ms cold → 53–72 ms warm). Cache for this scene is 0.4–2.3 MB. Put it on a persistent path if `$HOME` is ephemeral between deploys |
| `MESA_SHADER_CACHE_DISABLE` | unset | set to `1` only to debug; every process then pays the full ~0.8 s llvmpipe GLSL→LLVM JIT |
| `BENCH_ORBIT_START/END/STEP/W/H/SHADOWS/PERIOD/DIR` | set from flags | read directly by `bench_render_orbit.main` when you run the binary by hand |

## 2. Run

```sh
# one machine, full 5-second orbit (120 frames, 640x360, shadows on) + mp4
tools/render_vps.sh --out frames --frames 120 --encode

# quick look (24 frames ≈ 0.3–0.7 s of rendering after setup)
tools/render_vps.sh --out frames --frames 24 --encode

# by hand with the bench entry (uses bench/package.blood)
bench/run.sh renderorbit                       # 24 frames, 640x360, shadows on, PPMs -> ${TMPDIR:-/tmp}/blood_bench_render_orbit
BENCH_ORBIT_DIR=frames BENCH_ORBIT_FRAMES=48 BENCH_ORBIT_SHADOWS=0 \
  blood run --release bench_render_orbit.main
```

`bench/run.sh renderorbit` never writes into the repo checkout: unless you set
`BENCH_ORBIT_DIR`, it removes old `three_orbit_*.ppm` files and renders into
`${TMPDIR:-/tmp}/blood_bench_render_orbit` (it prints the directory it used).
The orbit bench binary itself still defaults to `.` when run directly without
`BENCH_ORBIT_DIR`.

`bench/run.sh cpuframe` likewise never writes into the repo checkout: it
writes its four `three_cpuframe_<w>x<h>_sh<0|1>.ppm` files to
`$BENCH_CPUFRAME_DIR` when set, otherwise to
`${TMPDIR:-/tmp}/blood_bench_render_cpu_frame` (old
`three_cpuframe_*.ppm` files there are removed first and the directory is
printed). The bench binary itself also defaults to
`${TMPDIR:-/tmp}/blood_bench_render_cpu_frame` when run directly without
`BENCH_CPUFRAME_DIR`, creates that directory if missing (real EGL only; stub
mode writes no PPMs), and prints `ppm_dir: …`; `BENCH_CPUFRAME_DIR=.` restores
the old cwd behaviour.

The binary prints per frame `frame=<iiii> angle_rad=… ms=… render_ms=… readback_ms=… pixels_lit=… checksum=… ppm_written=1`,
then a `summary:` line (first/median/best/mean/total ms, pixels_lit min/max,
combined checksum, draw calls/triangles, PPM counts) and the script adds wall
time and a frame-file check.

### 2.1 ffmpeg encode

The script's `--encode` runs (and `--ffmpeg` prints):

```sh
ffmpeg -y -framerate 24 -pattern_type glob -i 'frames/three_orbit_*.ppm' \
  -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart frames.mp4
```

(`-pattern_type glob` sorts `three_orbit_0000.ppm … three_orbit_0119.ppm`
lexicographically = frame order; verified locally: 24 frames 640x360 → 140 KB
h264 yuv420p 24 fps mp4.) PPM is RGB24; `-pix_fmt yuv420p` makes it play
everywhere. Add `-vf "pad=ceil(iw/2)*2:ceil(ih/2)*2"` only if you render an odd
size. Delete the PPM directory after encoding if disk is tight.

`--encode` does not actually glob `<out>`: it symlinks only the frames of the
run (`[start, end)` stride `step`) into a temp directory and encodes that, so
stale or foreign `three_orbit_*.ppm` files in `<out>` are never included
(verified: garbage `three_orbit_0009.ppm` / `0010.ppm` left in `<out>` while
`--frames 2 --encode` produced a 2-frame mp4). `--ffmpeg` prints the plain
glob command above (for manual use on a directory that holds exactly the
frames you want) and exits before building, rendering, or creating `<out>`.

## 3. Frame sharding across K VPS instances

Frames are a **pure function of their absolute index** (camera angle =
`2π·i/PERIOD`; nothing depends on process state or frame order), so any
partition of `[0, N)` is safe and produces **byte-identical PPMs** to a single
sequential run (verified: `--shard 0/2` + `--shard 1/2` vs the full run → same
per-frame MD5s, e.g. frame 0000 `487f7507…`, 0011 `b1630399…`, 0023 `5ac96267…`).

Cyclic sharding (`--shard I/K` → frames `I, I+K, I+2K, … < N`) balances the
orbit load evenly; contiguous ranges (`--start/--end`, `--step 1`) also work
and make per-instance ffmpeg encoding possible.

```sh
# on VPS 0..3 (K=4), same binary/repo, each writes its own directory:
tools/render_vps.sh --out frames --frames 120 --shard 0/4
tools/render_vps.sh --out frames --frames 120 --shard 1/4
tools/render_vps.sh --out frames --frames 120 --shard 2/4
tools/render_vps.sh --out frames --frames 120 --shard 3/4
```

Collect and encode (on one machine, or after `rsync -a vpsI:frames/ all/`):

```sh
mkdir -p all && for i in 0 1 2 3; do rsync -a vps$i:frames/ all/; done
ls all/three_orbit_*.ppm | wc -l          # must equal 120
ffmpeg -y -framerate 24 -pattern_type glob -i 'all/three_orbit_*.ppm' \
  -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart orbit.mp4
```

Notes:
- Every shard pays the per-process startup (scene setup ~3 ms, first frame
  50–110 ms warm cache / ~0.8 s cold, Mesa JIT) and the first-frame cache fill;
  keep shards ≥ ~30 frames so startup stays < 5 % of the shard.
- `--encode` on a shard warns: it would encode only that shard's PPMs. For
  contiguous ranges you can encode per instance and `ffmpeg -f concat` the
  parts, or just gather PPMs first as above.
- Re-running a shard into the same `<out>` is safe: the script deletes only
  the frames it is about to write, so other shards' PPMs already in that
  directory are kept and a stale copy of a frame this run writes is removed
  before the render.
- The `combined_checksum` in each process's summary is a fold over the frames
  **that process emitted**, so it differs between shards by design; compare
  per-frame `checksum=` values or PPM MD5s instead.
- `PERIOD` must be identical on every instance (it is part of the camera
  angle); the script passes `--period` / `BENCH_ORBIT_PERIOD` through.
- A machine can also run two instances with `LP_NUM_THREADS=$(nproc)/2` each;
  llvmpipe worker threads are the bottleneck, so this scales roughly like
  fewer threads per process — prefer more VPS instances or frames, not
  oversubscription.

## 4. Expected performance

All numbers below were measured on the 8-core Apple Silicon dev box (8 GB,
macOS 26, Mesa 26.3.3 Homebrew, llvmpipe LLVM 23.1.8 128-bit, GLES 3.2), which
was **shared** during the runs (load average 4.4–7.0). Treat ±30 % as noise;
the deterministic outputs (checksums, PPM MD5s) are not affected. A Linux VPS
with fewer/slower cores is proportionally slower; the front-end is
single-threaded, so core count mainly buys llvmpipe workers (1.8–2.2x from 1→8
threads on this scene).

**Round 25 re-measure (after perf 23B, HEAD bbfdf13, load 5.5–6.5):** the
front-end got 2–5x faster and is now only ~11 % of a real frame — llvmpipe
rasterization is ~89 %. The tables below give the current (Round 25) numbers
first, with Round 23/24 for history. Full data: `bench/RESULTS.md` Round 25.

### 4.1 Static frame (Round 25; `bench_render_cpu_frame_bench.blood`, 300 meshes, 5 lights)

| config | calls / tris | frame1 warm | steady render() med | readback (raster flush) | **frame_total (R27 single run; R25 min)** | stub front-end (R25) | raster + driver |
|---|---|---:|---:|---:|---:|---:|---:|
| 256x256 shadows off | 284 / 12 656 | 35–46 ms | 2.32 ms | 1.65 ms | **3.90 ms** (4.97) | 0.55 ms | ~85–90 % |
| 256x256 shadows on | 360 / 15 948 | 48–52 ms | 5.63 ms | 1.97 ms | **6.01 ms** (7.21) | 0.80 ms | ~85–90 % |
| 640x360 shadows off | 300 / 13 392 | 2.6 ms | 2.28 ms | 2.70 ms | **5.01 ms** (6.27) | 0.66 ms | ~85–90 % |
| 640x360 shadows on | 376 / 16 684 | 5.0 ms | 4.82 ms | 2.89 ms | **7.23 ms** (9.37) | 1.01 ms | ~85–90 % |

`frame_total = render() + readRenderTargetPixels` (llvmpipe defers most
rasterization to the first readback). Front-end = same binary with
`THREE_GL_STUB=1`. RSS 238 MB max real EGL, 23.5 MB stub (Round 23: 197 MB).
LP_NUM_THREADS 1→8: 1.8–2.2x frame_total (T1/T4/T8 mins, 640x360 on:
17.56 / 10.18 / 8.39 ms).

**Round 27 correction (real maps):** Rounds 23–26 benches cloned a fresh
version-0 `DataTexture` with Blood's built-in `.clone()` (structural copy, keeps
`version == 0`), so `WebGLTextures.setTexture2D` never uploaded it and every
mapped pixel rendered black. The benches now use `Texture.duplicate()` (= three.js
`clone()`: `default() + to_copy`, bumps `version` 0 → 1). Corrected deterministic
outputs: checksums **`22809252` / `22633316` / `71072807` / `70669021`** (was
`21762754` / `21612629` / `68563815` / `68266204`), PPM MD5s `36f16980…` /
`537ed6ae…` / `4b1c0cd3…` / `8a4648f4…`; `pixels_lit`, calls/tris and PPM sizes
unchanged. Real 32x32 map sampling on llvmpipe costs no measurable time at this
scene (only 8/24 Standard + Physical pool materials mapped); the lower R27
frame_total vs R25 is load variance (single process), not a speedup. Full data:
`bench/RESULTS.md` Round 27. **Port note:** `Texture.clone()` itself cannot be
changed (Blood reserves the `clone` method name); use `Texture.duplicate()` (or
`needsUpdate()` after `.clone()`) whenever a cloned texture must be sampled.

### 4.2 Orbit batch (Round 25; `bench/render_orbit_bench.blood`, 24 frames)

| run | first frame | steady median | mean/frame | total (24 frames) | RSS (max) |
|---|---:|---:|---:|---:|---:|
| 640x360 shadows on, T8, warm cache (3 processes, R25) | 65–89 ms | 14.0–16.6 ms | 17.0–19.1 ms | **408–459 ms** | 136 MB |
| 640x360 shadows on, T8 (Round 24) | 67–180 ms | 15.4–17.0 ms | 18.7–24.5 ms | 450–588 ms | 142–147 MB |
| 640x360 shadows off, T8 (R25 / R24) | 43–53 / 38–48 ms | 7.7–9.0 / 4.9–7.8 ms | 9.5–11.2 / 6.3–9.9 ms | **227–269** / 151–239 ms | 103 / 104 MB |
| 320x180 shadows on, T8 (Round 24) | 57 ms | 10.1 ms | 12.1 ms | 291 ms | — |
| 640x360 shadows on, T1 / T4 / T8 (R25, 2 runs each) | 74–96 ms | 23.2 / 18.8 / 10.0 ms (mins) | 27.1 / 21.2 / 13.5 ms | **650 / 509 / 323 ms** (mins) | — |
| 640x360 shadows on, T1 / T2 / T4 / T8 (Round 24) | 63–66 ms | 25.5 / 17.8 / 13.4 / 11.3 ms | 28.9 / 19.8 / 15.5 / 12.8 ms | 693 / 476 / 372 / 307 ms | — |
| stub front-end (`THREE_GL_STUB=1`, 24 frames, R25) | 8–10 ms | **1.17–1.76 ms** | 1.69–2.18 ms | **41–52 ms** | 16 MB |
| stub front-end (Round 24) | 10.5 ms | 5.2 ms | 5.6 ms | 134 ms | 16 MB |
| cold shader cache (`MESA_SHADER_CACHE_DIR` fresh, R24) | 786 ms | 15.2 ms | 53.8 ms | 1 291 ms | — |
| second process, same fresh cache (R24) | 113 ms | 15.1 ms | 21.3 ms | 510 ms | — |
| cache disabled (`MESA_SHADER_CACHE_DISABLE=1`, R24) | 850 ms | 21.3 ms | 61.3 ms | 1 471 ms | — |

- First frame is the only one paying llvmpipe GLSL→LLVM JIT (~0.5–0.9 s cold;
  50–110 ms warm, dominated by link/upload/FBO setup). Everything after is
  ~10–17 ms per 640x360 frame with shadows, ~7–9 ms without.
- **Round 27 real-map correction:** the Round 24/25 PPM MD5s (`487f7507…` on,
  `fbba8993…` off) and combined checksums (`8064790270792416` / `2193485462182548`)
  were rendered with black maps (texture clone never uploaded). With
  `Texture.duplicate()` frame 0000 is now MD5 `8a4648f4ff34a57a9bfcd9323db39227`
  (checksum `70669021`) shadows on and `4b1c0cd3f524bee58fbc86bd6d55cf5c`
  (`71072807`) off, identical to the static `render_cpu_frame` 640x360 frames;
  frames 0001/0002 MD5s `2df88ae9…` / `5ed90c55…`, checksums `70772881` /
  `70838591`; 3-frame run `combined_checksum=1222108892020` (re-run the 24-frame
  orbit for a full new set). Per-frame timing is unchanged within load noise
  (steady 6.4–6.8 ms for frames 1–2 in the 3-frame run; cold first frame 250 ms).
  See `bench/RESULTS.md` Round 27.
- 320x180 is only ~20–25 % faster than 640x360 with shadows on → at this size
  the frame is **per-draw bound**, not fill bound (300 draw calls, 371 with the
  shadow pass, 16 488 triangles — `info.render` counters as reported at the
  last frame; shadows off: 295 / 13 196). Adding pixels is nearly free until
  fill starts to dominate (see §6 for 1080p).
- Memory: one render process peaks at **~136 MB RSS** shadows on (~103 MB
  shadows off, ~16 MB stub) including Mesa/LLVM/llvmpipe workers. llvmpipe JIT
  is per process.

### 4.3 Making it faster on CPU (Round 26; `bench/raster_bench.blood`, 300 meshes, 640x360, 8 threads)

llvmpipe raster is ~85–90 % of a real frame after Round 23B, so the remaining
levers are raster levers. `bench/run.sh raster` renders the same 300-mesh scene as
baseline / instanced / merged / material sweep / resolution sweep / shadow sweep;
full tables in `bench/RESULTS.md` Round 26. Baseline = 300 Mesh, mixed materials,
shadows off = **3.71 ms** frame_total (min over 7 processes; corrected — see note
below and `bench/RESULTS.md` Round 26 §2 correction note).

| lever | measured effect (frame_total min) | notes |
|---|---|---|
| **Shadows off** (or Basic receivers) | 5.94 → 3.71 ms (**1.6x**, baseline 512 map) | +2.04 ms is the PCF receive shader even with 0 casters (pre-correction figure); the 100-caster shadow-map pass is only ~1.1 ms; map 256→512 flat, 512→1024 +1.0 ms |
| **Simpler materials** (Standard/Physical → Basic) | off 4.19 → 2.24 ms (**1.87x**); on 7.32 → 2.74 ms (**2.67x**) | raster multipliers off: Basic 1.0x, Lambert 1.3x, Standard 1.7x, Physical 2.0x; with shadows: 1.0x / 2.1x / 2.9x / 2.7x; Basic 2.74 ms on vs Standard 7.32 ms = 2.7x |
| **Resolution** | 1280x720 → 640x360 **2.0x** (6.78 → 3.36); 640x360 → 256x256 1.19x | raster ≈ 1.7 ms + 4.7 ns per output pixel (shadows off); 1080p ≈ **12 ms off / ~15 ms on** (extrapolated) |
| **InstancedMesh** (1 draw per geometry×material bucket) | off 3.36 → 2.88 ms (**1.17x**); on 6.71 → 5.62 ms (**1.19x**) | 300 → 8 draws, front-end 0.55 → 0.08 ms (7.3x); use for repeated geometry+material |
| **Merged static geometry** (`mergeGeometries`) | raster 2.81 → 2.46 ms off, 5.96 → 5.24 ms on; **net loss today** (4.47 off / 7.09 on) | front-end 2.0 ms: the pipeline deep-copies each unique large geometry once per frame (`updateObjectGeometryById`) — needs a src fix (w213); prefer InstancedMesh until then |
| **`LP_NUM_THREADS` 1 → 8** | **2.35x** (9.15 → 3.89 off; 14.75 → 6.27 on) | 2 threads 1.6x, 4 threads 2.0x; use `$(nproc)`, cap 8–16 |
| **Fewer shadow casters** (100 → 34 → 0) | 6.71 → 5.83 → 5.46 ms (1.15x / 1.23x) | shadow-map pass is a small part of the shadow cost |
| **Warm shader cache** | frame 1 379–709 ms → 35–74 ms (**~10x** first frame) | steady frames unchanged; keep `MESA_SHADER_CACHE_DIR` persistent |

**Correction (post-Round 26):** the original material-sweep table had Basic and
Lambert at the same checksum (`45444492`) because the bench's `map` texture was
never uploaded (`dt.texture.clone()` without `needsUpdate()`; Blood's derived
`clone()` leaves `version == 0`, so `WebGLTextures.setTexture2D` skips the upload
and every mapped pixel rendered black). Fixed in `bench/raster_bench.blood`; the
material row and baseline above are the corrected 7-process measurements. The
material lever is now **larger** (Physical 1.9x off / 2.5x on vs Basic; Standard
2.7x on) and the shadow lever on the baseline is smaller (1.6x vs 2.0x); ranking
(shadows off / simpler materials first, then resolution, InstancedMesh) is
unchanged. **Round 27 (w226) re-ran all 20 raster configs with real maps**
(`Texture.duplicate()`, see `bench/RESULTS.md` Round 27 §3): baseline 640x360
off/on checksums `71072807` / `70669021`, material sweep `66441159` (Basic),
`54513426`/`54262855` (Lambert), `55199559`/`55007056` (Standard),
`54844135`/`54664068` (Physical); instanced/merged/resolution/shadow checksums
also updated (`55615197`/`54915696` instanced, `55615055`/`54915589` merged,
`22809252` 256x256, `284376423` 1280x720, `70663671`/`70666048` shadow maps
256/1024, `71072807` cast=0, `70943661` cast=34). Single-run times confirm the
ranking and the shadow/material levers (baseline 3.94 / 6.58 ms off/on; Basic
3.06 / 3.58 ms; shadows on adds ~2.6 ms on the baseline, Basic receivers remove
most of it); real map sampling adds no measurable llvmpipe cost at this scene.

Env knobs checked on Mesa 26.3.3 Homebrew (`strings libgallium-26.3.3.dylib`):
`LP_TILE_SIZE` **does not exist**; `GALLIUM_DRIVER=llvmpipe` (or
`THREE_GL_DRIVER=llvmpipe`) is the only working driver — `softpipe`/`swrast` fail
to create a screen (`eglInitialize failed 0x3001`) and fall back to stub;
`LP_NATIVE_VECTOR_WIDTH=256` works (reports 256 bits) but gives no steady gain
(4.41 / 6.58 ms vs 3.89 / 6.27) and pays a new cold JIT; desktop GL 3.3 cannot be
forced by env (backend tries GLES3 first), so GLES3 vs GL3.3 speed is unmeasured.
`MESA_SHADER_CACHE_DISABLE=1` makes every process pay 403 / 709 ms on frame 1.

**CPU VPS recipe:** `LP_NUM_THREADS=$(nproc)` (cap 8–16), warm persistent
`MESA_SHADER_CACHE_DIR`, `GALLIUM_DRIVER=llvmpipe`; render 640x360–720p unless
1080p is required; use InstancedMesh for repeated meshes, Basic/Lambert where PBR
is not needed, shadows only on the key light with few casters. The levers were
measured one at a time and act on different parts of the frame (front-end, fill,
shadow pass), so they compound on fill-bound frames.

## 5. Memory / sizing

| item | size |
|---|---|
| render process RSS, 640x360 shadows on | ~136 MB (Round 25; Round 24: 142–147 MB; Round 23 static bench 238 MB with the 256x256 + 640x360 sweep in one process, was 197 MB before 23B) |
| render process RSS, shadows off | ~103 MB |
| stub front-end process | ~16 MB |
| binary `build/render_orbit` | ~2.4 MB |
| Mesa shader cache (this scene) | 0.4–2.3 MB |
| PPM frame 640x360 | 691 215 B (15 B header + 691 200) |
| PPM frame 1280x720 | 2 764 816 B (16 B header + 2 764 800; 2.76 MB) |
| PPM frame 1920x1080 | 6 220 817 B (17 B header + 6 220 800; 6.22 MB) |
| 120 frames 640x360 / 720p / 1080p | 83 MB / 332 MB / 746 MB |
| h264 mp4, 24 frames 640x360 crf 18 | ~140 KB |

- PPM header is `P6\n<W> <H>\n255\n` = `9 + digits(W) + digits(H)` bytes, so the
  size is `header + W·H·3`: 320x180 = 172 815 B (15 B header), 640x360 =
  691 215 B (15), 1280x720 = 2 764 816 B (16), 1920x1080 = 6 220 817 B (17).
  All four verified by writing a frame and `stat`-ing the file; `render_vps.sh`
  computes the header length from the digits of W/H when it reports
  `frames ok: … each N bytes expected`.
- **1 GB VPS**: one render instance at 640x360–720p is comfortable; nothing
  else heavy on the box.
- **2 GB VPS**: one instance at 1080p, or two 640x360 instances with
  `LP_NUM_THREADS` halved — but vCPUs, not RAM, limit throughput.
- **4 GB VPS**: single instance with `LP_NUM_THREADS=$(nproc)` (cap 8) is the
  intended configuration; memory is never the limit, llvmpipe workers are
  (the serial front-end is only ~0.6–1.0 ms after 23B).
- Frame count is bounded only by disk: 120 frames at 1080p = 746 MB of PPM.
  Encode and delete, or shard output across instances.

## 6. Honest limits

- **llvmpipe fill-rate at 1080p.** The measured scene covers only 21–32 % of
  the frame (pixels_lit 46 628–54 550 of 230 400 at 640x360). **Round 26
  scaling:** raster ≈ 1.7 ms fixed + 4.7 ns per output pixel at 8 threads
  (256x256 / 640x360 / 1280x720 = 2.21 / 2.81 / 6.07 ms raster), so this scene
  at 1080p (2.07 M px, ~431 k lit) extrapolates to **~12 ms/frame shadows off
  and ~15 ms with the 512 shadow** on the 8-core dev box — not 9x the 640x360
  cost, because the fixed part does not scale. A **full-screen PBR** scene
  (100 % coverage, ~5x the fill term) is the ~100 ms/frame order of magnitude
  from the Round 23 estimate. A small VPS with fewer/slower cores scales roughly
  with `LP_NUM_THREADS` (1→8 = 2.35x here). Measure the real scene with
  `--width 1920 --height 1080` before promising frame rates.
- **No MSAA / antialiasing** on llvmpipe (render targets are single-sample);
  edges are aliased in the PPMs. No post-processing/TAA in this path.
- **One implicit GL context per process, single-threaded Blood side, serial GL
  submit.** Parallelism = multiple processes/VPS instances (frame sharding),
  not threads inside one renderer. Blood threads are not used.
- **llvmpipe defers rasterization to the first readback**: time frames as
  `render() + readRenderTargetPixels` (what the bench reports); `render()`
  alone under-reports by 2–10 ms.
- **Shader cache warmup**: first frame in a fresh process/cache costs ~0.5–0.9 s
  (GLSL→LLVM JIT). Warm cache 10–15x cheaper. First process after a deploy,
  Mesa upgrade or scene shader change pays it once per machine.
- **Output is binary PPM (P6) only** (`three_gl_write_ppm`); convert/encode
  with ffmpeg or ImageMagick. No PNG/JPEG writer, no audio, no video muxing in
  the port.
- **No GPU path**: this is CPU rendering. A GPU VPS with EGL/DRM would need a
  different backend; the EGL surfaceless + llvmpipe path is the supported
  headless configuration.
- **Determinism**: pixels depend only on frame index + render settings; PPM
  MD5s are identical across runs and `LP_NUM_THREADS=1/2/4/8` and identical
  between sequential and sharded runs. Don't rely on that across Mesa/LLVM
  versions (JIT codegen differences can change rounding).
- **Tested scope**: the runbook's Linux commands were exercised on macOS with
  Homebrew Mesa (same `dlopen` code path, `libEGL.dylib`/`libGLESv2.dylib`
  from `/opt/homebrew/lib`); the Linux VPS itself was not available in this
  round. If `libEGL.so.1`/`libGLESv2.so.2` differ on your distro, the backend
  reports the reason in its first output line.

## 7. Troubleshooting

**Check which backend you got.** The first lines of every run print
`backend: egl:gles3:<GL_RENDERER> | <GL_VERSION> | <GL_VENDOR>` (e.g.
`egl:gles3:llvmpipe (LLVM 23.1.8, 128 bits) | OpenGL ES 3.2 Mesa 26.3.3 | Mesa`)
or `backend: stub` followed by `stub backend unavailable: <reason>`. With the
stub there is no rasterization: the orbit bench prints `mode=stub(front-end
only)`, writes no PPMs and exits 0 by design.

| symptom | cause / fix |
|---|---|
| `backend: stub` + `stub backend unavailable: libEGL not found` | Mesa EGL not installed or not in the loader path: `apt-get install -y libegl1 libegl-mesa0`, then `ldconfig -p \| grep libEGL.so.1`. The backend `dlopen`s `libEGL.so.1`, `libEGL.so`, `libGLESv2.so.2`, `libGL.so.1` by name. |
| `backend: stub` + `stub backend unavailable: THREE_GL_STUB=1` | `THREE_GL_STUB=1` is exported in your shell/env (or `--stub`); `unset THREE_GL_STUB`. |
| `eglInitialize failed (...)` / `eglMakeCurrent failed` in the reason | Mesa found but the surfaceless/GLES context failed: make sure `libgl1-mesa-dri` (llvmpipe driver) and `libgles2` are installed, `GALLIUM_DRIVER=llvmpipe`, no `LIBGL_ALWAYS_SOFTWARE`/`EGL_PLATFORM` override is fighting it; try `THREE_GL_BACKEND=egl` explicitly to see the reason. |
| `eglInitialize` works but the frame is all background / `pixels_lit=0` | Not seen with the shipped bench; if you write your own bench, keep `r.pipeline` inside the renderer across `setSize`/`setRenderTarget`/`render` (Round 23 note), and call `readRenderTargetPixels` after `render`. |
| Frames are byte-identical to the previous shard's, or shards disagree | `BENCH_ORBIT_PERIOD` must be the same everywhere; `--start/--end/--step` are absolute indices, not local counts. Compare per-frame `checksum=` or PPM MD5s, not `combined_checksum`. |
| `error: N PPM frame(s) could not be written to dir '...'` | Output directory missing/unwritable (the bench creates it via `make_dir_all`, but a path under `/dev/null` or a read-only mount fails). Use `--out` under your home/data disk. |
| Every process takes ~0.8–1 s extra on frame 1 | Shader cache cold or disabled: check `MESA_SHADER_CACHE_DIR` is writable and persistent, `MESA_SHADER_CACHE_DISABLE` is unset. First process after deploy always pays it. To measure a cold cache on purpose: `MESA_SHADER_CACHE_DIR=$(mktemp -d)`. |
| `render_vps: error: no prebuilt binary ... and the Blood compiler ('blood') is not on PATH` | Either install Blood (`~/.blood/bin/blood`) or copy a prebuilt `build/render_orbit` from a Linux build machine and pass `--bin`. |
| `render_vps: error: --bin binary not found or not executable: ...` | `--bin` never builds; the path is resolved against your current directory. Check the path/`chmod +x`, or drop `--bin` to let the script build `build/render_orbit`. |
| `render_vps: error: render binary exited with status 1` | The bench reported a fatal error in its output above (`readRenderTargetPixels failed`, `empty frame range`, or `N PPM frame(s) could not be written`). Fix the cause (e.g. writable `--out`) and re-run. |
| `render_vps: error: N frame file(s) missing in ...` | The binary exited 0 but wrote no frames for the expected range — usually the backend fell back to the stub (see the `backend: stub` + reason lines) because Mesa is missing. Install Mesa or pass `--stub` to accept a stub-only run. |
| Script warns `libEGL.so.1 not found in the dynamic linker cache` | Same as the first row: install the apt packages before rendering. |
| Render is slower than expected | Check `LP_NUM_THREADS` (default `$(nproc)`; 2–4 threads capture most of the 1→8 gain on this scene), machine load (`uptime`), and whether another render process is competing for the same vCPUs. Use `--shadows 0` (~2x faster) or a smaller size for drafts; keep shadows for the final pass. |
| `blood build` is slow | It is a release build (~60 s on a shared box); build once and reuse `build/render_orbit` (the script does this automatically when the binary is newer than the bench source; `--bin` skips the check). |

Quick smoke test without touching the GPU-less path (exits 0, no PPMs):

```sh
tools/render_vps.sh --stub --frames 2 --out /tmp/orbit_stub && echo "stub ok"
THREE_GL_STUB=1 bench/run.sh renderorbit
```
