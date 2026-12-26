#!/usr/bin/env bash
# render_vps.sh — VPS batch rendering helper for the three.js Blood port (Phase E).
#
# Renders the `bench_render_orbit` animation (300-mesh PBR scene, orbiting camera)
# frame by frame through the REAL EGL/llvmpipe backend and writes one binary PPM
# per frame: <out>/three_orbit_<iiii>.ppm. Work can be split across K machines
# by absolute frame index (frames are pure functions of their index, so shards
# produce byte-identical PPMs to a single sequential run).
#
# Quick start (Linux VPS or macOS with Mesa, run from anywhere):
#   tools/render_vps.sh --out frames --frames 120                 # all 120 frames
#   tools/render_vps.sh --out frames --frames 120 --encode        # + frames.mp4
#   tools/render_vps.sh --out shard1 --frames 120 --shard 0/4     # VPS 0 of 4
#   tools/render_vps.sh --out shard2 --frames 120 --shard 1/4     # VPS 1 of 4
#   tools/render_vps.sh --out frames --frames 120 --shadows 0 --width 320 --height 180
#   tools/render_vps.sh --bin ./build/render_orbit --out frames   # prebuilt binary, no build
#   tools/render_vps.sh --stub --frames 2                         # front-end smoke test, exit 0
#
# Paths: a relative --out / --bin (and relative OUT_DIR / BENCH_ORBIT_DIR /
# RENDER_ORBIT_BIN values) are resolved against the directory you run the script
# from, NOT the repo root; the printed ffmpeg command then shows the absolute
# output path.
#
# Environment equivalents (flags win):
#   FRAME_START (0) FRAME_END (120) FRAME_STEP (1)  absolute frame range [START, END) stride STEP
#   OUT_DIR / BENCH_ORBIT_DIR (./frames)            output directory for the PPM frames
#   BENCH_ORBIT_W (640) BENCH_ORBIT_H (360)         render size
#   BENCH_ORBIT_SHADOWS (1)                         1 = 512x512 PCF shadow pass, 0 = off
#   BENCH_ORBIT_PERIOD (120)                        frames per full camera orbit
#   LP_NUM_THREADS ($(nproc))                       llvmpipe worker threads (cap 8: 2-4 capture most of it)
#   MESA_SHADER_CACHE_DIR ($HOME/.cache/mesa_shader_cache)  keep ON: warm cache cuts frame1 10-15x
#   THREE_GL_BACKEND (egl)                          egl | stub | auto; `stub` (or auto/egl when
#                                                   libEGL is missing) runs the stub: no PPMs, exit 0
#   RENDER_ORBIT_BIN (build/render_orbit)           prebuilt binary path (used when present / --bin)
#   FPS (24)                                        frame rate for --encode
#   BLOOD_BIN / BLOOD (blood)                       Blood compiler used for the build
#
# See docs/VPS.md for the full Ubuntu runbook (apt packages, frame sharding across
# instances, ffmpeg encode, memory sizing, troubleshooting).
set -euo pipefail

CALLER_PWD=$PWD
ROOT=$(cd "$(dirname "$0")/.." && pwd)

die() { echo "render_vps: error: $*" >&2; exit 2; }
note() { echo "render_vps: $*"; }

# ---- defaults (env first, flags override) ----
START=${FRAME_START:-0}
END=${FRAME_END:-}
STEP=${FRAME_STEP:-1}
OUT=${OUT_DIR:-${BENCH_ORBIT_DIR:-frames}}
WIDTH=${BENCH_ORBIT_W:-640}
HEIGHT=${BENCH_ORBIT_H:-360}
SHADOWS=${BENCH_ORBIT_SHADOWS:-1}
PERIOD=${BENCH_ORBIT_PERIOD:-120}
STUB=0
ENCODE=0
FPS=${FPS:-24}
REBUILD=0
LTO=${RENDER_ORBIT_LTO:-off}
SHARD=""
BIN_ARG=""
BIN=${RENDER_ORBIT_BIN:-$ROOT/build/render_orbit}
THREADS=${LP_NUM_THREADS:-}
if [ -z "$THREADS" ]; then
  if command -v nproc >/dev/null 2>&1; then THREADS=$(nproc); else THREADS=$(sysctl -n hw.ncpu 2>/dev/null || echo 4); fi
fi
CACHE_DIR=${MESA_SHADER_CACHE_DIR:-$HOME/.cache/mesa_shader_cache}
BACKEND=${THREE_GL_BACKEND:-egl}

