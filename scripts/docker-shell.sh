#!/usr/bin/env bash
# Opens a bash shell inside the LLVM/Clang 23 image with this repository
# mounted at /work, so edits made on the host are visible in the container
# (and build outputs land back on the host).
#
# The container is removed on exit (--rm); nothing inside it is kept except
# what is written under /work.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${CXXCOVER_IMAGE:-bnongpoh/llvm-23.dev:latest}"

exec docker run --rm -it \
    -v "$ROOT":/work \
    -w /work \
    "$IMAGE" bash
