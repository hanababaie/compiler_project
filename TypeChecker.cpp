// This file checks the types and other semantic rules of the program
// it uses the AST and the symbol table to find semantic errors
#include "TypeChecker.h"

// these functions put quotes around names and types in error messages
static std::string quote(const std::string& s) { return "'" + s + "'"; }
static std::string quoteType(const Type& t) { return "'" + t.toString() + "'"; }

// Compile-time evaluation
// This function tries to calculate the value of a constant expression
// True is treated as 1 and false as 0
// If the expression is not constant or has division by zero, it returns false
static bool tryEval(Expr* e, long long& out) {
    switch (e->kind) {
        case N_LITERAL: {
            // literals already have a value, so we can use it directly
            Literal* l = static_cast<Literal*>(e);
            if (l->isBool) out = l->boolValue ? 1 : 0;
            else out = l->intValue;
            return true;
        }
        case N_IDENTIFIER: {
            // a constant identifier can also be used in a constant expression
            Identifier* id = static_cast<Identifier*>(e);
            if (id->symbol != NULL && id->symbol->kind == SYM_CONSTANT && id->symbol->hasConstValue) {
                out = id->symbol->constValue;
                return true;
            }
            return false;
        }
        case N_UNARY: {
            // Calculate unary operations like minus and not
            UnaryExpr* u = static_cast<UnaryExpr*>(e);
            if (u->isPostfix || !tryEval(u->operand, out)) return false;
            if (u->op == OP_NEG) { out = -out; return true; }
            if (u->op == OP_NOT) { out = !out; return true; }
            return false;
        }
        case N_BINARY: {
            // First calculate both sides, then apply the operator
            BinaryExpr* b = static_cast<BinaryExpr*>(e);
            long long l, r;
            if (!tryEval(b->lhs, l) || !tryEval(b->rhs, r)) return false;
            switch (b->op) {
                case OP_ADD: out = l + r; return true;
                case OP_SUB: out = l - r; return true;
                case OP_MUL: out = l * r; return true;
                case OP_DIV: if (r == 0) return false; out = l / r; return true;
                case OP_MOD: if (r == 0) return false; out = l % r; return true;
                case OP_LT: out = l < r; return true;
                case OP_GT: out = l > r; return true;
                case OP_LE: out = l <= r; return true;
                case OP_GE: out = l >= r; return true;
                case OP_EQ: out = l == r; return true;
                case OP_NE: out = l != r; return true;
                case OP_AND: out = l && r; return true;
                case OP_OR: out = l || r; return true;
                default: return false;
            }
        }
        default:
            return false;
    }
}

// helpers
// These are the general functions used by the type checker
TypeChecker::TypeChecker(SymbolTable* symbolTable, ErrorReporter* errorReporter) {
    // Save the objects that the type checker needs
    symbols = symbolTable;
    errors = errorReporter;
    currentFunction = NULL;
    loopDepth = 0;
}

void TypeChecker::error(Node* n, const std::string& msg) {
    // report the error using the node position
    errors->report(ERR_SEMANTIC, n->line, n->col, msg);
}

void TypeChecker::warn(Node* n, const std::string& msg) {
    // report a warning using the node position
    errors->warning(ERR_SEMANTIC, n->line, n->col, msg);
}

// This saves the name and position of a variable or constant declared later
static void rememberDeclaredName(std::map<std::string, Position>& m, Stmt* s) {
    std::string name;
    // get the name only when this statement declares a variable or constant
    if (s->kind == N_VARDECL) name = static_cast<VarDecl*>(s)->name;
    else if (s->kind == N_CONSTDECL) name = static_cast<ConstDecl*>(s)->name;
    else return;
    if (m.find(name) == m.end()) {
        Position p;
        p.line = s->line;
        p.col = s->col;
        m[name] = p;
    }
}

