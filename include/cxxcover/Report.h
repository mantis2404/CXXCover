#pragma once

#include <string>

namespace cxxcover {

struct CategoryStats {
    unsigned found = 0;
    unsigned covered = 0;
    double coverage = 0.0; // percentage, 0-100
};

struct CoverageReport {
    CategoryStats functions;
    CategoryStats statements;
    CategoryStats branches;
    CategoryStats conditions;
};

// Parses a coverage.dat file (in whatever format your runtime library
// writes) and computes found/covered/coverage per the definitions in
// README.md's coverage-type sections. Returns false (after printing a
// diagnostic to stderr) on I/O or format error.
bool loadCoverageReport(const std::string &path, CoverageReport &outReport);

void printHumanReadable(const CoverageReport &report);

// Emits the fixed JSON schema documented in README.md -- this part IS
// graded on exact shape, unlike coverage.dat's format.
void printJson(const CoverageReport &report);

} // namespace cxxcover