usage() {
  sed -n '2,39p' "$0" | sed 's/^# \{0,1\}//'
  cat <<'EOF'

Flags:
  --out DIR            output directory for three_orbit_<iiii>.ppm (default: frames, relative to cwd)
  --frames N           total frames of the animation (= END when --end is not given; default 120)
  --start N            first absolute frame index (FRAME_START, default 0)
  --end N              exclusive end frame index (FRAME_END)
  --step N             frame stride (FRAME_STEP, default 1)
  --shard I/K          convenience: frame index i with i % K == I  (sets start=I, step=K)
  --period N           frames per full orbit (BENCH_ORBIT_PERIOD, default 120)
  --width W            render width (default 640)
  --height H           render height (default 360)
  --shadows 0|1        shadow pass on/off (default 1)
  --threads N          LP_NUM_THREADS (default nproc; cap at 8)
  --bin PATH           use this prebuilt binary as-is: never builds; error if missing/not executable
  --rebuild            force a rebuild of the bench binary (ignored with --bin)
  --lto off|thin|full  LTO mode for blood build (RENDER_ORBIT_LTO, default: off)
  --stub               force the recording stub (front-end only, no PPMs, exit 0)
                       (THREE_GL_BACKEND=stub in the environment does the same)
  --encode             after rendering, encode the expected frames [start,end) to <out>.mp4 via ffmpeg
                       (staged from the expected frame list, so stale PPMs in <out> are never encoded)
  --ffmpeg             validate arguments, print the ffmpeg command that would be used and exit
                       (nothing is built, rendered or written)
  -h, --help           this help
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --out) OUT=${2:?--out needs a directory}; shift 2 ;;
    --frames) END=${2:?--frames needs a number}; shift 2 ;;
    --start) START=${2:?--start needs a number}; shift 2 ;;
    --end) END=${2:?--end needs a number}; shift 2 ;;
    --step) STEP=${2:?--step needs a number}; shift 2 ;;
    --shard) SHARD=${2:?--shard needs I/K}; shift 2 ;;
    --period) PERIOD=${2:?--period needs a number}; shift 2 ;;
    --width) WIDTH=${2:?--width needs a number}; shift 2 ;;
    --height) HEIGHT=${2:?--height needs a number}; shift 2 ;;
    --shadows) SHADOWS=${2:?--shadows needs 0|1}; shift 2 ;;
    --threads) THREADS=${2:?--threads needs a number}; shift 2 ;;
    --bin) BIN_ARG=${2:?--bin needs a path}; shift 2 ;;
    --rebuild) REBUILD=1; shift ;;
    --lto) LTO=${2:?--lto needs off|thin|full}; shift 2 ;;
    --stub) STUB=1; shift ;;
    --encode) ENCODE=1; shift ;;
    --ffmpeg) ENCODE=print; shift ;;
    -h|--help) usage; exit 0 ;;
    *) die "unknown argument '$1' (try --help)" ;;
  esac
done

# ---- sharding ----
if [ -n "$SHARD" ]; then
  case "$SHARD" in
    */*) I=${SHARD%%/*}; K=${SHARD##*/} ;;
    *) die "--shard expects I/K (e.g. 0/4)" ;;
  esac
  case "$I$K" in *[!0-9]*|"") die "--shard I/K must be non-negative integers" ;; esac
  [ "$K" -ge 1 ] || die "--shard K must be >= 1"
  [ "$I" -lt "$K" ] || die "--shard I must be < K"
  START=$I
  STEP=$K
fi
case "$START$STEP$WIDTH$HEIGHT$PERIOD$SHADOWS$FPS" in *[!0-9]*) die "numeric option expected a non-negative integer (check --start/--step/--width/--height/--period/--shadows/FPS)" ;; esac
[ -n "$END" ] || END=120
case "$END" in *[!0-9]*) die "--frames/--end must be a non-negative integer" ;; esac
[ "$STEP" -ge 1 ] || STEP=1
[ "$FPS" -ge 1 ] || die "FPS must be >= 1"
[ "$WIDTH" -ge 16 ] && [ "$HEIGHT" -ge 16 ] || die "render size must be at least 16x16"