// This opens a new scope and saves declarations that appear later in it
void TypeChecker::pushScope(const std::vector<Stmt*>* stmts) {
    symbols->enterScope(); // start a new scope in the symbol table
    std::map<std::string, Position> later;
    pending.push_back(later); // Keep the declarations for this scope
    if (stmts == NULL) return;
    // Save the names of declarations in this block
    for (size_t i = 0; i < stmts->size(); i++) {
        rememberDeclaredName(pending.back(), (*stmts)[i]);
    }
}

void TypeChecker::popScope() {
    // leave the current scope in both lists
    symbols->exitScope();
    pending.pop_back();
}

// This checks the body of if, while or for; a single statement also gets a scope
void TypeChecker::checkBody(Stmt* s) {
    // a block already creates its own scope
    if (s->kind == N_BLOCK) {
        checkStmt(s);
        return;
    }
    pushScope(NULL);
    checkStmt(s);
    popScope();
}

// This checks an expression that must have a value; a void call cannot be used here
Type TypeChecker::value(Expr* e) {
    checkExpr(e);
    // a void function does not return a value
    if (e->type.kind == T_VOID) {
        std::string who = "call";
        if (e->kind == N_CALL) who = static_cast<CallExpr*>(e)->callee;
        error(e, "void function " + quote(who) + " used as a value");
        e->type = Type(T_ERROR);
    }
    return e->type;
}

// This looks for a name in the symbol table and reports an error if it is missing
Symbol* TypeChecker::resolve(const std::string& name, Node* at, bool isCall) {
    Symbol* s = symbols->lookup(name); // search in the current and outer scopes
    if (s != NULL) return s;
    // if it was not found, check whether it is declared later in an open scope
    for (int i = (int)pending.size() - 1; i >= 0; i--) {
        std::map<std::string, Position>::iterator it = pending[i].find(name);
        if (it != pending[i].end()) {
            error(at, quote(name) + " is used before its declaration (declared later at line " +
                      std::to_string(it->second.line) + ")");
            return NULL;
        }
    }
    if (isCall) error(at, "call to undeclared function " + quote(name));
    else error(at, "use of undeclared identifier " + quote(name));
    return NULL;
}

// This adds a name to the current scope and reports if it was already declared
Symbol* TypeChecker::declareSymbol(Node* at, const Symbol& proto) {
    Symbol sym = proto; // Make a copy before adding the source position
    sym.line = at->line;
    sym.col = at->col;
    Symbol* s = symbols->declare(sym);
    if (s == NULL) {
        Symbol* previous = symbols->lookupCurrentScope(proto.name);
        int previousLine = 0;
        if (previous != NULL) previousLine = previous->line;
        error(at, "redefinition of " + quote(proto.name) +
                  " in the same scope (previously declared at line " +
                  std::to_string(previousLine) + ")");
    }
    return s;
}

// This checks whether an expression contains only constant values and operations
bool TypeChecker::isConstExpr(Expr* e) {
    if (e->kind == N_LITERAL) return true;
    if (e->kind == N_IDENTIFIER) {
        Identifier* id = static_cast<Identifier*>(e);
        return id->symbol != NULL && id->symbol->kind == SYM_CONSTANT;
    }
    if (e->kind == N_UNARY) {
        UnaryExpr* u = static_cast<UnaryExpr*>(e);
        return !u->isPostfix && isConstExpr(u->operand);
    }
    if (e->kind == N_BINARY) {
        BinaryExpr* b = static_cast<BinaryExpr*>(e);
        return isConstExpr(b->lhs) && isConstExpr(b->rhs);
    }
    return false;
}

