# 02 — Reading the Clang AST

> Learned: 2026-12-16, Phase 1.
> Tool: `scripts/ast-dump.sh <file> [name]` (run inside `scripts/docker-shell.sh`).

## What the AST is
**In one line:** the AST (Abstract Syntax Tree) is the tree Clang builds from
source code: every function, statement and expression becomes a node, and a
node's children are its parts.

**Why it matters here:** everything `cxxcover` finds (functions, statements,
decisions, conditions) is found by walking this tree. Our tool never looks at
the raw text to *find* things. It only uses the text to *insert* probes, at
locations the tree gives us.

"Abstract" means details that don't change meaning are dropped: comments,
whitespace, most parentheses' positions (parentheses are kept as `ParenExpr`
nodes, since they affect grouping).

**How to see it:**
```bash
scripts/ast-dump.sh examples/test2_branch_partial.cpp sign
# = clang++ -std=c++17 -fsyntax-only -Xclang -ast-dump -Xclang -ast-dump-filter=sign <file>
```
`-fsyntax-only` parses without producing a binary. `-ast-dump-filter=<name>`
only shows declarations whose name contains `<name>`.

---

## Reading one dump line
```
IfStmt 0x62306a403a38 <line:5:5, line:6:16> has_else
│      │              │                     └─ extra facts about this node
│      │              └─ source range: where the node starts and ends
│      └─ memory address (unique id for this run; ignore it)
└─ node class: the C++ class in Clang (clang::IfStmt)
```
- Ranges use short forms: `col:9` = same line as the previous location,
  column 9; `line:6:16` = line 6, column 16.
- For expressions, the dump also shows the **type** (`'bool'`, `'int'`) and
  the **value category** (`lvalue` = refers to a storage location, e.g. a
  variable; no tag = a plain value).
- `|-` and `` `- `` draw the tree; `` `- `` is a node's last child.

---

## A complete small example: `sign` (test 2)
```cpp
4 int sign(int x) {
5     if (x >= 0)
6         return 1;
7
8     return -1;
9 }
```
```
FunctionDecl <4:1, 9:1> sign 'int (int)'        ← a function (found: 1)
|-ParmVarDecl x 'int'                            ← its parameter
`-CompoundStmt <col:17, line:9:1>                ← the { ... } body
  |-IfStmt <line:5:5, line:6:16>                 ← statement 1, decision 1
  | |-BinaryOperator 'bool' '>='                 ← the condition  x >= 0
  | | |-ImplicitCastExpr <LValueToRValue>        ← "read the value of x"
  | | | `-DeclRefExpr 'x'                        ← a use of the name x
  | | `-IntegerLiteral 0
  | `-ReturnStmt <line:6:9, col:16>              ← statement 2 (the 'then' body)
  |   `-IntegerLiteral 1
  `-ReturnStmt <line:8:5, col:13>                ← statement 3
    `-UnaryOperator prefix '-'
      `-IntegerLiteral 1
```

---

## The node types we care about

### Declarations (`...Decl`)
| Node | Source | Use for us |
|---|---|---|
| `FunctionDecl` | `int f(...) { ... }` | function coverage; only count it if it has a body (`hasBody()` / `doesThisDeclarationHaveABody()`) |
| `ParmVarDecl` | a parameter | ignore |
| `VarDecl` inside `DeclStmt` | `int total = 0;` | the `DeclStmt` is a statement |
| `CXXMethodDecl`, `CXXConstructorDecl` | class members | subclasses of `FunctionDecl`, so `VisitFunctionDecl` sees them too |

### Statements (`...Stmt`)
| Node | Source | Notes |
|---|---|---|
| `CompoundStmt` | `{ ... }` | a container: its children are the statements. **Braces are not statements**, so we count its children, not it |
| `IfStmt` | `if (c) A else B` | children: condition, then-body, optional else-body (`has_else`) |
| `WhileStmt` | `while (c) A` | condition, body |
| `ForStmt` | `for (init; c; inc) A` | 5 slots: init, condition-variable, condition, increment, body. Empty slots print as `<<<NULL>>>` |
| `DoStmt` | `do A while (c);` | body first, then condition |
| `ReturnStmt`, `BreakStmt`, `DeclStmt` | `return x;`, `break;`, `int y = 0;` | simple statements |
| `NullStmt` | a lone `;` | probably not counted (decision for Phase 2) |

