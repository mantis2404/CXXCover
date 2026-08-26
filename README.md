# CS7187: Homework-1

## 1. CXXCover

`cxxcover` is a source-based code coverage tool for C/C++ that you build
yourself, using the Clang AST. Coverage tools answer one question: **which
parts of a program did a given test run actually execute?** A test can pass
while leaving most of the program never run — coverage is how you find out.

`cxxcover` measures four kinds of coverage (defined precisely in §3):
**function**, **statement**, **branch**, and **condition** coverage,
including correct handling of C++ short-circuit evaluation (§3.4).

You will implement three pieces:

| Piece | What it does |
|---|---|
| **Static instrumentation** (`cxxcover analyze` / `cxxcover instrument`) | Reads a Clang AST and either reports what it found, or rewrites the source to insert coverage probes. |
| **Runtime library** (compiled into every instrumented program) | Turns "a probe fired while the program ran" into counted execution data, written to `coverage.dat`. |
| **Report** (`cxxcover report`) | Reads `coverage.dat` back and computes coverage percentages, as text or JSON. |

The complete pipeline:

```
 C++ Source
     │
     ▼                    STATIC (compile time, no execution)
 Clang AST     ─┐
     │          │  cxxcover analyze / cxxcover instrument
     ▼          │  read the AST once; optionally rewrite the source
Instrumented   ─┘
 Program
     │
     ▼                    DYNAMIC (run time, requires execution)
 Runtime       ─┐
 Library        │  compiled into the instrumented program;
     │          │  probes fire as the program actually runs
     ▼          │
coverage.dat   ─┘
     │
     ▼                    STATIC again (reads a file, no execution)
Coverage Report        cxxcover report
```

Everything above the `coverage.dat` line only ever *looks at source code*.
Everything from `coverage.dat` down only ever *looks at a file the runtime
wrote*. Those two halves never share memory or run in the same process —
they only ever talk through the files/text described in §4.

## 2. Static Instrumentation vs. Dynamic Runtime

These are the two fundamentally different techniques the tool combines, and
confusing them is the most common source of design mistakes. Keep them
straight:

### 2.1 Static instrumentation — done once, without running the program

Static instrumentation reads the Clang AST of the source file and either
records what it sees, or rewrites the source text. It never executes the
target program. It cannot know whether a branch was actually taken — only
that a branch *exists*.

**Example.** Given:

```cpp
int classify(int x) {
    if (x > 0)
        return 1;
    return 0;
}
```

| | |
|---|---|
| **Input** | the file above, as a `.cpp` path |
| **Output of `analyze`** | a report that a decision exists at this `if`, with one condition (`x > 0`) — see §4.1 |
| **Output of `instrument`** | a new `.cpp` file, still valid C++, where the `if`'s condition and function body contain inserted calls into a runtime library — see §4.1 |

Static instrumentation produces the **"found"** numbers in a report
(`functions found`, `branches found`, ...) and the physical program that,
when compiled and *run*, will produce the **"covered"** numbers.

### 2.2 Dynamic runtime — done every time the instrumented program executes

The runtime library is ordinary C++ linked into the instrumented program.
Its functions are called by the probes instrumentation inserted, while the
program is actually running with real inputs. It has no access to the
source code or the AST — only to the integer ids instrumentation baked into
each probe call, and the boolean values flowing through them at that
instant.

**Example.** Compile the instrumented version of `classify` above into a
program, then run:

```cpp
classify(10);
```

| | |
|---|---|
| **Input** | one concrete execution of the instrumented binary (here, one call, `classify(10)`) |
| **Output** | `coverage.dat`, written when the process exits normally, recording that the decision's TRUE outcome fired once and its FALSE outcome fired zero times |

Run `classify(-10)` too, and the *same* runtime state now shows both
outcomes as fired — that state is what makes "branch coverage" a runtime
fact, not a static one. Static analysis alone can tell you a branch
*exists*; only running the program can tell you whether it *fired*.

## 3. The Four Coverage Types

For each type below: what it asks, a worked example, and — explicitly —
what is knowable from static instrumentation alone versus what requires the
dynamic runtime to actually run.

### 3.1 Function coverage

**Question:** was a function executed at least once?

```cpp
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int main() { add(1, 2); }
```

- **Static input/output:** input is this file; `analyze` statically finds
  3 function *definitions* (`add`, `sub`, `main`) — this is the `found`
  count, knowable without running anything.