// This checks if a statement always returns from the function
bool TypeChecker::alwaysReturns(Stmt* s) {
    if (s == NULL) return false;
    if (s->kind == N_RETURN) return true;
    if (s->kind == N_BLOCK) {
        // Check the statements inside the block
        Block* b = static_cast<Block*>(s);
        for (size_t i = 0; i < b->stmts.size(); i++) {
            if (alwaysReturns(b->stmts[i])) return true;
        }
        return false;
    }
    if (s->kind == N_IF) {
        // both branches must return, and an else branch must exist
        IfStmt* i = static_cast<IfStmt*>(s);
        return i->elseBranch != NULL && alwaysReturns(i->thenBranch) && alwaysReturns(i->elseBranch);
    }
    return false;
}

// program
// this part starts semantic checking for the whole program
void TypeChecker::check(Program* n) {
    // save global names so we can detect use before declaration
    std::map<std::string, Position> globalNames;
    pending.push_back(globalNames);
    for (size_t i = 0; i < n->decls.size(); i++) {
        rememberDeclaredName(pending.back(), n->decls[i]);
    }

    // First, save all function names and parameter types
    // This lets functions call other functions declared later in the file
    for (size_t i = 0; i < n->decls.size(); i++) {
        if (n->decls[i]->kind != N_FUNCTION) continue;
        FunctionDecl* f = static_cast<FunctionDecl*>(n->decls[i]);
        Symbol s;
        s.name = f->name;
        s.kind = SYM_FUNCTION;
        s.type = Type(f->retType);
        for (size_t k = 0; k < f->params.size(); k++) {
            if (f->params[k]->baseType == T_VOID) s.paramTypes.push_back(Type(T_ERROR));
            else s.paramTypes.push_back(Type(f->params[k]->baseType));
        }
        f->symbol = declareSymbol(f, s);
    }

    Symbol* mainSym = symbols->lookup("main");
    if (mainSym == NULL || mainSym->kind != SYM_FUNCTION) {
        warn(n, "program has no 'main' function");
    } else if (mainSym->type.kind != T_INT || !mainSym->paramTypes.empty()) {
        warn(n, "'main' is expected to be declared as 'int main()'");
    }

    // Now check all declarations in the order they appear in the source code
    for (size_t i = 0; i < n->decls.size(); i++) {
        checkStmt(n->decls[i]);
    }
    pending.pop_back();
}

// Declarations
// These functions check variables, constants, parameters and functions
void TypeChecker::checkStmt(Stmt* s) {
    // Choose the right function based on the kind of statement
    switch (s->kind) {
        case N_VARDECL: checkVarDecl(static_cast<VarDecl*>(s)); break;
        case N_CONSTDECL: checkConstDecl(static_cast<ConstDecl*>(s)); break;
        case N_FUNCTION: checkFunction(static_cast<FunctionDecl*>(s)); break;
        case N_BLOCK: checkBlock(static_cast<Block*>(s)); break;
        case N_ASSIGN: checkAssign(static_cast<AssignStmt*>(s)); break;
        case N_EXPRSTMT: checkExpr(static_cast<ExprStmt*>(s)->expr); break;
        case N_IF: checkIf(static_cast<IfStmt*>(s)); break;
        case N_WHILE: checkWhile(static_cast<WhileStmt*>(s)); break;
        case N_FOR: checkFor(static_cast<ForStmt*>(s)); break;
        case N_RETURN: checkReturn(static_cast<ReturnStmt*>(s)); break;
        case N_PRINT: value(static_cast<PrintStmt*>(s)->value); break;
        case N_BREAK:
            if (loopDepth == 0) error(s, "'break' outside of a loop");
            break;
        case N_CONTINUE:
            if (loopDepth == 0) error(s, "'continue' outside of a loop");
            break;
        default:
            break;
    }
}

