// Parser.cpp
#include "Parser.h"
#include <cstdlib>   //atoi

static const int MAX_DEPTH = 1000; //the maximum nesting depth

//helpers
static bool isTypeToken(TokenType t){ //this checks if the token is a type
    return t == KW_INT || t == KW_BOOL || t == KW_VOID;
}

static TypeKind toTypeKind(TokenType t){ //this converts a type token to its TypeKind
    if (t == KW_INT) return T_INT;
    if (t == KW_BOOL) return T_BOOL;
    return T_VOID;
}

static bool startsExpr(TokenType t){ //this checks if the token can be the beginning of an expression
    return t == KW_NOT || t == MINUS || t == INT_LIT || t == KW_TRUE ||
           t == KW_FALSE || t == IDENT || t == LPAREN;
}

static void setPos(Node* n, const Token& t){ //this sets the line and column of a node using a token
    n->line = t.line;
    n->col = t.col;
}

static std::string describeToken(const Token& t){ //this returns a readable description of a token
    if (t.type == END_OF_FILE) //if it is the end of the file, return this message
        return "end of file";

    return "'" + t.lexeme + "'"; //otherwise, return the token's text inside quotes
}

Parser::Parser(const std::vector<Token>& tokens, ErrorReporter* errorReporter){ //this is the constructor of the parser
    toks = tokens; //copy the tokens into the parser
    errors = errorReporter; //store the pointer to the error reporter
    pos = 0; //start from the first token
    depth = 0; //start with no nested structures

    //make sure the list ends with END_OF_FILE
    if (toks.empty() || toks[toks.size() - 1].type != END_OF_FILE){
        toks.push_back(makeToken(END_OF_FILE, "", 1, 1)); //add an EOF token to the end
    }
}

//token helpers
const Token& Parser::cur() const{ //this returns the current token without changing the position
    return toks[pos]; 
}

const Token& Parser::prev() const{ //this returns the previous token
    if (pos > 0) //if there is a previous token, return it
        return toks[pos - 1];

    return toks[0]; //otherwise, return the first token
}

bool Parser::check(TokenType t) const{ //this checks if the current token has the given type
    return cur().type == t; 
}

Token Parser::advance(){ //this returns the current token and moves to the next one
    Token t = cur(); //store the current token
    if(t.type != END_OF_FILE) //if it is not EOF, we move to the next token
        pos++;

    return t; //return the stored token
}

bool Parser::match(TokenType t){ //this checks the current token and consumes it if its type matches
    if(!check(t))  //if the current token does not match, we return false
        return false;

    advance(); //if it matches, move to the next token
    return true;
}

//reports "expected X but found Y". A missing ';' is reported right after the
//previous token, which is where the programmer has to add it
void Parser::errorExpected(const std::string& what, bool afterPrevious) { //this reports an error when an expected token is missing
    int l = cur().line;
    int c = cur().col;
    if (afterPrevious && pos > 0) { //if the error should be after the previous token
        l = prev().line; //use the previous token's line
        c = prev().col + (int)prev().lexeme.size(); //set the column to the end of the previous token
    }
    errors->report(ERR_SYNTAX, l, c, "expected " + what + " but found " + describeToken(cur())); //report what was expected and what we found
}

void Parser::softError(const Token& at, const std::string& msg) { //this reports a syntax error without stopping the parsing
    errors->report(ERR_SYNTAX, at.line, at.col, msg);
}

Token Parser::expect(TokenType t, const std::string& what) { //this expects the current token to have the given type
    if (check(t)) //if it matches, consume and return the token
        return advance();

    //otherwise, we report the expected token
    errorExpected(what, t == SEMI);
    throw ParseError(); //stop parsing this part
}

void Parser::enterNesting() { //this increases the nesting depth and checks its limit
    depth++; //increase the depth
    if (depth > MAX_DEPTH) { //if the depth is greater than the allowed limit
        depth--; //undo the increase
        softError(cur(), "nesting is too deep (limit is 1000 levels)");
        throw ParseError(); //stop parsing this part
    }
}

void Parser::leaveNesting() { //this decreases the nesting depth
    depth--; 
}

