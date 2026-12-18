# Learning Notes — CXXCover

These notes are a learning journal for building `cxxcover`. Each file is
written so you can open it months later, cold, and get the full context back:
what the concept is, why it matters here, a small example, where it lives in
our code, and what goes wrong if you get it wrong.

## How to use these notes

- **Start here**, then read the phase files in order the first time.
- **Looking up a term?** Go to [glossary.md](glossary.md). Every entry links to
  the note that explains it in depth.
- **Why did we do X?** See [decisions.md](decisions.md). Each design decision
  is recorded with the alternatives we rejected.

## Index

| # | File | Topic | Status |
|---|---|---|---|
| 00 | [00-big-picture.md](00-big-picture.md) | What coverage is, the 3-part pipeline, static vs dynamic, the 4 coverage types | done |
| 01 | [01-environment-and-build.md](01-environment-and-build.md) | Module layout, CMake split, INTERFACE targets, ABI flags (libstdc++, RTTI), version header, Docker, runtime vs dev packages | done |
| 02 | [02-clang-ast.md](02-clang-ast.md) | Reading the AST: node types, decisions/conditions in the tree, implicit casts, source ranges, macros, SourceManager | done |
| 03 | 03-design.md | Statement definition, ids, runtime API, coverage.dat, "found" totals | planned |
| 04 | 04-runtime.md | Probes, `atexit`, static init order, NOT_EVALUATED | planned |
| 05 | 05-report.md | Parsing coverage.dat, formulas, JSON | planned |
| 06 | 06-analyze.md | RecursiveASTVisitor, breaking down `&&` / `\|\|` / `!` | planned |
| 07 | 07-rewriter.md | `clang::Rewriter`, inserting text safely, braces | planned |
| 08 | 08-short-circuit.md | Why wrapping only basic conditions keeps semantics | planned |
| 09 | 09-testing.md | Testing that behavior is unchanged, edge cases | planned |

Also: [glossary.md](glossary.md) · [decisions.md](decisions.md)

## Open issues
Problems found but not fixed yet. Remove a line once it is fixed.

| Found in | Issue | Fix planned in |
|---|---|---|
| Phase 1 | `cxxcover` can't parse files that include standard headers (`stddef.h` not found: Clang resource directory unknown). See [02](02-clang-ast.md#open-issue-found-in-this-phase-clangs-built-in-headers) | Phase 5 |

## Template for every note

Each concept section in a phase file follows this shape:

```
## <Concept>
**In one line:** ...
**Why it matters here:** ...
**Example:** (smallest code that shows it)
**In our code:** path/to/file.cpp — function name
**Gotchas:** what breaks if you get it wrong
**Further reading:** link(s)
```
