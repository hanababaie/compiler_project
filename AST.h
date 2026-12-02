// AST.h is for the abstract syntax tree and it is the the tree the Parser builds

//every node is a struct that starts from the base struct Node.
//every node has a kind To find out what a node really is,
//look at node->kind, then convert the pointer with static_cast
//like if (e->kind == N_BINARY){BinaryExpr* b = static_cast<BinaryExpr*>(e)}
//create nodes with new. every node remembers itself in a list, and freeAllNodes() deletes them all.
//The Type Checker fills in type and symbol(names).

//the node relations
// struct Node{ ... };
// struct Expr : Node{ ... };
// struct Stmt : Node{ ... };
// struct Program : Node{...};


#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct Symbol;

//the types we have
enum TypeKind { T_INT, T_BOOL, T_VOID, T_ERROR };

struct Type {
    //so each time has a name and a flag to show if it is an array and arary size
    TypeKind kind;
    bool isArray;
    int arraySize;

    Type(){ //this is the default constructor
        kind = T_ERROR; 
        isArray = false; 
        arraySize = 0; 
    }
    Type(TypeKind k){ //constructor when we only mention the type
        kind = k; 
        isArray = false; 
        arraySize = 0; 
    }
    Type(TypeKind k, bool array, int size){ //the comeplted constructor
        kind = k; 
        isArray = array; 
        arraySize = size; 
    }

    bool isError() const{  //toc check if the type is error or int or bool
        return kind == T_ERROR; 
    }
    bool isInt() const{ 
        return kind == T_INT && !isArray; 
    }
    bool isBool() const{ 
        return kind == T_BOOL && !isArray; 
    }

    //here we check if the items have the same type(the size of an array does not matter)
    bool equals(const Type& other) const{
        return kind == other.kind && isArray == other.isArray;
    }

    std::string toString() const { //this just make the type into a string
        std::string s = "<error>";
        if(kind == T_INT){ 
            s = "int";
        }
        else if(kind == T_BOOL){ 
            s = "bool";
        }
        else if (kind == T_VOID){ 
            s = "void";
        }
        if(isArray){ 
            s += "[]";
        }
        return s;
    }
};

//operators
enum Op {
    OP_ADD, 
    OP_SUB, 
    OP_MUL, 
    OP_DIV, 
    OP_MOD,
    OP_LT, 
    OP_GT, 
    OP_LE, 
    OP_GE, 
    OP_EQ, 
    OP_NE,
    OP_AND, 
    OP_OR,
    OP_NOT, 
    OP_NEG,     //negative
    OP_INC,     //++ and --
    OP_DEC      
};
//we declare them here and implement in .cpp file
const char* opName(Op op);
const char* typeKindName(TypeKind k);

//node kinds
enum NodeKind{ //each node identifies a kind,so that we can use it later to check their kind
    N_PROGRAM, 
    N_VARDECL, 
    N_CONSTDECL, 
    N_PARAM, 
    N_FUNCTION, 
    N_BLOCK,
    N_ASSIGN, 
    N_EXPRSTMT, 
    N_IF, 
    N_WHILE, 
    N_FOR, 
    N_RETURN, 
    N_PRINT,
    N_BREAK, 
    N_CONTINUE,
    N_LITERAL, //like this one identifies a literal
    N_IDENTIFIER, 
    N_ARRAYACCESS, 
    N_CALL, 
    N_UNARY, 
    N_BINARY,
    N_INITLIST
};

struct Node;//here we have a a structure called node
void registerNode(Node* n); //this remembers a node so freeAllNodes() can delete it, it give the node a pointer
void freeAllNodes();//this deletes every node that was created

//this is the base of all nodes
struct Node{
    NodeKind kind; //kind of the node(we have up ther )
    int line;// where the node starts in the source code
    int col;//and the col in that line

    Node(){ //the constructor
        kind = N_PROGRAM; //the initial value
        line = 0; 
        col = 0; 
        registerNode(this); 
    }

    virtual ~Node(){} //this is a destructor for when we want to delete an objet with its node
};

// ---------------------------------------------------------- expressions
//an Expr is a node that has a value, so it has a type
struct Expr : Node{ //it inherit from the node
    Type type;//and it has a type filled in by the type checker
};

struct Literal : Expr{ //it is for literals and it inherits from the exp
    bool isBool;//if it is a boolean
    int intValue;//its int value
    bool boolValue;//or its boolean value if it is boolean
    Literal(){ //its constructor with default values
        kind = N_LITERAL;
        isBool = false;
        intValue = 0; 
        boolValue = false; 
    }
};

struct Identifier : Expr{//this shows the identifiers 
    std::string name; //they have a name(value)
    Symbol* symbol;//we fill this with type checker
    Identifier(){ //its constructor
        kind = N_IDENTIFIER; 
        symbol = NULL; 
    }
};

struct ArrayAccess : Expr {//for accessing the arrays
    std::string name;//name
    Expr* index;//index of the array we want(it can be an exp like i + 2)
    Symbol* symbol;//its symbol
    ArrayAccess(){ 
        kind = N_ARRAYACCESS;
        index = NULL;
        symbol = NULL; 
    }
};

struct CallExpr : Expr{ //for calling functions 
    std::string callee; //name of the function
    std::vector<Expr*> args; //its argumans
    Symbol* symbol; //pointer to the symbol table
    CallExpr(){ 
        kind = N_CALL; 
        symbol = NULL; 
    }
};

