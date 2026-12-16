#pragma once

#include <string>

namespace cxxcover {

// Parses `inputPath` with Clang and walks its AST with a
// RecursiveASTVisitor. This starter only proves the Clang Tooling plumbing
// works: it prints the name of every function *definition* found in the
// main file (see Visitor::VisitFunctionDecl in src/analysis/Analyzer.cpp). Returns
// false (after printing a diagnostic to stderr) on parse failure.
//
// This is a template, not a working `analyze` / `instrument` pipeline.
// Identifying executable statements, decisions, and conditions; assigning
// them ids; rewriting the source to insert coverage probes; and producing
// a still-compilable instrumented .cpp file are all your design. See
// README.md for the exact, non-negotiable input/output contract each CLI
// command must satisfy -- everything between those fixed points is yours
// to build.
bool walkFunctionDecls(const std::string &inputPath);

} // namespace cxxcover
