#!/usr/bin/env bash
# Configures and builds cxxcover into build/. Run it inside the container
# (see scripts/docker-shell.sh). Extra arguments go to the configure step,
# e.g.  scripts/build.sh -DCMAKE_BUILD_TYPE=Debug
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

cmake -S "$ROOT" -B "$ROOT/build" "$@"
cmake --build "$ROOT/build" -j"$(nproc)"

echo
"$ROOT/build/cxxcover" --version