//--------------------------------------------------------- error recovery
//after an error inside a block: skip tokens until a new statement can start
//braces are counted, so a '}' that closes a nested block we are skipping is
//not mistaken for the end of the enclosing block
void Parser::synchronizeStmt() { //this skips tokens after an error inside a block to find a safe place to continue
    int braces = 0;  //this counts the braces inside the part we are skipping

    while (!check(END_OF_FILE)) { //continue until reach the end of the file
        TokenType t = cur().type;
        if (t == LBRACE) { //if find an opening brace
            braces++; //increase the number of open braces
            advance(); //consume the brace

        } else if (t == RBRACE) { //if find a closing brace
            if (braces == 0) //if it closes the enclosing block, stop without consuming it
                return;

            //otherwise, it closes a nested block we are skipping
            braces--;
            advance(); //consume the closing brace

            if (braces == 0) //if finished skipping the nested block, stop
                return; 

        } else if (t == SEMI) { //if find a semicolon
            advance(); //consume it
            if (braces == 0) //if we are not inside a nested block, stop here
                return;

        } else if (t == KW_IF || t == KW_WHILE || t == KW_FOR || t == KW_RETURN ||
                   t == KW_PRINT || t == KW_BREAK || t == KW_CONTINUE ||
                   t == KW_INT || t == KW_BOOL || t == KW_VOID || t == KW_FINAL) { //if find a token that can start a statement or declaration
            if (braces == 0) //if we are not inside a nested block, stop before this new statement
                return;

            //otherwise, consume the token while skipping the nested block
            advance();

        } else {
            advance(); //consume other tokens while looking for a safe place
        }
    }
}

//after an error at the top level: skip to the next declaration.
void Parser::synchronizeTop() { //this skips tokens after an error in a top-level declaration

    while (!check(END_OF_FILE)) { //continue until reach the end of the file
        TokenType t = cur().type;
        if (t == SEMI || t == RBRACE) { //if find a semicolon or closing brace
            advance(); //consume it
            return;

        } else if (t == LBRACE) { //if we find an opening brace
            int braces = 0; //this counts the braces in the function body we are skipping

            while (!check(END_OF_FILE)) { //continue until we reach the end of the file
                if (check(LBRACE)) { //if find an opening brace
                    braces++; 

                } else if (check(RBRACE)) { //if we find a closing brace
                    braces--;
                
                    if (braces == 0) { //if reached the end of the function body
                        advance(); //consume the closing brace
                        match(SEMI); //also consume a semicolon if there is one, for example after {1,2,3}
                        return;
                    }
                }
                advance(); //move to the next token
            }
            return; //stop if reached the end of the file
        } else if (t == KW_INT || t == KW_BOOL || t == KW_VOID || t == KW_FINAL) { //if we find the beginning of a new declaration
            return; //stop before the new declaration
        } else {
            advance(); //consume other tokens while looking for a safe place
        }
    }
}

//----------------------------------------------------------- declarations
Program* Parser::parseProgram() { //this parses the whole program and creates its Program node
    Program* prog = new Program(); //create the root node of the AST
    setPos(prog, cur());
    while (!check(END_OF_FILE)) {
        size_t start = pos; //save the current position
        int savedDepth = depth; //save the current nesting depth
        try {
            prog->decls.push_back(parseTopDecl()); //we parse a declaration and add it to the program
        } catch (ParseError&) {
            depth = savedDepth; //restore the nesting depth
            synchronizeTop(); //skip tokens until a safe place
            if (pos == start) //we move forward if parsing did not move
                advance();
        }
    }
    return prog;
}

//TopDecl -> final Type id = Expr ;   |   Type id ( function )   |   Type id ( variable )
Stmt* Parser::parseTopDecl() { //this parses a top-level declaration
    if (check(KW_FINAL))  //if it starts with final, we parse a constant
        return parseConstDecl();
    if (!isTypeToken(cur().type)) {
        errorExpected("a declaration (type or 'final')", false);
        throw ParseError();
    }
    Token typeTok = advance();
    Token nameTok = expect(IDENT, "identifier");
    //after "Type id": a '(' means function, anything else is a variable
    if (check(LPAREN)) 
        return parseFunctionRest(typeTok, nameTok);

    return parseVarRest(typeTok, nameTok);
}

//FunctionDecl: the part after "Type id":  ( params ) { body }
Stmt* Parser::parseFunctionRest(const Token& typeTok, const Token& nameTok) { //this parses the rest of a function declaration
    FunctionDecl* fn = new FunctionDecl();

    //store the return type and function name
    setPos(fn, typeTok);
    fn->retType = toTypeKind(typeTok.type);
    fn->name = nameTok.lexeme;
    expect(LPAREN, "'('");
    if (!check(RPAREN)) { //read the parameters if the list is not empty
        do {
            fn->params.push_back(parseParam());
        } while (match(COMMA));
    }
    expect(RPAREN, "')'");
    //the function body is a block of statements
    fn->body = parseBlock();
    return fn;
}

