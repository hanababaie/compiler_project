
// idea: there is one function for every rule of the grammar. Each function
// looks at the next token, decides what to read, and calls the functions of
// the smaller rules it contains.
//
// Error recovery ("panic mode"): when a syntax error is found we throw a
// ParseError. It is caught in parseBlock (per statement) or parseProgram (per
// top-level declaration), we skip tokens up to a safe place, and continue.
// That way several errors can be reported in one run.
#pragma once
#include <string>
#include <vector>
#include "AST.h"
#include "ErrorReporter.h"
#include "Token.h"

struct ParseError {};   //this is used to stop parsing after reporting a syntax error

class Parser {
public:
    Parser(const std::vector<Token>& tokens, ErrorReporter* errors);
    //this is the constructor of the parser
    //tokens is the list of tokens created by the lexer
    //errors is a pointer to the object that reports syntax errors

    //always returns a Program (it may be incomplete if there were errors)
    Program* parseProgram();
    //this function starts parsing the whole program and returns its AST

private:
    std::vector<Token> toks; //the tokens that the parser reads
    ErrorReporter* errors; //this is a pointer to the object that reports syntax errors
    size_t pos; //this keeps the index of the current token
    int depth; //this keeps track of how deeply we are inside nested structures

    //---- working with tokens
    const Token& cur() const; //this returns the current token without changing the position
    const Token& prev() const; //this returns the previous token
    bool check(TokenType t) const; //this checks if the current token has the given type
    Token advance(); //this returns the current token and moves to the next one
    bool match(TokenType t); //this checks the current token and moves forward if it has the given type
    Token expect(TokenType t, const std::string& what); //this expects a token of the given type, otherwise reports an error
    void errorExpected(const std::string& what, bool afterPrevious); //this reports an error when the expected token is missing
    void softError(const Token& at, const std::string& msg); //this reports a syntax error without stopping the parsing
    void enterNesting(); //this increases the nesting depth and checks its limit
    void leaveNesting(); //this decreases the nesting depth

    //---- error recovery
    void synchronizeStmt(); //this skips tokens until it finds a safe place to continue parsing a statement
    void synchronizeTop(); //this skips tokens until it finds a safe place to continue parsing a top-level declaration

    //---- declarations
    Stmt* parseTopDecl(); //this parses a top-level declaration, such as a variable or function
    Stmt* parseFunctionRest(const Token& typeTok, const Token& nameTok); //this parses the rest of a function declaration after its return type and name
    Param* parseParam(); //this parses one function parameter
    Stmt* parseVarDecl(); //this parses a variable declaration
    Stmt* parseVarRest(const Token& typeTok, const Token& nameTok, bool consumeSemicolon = true); //this parses the rest of a variable declaration after its type and name
    Stmt* parseConstDecl(); //this parses a constant declaration
    Expr* parseInitializer(); //this parses the value used to initialize a variable or constant

    //---- statements
    Block* parseBlock(); //this parses a block of statements inside braces
    Stmt* parseStmt(); //this parses one statement
    Stmt* parseStmtBody(); //this parses the body of a statement, which may be a block or a single statement
    Stmt* parseIf(); //this parses an if statement, including its condition and branches
    Stmt* parseWhile(); //this parses a while loop
    Stmt* parseFor(); //this parses a for loop
    bool skipForHeader(size_t start); //error recovery for a broken for header
    Stmt* parseReturn(); //this parses a return statement
    Stmt* parsePrint(); //this parses a print statement
    Stmt* parseSimple(bool needSemicolon); //this parses a simple statement and optionally expects a semicolon

    //---- expressions (one function per precedence level)
    Expr* parseExpr(); //this parses an expression
    Expr* parseBinary(int level); //this parses a binary expression at the given precedence level
    Expr* parseUnary(); //this parses a unary expression
    Expr* parseUnaryBody(); //this parses the body of a unary expression
    Expr* parsePostfix(); //this parses postfix expressions, such as a++ or a function call
    Expr* parsePrimary(); //this parses a primary expression, such as a literal, identifier, or expression inside parentheses
};
