# Design Decisions Log

One entry per decision, newest at the bottom. Record the alternatives too, so
"why didn't we just ...?" has an answer later.

```
## D<n> — <title>   (date, phase)
**Decision:** ...
**Alternatives considered:** ...
**Why:** ...
**Consequences:** ...
```

---

## D1 — Keep learning notes inside the repo, in `docs/notes/`   (2026-12-16, setup)
**Decision:** notes live in `docs/notes/`, one file per phase, plus a glossary
and this decisions log.
**Alternatives considered:** one big `NOTES.md` (hard to navigate once large);
notes outside the repo (lost from version history).
**Why:** notes stay versioned next to the code they explain, and each phase's
commit carries its own note.
**Consequences:** `docs/` is an extra folder beyond the required deliverable
layout. That is allowed; the required folders stay where the README expects.

## D2 — Version with commits, CHANGELOG and a version number; no phase branches or tags   (2026-12-16, setup)
**Decision:** work directly on `main`. Track versions with prefixed commit
messages (`feat(runtime): ...`, `docs(notes): ...`), `CHANGELOG.md`, and the
version in `project(... VERSION x.y.z)` printed by `cxxcover --version`.
**Alternatives considered:** one branch per phase plus git tags per milestone.
**Why:** your choice: a single line of history is simpler for a solo project.
**Consequences:** bump the version and add a CHANGELOG entry at each milestone.

## D3 — One module per job, each a static library   (2026-12-16, setup)
**Decision:** `src/{cli,analysis,model,instrument,report}` with matching
`include/cxxcover/<module>/` headers; each module is a STATIC library.
**Alternatives considered:** all `.cpp` files in one flat `src/`, compiled
straight into the executable.
**Why:** clear boundaries (static AST work vs reading coverage.dat), and
modules can be unit-tested alone later.
**Consequences:** the executable is placed at `build/cxxcover` using
`CMAKE_RUNTIME_OUTPUT_DIRECTORY`, since its sources are in `src/cli/`.

## D4 — Clang flags apply only to Clang targets   (2026-12-16, setup)
**Decision:** `-stdlib=libstdc++` and `-fno-rtti` live on the INTERFACE target
`cxxcover::clang`, not in global `add_compile_options`.
**Alternatives considered:** keep the starter's global flags.
**Why:** the README says the runtime must build with default flags; global
flags were silently applied to it.
**Consequences:** any new Clang-using module must link `cxxcover::clang`.

## D5 — `include/cxxcover/Report.h` stays at its given path   (2026-12-16, setup)
**Decision:** don't move `Report.h` into `include/cxxcover/report/`; new report
headers may go there.
**Why:** the README names that exact path as the interface to implement.

## D6 — Add libstdc++ headers with our own Dockerfile   (2026-12-16, Phase 0)
**Decision:** `docker/Dockerfile` builds `cxxcover-dev` = course image +
`libstdc++-13-dev`. `scripts/docker-shell.sh` uses it, builds it on first
run, and runs as the host user with the repo mounted at `/work`.
**Alternatives considered:** `apt-get install` in every throwaway container
(lost on each exit); compiling with libc++ instead (ABI mismatch with
`libclang-cpp.so`, which uses libstdc++); waiting for a fixed course image.
**Why:** the course image can't compile anything with `-stdlib=libstdc++`.
The original starter fails too. A Dockerfile in git makes the fix repeatable.
**Consequences:** the grader's environment may differ from the course image;
worth telling course staff that the starter doesn't build in the image as shipped.
