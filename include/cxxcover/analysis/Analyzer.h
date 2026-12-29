#pragma once

#include "cxxcover/analysis/Model.h"

#include <string>

namespace cxxcover {

// Parses `inputPath` with Clang, walks its AST, and fills `model` with what
// it finds in the main file (not in #included headers). Returns false, after
// printing an error to stderr, if the file can't be opened or parsed.
bool analyzeFile(const std::string &inputPath, SourceModel &model);

} // namespace cxxcover
