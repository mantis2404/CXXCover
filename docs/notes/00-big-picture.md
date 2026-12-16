# 00 — The Big Picture

> Learned: 2026-12-16, while reading the assignment (README.md §1–§10).

## Code coverage
**In one line:** coverage tells you which parts of a program a test run
actually executed.

**Why it matters here:** a test can pass while most of the code never runs.
Coverage finds that untested code. `cxxcover` is a tool that measures it.

**Two numbers per category:**
- **found:** how many things exist (functions, statements, ...). Known by
  reading the source, without running anything.
- **covered:** how many of them ran. Known only by running the program.
- **coverage %** = `100 * covered / found`.

---

## The 3-part pipeline
**In one line:** read the source and add probes, run the program so the probes
count, then read the counts and print percentages.

```
source.cpp ──[instrument]──► instrumented.cpp            (STATIC: reads code)
instrumented.cpp + runtime ──[compile + run]──► coverage.dat   (DYNAMIC: runs code)
coverage.dat ──[report]──► percentages / JSON             (STATIC: reads a file)
```

| Part | Command / file | Runs when? |
|---|---|---|
| Static instrumentation | `cxxcover analyze`, `cxxcover instrument` | once, at build time |
| Runtime library | `runtime/coverage_runtime.{h,cpp}` | inside the user's program, every run |
| Report | `cxxcover report` | later, in a separate process |

**Key rule:** the parts never share memory. They talk only through files
(`instrumented.cpp`, then `coverage.dat`). If the runtime doesn't write
something to `coverage.dat`, the report cannot know it happened.

**Gotcha:** the runtime is compiled *into the user's program*, never into
`cxxcover`. So it must not depend on Clang/LLVM.

---

## Static vs dynamic
**In one line:** static = looking at code without running it; dynamic =
watching code while it runs.

| | Static (instrumentation) | Dynamic (runtime) |
|---|---|---|
| Sees | the source code / AST | only integer ids and live values |
| Knows | that a branch **exists** | whether a branch **fired** |
| Produces | the "found" numbers + the instrumented program | the "covered" numbers |

**Example:**
```cpp
int classify(int x) {
    if (x > 0) return 1;
    return 0;
}
```
Static: "there is 1 decision with 2 outcomes." Dynamic, after `classify(10)`:
"TRUE fired once, FALSE fired 0 times."

---

## The 4 coverage types

### Function coverage
Was each function entered at least once?
```cpp
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int main() { add(1, 2); }
```
found = 3, covered = 2 (`sub` never ran) → 66.67%.

### Statement coverage
Did each executable statement run? **We** must define exactly what counts as
a statement (braces, comments and blank lines never do). See 03-design.md.
```cpp
int abs_value(int x) {
    if (x >= 0)        // runs
        return x;      // runs
    return -x;         // does not run for abs_value(10)
}
```
2 / 3 = 66.67%.

### Branch (decision) coverage
Did each decision produce both TRUE and FALSE? Each decision counts **2**
toward found. Required sites: `if`, `while`, `for`.
`classify(10)` only → 1 / 2 = 50%. Add `classify(-10)` → 2 / 2 = 100%.

### Condition coverage
A **condition** is a basic boolean piece inside a decision, i.e. not itself an
`&&` / `||`. Covered = seen **both** TRUE and FALSE at least once.
```cpp
if (age >= 18 && member) ...   // C1: age >= 18, C2: member
```
Tests (25, true) and (20, false): C1 only TRUE (not covered), C2 TRUE and FALSE
(covered) → 1 / 2 = 50%.

---

## Short-circuit evaluation
**In one line:** in `a && b`, if `a` is false, C++ never evaluates `b`
(same for `a || b` when `a` is true).

**Why it matters here:** it's the hardest requirement (15 marks on its own).
- When `b` is skipped, record it as **NOT_EVALUATED**, not FALSE.
- Our instrumentation must **not** make `b` run. In `if (a && ++x > 10)`,
  `x` must stay unchanged when `a` is false.

**Example (public test 5):**
```cpp
int calls = 0;
bool expensive() { ++calls; return true; }
bool check(bool a) { return a && expensive(); }
int main() { check(false); return calls; }   // must return 0
```

---

## Surprises found while reading the repo
1. **Conditions appear outside `if`/`while`/`for` too.** Test 4 is
   `return a && b;` and expects 2 conditions. So every `&&` / `||` expression
   needs instrumenting, wherever it is.
2. **"found" must include code that never ran.** `report` only sees
   `coverage.dat`, so the instrumented program has to carry the full list of
   ids and write zeros for those that never fired.
3. **Build quirks** (details in [01-environment-and-build.md](01-environment-and-build.md)): `cxxcover` must be compiled
   with `-stdlib=libstdc++` and `-fno-rtti` to match the LLVM 23 build. The
   runtime must build with plain default flags.

---

## What is graded
| Component | Marks |
|---|---|
| Function coverage | 10 |
| Statement coverage | 20 |
| Branch coverage | 20 |
| Condition coverage | 25 |
| Short-circuit correctness | 15 |
| Build, code quality, documentation | 10 |

The **only** fixed output format is the JSON from `report --json`:
```json
{
  "functions":  { "found": 3, "covered": 2, "coverage": 66.67 },
  "statements": { "found": 5, "covered": 4, "coverage": 80.00 },
  "branches":   { "found": 4, "covered": 3, "coverage": 75.00 },
  "conditions": { "found": 4, "covered": 3, "coverage": 75.00 }
}
```
The `coverage.dat` format is ours to design (but must be documented).
