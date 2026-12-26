#include "cxxcover/Report.h"

#include <cstdio>     // std::printf
#include <fstream>    // std::ifstream: reading files
#include <iostream>   // std::cerr: error messages
#include <string>

namespace cxxcover {

// found == 0 means nothing to cover, which we report as 100%.
static void computeCoverage(CategoryStats &s) {
    s.coverage = s.found == 0 ? 100.0 : 100.0 * s.covered / s.found;
}

bool loadCoverageReport(const std::string &path, CoverageReport &out) {
    std::ifstream in(path);                       // open the file for reading
    if (!in) {
        std::cerr << "cxxcover: cannot open '" << path << "'\n";
        return false;
    }

    std::string magic;
    int version = 0;
    in >> magic >> version;                       // reads "CXXCOVER", then 1
    if (magic != "CXXCOVER" || version != 1) {
        std::cerr << "cxxcover: '" << path << "' is not a cxxcover v1 file\n";
        return false;
    }

    std::string kind;
    while (in >> kind) {                          // first word of each line
        if (kind == "FUNCTION") {
            unsigned id;
            unsigned long count;
            in >> id >> count;
            out.functions.found++;
            if (count > 0) out.functions.covered++;
        } else if (kind == "STATEMENT") {
            unsigned id;
            unsigned long count;
            in >> id >> count;
            out.statements.found++;
            if (count > 0) out.statements.covered++;
        } else if (kind == "BRANCH") {
            unsigned id;
            unsigned long t, f;
            in >> id >> t >> f;
            out.branches.found += 2;                  // a TRUE outcome and a FALSE outcome
            if (t > 0) out.branches.covered++;
            if (f > 0) out.branches.covered++;
        } else if (kind == "CONDITION") {
            unsigned d, c;
            unsigned long t, f, skipped;
            in >> d >> c >> t >> f >> skipped;
            out.conditions.found++;
            if (t > 0 && f > 0) out.conditions.covered++;   // seen both ways
        } else {
            std::cerr << "cxxcover: unknown line '" << kind << "' in '" << path << "'\n";
            return false;
        }
    }

    computeCoverage(out.functions);
    computeCoverage(out.statements);
    computeCoverage(out.branches);
    computeCoverage(out.conditions);
    return true;
}

static void printCategory(const char *name, const CategoryStats &s, bool last) {
    std::printf("  \"%s\": { \"found\": %u, \"covered\": %u, \"coverage\": %.2f }%s\n",
                name, s.found, s.covered, s.coverage, last ? "" : ",");
}

void printJson(const CoverageReport &r) {
    std::printf("{\n");
    printCategory("functions",  r.functions,  false);
    printCategory("statements", r.statements, false);
    printCategory("branches",   r.branches,   false);
    printCategory("conditions", r.conditions, true);
    std::printf("}\n");
}

void printHumanReadable(const CoverageReport &r) {
    std::printf("%-12s %8s %8s %9s\n", "category", "found", "covered", "coverage");
    std::printf("%-12s %8u %8u %8.2f%%\n", "functions",  r.functions.found,  r.functions.covered,  r.functions.coverage);
    std::printf("%-12s %8u %8u %8.2f%%\n", "statements", r.statements.found, r.statements.covered, r.statements.coverage);
    std::printf("%-12s %8u %8u %8.2f%%\n", "branches",   r.branches.found,   r.branches.covered,   r.branches.coverage);
    std::printf("%-12s %8u %8u %8.2f%%\n", "conditions", r.conditions.found, r.conditions.covered, r.conditions.coverage);
}

} // namespace cxxcover