Param* Parser::parseParam() { //this parses a function parameter
    if (!isTypeToken(cur().type)) { //a parameter must start with a type
        errorExpected("a parameter type", false);
        throw ParseError();
    }
    Token typeTok = advance();
    Token nameTok = expect(IDENT, "parameter name");
    Param* p = new Param();

    //save the parameter's type and name
    setPos(p, typeTok);
    p->baseType = toTypeKind(typeTok.type);
    p->name = nameTok.lexeme;
    return p;
}

//VarDecl -> Type id VarRest
Stmt* Parser::parseVarDecl() { //this parses a variable declaration
    //read the type and variable name first
    Token typeTok = advance();
    Token nameTok = expect(IDENT, "identifier");

    //parse the optional array size and initializer
    return parseVarRest(typeTok, nameTok);
}

//VarRest -> [ '[' intlit ']' ] [ '=' Initializer ] ';'
Stmt* Parser::parseVarRest(const Token& typeTok, const Token& nameTok, bool consumeSemicolon) { //this parses the optional array size and initializer of a variable
    VarDecl* v = new VarDecl();

    //store the variable's type and name
    setPos(v, typeTok);
    v->baseType = toTypeKind(typeTok.type);
    v->name = nameTok.lexeme;
    if (match(LBRACK)) { //if there is a '[', this variable is an array
        Token size = expect(INT_LIT, "array size (integer literal)");
        v->isArray = true;
        v->arraySize = atoi(size.lexeme.c_str());
        expect(RBRACK, "']'");
    }
    if (match(ASSIGN)) //the initializer is optional for variable declarations
        v->init = parseInitializer();

    //Ordinary declarations consume their semicolon; a for-init leaves it to parseFor.
    if (consumeSemicolon) expect(SEMI, "';'");
    return v;
}

//ConstDecl -> final Type id = Expr ;
Stmt* Parser::parseConstDecl() { //this parses a constant declaration
    Token finalTok = advance();
    if (!isTypeToken(cur().type)) { //a constant declaration must have a type after 'final'
        errorExpected("a type after 'final'", false);
        throw ParseError();
    }
    Token typeTok = advance();
    Token nameTok = expect(IDENT, "identifier");
    ConstDecl* c = new ConstDecl();

    //save the constant's type and name
    setPos(c, finalTok);
    c->baseType = toTypeKind(typeTok.type);
    c->name = nameTok.lexeme;

    //constants must have an initializer
    expect(ASSIGN, "'=' (constants must be initialized)");
    c->init = parseExpr();
    expect(SEMI, "';'");
    return c;
}

//initializer -> Expr  |  '{' Expr { ',' Expr } '}'
Expr* Parser::parseInitializer() { //this parses a variable initializer
    if (!check(LBRACE)) //a normal initializer is just an expression
        return parseExpr();
    
    //otherwise, read a list of expressions inside braces
    InitList* list = new InitList();
    setPos(list, advance());
    do { //read the first element and any elements after commas
        list->elements.push_back(parseExpr());
    } while (match(COMMA));
    expect(RBRACE, "'}'");
    return list;
}

//------------------------------------------------------------- statements
//Block -> '{' { Stmt } '}'
Block* Parser::parseBlock() { //this parses a block of statements
    Token open = expect(LBRACE, "'{'");
    Block* b = new Block();
    setPos(b, open);
    while (!check(RBRACE) && !check(END_OF_FILE)) { //keep parsing statements until the block ends or the file ends
        size_t start = pos;
        int savedDepth = depth;
        try {
            b->stmts.push_back(parseStmt());
        } catch (ParseError&) { //restore the nesting depth after a syntax error
            depth = savedDepth;
            synchronizeStmt(); //skip tokens until parsing can continue at the next statement
            if (pos == start && !check(RBRACE) && !check(END_OF_FILE)) //make sure we move forward if recovery did not consume anything
                advance();   //progress
        }
    }
    expect(RBRACE, "'}'");
    return b;
}

Stmt* Parser::parseStmt() { //this tracks how deeply statements are nested
    enterNesting();
    Stmt* s = parseStmtBody();
    leaveNesting();
    return s;
}

