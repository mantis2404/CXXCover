#pragma once

#include <string>
#include <vector>

namespace cxxcover {

struct FunctionInfo {
    std::string name;
    unsigned line;       // where it is in the source file
};

struct StatementInfo {
    unsigned line;
};

struct DecisionInfo {
    unsigned line;
    unsigned num_conditions;    // conditions in this decision only
};

struct SourceModel {
    std::vector<FunctionInfo> functions;    // functions[id] = info about that function
    std::vector<StatementInfo> statements;  // statements[id] = info about that statement
    std::vector<DecisionInfo> decisions;    // decisions[id] = info about that decision
};

} // namespace cxxcover
