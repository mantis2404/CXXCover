# 01 — Environment and Build System

> Learned: 2026-12-16, while restructuring the starter project.
> The Docker part is filled in when we first build in the container.

## Project layout and why it is split into modules
**In one line:** each folder holds one job, and the dependencies between
folders only go one way.

**Why it matters here:** the tool has clearly separate parts (read the AST,
rewrite code, read coverage.dat). Keeping them apart makes each one small,
easy to test, and easy to explain in the technical report.

```
src/cli/          main.cpp: parses arguments, calls the modules
src/analysis/     walks the Clang AST (finds functions, statements, ...)
src/model/        (Phase 2) plain data: what exists, with ids
src/instrument/   (Phase 6) rewrites source to insert probes
src/report/       (Phase 4) reads coverage.dat, computes percentages
runtime/          compiled into the user's program, never into cxxcover
include/cxxcover/ public headers, same subfolders as src/
```

Dependency direction: `cli → analysis/instrument/report → model`. `model`
depends on nothing, so it can be shared without pulling in Clang.

**Fixed paths we must not move** (the grader and `tests/run_examples.sh` use them):
`runtime/coverage_runtime.{h,cpp}`, `include/cxxcover/Report.h`,
`build/cxxcover`, `examples/`, `tests/run_examples.sh`.

**Gotcha:** git does not track empty folders, so a module's folder only
appears in the phase that adds code to it.

---

## CMake: top-level file + subdirectories
**In one line:** the top `CMakeLists.txt` sets project-wide settings and then
hands each folder to its own `CMakeLists.txt` with `add_subdirectory`.

**In our code:**
- `CMakeLists.txt`: compiler choice, C++17, output folder, version
- `cmake/LLVMToolchain.cmake`: finds LLVM 23, defines `cxxcover::clang`
- `src/CMakeLists.txt`: one STATIC library per module, plus the `cxxcover` executable
- `runtime/CMakeLists.txt`: the runtime library

**Gotcha:** sources moved to `src/cli/`, so the executable would normally end
up in `build/src/cxxcover`. `CMAKE_RUNTIME_OUTPUT_DIRECTORY` puts it back at
`build/cxxcover`, the path the grader expects.

---

## Choosing the compiler must happen before `project()`
**In one line:** `project()` is where CMake detects and locks in the compiler,
so `set(CMAKE_CXX_COMPILER ...)` after it does nothing.

**Example:**
```cmake
if(NOT CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX}
   AND EXISTS /opt/llvm23/bin/clang++)
    set(CMAKE_CXX_COMPILER /opt/llvm23/bin/clang++)
endif()
project(cxxcover VERSION 0.1.0 LANGUAGES CXX)
```
The `if` respects a compiler the user picked (`-DCMAKE_CXX_COMPILER=...` or the
`CXX` environment variable). It only applies the default if that compiler exists.

**Gotcha:** the starter had this `set` *after* `project()`, so it never took effect.

---

## Global flags vs target flags (INTERFACE targets)
**In one line:** `add_compile_options(...)` applies a flag to *every* target;
`target_compile_options(t ...)` applies it only to `t`. An **INTERFACE**
library is a bundle of settings, with no code, that passes those settings to
whatever links it.

**Why it matters here:** `cxxcover` needs `-stdlib=libstdc++` and `-fno-rtti`
to match how LLVM 23 was built (next section). The runtime must build with
plain default flags, because it is compiled into ordinary user programs. The
starter used global options, so the runtime got the Clang flags too.

**In our code:** `cmake/LLVMToolchain.cmake`
```cmake
add_library(cxxcover_clang INTERFACE)
target_compile_options(cxxcover_clang INTERFACE -stdlib=libstdc++ -fno-rtti)
...
target_link_libraries(cxxcover_analysis PUBLIC cxxcover::clang)  # gets the flags
# cxxcover_runtime does not link it, so it gets no Clang flags
```
`PUBLIC` means "use it myself and pass it on to whoever links me". So the
`cxxcover` executable, which links `cxxcover_analysis`, inherits the flags too.

---

## The two ABI flags: `-stdlib=libstdc++` and `-fno-rtti`
**In one line:** our code must be compiled the same way as `libclang-cpp.so`,
or the linker can't match symbols.

- **ABI** (Application Binary Interface): how compiled code lays out types and
  names symbols. Two pieces of code can only link if their ABIs match.
- **`-stdlib=libstdc++`**: C++ has two main standard libraries, GNU
  **libstdc++** and LLVM **libc++**. `std::string` from one is a different
  type from the other's. This Clang defaults to libc++, but `libclang-cpp.so`
  used libstdc++, so we must pick libstdc++ too.
- **`-fno-rtti`**: RTTI (Run-Time Type Information) powers `typeid` and
  `dynamic_cast`. A class that inherits from a Clang class (e.g. our
  `ASTFrontendAction` subclass) needs the parent's RTTI data
  (`typeinfo for ...`). LLVM was built without RTTI, so that data does not
  exist. Turning RTTI off in our code avoids looking for it.

**Gotcha:** both fail at **link** time, not compile time, with errors like
`undefined reference to 'typeinfo for clang::ASTFrontendAction'`. That
message almost always means an RTTI mismatch.

---

