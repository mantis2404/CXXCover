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

## Docker environment
_To be filled in Phase 0: the image, mounting the repo with `-v`, why the
container is removed after use (`--rm`), building inside it._
Scripts: `scripts/docker-shell.sh` (open a shell), `scripts/build.sh` (build).
