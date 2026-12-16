#!/usr/bin/env bash
# Runs a shell (or one command) inside the cxxcover-dev image, with this
# repository mounted at /work, so edits made on the host are visible in the
# container and build outputs land back on the host.
#
#   scripts/docker-shell.sh                    # interactive bash
#   scripts/docker-shell.sh scripts/build.sh   # run one command and exit
#
# cxxcover-dev is the course image plus libstdc++ headers (docker/Dockerfile).
# It is built automatically the first time.
#
# The container is removed on exit (--rm); nothing inside it is kept except
# what is written under /work. It runs as your own user id, so files it
# creates (e.g. build/) are owned by you, not by the image's user.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${CXXCOVER_IMAGE:-cxxcover-dev}"

if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    echo "Building $IMAGE from docker/Dockerfile (first run only)..." >&2
    docker build -t "$IMAGE" "$ROOT/docker"
fi

TTY_FLAGS=()
[ -t 0 ] && [ -t 1 ] && TTY_FLAGS=(-it)

exec docker run --rm "${TTY_FLAGS[@]}" \
    -u "$(id -u):$(id -g)" \
    -v "$ROOT":/work \
    -w /work \
    "$IMAGE" "${@:-bash}"
