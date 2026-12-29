#pragma once

#include <string>
#include <vector>

namespace cxxcover {

struct FunctionInfo {
    std::string name;
    unsigned line;       // where it is in the source file
};

struct SourceModel {
    std::vector<FunctionInfo> functions;    // functions[id] = info about that function
};

} // namespace cxxcover