## One place for the version number (`configure_file`)
**In one line:** CMake can turn a template file into a real header, filling in
variables like `@PROJECT_VERSION@`.

**In our code:** `include/cxxcover/Version.h.in` → `build/generated/cxxcover/Version.h`
```cpp
inline constexpr const char *kVersion = "@PROJECT_VERSION@";
inline constexpr int kCoverageDataFormat = 1;
```
The version is written only once, in `project(... VERSION 0.1.0)`. Running
`cxxcover --version` prints it, and `CHANGELOG.md` records what each version added.

**Why a format version for coverage.dat:** if we change the file layout later,
`report` can reject an old file clearly instead of printing wrong numbers.

---

## Docker: images, containers, mounts
> Learned: 2026-12-16, Phase 0.

**In one line:** an **image** is a frozen filesystem with a toolchain
installed; a **container** is a running, throwaway copy of it.

**Why it matters here:** the assignment needs one exact toolchain (LLVM/Clang 23
with headers and `libclang-cpp.so` in `/opt/llvm23`). The image gives everyone,
including the grader, the same one, whatever is installed on their own machine.

**How we use it** (`scripts/docker-shell.sh`):
```bash
docker run --rm -it -u "$(id -u):$(id -g)" -v "$ROOT":/work -w /work cxxcover-dev bash
```
| Flag | Meaning |
|---|---|
| `--rm` | delete the container on exit; anything not under `/work` is lost |
| `-it` | interactive terminal (left out when running a single command from a script) |
| `-u $(id -u):$(id -g)` | run as *your* user id, so files written to `build/` are owned by you; without it they belong to the image's user (id 1001) |
| `-v $ROOT:/work` | **bind mount**: the repo on your disk appears at `/work`; edits on either side are the same file |
| `-w /work` | start in that folder |

**Daily use:**
```bash
scripts/docker-shell.sh                    # shell inside the container
scripts/docker-shell.sh scripts/build.sh   # just build, then exit
```

**Why mount instead of cloning inside the container (as the README says):**
with `--rm`, a clone inside the container disappears on exit. With a mount, the
code and `build/` stay on your disk, and you edit with your normal editor.

**Gotcha: `permission denied ... docker.sock`.** The Docker daemon only accepts
users in the `docker` group. After `sudo usermod -aG docker $USER`, programs
that were already running don't get the new group until you log out and back
in. Meanwhile, `sg docker -c "<command>"` runs one command with the group.
Check with `id -nG` (your current groups) vs `getent group docker` (who is
in the group).

---

## A library's runtime package vs its development package
> Learned: 2026-12-16, Phase 0 (the image was missing headers).

**In one line:** using a library needs two different things: the **shared
library** (`.so`) when a program *runs*, and the **headers** (`.h`, `<string>`)
when code is *compiled*. Linux distributions package them separately.

| Package | Contains | Needed for |
|---|---|---|
| `libstdc++6` | `libstdc++.so.6` | running programs |
| `libstdc++-13-dev` | `/usr/include/c++/13/` headers (`<string>`, `<vector>`, ...) | compiling programs |

**What happened:** the course image had only `libstdc++6`. `cxxcover` must use
`-stdlib=libstdc++` (see the ABI section above), so even `#include <string>`
failed:
```
Analyzer.h:3:10: fatal error: 'string' file not found
```
The original starter failed the same way, so it was the image, not our code.

**How we diagnosed it** (useful commands for any "header not found" error):
```bash
echo | clang++ -stdlib=libstdc++ -x c++ -E -v -   # prints the header search path
ls /usr/include/c++/                              # are libstdc++ headers there?
ldd /opt/llvm23/lib/libclang-cpp.so               # which C++ library does it load?
nm -DC libclang-cpp.so | grep std::__cxx11        # __cxx11 = libstdc++ types, std::__1 = libc++
```

**The fix** (`docker/Dockerfile`): a small image built on top of the course image:
```dockerfile
FROM bnongpoh/llvm-23.dev:latest
USER root
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++-13-dev \
 && rm -rf /var/lib/apt/lists/*
USER user
```
- `FROM`: start from the course image, unchanged.
- `USER root`: installing packages needs root; switch back afterwards.
- Version **13** matches the GCC files already in the image
  (`/usr/lib/gcc/x86_64-linux-gnu/13`).
- `rm -rf /var/lib/apt/lists/*`: delete the downloaded package index so the
  image layer stays small.

`scripts/docker-shell.sh` builds this `cxxcover-dev` image automatically the
first time.

**Gotcha:** the container sets `CXXFLAGS=-stdlib=libc++` in its environment.
CMake adds that to every target, so the runtime library builds with libc++
(the image default, which is fine). `cxxcover` adds `-stdlib=libstdc++` later
on the command line, and the last flag wins.

---

## Phase 0 checkpoint (2026-12-16)
- `scripts/docker-shell.sh scripts/build.sh` → builds, prints `cxxcover 0.1.0`
- `build/cxxcover analyze examples/*.cpp` → lists every function in all 6 examples
- README compile recipe (`clang++ -std=c++17 <prog>.cpp runtime/coverage_runtime.cpp -Iruntime`) works
- `tests/run_examples.sh` fails at `instrument`, as expected (not written yet)
