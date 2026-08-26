#include "coverage_runtime.h"

// TODO: implement the runtime library declared in coverage_runtime.h.
//
// At minimum it must, while the instrumented program runs: count how many
// times each function/statement executed, how many times each decision
// evaluated TRUE/FALSE, and how many times each condition was observed
// TRUE, FALSE, or NOT_EVALUATED -- then, when the program exits normally,
// write all of it to a file named "coverage.dat" in a format you design and
// document (README.md, "Coverage Data File").
//
// Every function you add here must never change the instrumented program's
// behavior: in particular, whatever wraps a branch/condition value must
// always return that value unchanged.