- **Dynamic input/output:** input is running `main()`, which calls `add`
  but never `sub`; the runtime records `add` and `main` entered ≥ once,
  `sub` entered 0 times — this is the `covered` count, only knowable by
  executing the program.
- **Result:** `functions found = 3`, `functions covered = 2` → **66.67%**.

### 3.2 Statement / line coverage

**Question:** did this executable statement run?

```cpp
int abs_value(int x) {
    if (x >= 0)
        return x;
    return -x;
}
```

Running `abs_value(10)`: the `if` and `return x` execute; `return -x` does
not. **Statement coverage = 2 / 3 = 66.67%.**

You must define, precisely and consistently, which AST constructs count as
an "executable statement" (comments, whitespace, and braces never do) and
document that definition. This is a static decision (what counts); whether
each one *ran* is a dynamic fact.

### 3.3 Decision / branch coverage

**Question:** did each outcome (TRUE, FALSE) of a decision occur?

```cpp
int classify(int x) {
    if (x > 0) return 1;
    return 0;
}
```

- Statically: one decision, two possible outcomes → `branches found = 2`.
- Run only `classify(10)`: TRUE fires, FALSE never does →
  `branches covered = 1` → **50%**.
- Also run `classify(-10)`: both outcomes fire → `branches covered = 2` →
  **100%**.

Mandatory decision sites: `if`, `while`, `for`.

### 3.4 Condition coverage (and short-circuit evaluation)

**Question:** was each atomic (non-`&&`/`||`) condition inside a decision
observed both TRUE and FALSE?

```cpp
bool access(int age, bool member) {
    if (age >= 18 && member)
        return true;
    return false;
}
```

One decision, two conditions: `C1: age >= 18`, `C2: member`.

Run `access(25, true)` then `access(20, false)`:

| Test | C1 | C2 | Decision |
|---|---|---|---|
| 1 | TRUE | TRUE | TRUE |
| 2 | TRUE | FALSE | FALSE |

C2 was observed both TRUE and FALSE → covered. C1 was only ever observed
TRUE → not covered. **Condition coverage = 1 / 2 = 50%.**

```
Condition coverage =
    (# conditions observed BOTH true and false) / (total # conditions)
```

**Short-circuit evaluation is mandatory and graded separately.** Given:

```cpp
if (a && expensive())
    foo();
```

When `a == false`, C++ never evaluates `expensive()`. The correct
observation is `C1 = FALSE`, `C2 = NOT_EVALUATED`, `Decision = FALSE` — it
is a bug to record `C2 = FALSE`, because `expensive()` did not run. Your
instrumentation must preserve, exactly, the original evaluation order,
short-circuiting, and side effects (`if (a && ++x > 10)` must leave `x`
unmodified when `a` is false). This is the single hardest correctness
requirement in the assignment.

## 4. The Contract

Everything above is background. This section is the actual interface the
grader checks — implement it exactly; how you get there is entirely up to
you (RecursiveASTVisitor, ASTMatchers, whatever internal data structures
you like).

### 4.1 CLI

Your executable, built as `build/cxxcover`, must support:

```
cxxcover analyze <source>
cxxcover instrument <source> -o <output>
cxxcover report <coverage-file> [--json]
```

| Command | Input | Output |
|---|---|---|
| `analyze <source>` | a `.cpp` path | a human-readable summary of the functions/statements/decisions/conditions found in it, to stdout. Exact formatting is not graded. |
| `instrument <source> -o <output>` | a `.cpp` path | a new file at `<output>`: valid, compilable C++, behaviorally identical to `<source>` except that it calls into your runtime library's probes. |
| `report <coverage-file> [--json]` | a `coverage.dat` path | coverage percentages: human-readable to stdout by default, or the exact JSON schema in §4.3 with `--json`. |

### 4.2 `coverage.dat` — internal contract, format is yours

`coverage.dat` is written by your runtime library when the instrumented
program exits normally, and read by your `report` command. **You own both
ends of this file**, so its exact format is not graded — but it must exist,
and it must carry enough information to compute every number in §4.3. At
minimum that means, per id your static analysis assigned: how many times
each function/statement executed, how many times each decision was TRUE and
FALSE, and how many times each condition was TRUE, FALSE, and
NOT_EVALUATED. One reasonable line-based design:

