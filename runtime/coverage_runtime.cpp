#include "coverage_runtime.h"
#include <vector>
#include <cstdio>    // fopen, fprintf, fclose
#include <cstdlib>   // atexit

namespace cxxcover {
namespace {

struct ConditionCount {
    unsigned long true_count = 0;
    unsigned long false_count = 0;
};

struct Counters {
    std::vector<unsigned long> functions;    // functions[id] = times run
    std::vector<unsigned long> statements;   // statements[id] = times run
    std::vector<unsigned long> decision_true;    // decision_true[id]  = times TRUE
    std::vector<unsigned long> decision_false;   // decision_false[id] = times FALSE
    std::vector<std::vector<ConditionCount>> conditions;   // conditions[decision][condition]
};

Counters &counters() {
    static Counters *c = new Counters();     // created on the first call only
    return *c;
}

void save() {
    FILE *f = std::fopen("coverage.dat", "w");
    if (!f) return;                               // can't write: give up quietly
    const Counters &c = counters();
    std::fprintf(f, "CXXCOVER 1\n");
    for (size_t i = 0; i < c.functions.size(); i++)
        std::fprintf(f, "FUNCTION %zu %lu\n", i, c.functions[i]);
    for (size_t i = 0; i < c.statements.size(); i++)
        std::fprintf(f, "STATEMENT %zu %lu\n", i, c.statements[i]);
    for (size_t i = 0; i < c.decision_true.size(); i++)
        std::fprintf(f, "BRANCH %zu %lu %lu\n", i, c.decision_true[i], c.decision_false[i]);
    for (size_t d = 0; d < c.conditions.size(); d++) {
        unsigned long runs = c.decision_true[d] + c.decision_false[d];   // times decision d ran
        for (size_t k = 0; k < c.conditions[d].size(); k++) {
            const ConditionCount &cc = c.conditions[d][k];
            unsigned long seen = cc.true_count + cc.false_count;
            unsigned long skipped = runs > seen ? runs - seen : 0;        // the subtraction
            std::fprintf(f, "CONDITION %zu %zu %lu %lu %lu\n",
                         d, k, cc.true_count, cc.false_count, skipped);
        }
    }
    std::fclose(f);
}

} // namespace

void on_function(unsigned id)  { counters().functions[id]++; }
void on_statement(unsigned id) { counters().statements[id]++; }

bool on_decision(unsigned decision, bool value) {
    if (value) counters().decision_true[decision]++;
    else       counters().decision_false[decision]++;
    return value;
}

bool on_condition(unsigned decision, unsigned condition, bool value) {
    ConditionCount &cc = counters().conditions[decision][condition];
    if (value) cc.true_count++;
    else       cc.false_count++;
    return value;
}

Init::Init(unsigned num_functions, unsigned num_statements, unsigned num_decisions,
           const unsigned *conditions_per_decision) {
    counters().functions.resize(num_functions);
    counters().statements.resize(num_statements);
    counters().decision_true.resize(num_decisions);
    counters().decision_false.resize(num_decisions);
    counters().conditions.resize(num_decisions);              // one inner list per decision
    for (unsigned d = 0; d < num_decisions; d++)
        counters().conditions[d].resize(conditions_per_decision[d]);
    std::atexit(save);
}

} // namespace cxxcover
