#include "cxxcover/analysis/Analyzer.h"

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/ParentMapContext.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/raw_ostream.h"

#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace clang;

namespace cxxcover {

namespace {

// True if S stands as a statement of its own directly under `parent`.
bool isStatementUnder(const Stmt *parent, const Stmt *S) {
    if (isa<CompoundStmt>(parent))
        return true;                                    // directly inside { }
    if (auto *I = dyn_cast<IfStmt>(parent))
        return S == I->getThen() || S == I->getElse();  // unbraced if / else body
    if (auto *W = dyn_cast<WhileStmt>(parent))
        return S == W->getBody();
    if (auto *F = dyn_cast<ForStmt>(parent))
        return S == F->getBody();
    if (auto *R = dyn_cast<CXXForRangeStmt>(parent))    // for (int x : list)
        return S == R->getBody();
    if (auto *D = dyn_cast<DoStmt>(parent))
        return S == D->getBody();
    return false;                                       // only a part of something
}

// Splits a decision into its conditions, left to right. Every && and || it
// splits is added to `claimed`, so it isn't counted as a decision again.
void collectConditions(const Expr *E, std::vector<const Expr *> &out,
                       std::set<const Expr *> &claimed) {
    E = E->IgnoreParenImpCasts();               // look through ( ) and hidden conversions
    if (auto *B = dyn_cast<BinaryOperator>(E); B && B->isLogicalOp()) {
        claimed.insert(B);
        collectConditions(B->getLHS(), out, claimed);      // left side of && or ||
        collectConditions(B->getRHS(), out, claimed);      // right side
    } else if (auto *U = dyn_cast<UnaryOperator>(E); U && U->getOpcode() == UO_LNot) {
        collectConditions(U->getSubExpr(), out, claimed);  // what's behind the !
    } else {
        out.push_back(E);                       // can't be split: this is a condition
    }
}

class Visitor : public RecursiveASTVisitor<Visitor> {
public:
    Visitor(ASTContext &C, SourceModel &M) : Ctx(C), SM(C.getSourceManager()), Model(M) {}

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

    bool VisitStmt(Stmt *S) {
        if (isa<CompoundStmt>(S) || isa<NullStmt>(S))
            return true;                          // { } and a lone ; don't count
        if (!SM.isInMainFile(S->getBeginLoc()))
            return true;                          // came from a header
        auto parents = Ctx.getParents(*S);
        const Stmt *parent = parents.empty() ? nullptr : parents[0].get<Stmt>();
        if (parent && isStatementUnder(parent, S))
            Model.statements.push_back({SM.getExpansionLineNumber(S->getBeginLoc())});
        return true;
    }

    bool VisitIfStmt(IfStmt *I)       { addDecision(I->getCond()); return true; }
    bool VisitWhileStmt(WhileStmt *W) { addDecision(W->getCond()); return true; }
    bool VisitForStmt(ForStmt *F)     { addDecision(F->getCond()); return true; }
    bool VisitDoStmt(DoStmt *D)       { addDecision(D->getCond()); return true; }

    bool VisitConditionalOperator(ConditionalOperator *C) {
        addDecision(C->getCond());        // the part before the ?
        return true;
    }

    bool VisitBinaryOperator(BinaryOperator *B) {
        if (B->isLogicalOp() && !Claimed.count(B))
            addDecision(B);               // a standalone && or ||
        return true;
    }

private:
    void addDecision(const Expr *cond) {
        if (!cond)
            return;                               // for (;;) has no condition
        if (!SM.isInMainFile(cond->getBeginLoc()))
            return;                               // came from a header
        std::vector<const Expr *> conditions;
        collectConditions(cond, conditions, Claimed);   // fills the list
        Model.decisions.push_back({SM.getExpansionLineNumber(cond->getBeginLoc()),
                                   (unsigned)conditions.size()});
    }

    ASTContext &Ctx;
    SourceManager &SM;
    SourceModel &Model;
    std::set<const Expr *> Claimed;     // && and || that already belong to a decision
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