void TypeChecker::checkVarDecl(VarDecl* n) {
    // Create the type written in the variable declaration
    Type declared(n->baseType, n->isArray, n->arraySize);
    bool bad = false;   // true if the declaration has an error
    if (n->baseType == T_VOID) {
        error(n, "variable " + quote(n->name) + " cannot have type 'void'");
        bad = true;
    }
    if (n->isArray && n->arraySize <= 0) {
        error(n, "array " + quote(n->name) + " must have a positive size");
        bad = true;
    }

    if (n->init != NULL) {
        if (n->init->kind == N_INITLIST) {
            // This is an array initializer, for example: int a[3] = {1, 2, 3};
            InitList* list = static_cast<InitList*>(n->init);
            list->type = declared;
            if (!n->isArray) {
                error(list, quote(n->name) + " is not an array; an initializer list cannot be used");
            }
            for (size_t i = 0; i < list->elements.size(); i++) {
                Expr* e = list->elements[i]; // check each array element
                Type t = value(e);
                if (n->isArray && !bad && !t.isError() && !t.equals(Type(n->baseType))) {
                    error(e, "array element initializer has type " + quoteType(t) +
                             ", expected " + quoteType(Type(n->baseType)));
                }
                if (symbols->inGlobalScope() && !t.isError() && !isConstExpr(e)) {
                    error(e, "initializer of a global variable must be a constant expression");
                }
            }
            if (n->isArray && n->arraySize > 0 && list->elements.size() > (size_t)n->arraySize) {
                error(list, "too many initializers for array " + quote(n->name) + ": size is " +
                            std::to_string(n->arraySize) + " but " +
                            std::to_string(list->elements.size()) + " values were given");
            }
        } else {
            // This is a normal variable initializer, for example: int x = 5;
            Type t = value(n->init);
            if (n->isArray) {
                error(n->init, "array " + quote(n->name) + " must be initialized with a list {...}");
            } else if (!bad && !t.isError() && !t.equals(declared)) {
                error(n->init, "cannot initialize variable " + quote(n->name) + " of type " +
                               quoteType(declared) + " with a value of type " + quoteType(t));
            }
            if (symbols->inGlobalScope() && !t.isError() && !isConstExpr(n->init)) {
                error(n->init, "initializer of a global variable must be a constant expression");
            }
        }
    }

    Symbol s;
    s.name = n->name;
    s.kind = SYM_VARIABLE;
    if (bad) s.type = Type(T_ERROR);
    else s.type = declared;
    s.hasInit = (n->init != NULL);
    // add the variable after checking its initializer
    n->symbol = declareSymbol(n, s);
}

void TypeChecker::checkConstDecl(ConstDecl* n) {
    // Constants must have a valid type and an initializer
    bool bad = (n->baseType == T_VOID);
    if (bad) error(n, "constant " + quote(n->name) + " cannot have type 'void'");
    Type declared(n->baseType);
    Type t = value(n->init);
    if (!bad && !t.isError() && !t.equals(declared)) {
        error(n->init, "cannot initialize constant " + quote(n->name) + " of type " +
                       quoteType(declared) + " with a value of type " + quoteType(t));
    }
    if (symbols->inGlobalScope() && !t.isError() && !isConstExpr(n->init)) {
        error(n->init, "initializer of a global constant must be a constant expression");
    }

    Symbol s;
    s.name = n->name;
    s.kind = SYM_CONSTANT;
    if (bad) s.type = Type(T_ERROR);
    else s.type = declared;
    s.hasInit = true;
    long long v;
    // Save the value if the constant expression can be calculated
    if (!bad && tryEval(n->init, v)) {
        s.hasConstValue = true;
        s.constValue = v;
    }
    n->symbol = declareSymbol(n, s);
}

void TypeChecker::checkParam(Param* n) {
    // add the function parameter to the current scope
    bool bad = (n->baseType == T_VOID);
    if (bad) error(n, "parameter " + quote(n->name) + " cannot have type 'void'");
    Symbol s;
    s.name = n->name;
    s.kind = SYM_PARAMETER;
    if (bad) s.type = Type(T_ERROR);
    else s.type = Type(n->baseType);
    s.hasInit = true;
    n->symbol = declareSymbol(n, s);
}

