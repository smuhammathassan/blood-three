#!/bin/sh
# web/build.sh — build the `three` Blood package as a wasm32-unknown-unknown
# cdylib for web/gl_glue.js.
#
#   usage: web/build.sh [out.wasm]        (default: web/three.wasm)
#
# What it does (see docs/renderer-webgl.md):
#   1. Copies package.blood + src/ into a temp directory (the repo's own
#      package.blood links the native C stub src/renderers/gl/gl_stub.c, which
#      cannot be linked for wasm; the integrator owns that file, so we do not
#      touch it).
#   2. Rewrites the ffi block for wasm:
#        symbols: ["gl_*", "three_*", "blood_*"]   (gl_* imports + @export entries)
#        common: Link { ld_flags: ["--allow-undefined", "--export-memory"] }
#   3. Runs `blood build <tmp> --target wasm32-unknown-unknown --emit cdylib`.
#   4. Copies the resulting wasm to the output path.
#
# Requirements:
#   - blood 0.0.22 on PATH (or $HOME/.blood/bin/blood)
#   - wasm-ld (LLVM lld) on PATH or $BLOOD_WASM_LD (blood guide ffi)
#   - at least one @export function in src/ (a cdylib needs an exported entry;
#     web/gl_glue.js's loadBloodThree() looks for three_webgl_demo, three_demo,
#     three_main, blood_main, main — pass options.entry to override)
set -eu

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
out=${1:-"$here/three.wasm"}

case ":$PATH:" in
  *":$HOME/.blood/bin:"*) ;;
  *) PATH="$HOME/.blood/bin:$PATH"; export PATH ;;
esac

if ! command -v blood >/dev/null 2>&1; then
  echo "build.sh: 'blood' compiler not found (expected in \$HOME/.blood/bin or on PATH)" >&2
  exit 1
fi

if [ -z "${BLOOD_WASM_LD:-}" ] && ! command -v wasm-ld >/dev/null 2>&1; then
  echo "build.sh: wasm-ld not found. Install LLVM lld (e.g. 'brew install llvm' and add its bin to PATH) or set BLOOD_WASM_LD=/path/to/wasm-ld." >&2
  echo "  A wasm32-capable clang is also required: Apple clang cannot target wasm32-unknown-unknown;" >&2
  echo "  set BLOOD_CC=/opt/homebrew/opt/llvm/bin/clang (Intel: /usr/local/opt/llvm/bin/clang)." >&2
  exit 1
fi

# Apple's clang has no WebAssembly backend; blood reports this as
# "'clang' cannot target wasm32-unknown-unknown" and suggests BLOOD_CC.
if [ -z "${BLOOD_CC:-}" ] && ! clang --print-targets 2>/dev/null | grep -q wasm32; then
  echo "build.sh: the default clang has no wasm32 backend. Install Homebrew LLVM (brew install llvm lld) and set" >&2
  echo "  BLOOD_CC=/opt/homebrew/opt/llvm/bin/clang BLOOD_WASM_LD=/opt/homebrew/opt/lld/bin/wasm-ld" >&2
  exit 1
fi

tmp=$(mktemp -d "${TMPDIR:-/tmp}/blood-three-web.XXXXXX")
trap 'rm -rf "$tmp"' EXIT INT TERM

cp -R "$root/src" "$tmp/src"
cp "$root/package.blood" "$tmp/package.blood"

# Rewrite the ffi Link for wasm (no C stub, undefined gl_* imports allowed,
# linear memory exported so the JS glue can attach it).
perl -0pi -e '
  if (/common:\s*Link\s*\{[^}]*\}/s) {
    s/common:\s*Link\s*\{[^}]*\}/common: Link { ld_flags: ["--allow-undefined", "--export-memory"] }/s;
  } else {
    s/(symbols:\s*\[[^\]]*\]\n)/$1        common: Link { ld_flags: ["--allow-undefined", "--export-memory"] }\n/;
  }
  s/symbols:\s*\["gl_\*"\]/symbols: ["gl_*", "three_*", "blood_*"]/;
' "$tmp/package.blood"

if ! grep -q -- '--export-memory' "$tmp/package.blood"; then
  echo "build.sh: failed to rewrite ffi Link in a temp copy of package.blood" >&2
  exit 1
fi

mkdir -p "$(dirname "$out")"
rm -f "$tmp/out.wasm"

echo "build.sh: blood build (wasm32-unknown-unknown, cdylib) -> $out"
set +e
(cd "$tmp" && blood build . --target wasm32-unknown-unknown --emit cdylib --release -o "$tmp/out.wasm")
status=$?
set -e

if [ "$status" -ne 0 ] || [ ! -f "$tmp/out.wasm" ]; then
  echo "build.sh: build failed (exit $status)." >&2
  echo "  - 'wasm-ld not found' means LLVM lld is not installed; see BLOOD_WASM_LD above." >&2
  echo "  - 'cannot target wasm32-unknown-unknown' means clang lacks the wasm backend; set BLOOD_CC above." >&2
  exit 1
fi

cp "$tmp/out.wasm" "$out"
ls -l "$out"
echo "build.sh: done. Serve this directory over HTTP (e.g. 'python3 -m http.server -d web 8080') and open demo.html."
