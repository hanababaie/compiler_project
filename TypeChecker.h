// TypeChecker.h is for semantic analysis of the program.
// It uses the AST and SymbolTable to check the program and find semantic errors.
// The TypeChecker also fills in the types and symbols inside the AST nodes.

#pragma once
#include <map>
#include <string>
#include <vector>
#include "AST.h"
#include "ErrorReporter.h"
#include "SymbolTable.h"

//This stores the line and column of a declaration
struct Position {
    int line;
    int col;
};

//This class checks the semantic rules of the program
class TypeChecker {
public:
    //The constructor gets the symbol table and the error reporter
    TypeChecker(SymbolTable* symbols, ErrorReporter* errors);

    //Starts checking the program from its AST
    void check(Program* program);

private:
    SymbolTable* symbols;       //Stores information about declared names
    ErrorReporter* errors;      //Reports semantic errors and warnings
    FunctionDecl* currentFunction;   //The function we are checking now
    int loopDepth;                   //How many loops we are inside

    //For each open scope, this stores names that are declared later in that scope
    //It helps report using a name before its declaration
    std::vector< std::map<std::string, Position> > pending;

  
    //General helper functions
    void error(Node* n, const std::string& msg); //Reports an error at a node
    void warn(Node* n, const std::string& msg); //Reports a warning at a node
    void pushScope(const std::vector<Stmt*>* stmts); //Opens a new scope
    void popScope(); //Closes the current scope
    void checkBody(Stmt* s); //Checks a function or block body
    Type value(Expr* e); //Checks an expression and returns its type
    Symbol* resolve(const std::string& name, Node* at, bool isCall); //Finds a declared name
    Symbol* declareSymbol(Node* at, const Symbol& proto); //adds a symbol to the current scope
    bool isConstExpr(Expr* e); //Checks if an expression is constant
    bool alwaysReturns(Stmt* s); //Checks if a statement always returns from a function

    //Declarations and statements
    void checkStmt(Stmt* s); //Checks a statement
    void checkVarDecl(VarDecl* n); //Checks a variable declaration
    void checkConstDecl(ConstDecl* n); //Checks a constant declaration
    void checkParam(Param* n); //Checks a function parameter
    void checkFunction(FunctionDecl* n); //Checks a function and its body
    void checkBlock(Block* n); //Checks all statements in a block
    void checkAssign(AssignStmt* n); //Checks an assignment
    void checkIf(IfStmt* n); //Checks an if statement
    void checkWhile(WhileStmt* n); //Checks a while loop
    void checkFor(ForStmt* n); //Checks a for loop
    void checkReturn(ReturnStmt* n); //Checks a return statement

    //Expressions (each function sets the expression's type)
    void checkExpr(Expr* e); //Checks an expression
    void checkIdentifier(Identifier* n); //Checks the use of an identifier
    void checkArrayAccess(ArrayAccess* n); //Checks access to an array element
    void checkCall(CallExpr* n); //Checks a function call and its arguments
    void checkUnary(UnaryExpr* n); //Checks a unary operation
    void checkBinary(BinaryExpr* n); //Checks a binary operation
    void checkInitList(InitList* n); //Checks an array initializer list
};