void TypeChecker::checkFunction(FunctionDecl* n) {
    // Remember which function is being checked
    currentFunction = n;
    loopDepth = 0;
    // Parameters and local variables use the same scope
    // so a local variable cannot have the same name as a parameter
    pushScope(&n->body->stmts);
    for (size_t i = 0; i < n->params.size(); i++) checkParam(n->params[i]);
    for (size_t i = 0; i < n->body->stmts.size(); i++) checkStmt(n->body->stmts[i]);
    popScope();
    // a non-void function should return a value on every path
    if (n->retType != T_VOID && !alwaysReturns(n->body)) {
        warn(n, "control may reach the end of non-void function " + quote(n->name) +
                " without returning a value");
    }
    currentFunction = NULL;
}

// Statements
// These functions check assignments, conditions, loops and return statements
void TypeChecker::checkBlock(Block* n) {
    // every block has its own scope
    pushScope(&n->stmts);
    for (size_t i = 0; i < n->stmts.size(); i++) checkStmt(n->stmts[i]);
    popScope();
}

void TypeChecker::checkAssign(AssignStmt* n) {
    // Check the left side and the value being assigned
    checkExpr(n->target);
    Type v = value(n->value);

    Symbol* sym = NULL;
    std::string name;
    if (n->target->kind == N_IDENTIFIER) {
        Identifier* id = static_cast<Identifier*>(n->target);
        sym = id->symbol;
        name = id->name;
    } else if (n->target->kind == N_ARRAYACCESS) {
        ArrayAccess* a = static_cast<ArrayAccess*>(n->target);
        sym = a->symbol;
        name = a->name;
    }

    // Constants cannot be changed after they are declared
    if (sym != NULL && sym->kind == SYM_CONSTANT) {
        error(n, "cannot assign to constant " + quote(name));
    }
    if (!n->target->type.isError() && !v.isError() && !n->target->type.equals(v)) {
        error(n->value, "cannot assign a value of type " + quoteType(v) + " to " + quote(name) +
                        " of type " + quoteType(n->target->type));
    }
}

void TypeChecker::checkIf(IfStmt* n) {
    // The if condition must be a boolean value
    Type t = value(n->cond);
    if (!t.isError() && !t.isBool()) {
        error(n->cond, "condition of 'if' must be bool, got " + quoteType(t));
    }
    checkBody(n->thenBranch);
    if (n->elseBranch != NULL) checkBody(n->elseBranch);
}

void TypeChecker::checkWhile(WhileStmt* n) {
    // Check the condition and then check the loop body
    Type t = value(n->cond);
    if (!t.isError() && !t.isBool()) {
        error(n->cond, "condition of 'while' must be bool, got " + quoteType(t));
    }
    loopDepth++;
    checkBody(n->body);
    loopDepth--;
}

void TypeChecker::checkFor(ForStmt* n) {
    // The for loop has its own scope for the loop variable
    pushScope(NULL);   // the loop variable lives in its own scope
    if (n->init != NULL) checkStmt(n->init);
    if (n->cond != NULL) {
        Type t = value(n->cond);
        if (!t.isError() && !t.isBool()) {
            error(n->cond, "condition of 'for' must be bool, got " + quoteType(t));
        }
    }
    if (n->post != NULL) checkStmt(n->post);
    loopDepth++;
    checkBody(n->body);
    loopDepth--;
    popScope();
}

void TypeChecker::checkReturn(ReturnStmt* n) {
    // Check the returned value against the function return type
    if (currentFunction == NULL) return;
    Type ret(currentFunction->retType);
    if (ret.kind == T_VOID) {
        if (n->value != NULL) {
            checkExpr(n->value);
            error(n, "void function " + quote(currentFunction->name) + " cannot return a value");
        }
    } else if (n->value == NULL) {
        error(n, "function " + quote(currentFunction->name) + " must return a value of type " +
                 quoteType(ret));
    } else {
        Type t = value(n->value);
        if (!t.isError() && !t.equals(ret)) {
            error(n->value, "return type mismatch in function " + quote(currentFunction->name) +
                            ": expected " + quoteType(ret) + " but got " + quoteType(t));
        }
    }
}

