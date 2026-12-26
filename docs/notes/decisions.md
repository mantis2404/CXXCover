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

## D7 — What counts as a statement   (2026-12-18, Phase 2 Round A)
**Decision:** a statement is any node that is a direct child of a `{ }` block
(`CompoundStmt`), or the body of an `if`/`else`/`while`/`for`/`do` written
without braces. The block itself and the empty statement `;` (`NullStmt`)
are not counted. Declarations, expressions, `return`/`break`/`continue` and
the `if`/`while`/`for`/`do` statements themselves are counted. The parts of a
`for` header (init, increment) belong to the `for`, not counted separately.
**Alternatives considered:** counting `{ }` blocks too; counting source lines
instead of AST statements.
**Why:** blocks have nothing of their own to execute: they run exactly when
their first statement runs, so counting them adds no information and inflates
both found and covered (an empty `{}` would be a "statement" with nothing in
it). Matches the README's `abs_value` example (3 statements).
**Consequences:** probes go before each counted statement; unbraced bodies
need braces added when instrumenting (Phase 7).

## D8 — Decision sites   (2026-12-18, Phase 2 Round A)
**Decision:** decisions are the conditions of `if`, `while`, `for` (required),
`do … while`, the ternary `?:`, and any `&&`/`||` expression that is not
already part of another decision (e.g. `return a && b;`). Each adds 2 to
"branches found". A plain boolean like `bool ok = x > 0;` is not a decision.
**Alternatives considered:** only `if`/`while`/`for`.
**Why:** conditions must belong to a decision (README's
`CONDITION <decision_id> <condition_id>`), and the formal definition of a
decision is any boolean expression made of conditions and `&&`/`||`.
**Consequences:** if the grader expects only `if`/`while`/`for`, branch totals
on files with standalone `&&`/`||`, `do` or `?:` will be higher than expected.
Documented as a deliberate choice in the technical report.

## D9 — Edge cases   (2026-12-18, Phase 2 Round A)
**Decision:**
- `for (;;)`: no decision (nothing is evaluated).
- `if (int y = *p)`: rewrite with C++17's if-initializer,
  `if (int y = *p; probe(y))`. `while (T v = ...)` is a documented limitation.
- `else if`: the inner `if` is an ordinary decision and statement.
- Macros: a macro use inside a condition is one condition, wrapped from
  outside; text is never inserted inside a macro expansion.
- Functions: count those with a body, written in the main file, not
  compiler-generated (implicit) and not `= default`. A template counts once.
**Why:** each keeps the rewritten code valid and behaviorally identical.
