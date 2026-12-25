#!/bin/sh
# Run the Blood benchmark suite in release mode.
#
#   bench/run.sh                 # all benchmarks
#   bench/run.sh math geometry   # selected ones (math | geometry | raycast | alloc | scene | animation | render | nodes | ... | cpuframe | renderorbit)
#
# The bench files live in the `three_bench` workspace package (bench/package.blood)
# and are run by entry symbol: `blood run --release <namespace>.main`.
# (`blood run FILE.blood` compiles a single-file script and cannot see the `three`
# package, so the entry-symbol form is the one that works.)
set -eu
export PATH="$HOME/.blood/bin:$PATH"
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
targets=${*:-math geometry geomutils raycast alloc scene animation render nodes webgpu loaders exporters rendercpu fullframe cpuframe renderorbit}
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
    *) entry="$t" ;;
  esac
  echo "--- $t ($entry) ---"
  blood run --release "$entry"
done
