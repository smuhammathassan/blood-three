#!/bin/sh
# Run the Blood benchmark suite in release mode.
#
#   bench/run.sh                 # all benchmarks
#   bench/run.sh math geometry   # selected ones (math | geometry | raycast | alloc | scene | animation | render | nodes | ... | cpuframe | renderorbit | raster)
#
# renderorbit writes its 24 PPM frames to $BENCH_ORBIT_DIR when set, otherwise to
# ${TMPDIR:-/tmp}/blood_bench_render_orbit (never into the repo checkout).
# raster (Round 26) renders the 300-mesh scene as baseline / instanced / merged / material
# sweep / resolution sweep / shadow sweep on the real EGL/llvmpipe backend; BENCH_RASTER_SET=base
# restricts it to the two baseline 640x360 configs (env tuning).
# cpuframe writes its four PPMs (three_cpuframe_<w>x<h>_sh<0|1>.ppm) to $BENCH_CPUFRAME_DIR
# when set, otherwise to ${TMPDIR:-/tmp}/blood_bench_render_cpu_frame (never into the repo checkout).
#
# The bench files live in the `three_bench` workspace package (bench/package.blood)
# and are run by entry symbol: `blood run --release <namespace>.main`.
# (`blood run FILE.blood` compiles a single-file script and cannot see the `three`
# package, so the entry-symbol form is the one that works.)
# Set BENCH_LTO=thin (or full) to build via `blood build --release --lto=...` into a
# temp binary before executing (useful for WGSL/WebGPU benches; `blood run` does not
# accept `--lto`).
set -eu
export PATH="$HOME/.blood/bin:$PATH"
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
run_entry() {
  _entry=$1
  if [ -n "${BENCH_LTO:-}" ] && [ "${BENCH_LTO}" != "off" ]; then
    _tmpbin=$(mktemp "${TMPDIR:-/tmp}/blood_bench_lto.XXXXXX")
    blood build --release --lto="$BENCH_LTO" "$_entry" -o "$_tmpbin"
    _rc=0
    "$_tmpbin" || _rc=$?
    rm -f "$_tmpbin"
    return "$_rc"
  else
    blood run --release "$_entry"
  fi
}
targets=${*:-math geometry geomutils raycast alloc scene animation render nodes webgpu loaders exporters rendercpu fullframe cpuframe renderorbit raster}
for t in $targets; do
  case "$t" in
    math) entry=bench_math.main ;;
    geometry) entry=bench_geometry.main ;;
    raycast) entry=bench_raycast.main ;;
    alloc) entry=bench_alloc.main ;;
    scene) entry=bench_scene.main ;;
    animation) entry=bench_animation.main ;;
    render) entry=bench_render.main ;;
    nodes) entry=bench_nodes.main ;;
    webgpu) entry=bench_webgpu.main ;;
    loaders) entry=bench_loaders.main ;;
    geomutils) entry=bench_geometry_utils.main ;;
    exporters) entry=bench_exporters.main ;;
    rendercpu) entry=bench_render_cpu.main ;;
    fullframe) entry=bench_fullframe.main ;;
    cpuframe) entry=bench_render_cpu_frame.main ;;
    renderorbit) entry=bench_render_orbit.main ;;
    raster) entry=bench_raster.main ;;
    *) entry="$t" ;;
  esac
  echo "--- $t ($entry) ---"
  if [ "$t" = renderorbit ]; then
    if [ -z "${BENCH_ORBIT_DIR:-}" ]; then
      BENCH_ORBIT_DIR=${TMPDIR:-/tmp}/blood_bench_render_orbit
      rm -f "$BENCH_ORBIT_DIR"/three_orbit_*.ppm
      echo "    (PPM frames -> $BENCH_ORBIT_DIR; override with BENCH_ORBIT_DIR=DIR)"
    fi
    mkdir -p "$BENCH_ORBIT_DIR"
    BENCH_ORBIT_DIR="$BENCH_ORBIT_DIR" run_entry "$entry"
  elif [ "$t" = cpuframe ]; then
    if [ -z "${BENCH_CPUFRAME_DIR:-}" ]; then
      BENCH_CPUFRAME_DIR=${TMPDIR:-/tmp}/blood_bench_render_cpu_frame
      rm -f "$BENCH_CPUFRAME_DIR"/three_cpuframe_*.ppm
      echo "    (PPM frames -> $BENCH_CPUFRAME_DIR; override with BENCH_CPUFRAME_DIR=DIR)"
    fi
    mkdir -p "$BENCH_CPUFRAME_DIR"
    BENCH_CPUFRAME_DIR="$BENCH_CPUFRAME_DIR" run_entry "$entry"
  else
    run_entry "$entry"
  fi
done