//looks at the first token to decide which kind of statement follows
Stmt* Parser::parseStmtBody() { //this parses a statement based on its first token
    TokenType t = cur().type;

    //check for declarations and control-flow statements
    if (t == KW_INT || t == KW_BOOL || t == KW_VOID) 
        return parseVarDecl();
    if (t == KW_FINAL) 
        return parseConstDecl();
    if (t == KW_IF) 
        return parseIf();
    if (t == KW_WHILE) 
        return parseWhile();
    if (t == KW_FOR) 
        return parseFor();
    if (t == KW_RETURN) 
        return parseReturn();
    if (t == KW_PRINT) 
        return parsePrint();
    if (t == KW_BREAK) { //break and continue only need their keyword and a semicolon
        BreakStmt* s = new BreakStmt();
        setPos(s, advance());
        expect(SEMI, "';'");
        return s;
    }
    if (t == KW_CONTINUE) {
        ContinueStmt* s = new ContinueStmt();
        setPos(s, advance());
        expect(SEMI, "';'");
        return s;
    }
    //a statement can also be a block or an expression statement
    if (t == LBRACE) 
        return parseBlock();
    if (startsExpr(t)) 
        return parseSimple(true);

    //the current token does not start a valid statement
    errorExpected("a statement", false);
    throw ParseError();
}

//IfStmt -> if ( Expr ) Stmt [ else Stmt ]
Stmt* Parser::parseIf() { //this parses an if statement
    IfStmt* s = new IfStmt();
    setPos(s, advance());

    //read the condition inside parentheses
    expect(LPAREN, "'('");
    s->cond = parseExpr();
    expect(RPAREN, "')'");
    //parse the statement that runs when the condition is true
    s->thenBranch = parseStmt();
    //"dangling else": an else always belongs to the nearest if,
    //so if the next token is 'else' we simply take it
    if (match(KW_ELSE)) 
        s->elseBranch = parseStmt();
    return s;
}

Stmt* Parser::parseWhile() { //this parses a while loop
    WhileStmt* s = new WhileStmt();
    setPos(s, advance());

    //read the loop condition and then its body
    expect(LPAREN, "'('");
    s->cond = parseExpr();
    expect(RPAREN, "')'");
    s->body = parseStmt();
    return s;
}

//ForStmt -> for ( [init] ; [cond] ; [post] ) Stmt
//this checks the third part of a for loop, it must be  i = ...  or  i++  or  i--
static bool isValidForPost(Stmt* s) {
    if (s->kind == N_ASSIGN) { //an assignment like i = i + 1 is fine
        return true;
    }
    if (s->kind == N_EXPRSTMT) { //otherwise it must be an expression statement like i++
        Expr* e = static_cast<ExprStmt*>(s)->expr;
        if (e->kind == N_UNARY) {
            UnaryExpr* u = static_cast<UnaryExpr*>(e);
            bool isIncDec = u->isPostfix && (u->op == OP_INC || u->op == OP_DEC); //x++ or x--
            bool isVariable = u->operand->kind == N_IDENTIFIER || u->operand->kind == N_ARRAYACCESS; //it must be on a variable or an array element
            return isIncDec && isVariable;
        }
    }
    return false; //anything else, like 1 + 2, is not allowed
}


//finds the ')' that closes the for header and moves after it
bool Parser::skipForHeader(size_t start) {
    int parens = 1; //we are already inside one '('
    int braces = 0; //for array lists like = {1, 2}
    for (size_t i = start; toks[i].type != END_OF_FILE; i++) {
        TokenType t = toks[i].type;
        if (t == LPAREN) {
            parens++;
        } else if (t == RPAREN) {
            parens--;
            if (parens == 0) {
                pos = i + 1;
                return true;
            }
        } else if (t == LBRACE) {
            if (braces == 0 && toks[i - 1].type != ASSIGN)
                return false; //this is the body, so ')' is missing
            braces++;
        } else if (t == RBRACE) {
            if (braces == 0)
                return false;
            braces--;
        }
    }
    return false;
}

