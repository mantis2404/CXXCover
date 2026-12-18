# Changelog

All notable changes to cxxcover. The version lives in one place:
`project(cxxcover VERSION x.y.z ...)` in the top-level `CMakeLists.txt`.

Format: newest first. Sections: **Added**, **Changed**, **Fixed**.

## [Unreleased]
### Added
- `scripts/ast-dump.sh`: print a file's Clang AST, optionally one function.
- Note 02 (reading the Clang AST) and an open-issues list in the notes index.

## [0.1.0] — 2026-12-16
### Added
- Learning notes in `docs/notes/` (index, big picture, glossary, decisions log).
- `cxxcover --version`, from a generated `Version.h` (with the coverage.dat
  format version).
- `docker/Dockerfile`: `cxxcover-dev` image = course image + `libstdc++-13-dev`
  (the course image has no libstdc++ headers, so nothing using Clang could compile).
- `scripts/docker-shell.sh` (builds the image on first use, runs as your user,
  accepts a command) and `scripts/build.sh`.
- This changelog and a `.gitignore` (build/, coverage.dat).

### Changed
- Split the build into `cmake/LLVMToolchain.cmake`, `src/CMakeLists.txt` and
  `runtime/CMakeLists.txt`. The Clang flags (`-stdlib=libstdc++`, `-fno-rtti`)
  now apply only to Clang-using targets, not to the runtime library.
- Moved the starter code into module folders: `src/cli/main.cpp`,
  `src/analysis/Analyzer.cpp`, `include/cxxcover/analysis/Analyzer.h`.
  Behavior unchanged.