### Expressions (`...Expr`, `...Operator`)
In Clang, **every expression is also a statement** (`Expr` inherits from
`Stmt`). So `x += 1;` appears directly in a `CompoundStmt` as a
`CompoundAssignOperator`, with no wrapper node. Anything in a `CompoundStmt`
is a statement, whatever its class.

| Node | Source | Notes |
|---|---|---|
| `BinaryOperator` | `a && b`, `a \|\| b`, `x >= 0`, `b = false` | opcode in quotes: `'&&'`, `'\|\|'`, `'>='`, `'='` |
| `UnaryOperator` | `!a`, `-1`, `++x`, `*p` | `prefix` / `postfix` |
| `ParenExpr` | `( ... )` | grouping only |
| `ImplicitCastExpr` | (invisible) | conversions the compiler adds; see below |
| `DeclRefExpr` | `a`, `x` | a use of a variable or function name |
| `CallExpr` | `valid(v)` | a function call |
| `ConditionalOperator` | `c ? a : b` | a decision too; optional for us |
| `CXXBoolLiteralExpr`, `IntegerLiteral` | `false`, `0` | constants |

---

## Decisions and conditions in the tree
The **decision** is the condition child of an `IfStmt` / `WhileStmt` /
`ForStmt` / `DoStmt`. The **conditions** are found by walking down through
`&&`, `||`, `!` and `( )` until something else is reached: those leaves are
the conditions.

### `return a && b;` (test 4): no `if` at all
```
ReturnStmt
`-BinaryOperator 'bool' '&&'       ← a decision with no IfStmt
  |-ImplicitCastExpr → DeclRefExpr 'a'   ← condition C1
  `-ImplicitCastExpr → DeclRefExpr 'b'   ← condition C2
```
This is why `&&`/`||` must be instrumented wherever they appear, not just
under an `IfStmt`.

### `(a && b) || c` (test 6, `classify`)
```
BinaryOperator '||'
|-ParenExpr
| `-BinaryOperator '&&'
|   |-... 'a'        ← C1
|   `-... 'b'        ← C2
`-... 'c'            ← C3
```
The tree already encodes precedence and grouping; we never parse operators
ourselves. Leaves left to right = evaluation order.

### `!a`
```
UnaryOperator prefix '!'
`-ImplicitCastExpr → DeclRefExpr 'a'    ← the condition is `a`; `!` is logic, like && and ||
```

### `a && ++x > 10` (test 6, `guarded`): the side-effect case
```
BinaryOperator '&&'
|-... 'a'                                 ← C1
`-BinaryOperator '>'                      ← C2 is the whole comparison
  |-ImplicitCastExpr → UnaryOperator prefix '++' → DeclRefExpr 'x'
  `-IntegerLiteral 10
```
`++x > 10` is one condition (its top operator is `>`, not `&&`/`||`). It
contains a side effect (`++x`), so the probe must wrap it **without
evaluating it a second time** and **only when `a` is true**. Phase 3 and
Phase 9 show how.

---

## `ImplicitCastExpr`: what the compiler adds silently
**In one line:** conversions you didn't write but the compiler performs.

| Cast kind | Meaning | Example |
|---|---|---|
| `LValueToRValue` | read the value stored in a variable | using `x` in `x >= 0` |
| `IntegralToBoolean` | int → bool | `if (n)` means `if (n != 0)` |
| `PointerToBoolean` | pointer → bool | `if (p)` |

**Why it matters here:** a condition isn't always `bool` in the source
(`if (n)`, `if (p)`). Our probe will take a `bool`, and C++ converts the
argument the same way the `if` would have.

**Gotcha:** when walking down to find conditions, look through
`ImplicitCastExpr` and `ParenExpr` (Clang has helpers:
`IgnoreParenImpCasts()`). Otherwise `(a && b)` looks like a `ParenExpr`, not
like an `&&`.

---

## Edge cases seen in the dump (to decide in Phase 2)
From `build/scratch/edge.cpp` (not committed; recreate if needed):

