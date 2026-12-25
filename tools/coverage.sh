#!/bin/sh
# tools/coverage.sh - three.js checkout vs Blood port file coverage.
#
# Usage: tools/coverage.sh
#   THREE_DIR=/path/to/three tools/coverage.sh   (default: <repo>/../three)
#
# For every directory under three/src and three/examples/jsm (including the
# roots and subdirectories), counts the three.js .js files and the Blood
# source files (*.blood, excluding *_tests.blood) in the mirrored Blood
# directory (three/src/X -> src/X, three/examples/jsm/X -> src/examples/jsm/X).
# A three.js file is matched when a Blood source file with the same basename
# exists anywhere in the same area (three/src -> src/ excluding src/examples,
# three/examples/jsm -> src/examples/jsm), so files the port keeps in a flat
# directory (e.g. src/nodes, src/extras) still count as ported. Files with no
# counterpart are MISSING. Prints a table with totals and the missing list.
# Exits 0.

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
THREE_DIR=${THREE_DIR:-"$REPO_DIR/../three"}

case "$THREE_DIR" in
    /*) ;;
    *) THREE_DIR="$REPO_DIR/$THREE_DIR" ;;
esac

if [ ! -d "$THREE_DIR/src" ] || [ ! -d "$THREE_DIR/examples/jsm" ]; then
    echo "coverage.sh: three.js checkout not found at $THREE_DIR" >&2
    echo "  set THREE_DIR or clone it next to the repo (see CONVENTIONS.md)" >&2
    exit 1
fi

REV="unknown"
if command -v git >/dev/null 2>&1; then
    REV=$(git -C "$THREE_DIR" rev-parse --short HEAD 2>/dev/null || echo unknown)
fi
echo "three.js checkout: $THREE_DIR (revision $REV)"
echo "blood port:        $REPO_DIR"
echo

TMP_MISSING=$(mktemp "${TMPDIR:-/tmp}/coverage-missing.XXXXXX") || exit 1
TMP_SRC_NAMES=$(mktemp "${TMPDIR:-/tmp}/coverage-src.XXXXXX") || exit 1
TMP_JSM_NAMES=$(mktemp "${TMPDIR:-/tmp}/coverage-jsm.XXXXXX") || exit 1
trap 'rm -f "$TMP_MISSING" "$TMP_SRC_NAMES" "$TMP_JSM_NAMES"' EXIT INT TERM

# Basenames of Blood source files per area (tests excluded).
find "$REPO_DIR/src" -path "$REPO_DIR/src/examples" -prune -o -type f -name '*.blood' ! -name '*_tests.blood' -exec basename {} \; > "$TMP_SRC_NAMES"
if [ -d "$REPO_DIR/src/examples/jsm" ]; then
    find "$REPO_DIR/src/examples/jsm" -type f -name '*.blood' ! -name '*_tests.blood' -exec basename {} \; > "$TMP_JSM_NAMES"
fi

TOTAL_THREE=0
TOTAL_BLOOD=0
TOTAL_MATCHED=0
TOTAL_MISSING=0

printf '%-44s %7s %7s %7s %7s\n' "directory" "three" "blood" "matched" "missing"
printf '%-44s %7s %7s %7s %7s\n' "--------------------------------------------" "-------" "-------" "-------" "-------"

# List every directory under src and examples/jsm, relative to THREE_DIR.
DIRS=$( (cd "$THREE_DIR" && find src examples/jsm -type d) | LC_ALL=C sort)

for three_rel in $DIRS; do
    case "$three_rel" in
        src|src/*) blood_rel="$three_rel"; names="$TMP_SRC_NAMES" ;;
        examples/jsm|examples/jsm/*) blood_rel="src/$three_rel"; names="$TMP_JSM_NAMES" ;;
        *) continue ;;
    esac

    three_dir="$THREE_DIR/$three_rel"
    blood_dir="$REPO_DIR/$blood_rel"

    n_three=0
    n_blood=0
    n_matched=0
    n_missing=0

    if [ -d "$blood_dir" ]; then
        n_blood=$(find "$blood_dir" -maxdepth 1 -type f -name '*.blood' ! -name '*_tests.blood' | wc -l | tr -d ' ')
    fi

    # Three .js files directly in this directory, sorted.
    js_list=$(find "$three_dir" -maxdepth 1 -type f -name '*.js' -exec basename {} \; | LC_ALL=C sort)

    for js in $js_list; do
        n_three=$((n_three + 1))
        base=${js%.js}
        # Entry bundles are ported under a dot-free name: Three.Core.js -> ThreeCore.blood.
        alt=$(printf '%s' "$base" | tr -d '.')
        if grep -Fxq "$base.blood" "$names" || { [ "$three_rel" = "src" ] && grep -Fxq "$alt.blood" "$names"; }; then
            n_matched=$((n_matched + 1))
        else
            n_missing=$((n_missing + 1))
            echo "$three_rel/$js" >> "$TMP_MISSING"
        fi
    done

    # Skip directories with nothing on either side.
    if [ "$n_three" -eq 0 ] && [ "$n_blood" -eq 0 ]; then
        continue
    fi

    printf '%-44s %7d %7d %7d %7d\n' "$three_rel" "$n_three" "$n_blood" "$n_matched" "$n_missing"

    TOTAL_THREE=$((TOTAL_THREE + n_three))
    TOTAL_BLOOD=$((TOTAL_BLOOD + n_blood))
    TOTAL_MATCHED=$((TOTAL_MATCHED + n_matched))
    TOTAL_MISSING=$((TOTAL_MISSING + n_missing))
done

printf '%-44s %7s %7s %7s %7s\n' "--------------------------------------------" "-------" "-------" "-------" "-------"
printf '%-44s %7d %7d %7d %7d\n' "TOTAL" "$TOTAL_THREE" "$TOTAL_BLOOD" "$TOTAL_MATCHED" "$TOTAL_MISSING"
echo

echo "MISSING FILES ($TOTAL_MISSING three.js .js files with no same-named .blood source):"
if [ "$TOTAL_MISSING" -eq 0 ]; then
    echo "  (none)"
else
    LC_ALL=C sort "$TMP_MISSING" | sed 's/^/  /'
fi

exit 0
