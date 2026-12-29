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
    Visitor(ASTContext &Ctx, SourceModel &M) : SM(Ctx.getSourceManager()), Model(M) {}

    bool VisitFunctionDecl(FunctionDecl *FD) {
        if (!FD->doesThisDeclarationHaveABody())
            return true;                    // only a promise: skip it, keep walking
        // Only record functions written in the file being analyzed, not
        // ones pulled in from headers.
        if (SM.isWrittenInMainFile(FD->getLocation()))
            Model.functions.push_back({FD->getNameAsString(),
                                       SM.getSpellingLineNumber(FD->getLocation())});
        return true;
    }

private:
    SourceManager &SM;
    SourceModel &Model;
};

class Consumer : public ASTConsumer {
public:
    explicit Consumer(SourceModel &M) : Model(M) {}
    void HandleTranslationUnit(ASTContext &Ctx) override {
        Visitor V(Ctx, Model);                      // pass it on
        V.TraverseDecl(Ctx.getTranslationUnitDecl());
    }

private:
    SourceModel &Model;
};

class Action : public ASTFrontendAction {
public:
    explicit Action(SourceModel &M) : Model(M) {}
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &,
                                                    StringRef) override {
        return std::make_unique<Consumer>(Model);   // pass it on
    }

private:
    SourceModel &Model;
};

} // namespace

bool analyzeFile(const std::string &inputPath, SourceModel &model) {
    std::ifstream in(inputPath);
    if (!in) {
        llvm::errs() << "cxxcover: cannot open '" << inputPath << "'\n";
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();

    std::vector<std::string> args = {"-std=c++17", "-fsyntax-only"};
    bool ok = clang::tooling::runToolOnCodeWithArgs(
        std::make_unique<Action>(model), ss.str(), args, inputPath);
    if (!ok) {
        llvm::errs() << "cxxcover: failed to parse '" << inputPath << "'\n";
        return false;
    }
    return true;
}

} // namespace cxxcover