| Source | What the tree shows | Problem to solve |
|---|---|---|
| `for (;;) break;` | condition slot is `<<<NULL>>>` | no condition text to wrap: no decision, or count it as always TRUE? |
| `if (a) .. else if (b) ..` | there is no "else if" node: the else-body is just another `IfStmt` | count the inner `if` as its own decision; careful with braces when adding probes |
| `if (int y = *p)` | `has_var`: a `DeclStmt` plus a condition that refers to `y` | the source text is a declaration, so it can't just be wrapped in `probe(...)` |
| `do { } while (c);` | `DoStmt`, condition after the body | optional decision site |
| `*p ? 1 : 0` | `ConditionalOperator` | optional decision site |
| `POSITIVE(n)` (a macro) | locations jump to **line 1**, where the macro is defined | can't insert text inside a macro definition (next section) |

---

## Source locations and the SourceManager
**In one line:** every node remembers where it came from as a
`SourceLocation`, a compact number. The `SourceManager` turns it back into
file / line / column and gives access to the text.

**Why it matters here:** the `Rewriter` (Phase 6) inserts text *at a
`SourceLocation`*. A wrong location means probes in the wrong place or code
that doesn't compile.

### `SourceRange` = begin and end
`ReturnStmt <line:6:9, col:16>` for `return 1;`:
```
return 1;
^      ^
col 9  col 16
```
**Gotcha:** the end location is the **start of the last token** (`1`), not the
end of it, and the `;` is not part of the statement's range at all. To insert
after a token, ask the Lexer for the token's end
(`Lexer::getLocForEndOfToken`), and find the `;` separately.

### Only instrument the main file
One `#include <vector>` added **579 `FunctionDecl` nodes** (and about 50,000
lines of dump) to a file containing one function. Those are library code and
must be ignored:
```cpp
if (SM.isWrittenInMainFile(FD->getLocation())) ...   // src/analysis/Analyzer.cpp
```

### Macros: spelling vs expansion location
With `#define POSITIVE(v) ((v) > 0)` and `if (POSITIVE(n))`:
- the **expansion location** is where the macro is *used* (line 6)
- the **spelling location** is where the characters actually are (line 1,
  in the `#define`)

The dump shows the spelling location, hence line 1. Text can't be inserted
inside a macro's expansion, so for nodes inside a macro (`Loc.isMacroID()`)
the plan is to wrap the whole macro use, or skip it and list it as a known
limitation. Decided in Phase 2.

---

## Open issue found in this phase: Clang's built-in headers
**Symptom:** `cxxcover analyze` on a file with `#include <vector>`:
```
fatal error: 'stddef.h' file not found
cxxcover: failed to parse 'build/scratch/inc.cpp'
```
**Cause:** some headers (`stddef.h`, `stdarg.h`, ...) come with the compiler
itself, in its **resource directory** (`/opt/llvm23/lib/clang/23/include`,
printed by `clang++ -print-resource-dir`). The `clang++` program finds that
folder relative to its own location. Our tool uses Clang *as a library*, so
it has no such location and doesn't know where to look.
**Fix (planned for Phase 5):** pass `-resource-dir=<path>` to the parser,
with the path found by CMake at configure time.
**Why it matters:** hidden tests may `#include <cstdio>` or similar; parse
failure means 0 marks for that file.

---

## Self-check
Answer from the dump of `nested` and `access` in `examples/test6_complex.cpp`
(`scripts/ast-dump.sh examples/test6_complex.cpp nested`). Answers below.

1. How many `IfStmt` nodes are in `nested`, and how are they related?
2. In `access`, what node class is each condition (`valid(v)`, `check_permission(v)`)?
3. How many statements does `nested` have, if a statement is "a child of a
   `CompoundStmt` or the body of an if/while/for"?
4. Why must C2 in `access` be wrapped so it is only evaluated when C1 is true?

<details><summary>Answers</summary>

1. Two. The inner `if (b && c)` is a child of the outer `if (a)`'s
   `CompoundStmt` body.
2. `CallExpr`, directly under the `&&` with no cast, because both functions
   already return `bool`. (The `ImplicitCastExpr <FunctionToPointerDecay>`
   *inside* the call is just the function name turning into a function
   pointer.) A function call is a condition, since it's not `&&`/`||`/`!`.
3. Three: `if (a)`, `if (b && c)`, `x += 1`.
4. `check_permission(v)` is a call; calling it when `valid(v)` is false would
   change behavior (side effects, or crashes if it relied on C1). C++ skips it,
   so must we, and we record it as NOT_EVALUATED.
</details>