// Expressions
// These functions check expressions and set their types
void TypeChecker::checkExpr(Expr* e) {
    // Choose the expression checker based on its kind
    switch (e->kind) {
        case N_LITERAL: {
            Literal* l = static_cast<Literal*>(e);
            if (l->isBool) l->type = Type(T_BOOL);
            else l->type = Type(T_INT);
            break;
        }
        case N_IDENTIFIER: checkIdentifier(static_cast<Identifier*>(e)); break;
        case N_ARRAYACCESS: checkArrayAccess(static_cast<ArrayAccess*>(e)); break;
        case N_CALL: checkCall(static_cast<CallExpr*>(e)); break;
        case N_UNARY: checkUnary(static_cast<UnaryExpr*>(e)); break;
        case N_BINARY: checkBinary(static_cast<BinaryExpr*>(e)); break;
        case N_INITLIST: checkInitList(static_cast<InitList*>(e)); break;
        default: break;
    }
}

void TypeChecker::checkIdentifier(Identifier* n) {
    // Find the identifier and get its type
    Symbol* s = resolve(n->name, n, false);
    n->symbol = s;
    n->type = Type(T_ERROR);
    if (s == NULL) return;
    if (s->kind == SYM_FUNCTION) {
        error(n, quote(n->name) + " is a function and cannot be used as a value");
        return;
    }
    if (s->type.isArray) {
        error(n, "array " + quote(n->name) + " cannot be used without an index");
        return;
    }
    n->type = s->type;
}

void TypeChecker::checkArrayAccess(ArrayAccess* n) {
    // Find the array and check the index type
    Symbol* s = resolve(n->name, n, false);
    n->symbol = s;
    n->type = Type(T_ERROR);
    Type index = value(n->index);
    if (!index.isError() && !index.isInt()) {
        error(n->index, "array index must be int, got " + quoteType(index));
    }
    if (s == NULL) return;
    if (s->kind == SYM_FUNCTION) {
        error(n, quote(n->name) + " is a function, not an array");
        return;
    }
    if (!s->type.isArray) {
        if (!s->type.isError()) {
            error(n, quote(n->name) + " is not an array and cannot be indexed");
        }
        return;
    }
    n->type = Type(s->type.kind);   // The type of one element
    // if the index is a constant, check that it is inside the array
    long long v;
    if (index.isInt() && s->type.arraySize > 0 && tryEval(n->index, v) &&
        (v < 0 || v >= s->type.arraySize)) {
        error(n->index, "array index " + std::to_string(v) + " is out of bounds for " +
                        quote(n->name) + " (size " + std::to_string(s->type.arraySize) + ")");
    }
}

void TypeChecker::checkCall(CallExpr* n) {
    // Find the function and check all arguments
    Symbol* s = resolve(n->callee, n, true);
    for (size_t i = 0; i < n->args.size(); i++) value(n->args[i]);
    n->symbol = s;
    n->type = Type(T_ERROR);
    if (s == NULL) return;
    if (s->kind != SYM_FUNCTION) {
        error(n, quote(n->callee) + " is not a function");
        return;
    }
    n->type = s->type;   // The value of a call has the function's return type
    // The number of arguments must match the number of parameters
    if (n->args.size() != s->paramTypes.size()) {
        error(n, "function " + quote(n->callee) + " expects " +
                 std::to_string(s->paramTypes.size()) + " argument(s) but " +
                 std::to_string(n->args.size()) + " were given");
        return;
    }
    for (size_t i = 0; i < n->args.size(); i++) {
        // Compare each argument type with its parameter type
        const Type& argType = n->args[i]->type;
        const Type& paramType = s->paramTypes[i];
        if (!argType.isError() && !paramType.isError() && !argType.equals(paramType)) {
            error(n->args[i], "argument " + std::to_string(i + 1) + " of call to " +
                              quote(n->callee) + ": expected " + quoteType(paramType) +
                              " but got " + quoteType(argType));
        }
    }
}