```
CXXCOVER 1
FUNCTION  <id> <execution_count>
STATEMENT <id> <execution_count>
BRANCH    <id> <true_count> <false_count>
CONDITION <decision_id> <condition_id> <true_count> <false_count> <not_evaluated_count>
```

Whatever you choose, document it in your technical report (§9).

### 4.3 JSON report — external contract, format is fixed

This is the one output the grader parses directly, so match it exactly:
these field names, this nesting, these four category keys.

```json
{
  "functions":  { "found": 3, "covered": 2, "coverage": 66.67 },
  "statements": { "found": 5, "covered": 4, "coverage": 80.00 },
  "branches":   { "found": 4, "covered": 3, "coverage": 75.00 },
  "conditions": { "found": 4, "covered": 3, "coverage": 75.00 }
}
```

Definitions, applied per category:

- **function / statement:** `covered` = count of ids with execution count > 0.
- **branch:** each decision contributes 2 to `found` (its TRUE and FALSE
  outcomes); `covered` = count of outcomes observed ≥ 1 time.
- **condition:** `covered` = count of conditions observed **both** TRUE and
  FALSE at least once; NOT_EVALUATED counts toward neither.
- `coverage` = `100 * covered / found`, as a percentage. Decide (and
  document) what to output when `found == 0` for a category — the spec
  does not fix this, so pick something sensible and be consistent.

## 5. How the Pieces Actually Link Together

This is direction, not implementation — the reasoning is yours, but these
mechanics are fixed points you must design around:

1. **Instrumentation calls into a runtime API you design.** Your
   `instrument` command inserts function calls (e.g. wrapping a boolean
   condition, or sitting at the top of a function body) into the rewritten
   source. Those calls have to resolve to *something* — so you declare that
   API yourself in `runtime/coverage_runtime.h`, and the instrumented
   output must `#include` it.
2. **The instrumented file and the runtime are two translation units,
   compiled and linked into one binary** — never linked into `cxxcover`
   itself. The exact recipe (§7):
   ```
   clang++ -std=c++17 instrumented.cpp runtime/coverage_runtime.cpp \
       -Iruntime -o program
   ```
3. **The runtime accumulates state in memory while `program` runs**, then
   writes `coverage.dat` when the process exits normally. `std::atexit` is
   the natural hook — watch static initialization/destruction order if
   `coverage.dat` comes out empty or the program crashes on exit.
4. **`cxxcover report` is a separate process, run later.** It never shares
   memory with the runtime — `coverage.dat` is the *only* channel between
   "what happened while the program ran" and the report. If your runtime
   doesn't write something to that file, `report` cannot know it happened.

You need your own way to remember, from the `instrument` pass, what ids
exist at all (so `report` can print accurate `found` totals even for code
that never ran) — no data structure is provided for this; design one.

## 6. Environment Setup (Docker)

This assignment needs a specific LLVM/Clang 23 dev install (headers plus
`libclang-cpp.so`). If you don't already have a matching toolchain, the
fastest way to get one is the provided Docker image.

> **Platform note:** this image is built for **Linux x86/64 only**. It will
> **not** run on Mac ARM (Apple Silicon: M1/M2/M3/...) machines, and no ARM
> variant is provided. Use a Linux x86/64 machine, or an x86/64 VM/cloud
> instance, instead.

**1. Install Docker** — <https://docs.docker.com/get-docker/>. Confirm it
works:

```bash
docker --version
```

**2. Pull the image:**

```bash
docker pull bnongpoh/llvm-23.dev:latest
```

**3. Start the container with a shell:**

```bash
docker run -it bnongpoh/llvm-23.dev:latest bash
```

This drops you into `bash` inside the container, with LLVM/Clang 23 already
installed at the path this project's `CMakeLists.txt` expects.

**4. Clone this repository inside the container:**

```bash
git clone <your-repo-url>
cd <repo-directory>
```

**5. Build, to confirm the setup works:**

```bash
cmake -S . -B build
cmake --build build
```

If `cmake --build build` finishes without errors, your environment is
correctly set up — you're ready to start implementing the assignment (§1–§5
above) inside the container.

## 7. Build and Run

```bash
cmake -S . -B build
cmake --build build
```

This builds `build/cxxcover` and `build/libcxxcover_runtime.a` (the latter
purely to prove `runtime/coverage_runtime.cpp` compiles standalone — it is
never linked into `cxxcover` itself).