Stmt* Parser::parseFor() { //this parses a for loop
    ForStmt* f = new ForStmt();
    setPos(f, advance());
    expect(LPAREN, "'('");
    size_t headerStart = pos; //the first token inside the '(' of the for
    int savedDepth = depth;
    try {
        if (!check(SEMI)) { //the init part is optional
            if (isTypeToken(cur().type)) {
                // A for initializer is a VarDecl without its terminating semicolon.
                Token typeTok = advance();
                Token nameTok = expect(IDENT, "identifier");
                f->init = parseVarRest(typeTok, nameTok, false);
            } else { //otherwise, init must be an assignment like i = 0
                Token initTok = cur();
                f->init = parseSimple(false);
                if (f->init->kind != N_ASSIGN) {
                    softError(initTok, "for-loop initializer must be a declaration or an assignment");
                }
            }
        }
        expect(SEMI, "';'");

        //the condition is optional
        if (!check(SEMI))
            f->cond = parseExpr();
        expect(SEMI, "';'");

        //the post part is also optional
        if (!check(RPAREN)) {
            Token postTok = cur();
            f->post = parseSimple(false);
            if (!isValidForPost(f->post)) {
                softError(postTok, "for-loop update must be an assignment, 'x++' or 'x--'");
            }
        }
        expect(RPAREN, "')'");
    } catch (ParseError&) {
        //the error is already reported, we jump over the rest of the header
        depth = savedDepth;
        if (!skipForHeader(headerStart))
            throw; //there is no matching ')', use the normal recovery
    }

    f->body = parseStmt();
    return f;
}

Stmt* Parser::parseReturn() { //this parses a return statement
    ReturnStmt* s = new ReturnStmt();
    setPos(s, advance());

    if (!check(SEMI)) //a return statement may have a value or may be empty
        s->value = parseExpr();
    expect(SEMI, "';'");
    return s;
}

Stmt* Parser::parsePrint() { //this parses a print statement
    PrintStmt* s = new PrintStmt();
    setPos(s, advance());
    //print always takes an expression to output
    s->value = parseExpr();
    expect(SEMI, "';'");
    return s;
}

//SimpleStmt -> Expr [ '=' Expr ] [ ';' ]
//an assignment ("x = 5;") and an expression statement ("f(1);") both start
//with an expression. So we read an expression first; if '=' follows, it was
//the left side of an assignment
Stmt* Parser::parseSimple(bool needSemicolon) { //this parses an assignment or an expression statement
    //save the first token so we can use it as the statement's position
    Token start = cur();
    Expr* e = parseExpr();
    Stmt* result;
    if (check(ASSIGN)) { //if '=' follows the expression, this is an assignment
        advance(); 
        if (e->kind != N_IDENTIFIER && e->kind != N_ARRAYACCESS) { //only variables and array elements can be assigned to
            softError(start, "invalid assignment target: left side must be a variable "
                             "or an array element");
        }
        AssignStmt* a = new AssignStmt();
        setPos(a, start);
        a->target = e;
        a->value = parseExpr();
        result = a;
    } else { //otherwise, the expression is used as a statement by itself
        ExprStmt* s = new ExprStmt();
        setPos(s, start);
        s->expr = e;
        result = s;
    }

    //some statements, like the init and post parts of a for-loop, do not need a semicolon here
    if (needSemicolon) 
        expect(SEMI, "';'");
    return result;
}

//------------------------------------------------------------ expressions
Expr* Parser::parseExpr() { //this tracks nesting while parsing an expression
    enterNesting();
    Expr* e = parseBinary(0);
    leaveNesting();
    return e;
}

//precedence levels, from the lowest to the highest:
//  0: or   1: and   2: == !=   3: < > <= >=   4: + -   5: * / %
//then unary operators, then postfix, then primary expressions
//if the token t is a binary operator of this level, stores it in op
static bool operatorAtLevel(int level, TokenType t, Op& op) { //this checks if a token is an operator at the given precedence level
    //check whether the token is an operator at the current precedence level
    if (level == 0 && t == KW_OR) { 
        op = OP_OR; 
        return true; 
    }
    if (level == 1 && t == KW_AND) { 
        op = OP_AND; 
        return true; 
    }
    if (level == 2) {
        if (t == EQ) { 
            op = OP_EQ; 
            return true; 
        }
        if (t == NE) { 
            op = OP_NE; 
            return true; 
        }
    }
    if (level == 3) {
        if (t == LT) { 
            op = OP_LT; 
            return true; 
        }
        if (t == GT) { 
            op = OP_GT; 
            return true; 
        }
        if (t == LE) { 
            op = OP_LE; 
            return true; 
        }
        if (t == GE) { 
            op = OP_GE; 
            return true; 
        }
    }
    if (level == 4) {
        if (t == PLUS) { 
            op = OP_ADD; 
            return true; 
        }
        if (t == MINUS) { 
            op = OP_SUB; 
            return true; 
        }
    }
    if (level == 5) {
        if (t == STAR) { 
            op = OP_MUL; 
            return true; 
        }
        if (t == SLASH) { 
            op = OP_DIV; 
            return true; 
        }
        if (t == PERCENT) { 
            op = OP_MOD; 
            return true; 
        }
    }
    return false; //the token is not an operator at this level
}