# ---- resolve relative paths against the caller's cwd (not the repo root) ----
case "$OUT" in /*) ;; *) OUT="$CALLER_PWD/$OUT" ;; esac
if [ -n "$BIN_ARG" ]; then BIN=$BIN_ARG; fi
case "$BIN" in /*) ;; *) BIN="$CALLER_PWD/$BIN" ;; esac

FFMPEG_CMD="ffmpeg -y -framerate $FPS -pattern_type glob -i '$OUT/three_orbit_*.ppm' -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart '$OUT.mp4'"

# --ffmpeg: print the command and exit BEFORE any mkdir/build/render.
if [ "$ENCODE" = "print" ]; then
  echo "$FFMPEG_CMD"
  exit 0
fi

if [ "$START" -ge "$END" ]; then
  note "empty frame range [$START, $END): nothing to render (shard past the end?)"
  exit 0
fi

# THREE_GL_BACKEND=stub|stub in the environment means stub mode (same as --stub).
if [ "$BACKEND" = "stub" ]; then STUB=1; fi

# ---- platform + environment ----
cd "$ROOT"
OS=$(uname -s 2>/dev/null || echo unknown)

export THREE_GL_BACKEND="$BACKEND"
export GALLIUM_DRIVER=${GALLIUM_DRIVER:-llvmpipe}
export LP_NUM_THREADS="$THREADS"
export MESA_SHADER_CACHE_DIR="$CACHE_DIR"
if [ "$STUB" = 1 ]; then export THREE_GL_STUB=1; else unset THREE_GL_STUB 2>/dev/null || true; fi
# bench inputs
export BENCH_ORBIT_START="$START"
export BENCH_ORBIT_END="$END"
export BENCH_ORBIT_STEP="$STEP"
export BENCH_ORBIT_W="$WIDTH"
export BENCH_ORBIT_H="$HEIGHT"
export BENCH_ORBIT_SHADOWS="$SHADOWS"
export BENCH_ORBIT_PERIOD="$PERIOD"
export BENCH_ORBIT_DIR="$OUT"

CACHE_PARENT=$(dirname "$CACHE_DIR")
mkdir -p "$CACHE_PARENT" 2>/dev/null || true

# ---- binary: --bin uses the prebuilt binary as-is (never builds); otherwise build with blood if needed ----
SRC="$ROOT/bench/render_orbit_bench.blood"
if [ -n "$BIN_ARG" ]; then
  [ -x "$BIN" ] || die "--bin binary not found or not executable: $BIN (--bin never builds; drop --bin to let the script build it)"
else
  need_build=0
  if [ ! -x "$BIN" ]; then
    need_build=1
  elif [ "$REBUILD" = 1 ]; then
    need_build=1
  elif [ -f "$SRC" ] && [ "$SRC" -nt "$BIN" ]; then
    need_build=1
  fi
  BLOOD=${BLOOD:-blood}
  if [ "$need_build" = 1 ]; then
    if ! command -v "$BLOOD" >/dev/null 2>&1; then
      export PATH="$HOME/.blood/bin:$PATH"
    fi
    if ! command -v "$BLOOD" >/dev/null 2>&1; then
      die "no prebuilt binary at $BIN and the Blood compiler ('blood') is not on PATH. Either install Blood (see docs/VPS.md) or copy a prebuilt release binary to build/render_orbit and pass --bin."
    fi
    [ -f "$SRC" ] || die "bench source not found: $SRC (run this script from a checkout of the repo)"
    mkdir -p "$(dirname "$BIN")"
    case "$LTO" in
      off|thin|full) ;;
      *) die "--lto must be off, thin, or full (got '$LTO')" ;;
    esac
    if [ "$LTO" = "off" ]; then
      note "building $BIN (blood build --release bench_render_orbit.main) ..."
      t_build0=$(date +%s 2>/dev/null || echo 0)
      "$BLOOD" build --release bench_render_orbit.main -o "$BIN"
    else
      note "building $BIN (blood build --release --lto=$LTO bench_render_orbit.main) ..."
      t_build0=$(date +%s 2>/dev/null || echo 0)
      "$BLOOD" build --release --lto="$LTO" bench_render_orbit.main -o "$BIN"
    fi
    t_build1=$(date +%s 2>/dev/null || echo 0)
    note "build done in $((t_build1 - t_build0)) s"
  fi
fi
[ -x "$BIN" ] || die "binary not executable: $BIN"
# stub mode writes no frames, so don't create the output directory for it
if [ "$STUB" != 1 ]; then mkdir -p "$OUT" || die "cannot create output directory: $OUT"; fi

# ---- Mesa notes (platform detection; the backend dlopens libEGL itself) ----
if [ "$STUB" != 1 ]; then
  if [ "$OS" = "Linux" ]; then
    if command -v ldconfig >/dev/null 2>&1 && ! ldconfig -p 2>/dev/null | grep -q 'libEGL\.so\.1'; then
      note "warning: libEGL.so.1 not found in the dynamic linker cache; install libegl1 libgl1 libgl1-mesa-dri libgles2 (apt) or the run will fall back to the stub"
    fi
  elif [ "$OS" = "Darwin" ]; then
    if [ ! -e /opt/homebrew/lib/libEGL.dylib ] && [ ! -e /usr/local/lib/libEGL.dylib ]; then
      note "warning: no Homebrew Mesa libEGL.dylib found (/opt/homebrew/lib or /usr/local/lib); install mesa or the run will fall back to the stub"
    fi
  fi
fi

# ---- stale-frame cleanup: drop only the frames this run is about to write ----
# (other frames already in OUT - e.g. other shards gathered on one machine - are kept)
i=$START
while [ "$i" -lt "$END" ]; do
  rm -f "$(printf "%s/three_orbit_%04d.ppm" "$OUT" "$i")"
  i=$((i + STEP))
done

# ---- run ----
NFRAMES=$(( (END - START + STEP - 1) / STEP ))
note "render: bin=$BIN out=$OUT frames=[$START,$END) step=$STEP ($NFRAMES frames) size=${WIDTH}x${HEIGHT} shadows=$SHADOWS period=$PERIOD"
note "env: THREE_GL_BACKEND=$THREE_GL_BACKEND GALLIUM_DRIVER=$GALLIUM_DRIVER LP_NUM_THREADS=$LP_NUM_THREADS MESA_SHADER_CACHE_DIR=$MESA_SHADER_CACHE_DIR${THREE_GL_STUB:+ THREE_GL_STUB=$THREE_GL_STUB} os=$OS"

T0=$(date +%s 2>/dev/null || echo 0)
T0NS=""
if command -v perl >/dev/null 2>&1; then
  T0NS=$(perl -MTime::HiRes=time -e 'printf "%.0f", time()*1000')
fi

RC=0
"$BIN" || RC=$?
T1=$(date +%s 2>/dev/null || echo 0)
if [ -n "$T0NS" ] && command -v perl >/dev/null 2>&1; then
  T1NS=$(perl -MTime::HiRes=time -e 'printf "%.0f", time()*1000')
  note "wall: $((T1NS - T0NS)) ms total (process incl. setup + first-frame shader JIT + PPM writes)"
fi
[ "$RC" -eq 0 ] || die "render binary exited with status $RC"

if [ "$STUB" = 1 ]; then
  note "stub mode: front-end only, no PPM frames written; exiting 0"
  exit 0
fi

# ---- verify outputs ----
MISSING=0
i=$START
COUNT=0
while [ "$i" -lt "$END" ]; do
  f=$(printf "%s/three_orbit_%04d.ppm" "$OUT" "$i")
  if [ ! -s "$f" ]; then
    echo "render_vps: missing frame file: $f" >&2
    MISSING=$((MISSING + 1))
  else
    COUNT=$((COUNT + 1))
  fi
  i=$((i + STEP))
done
[ "$MISSING" -eq 0 ] || die "$MISSING frame file(s) missing in $OUT"
# PPM header is "P6\n<W> <H>\n255\n" = 9 + digits(W) + digits(H) bytes
ppm_digits() { local n=$1 d=1; while [ "$n" -ge 10 ]; do n=$((n / 10)); d=$((d + 1)); done; echo "$d"; }
BYTES=$((WIDTH * HEIGHT * 3))
HDR=$((9 + $(ppm_digits "$WIDTH") + $(ppm_digits "$HEIGHT")))
note "frames ok: $COUNT PPM files in $OUT (each $((BYTES + HDR)) bytes expected for ${WIDTH}x${HEIGHT}: ${HDR}-byte P6 header + $BYTES pixel bytes)"

# ---- optional ffmpeg encode ----
# Only the frames of this run ([START, END) stride STEP) are encoded: they are
# staged as symlinks into a temp dir so leftover three_orbit_*.ppm files in
# OUT can never leak into the video.
if [ "$ENCODE" = 1 ]; then
  if [ "$START" != 0 ] || [ "$STEP" != 1 ]; then
    note "warning: encoding a shard/partial range ($START..$END step $STEP); copy all shard PPMs into one directory first for a complete video"
  fi
  if ! command -v ffmpeg >/dev/null 2>&1; then
    note "ffmpeg not found; encode later with:"
    echo "  $FFMPEG_CMD"
    exit 0
  fi
  STAGE=$(mktemp -d "${TMPDIR:-/tmp}/render_vps_encode.XXXXXX")
  trap 'rm -rf "$STAGE"' EXIT
  i=$START
  while [ "$i" -lt "$END" ]; do
    name=$(printf "three_orbit_%04d.ppm" "$i")
    ln -s "$OUT/$name" "$STAGE/$name" 2>/dev/null || cp "$OUT/$name" "$STAGE/$name"
    i=$((i + STEP))
  done
  note "encoding $COUNT frame(s) from $OUT: $FFMPEG_CMD"
  ffmpeg -y -hide_banner -loglevel error -framerate "$FPS" -pattern_type glob -i "$STAGE/three_orbit_*.ppm" \
    -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart "$OUT.mp4"
  rm -rf "$STAGE"
  trap - EXIT
  note "encoded: $OUT.mp4"
fi
