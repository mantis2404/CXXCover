#!/usr/bin/env bash
# Prints the Clang AST of a source file, the same tree cxxcover's visitor walks.
# Run inside the container (scripts/docker-shell.sh).
#
#   scripts/ast-dump.sh examples/test2_branch_partial.cpp          # whole file
#   scripts/ast-dump.sh examples/test6_complex.cpp classify        # one function
#
# The optional second argument filters to declarations whose name contains it,
# which hides the many implicit declarations Clang adds to every file.
set -euo pipefail

if [ $# -lt 1 ]; then
    echo "usage: $0 <source.cpp> [name-filter]" >&2
    exit 1
fi

SRC="$1"
ARGS=(-std=c++17 -fsyntax-only -fno-color-diagnostics -Xclang -ast-dump)
[ $# -ge 2 ] && ARGS+=(-Xclang "-ast-dump-filter=$2")

clang++ "${ARGS[@]}" "$SRC"