void TypeChecker::checkUnary(UnaryExpr* n) {
    // First check the type of the operand
    Type t = value(n->operand);
    n->type = Type(T_ERROR);

    if (n->op == OP_INC || n->op == OP_DEC) {
        // ++ and -- can only be used with a variable or an array element
        Symbol* sym = NULL;
        std::string name;
        if (n->operand->kind == N_IDENTIFIER) {
            Identifier* id = static_cast<Identifier*>(n->operand);
            sym = id->symbol;
            name = id->name;
        } else if (n->operand->kind == N_ARRAYACCESS) {
            ArrayAccess* a = static_cast<ArrayAccess*>(n->operand);
            sym = a->symbol;
            name = a->name;
        } else {
            error(n, std::string("operand of '") + opName(n->op) +
                     "' must be a variable or array element");
            return;
        }
        if (t.isError()) return;
        if (!t.isInt()) {
            error(n, std::string("'") + opName(n->op) + "' requires an int operand, got " + quoteType(t));
            return;
        }
        if (sym != NULL && sym->kind == SYM_CONSTANT) {
            error(n, "cannot modify constant " + quote(name));
            return;
        }
        n->type = Type(T_INT);
        return;
    }

    if (t.isError()) return;
    if (n->op == OP_NOT) {
        if (!t.isBool()) error(n, "operator 'not' requires a bool operand, got " + quoteType(t));
        else n->type = Type(T_BOOL);
    } else {   // this is the unary minus operation
        if (!t.isInt()) error(n, "unary '-' requires an int operand, got " + quoteType(t));
        else n->type = Type(T_INT);
    }
}

void TypeChecker::checkBinary(BinaryExpr* n) {
    // Check the types of the left and right operands
    Type l = value(n->lhs);
    Type r = value(n->rhs);
    n->type = Type(T_ERROR);
    if (l.isError() || r.isError()) return;   // One of the operands already has an error
    std::string op = opName(n->op);
    std::string got = "got " + quoteType(l) + " and " + quoteType(r);

    // Check which types are allowed for this operator
    switch (n->op) {
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_MOD:
            if (!l.isInt() || !r.isInt()) {
                error(n, "operator '" + op + "' requires int operands, " + got);
                return;
            }
            n->type = Type(T_INT);
            if (n->op == OP_DIV || n->op == OP_MOD) {
                long long v;
                if (tryEval(n->rhs, v) && v == 0) error(n->rhs, "division by zero");
            }
            return;
        case OP_LT: case OP_GT: case OP_LE: case OP_GE:
            if (!l.isInt() || !r.isInt()) {
                error(n, "operator '" + op + "' requires int operands, " + got);
                return;
            }
            n->type = Type(T_BOOL);
            return;
        case OP_EQ: case OP_NE:
            if (!l.equals(r)) {
                error(n, "operator '" + op + "' requires operands of the same type, " + got);
                return;
            }
            n->type = Type(T_BOOL);
            return;
        case OP_AND: case OP_OR:
            if (!l.isBool() || !r.isBool()) {
                error(n, "operator '" + op + "' requires bool operands, " + got);
                return;
            }
            n->type = Type(T_BOOL);
            return;
        default:
            return;
    }
}

void TypeChecker::checkInitList(InitList* n) {
    // an initializer list is only valid when it belongs to an array declaration
    for (size_t i = 0; i < n->elements.size(); i++) value(n->elements[i]);
    error(n, "an initializer list can only be used to initialize an array");
    n->type = Type(T_ERROR);
}
