#!/usr/bin/env bash
# Development sanity check, not the grader: builds cxxcover, then runs every
# examples/*.cpp through analyze -> instrument -> compile -> run -> report
# and asserts the found/covered numbers README.md's public test cases call
# out. Run it often while you work.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
CXX="${CXX:-/opt/llvm23/bin/clang++}"
WORK="$BUILD/tests-tmp"

cmake -S "$ROOT" -B "$BUILD" >/dev/null
cmake --build "$BUILD" -j"$(nproc)" >/dev/null

rm -rf "$WORK"
mkdir -p "$WORK"

# name -> expected "category:found:covered" assertions (space-separated),
# for the examples that map directly onto README.md's public tests.
declare -A EXPECTATIONS=(
    [test1_function]="functions:3:2"
    [test2_branch_partial]="branches:2:1"
    [test3_branch_full]="branches:2:2"
    [test4_condition]="conditions:2:2"
)

fail=0

check_expectation() {
    local json="$1" spec="$2"
    local category found_want covered_want
    IFS=: read -r category found_want covered_want <<<"$spec"
    python3 - "$json" "$category" "$found_want" "$covered_want" <<'EOF'
import json, sys
path, category, found_want, covered_want = sys.argv[1:5]
with open(path) as f:
    data = json.load(f)
got = data[category]
found_want, covered_want = int(found_want), int(covered_want)
if got["found"] != found_want or got["covered"] != covered_want:
    print(f"  MISMATCH {category}: want found={found_want} covered={covered_want}, "
          f"got found={got['found']} covered={got['covered']}")
    sys.exit(1)
print(f"  ok: {category} found={got['found']} covered={got['covered']}")
EOF
}

for src in "$ROOT"/examples/*.cpp; do
    name=$(basename "$src" .cpp)
    dir="$WORK/$name"
    mkdir -p "$dir"
    echo "== $name =="

    if ! "$BUILD/cxxcover" instrument "$src" -o "$dir/$name.instrumented.cpp" >"$dir/instrument.log" 2>&1; then
        echo "  FAIL: instrument (see $dir/instrument.log)"
        fail=1
        continue
    fi

    if ! "$CXX" -std=c++17 "$dir/$name.instrumented.cpp" \
        "$ROOT/runtime/coverage_runtime.cpp" -I"$ROOT/runtime" \
        -o "$dir/$name.bin" 2>"$dir/compile.log"; then
        echo "  FAIL: compile instrumented program (see $dir/compile.log)"
        fail=1
        continue
    fi

    set +e
    (cd "$dir" && ./"$name.bin")
    run_status=$?
    set -e

    if [ "$name" = "test5_short_circuit" ]; then
        # main() returns the `calls` global (see examples/test5_short_circuit.cpp);
        # README.md section 20 Test 5 requires it stay 0 -- expensive() must
        # never run when short-circuited.
        if [ "$run_status" -ne 0 ]; then
            echo "  MISMATCH: expensive() ran $run_status time(s), want 0 (short-circuit violated)"
            fail=1
        else
            echo "  ok: expensive() never called (calls == 0)"
        fi
    fi

    if [ ! -f "$dir/coverage.dat" ]; then
        echo "  FAIL: no coverage.dat produced"
        fail=1
        continue
    fi

    "$BUILD/cxxcover" report "$dir/coverage.dat" --json >"$dir/report.json"

    if [ -n "${EXPECTATIONS[$name]:-}" ]; then
        if ! check_expectation "$dir/report.json" "${EXPECTATIONS[$name]}"; then
            fail=1
        fi
    else
        echo "  ok: ran, coverage.dat + report produced (no fixed expectation for this example)"
    fi
done

echo
if [ "$fail" -eq 0 ]; then
    echo "All checks passed."
else
    echo "Some checks FAILED."
fi
exit "$fail"
