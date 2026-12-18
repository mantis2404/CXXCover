# Glossary

Short definitions. Follow the link for the full explanation.

| Term | Meaning | Details |
|---|---|---|
| ABI | Application Binary Interface: how compiled code lays out types and names symbols; must match to link | [01](01-environment-and-build.md#the-two-abi-flags--stdliblibstdc-and--fno-rtti) |
| AST | Abstract Syntax Tree: the tree of nodes Clang builds from source code | [02](02-clang-ast.md#what-the-ast-is) |
| Bind mount | Docker `-v host:container`: a host folder appears inside the container; same files on both sides | [01](01-environment-and-build.md#docker-images-containers-mounts) |
| Branch / decision | A point where code chooses a path (`if`, `while`, `for`); has a TRUE and a FALSE outcome | [00](00-big-picture.md#branch-decision-coverage) |
| CompoundStmt | AST node for `{ ... }`; its children are statements, it is not one itself | [02](02-clang-ast.md#statements-stmt) |
| Condition | A basic boolean piece inside a decision, not itself `&&` / `\|\|` | [00](00-big-picture.md#condition-coverage) |
| configure_file | CMake command that fills `@VAR@` placeholders in a template file | [01](01-environment-and-build.md#one-place-for-the-version-number-configure_file) |
| Container | A running, throwaway copy of a Docker image | [01](01-environment-and-build.md#docker-images-containers-mounts) |
| coverage.dat | File the runtime writes when the program exits; the only link to `report` | [00](00-big-picture.md#the-3-part-pipeline) |
| Covered | Count of items that actually ran (dynamic) | [00](00-big-picture.md#code-coverage) |
| DeclRefExpr | AST node for a use of a name (variable, function) | [02](02-clang-ast.md#expressions-expr-operator) |
| Development package (`-dev`) | Linux package with a library's headers, needed to compile against it | [01](01-environment-and-build.md#a-librarys-runtime-package-vs-its-development-package) |
| Docker image | A frozen filesystem with a toolchain installed; `cxxcover-dev` is ours | [01](01-environment-and-build.md#docker-images-containers-mounts) |
| Dockerfile | Recipe for building an image on top of another (`FROM`, `RUN`, `USER`) | [01](01-environment-and-build.md#a-librarys-runtime-package-vs-its-development-package) |
| Dynamic | Learned by running the program | [00](00-big-picture.md#static-vs-dynamic) |
| Expansion / spelling location | Where a macro is used vs where its characters are written (`#define`) | [02](02-clang-ast.md#macros-spelling-vs-expansion-location) |
| Found | Count of items that exist in the source (static) | [00](00-big-picture.md#code-coverage) |
| ImplicitCastExpr | A conversion the compiler adds silently (`LValueToRValue`, `IntegralToBoolean`) | [02](02-clang-ast.md#implicitcastexpr-what-the-compiler-adds-silently) |
| Instrumentation | Rewriting source to add probe calls | [00](00-big-picture.md#the-3-part-pipeline) |
| INTERFACE library | CMake target with no code that passes settings (flags, includes) to whatever links it | [01](01-environment-and-build.md#global-flags-vs-target-flags-interface-targets) |
| libstdc++ / libc++ | The GNU and LLVM C++ standard libraries; not interchangeable | [01](01-environment-and-build.md#the-two-abi-flags--stdliblibstdc-and--fno-rtti) |
| NOT_EVALUATED | A condition skipped because of short-circuit; counts as neither TRUE nor FALSE | [00](00-big-picture.md#short-circuit-evaluation) |
| Probe | A call inserted into the code that tells the runtime "this ran" | [00](00-big-picture.md#the-3-part-pipeline) |
| Resource directory | Folder with Clang's own built-in headers (`stddef.h`); `clang++ -print-resource-dir` | [02](02-clang-ast.md#open-issue-found-in-this-phase-clangs-built-in-headers) |
| RTTI | Run-Time Type Information (`typeid`, `dynamic_cast`); LLVM 23 here is built without it | [01](01-environment-and-build.md#the-two-abi-flags--stdliblibstdc-and--fno-rtti) |
| Runtime library | Code compiled into the user's program that counts probes and writes coverage.dat | [00](00-big-picture.md#the-3-part-pipeline) |
| Short-circuit | `a && b` skips `b` when `a` is false; `a \|\| b` skips `b` when `a` is true | [00](00-big-picture.md#short-circuit-evaluation) |
| SourceLocation / SourceRange | Where a node is in the source; a range's end is the *start* of its last token | [02](02-clang-ast.md#source-locations-and-the-sourcemanager) |
| SourceManager | Clang object that maps locations to file/line/column and text | [02](02-clang-ast.md#source-locations-and-the-sourcemanager) |
| Static | Learned by reading code, without running it | [00](00-big-picture.md#static-vs-dynamic) |