//reads  operand { operator operand }  for one precedence level
//the loop makes the operators left-associative: a - b - c = (a - b) - c
Expr* Parser::parseBinary(int level) {
    if (level == 6) //after all binary precedence levels, parse unary expressions
        return parseUnary();

    Expr* left = parseBinary(level + 1);
    Op op = OP_ADD;
    int added = 0; //every operator makes the tree one level deeper
    while (operatorAtLevel(level, cur().type, op)) {
        enterNesting();
        added++;
        Token opTok = advance();
        BinaryExpr* b = new BinaryExpr();
        setPos(b, opTok);
        b->op = op;
        b->lhs = left;
        b->rhs = parseBinary(level + 1);
        left = b;
    }
    depth -= added;
    return left;
}

Expr* Parser::parseUnary() { //this tracks nesting while parsing a unary expression
    enterNesting();
    Expr* e = parseUnaryBody();
    leaveNesting();
    return e;
}

//UnaryExpr -> ( not | - ) UnaryExpr | PostfixExpr
Expr* Parser::parseUnaryBody() { //this parses a unary expression or a postfix expression
    if (check(KW_NOT) || check(MINUS)) {
        Token opTok = advance();
        UnaryExpr* u = new UnaryExpr();
        setPos(u, opTok);
        if (opTok.type == KW_NOT) //store which unary operation was used
            u->op = OP_NOT;

        else 
            u->op = OP_NEG;

        //unary operators can be followed by another unary expression
        u->operand = parseUnary();
        return u;
    } 
    return parsePostfix(); //if there is no unary operator, parse a postfix expression
}

//PostfixExpr -> Primary { ++ | -- }
Expr* Parser::parsePostfix() {
    Expr* p = parsePrimary();
    int added = 0; //same depth limit for long x++ ++ ++ chains
    while (check(INC) || check(DEC)) {
        enterNesting();
        added++;
        Token opTok = advance();
        UnaryExpr* u = new UnaryExpr();
        setPos(u, opTok);
        if (opTok.type == INC)
            u->op = OP_INC;
        else
            u->op = OP_DEC;
        u->isPostfix = true;
        u->operand = p;
        p = u;
    }
    depth -= added;
    return p;
}

//Primary -> intlit | true | false | id | id ( args ) | id [ Expr ] | ( Expr )
Expr* Parser::parsePrimary() { //this parses a primary expression
    Token t = cur();
    if (t.type == INT_LIT) { //integer literal: convert its text to an integer value
        advance();
        Literal* l = new Literal();
        setPos(l, t);
        l->intValue = atoi(t.lexeme.c_str());
        return l;
    }
    if (t.type == KW_TRUE || t.type == KW_FALSE) { //boolean literal: store whether it is true or false
        advance();
        Literal* l = new Literal();
        setPos(l, t);
        l->isBool = true;
        l->boolValue = (t.type == KW_TRUE);
        return l;
    }
    if (t.type == IDENT) {
        advance();
        if (match(LPAREN)) { //an identifier followed by '(' is a function call
            CallExpr* c = new CallExpr();
            setPos(c, t);
            c->callee = t.lexeme;
            if (!check(RPAREN)) { //read the arguments if the call has any
                do {
                    c->args.push_back(parseExpr());
                } while (match(COMMA));
            }
            expect(RPAREN, "')'");
            return c;
        }
        if (match(LBRACK)) { //an identifier followed by '[' is an array access
            ArrayAccess* a = new ArrayAccess();
            setPos(a, t);
            a->name = t.lexeme;
            a->index = parseExpr();
            expect(RBRACK, "']'");
            return a;
        }
        //otherwise, this is a regular identifier
        Identifier* id = new Identifier();
        setPos(id, t);
        id->name = t.lexeme;
        return id;
    }
    if (t.type == LPAREN) { //parentheses only group an expression; they do not create a node
        //parentheses only group; they do not create a node
        advance();
        Expr* e = parseExpr();
        expect(RPAREN, "')'");
        return e;
    }
    //the current token does not match any kind of primary expression
    errorExpected("an expression", false);
    throw ParseError();
}