# cxxcover development image.
#
# The course image ships LLVM/Clang 23, but only the libstdc++ *runtime*
# (libstdc++6), not its headers. libclang-cpp.so was built against libstdc++,
# so cxxcover must compile with -stdlib=libstdc++, and without the headers
# even `#include <string>` fails. This adds them and nothing else.
#
# The headers must match the GCC version whose support files are already in
# the image (/usr/lib/gcc/x86_64-linux-gnu/13), hence libstdc++-13-dev.
#
# Build:  docker build -t cxxcover-dev docker/
# Use:    scripts/docker-shell.sh

FROM bnongpoh/llvm-23.dev:latest

USER root
RUN apt-get update \
 && apt-get install -y --no-install-recommends libstdc++-13-dev \
 && rm -rf /var/lib/apt/lists/*

# Back to the base image's unprivileged user.
USER user
