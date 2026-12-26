// Public API of the cxxcover runtime library: the code compiled directly
// into every instrumented program (README.md, "Runtime Library"). Whatever
// you declare here is what the code your `instrument` command generates
// calls into, so the two must agree exactly.
//
// This header currently declares nothing. Designing the API -- what
// functions exist, what each one records, what ids/values it takes, what it
// returns -- is part of the assignment.
//
// Constraint that will not change: this header (and coverage_runtime.cpp)
// must have no dependency on Clang/LLVM. Instrumented programs are compiled
// as ordinary C++ with a plain compiler (README.md, "Build and Execution
// Workflow"), so anything you add here has to build standalone with any
// C++17 compiler.
#pragma once

namespace cxxcover {

void on_function(unsigned id);
void on_statement(unsigned id);
bool on_decision(unsigned decision, bool value);
bool on_condition(unsigned decision, unsigned condition, bool value);

struct Init {
    Init(unsigned num_functions, unsigned num_statements, unsigned num_decisions,
         const unsigned *conditions_per_decision);
};

} // namespace cxxcover
