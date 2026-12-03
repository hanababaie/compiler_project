// TypeChecker.h -- semantic analysis.
//
// Walks the AST, uses the SymbolTable to look names up, reports semantic
// errors, and fills in the annotations: Expr::type and the Symbol* fields.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "AST.h"
#include "ErrorReporter.h"
#include "SymbolTable.h"

struct Position {
    int line;
    int col;
};

class TypeChecker {
public:
    TypeChecker(SymbolTable* symbols, ErrorReporter* errors);

    void check(Program* program);

private:
    SymbolTable* symbols;
    ErrorReporter* errors;
    FunctionDecl* currentFunction;   // the function whose body we are checking
    int loopDepth;                   // how many loops we are inside (for break/continue)

    // For every open scope: names that are declared LATER in that scope.
    // Used to say "used before its declaration" instead of "undeclared".
    std::vector< std::map<std::string, Position> > pending;

    // ---- helpers
    void error(Node* n, const std::string& msg);
    void warn(Node* n, const std::string& msg);
    void pushScope(const std::vector<Stmt*>* stmts);
    void popScope();
    void checkBody(Stmt* s);
    Type value(Expr* e);
    Symbol* resolve(const std::string& name, Node* at, bool isCall);
    Symbol* declareSymbol(Node* at, const Symbol& proto);
    bool isConstExpr(Expr* e);
    bool alwaysReturns(Stmt* s);

    // ---- declarations and statements
    void checkStmt(Stmt* s);
    void checkVarDecl(VarDecl* n);
    void checkConstDecl(ConstDecl* n);
    void checkParam(Param* n);
    void checkFunction(FunctionDecl* n);
    void checkBlock(Block* n);
    void checkAssign(AssignStmt* n);
    void checkIf(IfStmt* n);
    void checkWhile(WhileStmt* n);
    void checkFor(ForStmt* n);
    void checkReturn(ReturnStmt* n);

    // ---- expressions (each one sets e->type)
    void checkExpr(Expr* e);
    void checkIdentifier(Identifier* n);
    void checkArrayAccess(ArrayAccess* n);
    void checkCall(CallExpr* n);
    void checkUnary(UnaryExpr* n);
    void checkBinary(BinaryExpr* n);
    void checkInitList(InitList* n);
};
