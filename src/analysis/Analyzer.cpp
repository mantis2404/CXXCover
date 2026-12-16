#include "cxxcover/analysis/Analyzer.h"

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/raw_ostream.h"

#include <fstream>
#include <sstream>
#include <string>

using namespace clang;

namespace cxxcover {

namespace {

class Visitor : public RecursiveASTVisitor<Visitor> {
public:
    explicit Visitor(ASTContext &Ctx) : SM(Ctx.getSourceManager()) {}

    bool VisitFunctionDecl(FunctionDecl *FD) {
        // Only report functions written in the file being analyzed, not
        // ones pulled in from headers.
        if (SM.isWrittenInMainFile(FD->getLocation()))
            llvm::outs() << "Function: " << FD->getNameAsString() << "\n";
        return true;
    }

private:
    SourceManager &SM;
};


class Consumer : public ASTConsumer {
public:
    void HandleTranslationUnit(ASTContext &Ctx) override {
        Visitor V(Ctx);
        V.TraverseDecl(Ctx.getTranslationUnitDecl());
    }
};

class Action : public ASTFrontendAction {
public:
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &,
                                                    StringRef) override {
        return std::make_unique<Consumer>();
    }
};

} // namespace

bool walkFunctionDecls(const std::string &inputPath) {
    std::ifstream in(inputPath);
    if (!in) {
        llvm::errs() << "cxxcover: cannot open '" << inputPath << "'\n";
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();

    std::vector<std::string> args = {"-std=c++17", "-fsyntax-only"};
    bool ok = clang::tooling::runToolOnCodeWithArgs(
        std::make_unique<Action>(), ss.str(), args, inputPath);
    if (!ok) {
        llvm::errs() << "cxxcover: failed to parse '" << inputPath << "'\n";
        return false;
    }
    return true;
}

} // namespace cxxcover
