#include "cxxcover/Version.h"
#include "cxxcover/analysis/Analyzer.h"
#include "cxxcover/Report.h"

#include <iostream>
#include <string>
#include <vector>

using namespace cxxcover;

namespace {

void printUsage() {
    std::cerr << "usage:\n"
              << "  cxxcover analyze <source>\n"
              << "  cxxcover instrument <source> -o <output>\n"
              << "  cxxcover report <coverage-file> [--json]\n"
              << "  cxxcover --version\n";
}

int runAnalyze(const std::string &source) {
    SourceModel model;
    if (!analyzeFile(source, model))
        return 1;
    std::cout << "functions: " << model.functions.size() << "\n";
    for (size_t id = 0; id < model.functions.size(); id++)
        std::cout << "  [" << id << "] " << model.functions[id].name
                  << " (line " << model.functions[id].line << ")\n";
    std::cout << "statements: " << model.statements.size() << "\n";
    for (size_t id = 0; id < model.statements.size(); id++)
        std::cout << "  [" << id << "] line " << model.statements[id].line << "\n";
    std::cout << "decisions: " << model.decisions.size() << "\n";
    for (size_t id = 0; id < model.decisions.size(); id++)
        std::cout << "  [" << id << "] line " << model.decisions[id].line
                  << " (conditions: " << model.decisions[id].num_conditions << ")\n";
    return 0;
}

int runInstrument(const std::string &source, const std::string &output) {
    // TODO: not implemented. Write a rewritten, compilable copy of `source`
    // to `output` that calls into runtime/coverage_runtime.h.
    (void)source;
    (void)output;
    std::cerr << "cxxcover: instrument not implemented\n";
    return 1;
}

int runReport(const std::string &file, bool json) {
    CoverageReport report;
    if (!loadCoverageReport(file, report))
        return 1;                       // the error was already printed
    if (json)
        printJson(report);
    else
        printHumanReadable(report);
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) {
        printUsage();
        return 1;
    }

    const std::string &command = args[0];

    if (command == "analyze") {
        if (args.size() != 2) {
            printUsage();
            return 1;
        }
        return runAnalyze(args[1]);
    }

    if (command == "instrument") {
        std::string source, output;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "-o" && i + 1 < args.size())
                output = args[++i];
            else if (source.empty())
                source = args[i];
            else {
                printUsage();
                return 1;
            }
        }
        if (source.empty() || output.empty()) {
            printUsage();
            return 1;
        }
        return runInstrument(source, output);
    }

    if (command == "report") {
        std::string file;
        bool json = false;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (args[i] == "--json")
                json = true;
            else if (file.empty())
                file = args[i];
            else {
                printUsage();
                return 1;
            }
        }
        if (file.empty()) {
            printUsage();
            return 1;
        }
        return runReport(file, json);
    }

    if (command == "--version") {
        std::cout << "cxxcover " << kVersion << "\n";
        return 0;
    }

    if (command == "-h" || command == "--help") {
        printUsage();
        return 0;
    }

    std::cerr << "cxxcover: unknown command '" << command << "'\n";
    printUsage();
    return 1;
}