struct UnaryExpr : Expr{ //for uniray expressions like - and -- and ++ and not
    Op op;//it use on of those operations
    Expr* operand; //the operand they use(only one operand)
    bool isPostfix;//for x++ and x--
    UnaryExpr(){ 
        kind = N_UNARY; 
        op = OP_NEG; 
        operand = NULL; 
        isPostfix = false; 
    }
};

struct BinaryExpr : Expr {//for binary expressions like - + * / < > ...
    Op op;
    Expr* lhs; //it is the left side  of the exp
    Expr* rhs; //it is the right side of the exp
    BinaryExpr(){ 
        kind = N_BINARY; 
        op = OP_ADD; 
        lhs = NULL; 
        rhs = NULL; 
    }
};

struct InitList : Expr { //we use this for arrays like {1,2,3}
    std::vector<Expr*> elements; //they are expr
    InitList(){ 
        kind = N_INITLIST; 
    }
};

//here we delare statements
struct Stmt : Node {};//inherit form the node


struct VarDecl : Stmt{  //here we declare variables like int x,int x = 5,int a[3] = {1,2,3}
    TypeKind baseType;//this is the type of the variable like T_int or...
    std::string name; //name if the variable
    bool isArray;//is it an array
    int arraySize;//array size
    Expr* init;//inital value, if there is not initial value it is null
    Symbol* symbol;
    VarDecl(){
        kind = N_VARDECL; 
        baseType = T_INT; 
        isArray = false; 
        arraySize = 0;
        init = NULL; 
        symbol = NULL;
    }
};

struct ConstDecl : Stmt {//declaring const values like final int x
    TypeKind baseType;
    std::string name;
    Expr* init;
    Symbol* symbol;
    ConstDecl(){ 
        kind = N_CONSTDECL; 
        baseType = T_INT; 
        init = NULL; 
        symbol = NULL; 
    }
};

struct Param : Node {//this shows a function parameter
    TypeKind baseType;//its type
    std::string name;//its name
    Symbol* symbol;
    Param(){ 
        kind = N_PARAM; 
        baseType = T_INT; 
        symbol = NULL; 
    }
};

struct Block : Stmt{//this represent a block {}
    std::vector<Stmt*> stmts; //it contains a bunch of statements in it
    Block(){ 
        kind = N_BLOCK; 
    }
};

struct FunctionDecl : Stmt{//used for the function declration
    TypeKind retType; //type of the thing that function returns
    std::string name; //name of the function
    std::vector<Param*> params; //its parameters
    Block* body; //block and body of the function
    Symbol* symbol; 
    FunctionDecl(){ 
        kind = N_FUNCTION; 
        retType = T_VOID; //default is void
        body = NULL; 
        symbol = NULL; 
    }
};

struct AssignStmt : Stmt{//for showing the assignment like int x = 5 or a[1] = 8
    Expr* target; //the identifier or the array access
    Expr* value; //value that we assign to the target
    AssignStmt(){ 
        kind = N_ASSIGN; 
        target = NULL; 
        value = NULL; 
    }
};

struct ExprStmt : Stmt{ //this is when we use an expr as an statement like f(5) or i++
    Expr* expr;
    ExprStmt(){ 
        kind = N_EXPRSTMT;
        expr = NULL; 
    }
};

struct IfStmt : Stmt{//for the if statements
    Expr* cond;//condition of the if 
    Stmt* thenBranch;//then brach part
    Stmt* elseBranch; //for the else branch, if we dont have else it is null
    IfStmt(){ 
        kind = N_IF; 
        cond = NULL; 
        thenBranch = NULL; 
        elseBranch = NULL; 
    }
};

struct WhileStmt : Stmt{ //for the while statement
    Expr* cond; //while condition
    Stmt* body; //for the body of the while and statements we have in it
    WhileStmt(){ 
        kind = N_WHILE; 
        cond = NULL; 
        body = NULL; 
    }
};

struct ForStmt : Stmt{ //for the for loops
    Stmt* init;//for the inital value and it can be VarDecl, AssignStmt, ExprStmt or null
    Expr* cond;//the check condition, it will be null if missing
    Stmt* post; //this shows how we change the value like i++ and it can be AssignStmt, ExprStmt or nul
    Stmt* body;//statements in its body
    ForStmt(){ 
        kind = N_FOR; 
        init = NULL; 
        cond = NULL; 
        post = NULL; 
        body = NULL; 
    }
};

struct ReturnStmt : Stmt{ //return statement
    Expr* value;//it represent the value we want to return and it will be null for "return;"
    ReturnStmt(){ 
        kind = N_RETURN; 
        value = NULL; 
    }
};

struct PrintStmt : Stmt{//a print statement
    Expr* value; //the value we will print
    PrintStmt(){ 
        kind = N_PRINT; 
        value = NULL; 
    }
};

struct BreakStmt : Stmt{ //for the break statement
    BreakStmt(){ 
        kind = N_BREAK;
     }
};

struct ContinueStmt : Stmt{ //for the continue 
    ContinueStmt(){ 
        kind = N_CONTINUE;
     }
};

//this represent the whole program: a list of VarDecl, ConstDecl and FunctionDecl
struct Program : Node{
    std::vector<Stmt*> decls;//the declarations we have
    Program(){ 
        kind = N_PROGRAM;
     }
};