Once `analyze`/`instrument`/`report` are implemented:

```bash
./build/cxxcover analyze examples/test4_condition.cpp

./build/cxxcover instrument examples/test4_condition.cpp \
    -o build/test4.instrumented.cpp

/opt/llvm23/bin/clang++ -std=c++17 \
    build/test4.instrumented.cpp runtime/coverage_runtime.cpp \
    -Iruntime -o build/test4

./build/test4                              # writes coverage.dat
./build/cxxcover report coverage.dat --json
```

Or run the whole pipeline against every file in `examples/`:

```bash
./tests/run_examples.sh
```

This is a development sanity check, not the grader — it asserts the exact
numbers §8's public tests specify.

### What's already provided

- CMake build (`CMakeLists.txt`) and CLI argument parsing (`src/main.cpp`).
- A minimal, working `RecursiveASTVisitor` in `src/Instrumenter.cpp`: it
  finds every function definition in a file and prints its name. This is
  the template for everything else you'll add — more `Visit*` overrides,
  more member state, and (for `instrument`) a `clang::Rewriter` used inside
  them to insert text instead of printing it.
- Empty stubs for `runtime/coverage_runtime.{h,cpp}`. `src/Report.cpp` is
  not provided at all -- create it yourself (the interface it must
  implement is `include/cxxcover/Report.h`) and add it to
  `CMakeLists.txt`'s `add_executable(cxxcover ...)` sources.
- `examples/` (sample programs matching §8's public tests) and
  `tests/run_examples.sh`.

### Two build quirks in this environment

- **`-stdlib=libstdc++`** — the LLVM build's `libclang-cpp.so` was built
  against libstdc++, but this Clang defaults to libc++; a mismatch fails at
  *link* time.
- **`-fno-rtti`** — this LLVM build has no RTTI, so compiling your own
  Clang-dependent translation units with default `-frtti` fails at link
  time (`undefined reference to 'typeinfo for ...'`).

Neither applies to `runtime/coverage_runtime.cpp` — it has no Clang
dependency and must build with any C++17 compiler and default flags, since
it is compiled into instrumented programs, not into `cxxcover`.

## 8. Public Test Cases

**Test 1 — function coverage.** `add`/`sub`/`main` as in §3.1, run only
`add(1, 2)` from `main`. Expected: `functions found = 3, covered = 2`.

**Test 2 — branch coverage, partial.** `sign(x)` as in §3.3, run only
`sign(10)`. Expected: `branches found = 2, covered = 1`.

**Test 3 — branch coverage, full.** Same, run `sign(10)` and `sign(-10)`.
Expected: `branches found = 2, covered = 2`.

**Test 4 — condition coverage.** `bool check(bool a, bool b) { return a && b; }`,
exercised with multiple `(a, b)` combinations; the grader checks the
recorded condition results.

**Test 5 — short-circuit.**

```cpp
int calls = 0;
bool expensive() { ++calls; return true; }
bool check(bool a) { return a && expensive(); }
int main() { check(false); }
```

The grader asserts `calls == 0` and that the second condition is recorded
as `NOT_EVALUATED`.

**Hidden tests** cover combinations such as `a || b`, `!a`, `(a && b) || c`,
`a && (b || c)`, nested decisions, loops (`while (a && b)`), side effects
inside conditions (`a && ++x > 10`), and conditions containing function
calls — designed to catch a syntactic-only transformation that doesn't
actually preserve semantics.

## 9. Deliverables

Submit:

```
cxxcover/
├── CMakeLists.txt
├── include/
├── src/
├── runtime/
├── tests/
├── examples/
└── README.md
```

Must build with `cmake -S . -B build && cmake --build build` and produce
`build/cxxcover`.

Also submit a short (4–6 page) technical report(TECHNICAL_REPORT.md) explaining: how functions,
executable statements, decisions, and atomic conditions are identified; how
ids are assigned; where instrumentation is inserted; how short-circuit
evaluation is preserved; how the runtime counters work; how `coverage.dat`
is generated and parsed; how coverage percentages are computed; and known
limitations.

## 10. Assessment

| Component | Marks |
|---|---|
| Function coverage | 10 |
| Statement/line coverage | 20 |
| Decision/branch coverage | 20 |
| Condition coverage | 25 |
| Short-circuit correctness | 15 |
| Build, code quality & documentation | 10 |
| **Total** | **100** |




