
#include "ASTPrinter.h"
#include "SymbolTable.h"


//we use this function to create a node with the type of the expr like "literal 5 : int"
static std::string typeNote(const Expr* e){
    if(e->type.isError()){ 
        return "";
    }
    return " : " + e->type.toString();
}


//this function create a note and tells that which symbol an identifier is referring to, like Identifier x : int <variable, scope 1>
static std::string symbolNote(const Symbol* s){
    if(s == NULL){ 
        return "";
    }

    std::string where = "global"; //scope by default(level = 0)
    if(s->scopeLevel != 0){ 
        where = "scope " + std::to_string(s->scopeLevel);
    }
    
    return std::string(" <") + s->kindName() + ", " + where + ">";
}


//this function print the line
static void printLine(std::ostream& os, const std::string& prefix, bool isLast, const std::string& text, bool isRoot = false){
    os << prefix;

    if(!isRoot){
        os << (isLast ? "\\-- " : "|-- ");
    }

    os << text << "\n";
    //os is the output stream we will print
    //prefix shows the branches of the parent nodes
    //isLast tells us if this is the last child of its parent
    //text is the information we want to print
}

static void printNode(Node* n, std::ostream& os, const std::string& prefix, bool isLast, bool isRoot); //we implement it later


//this function prints a child node one level deeper(does nothing for null)
static void printChild(Node* child, std::ostream& os, const std::string& prefix, bool isLast){ 
    if(child != NULL){ 
        printNode(child, os, prefix, isLast, false); //it calls the print node so we can print it child node
    }
}


//this function prints a label and its child, like cond: or body:
static void printLabeledChild(const std::string& label, Node* child, std::ostream& os, const std::string& prefix, bool isLast){
    printLine(os, prefix, isLast, label);

    std::string nextPrefix = prefix + (isLast ? "    " : "|   ");

    if(child != NULL){
        printChild(child, os, nextPrefix, true);
    }
}


static void printNode(Node* n, std::ostream& os, const std::string& prefix, bool isLast, bool isRoot){ //for printing node n, we need a pointer to it and output stream we have and its position in the tree
    
    if(n == NULL) return;

    std::string childPrefix = prefix;

    if(!isRoot){
        childPrefix += isLast ? "    " : "|   ";
    }

    switch (n->kind){ //what is the kind of the node, we mentioned in the ast file
        
        case N_PROGRAM:{ //if it is a program node
            Program* p = static_cast<Program*>(n); //convert the node pointer to the proper node pointe(here a program)
            printLine(os, prefix, isLast, "Program", isRoot);//print the information of the node
            for(size_t i = 0; i < p->decls.size(); i++){ //then we print its children
                printChild(p->decls[i], os, childPrefix, i == p->decls.size() - 1); 
            }
            break;
        }

        case N_VARDECL:{ //for the variable declaration
            VarDecl* v = static_cast<VarDecl*>(n);
            std::string s = std::string("VarDecl ") + typeKindName(v->baseType) + " " + v->name; //string o the  information and its variable type and its name, sth like this => VarDecl int age
            if (v->isArray) s += "[" + std::to_string(v->arraySize) + "]"; //if it was an array we add [arraysize] to it, VarDecl int age[5]
            printLine(os, prefix, isLast, s + symbolNote(v->symbol), isRoot); //we print the information
            printChild(v->init, os, childPrefix, true); //and its child, for printing the inital value of the variable like x = 5
            break;
        }

        case N_CONSTDECL:{ //for constant values declaration
            ConstDecl* c = static_cast<ConstDecl*>(n);
            printLine(os, prefix, isLast, std::string("ConstDecl ") + typeKindName(c->baseType) + " " + c->name + symbolNote(c->symbol), isRoot); //its info: constDecl int x
            printChild(c->init, os, childPrefix, true);//and its child, for printing the inital value of the variable like x = 5
            break;
        }

        case N_PARAM:{ //for function parameters
            Param* p = static_cast<Param*>(n);
            printLine(os, prefix, isLast, std::string("Param ") + typeKindName(p->baseType) + " " + p->name + symbolNote(p->symbol), isRoot); //info like: param int x
            break;
        }

        case N_FUNCTION:{//function declaration
            FunctionDecl* f = static_cast<FunctionDecl*>(n);
            printLine(os, prefix, isLast, std::string("FunctionDecl ") + typeKindName(f->retType) + " " + f->name + symbolNote(f->symbol), isRoot); //info like FunctionDecl int fun
            size_t totalChildren = f->params.size() + (f->body != NULL ? 1 : 0);

            for(size_t i = 0; i < f->params.size(); i++){ //here it print all its parameters as its children
                printChild(f->params[i], os, childPrefix, i == totalChildren - 1);
            }

            if(f->body != NULL){ //print its body as its child
                printChild(f->body, os, childPrefix, true);
            }
            break;
        }

        case N_BLOCK:{//for block declaration
            Block* b = static_cast<Block*>(n);
            printLine(os, prefix, isLast, "Block", isRoot);//info 
            for(size_t i = 0; i < b->stmts.size(); i++){ //here we print all its children(statements in that block)
                printChild(b->stmts[i], os, childPrefix, i == b->stmts.size() - 1);
            }
            break;
        }

        case N_ASSIGN:{//for the assignment
            AssignStmt* a = static_cast<AssignStmt*>(n);
            printLine(os, prefix, isLast, "AssignStmt", isRoot); //info
            printChild(a->target, os, childPrefix, false);//the left side of the =(target)
            printChild(a->value, os, childPrefix, true); //the right side of the =(value)
            break;
        }

        case N_EXPRSTMT:{//for expressions statements
            ExprStmt* s = static_cast<ExprStmt*>(n);
            printLine(os, prefix, isLast, "ExprStmt", isRoot);//info
            printChild(s->expr, os, childPrefix, true);//prints its children
            break;
        }

        case N_IF:{ //for the if statement
            IfStmt* s = static_cast<IfStmt*>(n);
            printLine(os, prefix, isLast, "IfStmt", isRoot);//first we print if


            printLabeledChild("cond:", s->cond, os, childPrefix, false);
            printLabeledChild("then:", s->thenBranch, os, childPrefix, s->elseBranch == NULL);

            if(s->elseBranch != NULL){//then else if we have else block
                printLabeledChild("else:", s->elseBranch, os, childPrefix, true);
            }
            //sth like this
            // IfStmt
            //   cond:
            //     BinaryExpr >
            //       Identifier x
            //       Literal 0
            //   then:
            //     Block
            //       PrintStmt
            //         Identifier x
            //   else:
            //     Block
            //       PrintStmt
            //         Literal 0
            break;
        }

        case N_WHILE:{//for while block
            WhileStmt* s = static_cast<WhileStmt*>(n);
            printLine(os, prefix, isLast, "WhileStmt", isRoot);//print the while node
            printLabeledChild("cond:", s->cond, os, childPrefix, false);//then in the next depth the cond
            printLabeledChild("body:", s->body, os, childPrefix, true);//then the body

            //like this
            // WhileStmt
            //     cond:
            //         BinaryExpr <
            //         Identifier x
            //         Literal 10
            //     body:
            //         Block
            //         AssignStmt
            //             Identifier x
            //             BinaryExpr +
            //             Identifier x
            //             Literal 1
            break; //without this break the while case runs the for case too and the program crashes
        }

        case N_FOR:{ //declaration of for loop
            ForStmt* s = static_cast<ForStmt*>(n);
            printLine(os, prefix, isLast, "ForStmt", isRoot);

            printLabeledChild("init:", s->init, os, childPrefix, false);
            printLabeledChild("cond:", s->cond, os, childPrefix, false);
            printLabeledChild("post:", s->post, os, childPrefix, false);
            printLabeledChild("body:", s->body, os, childPrefix, true);

            //sth like this
            // ForStmt
            //     init:
            //         VarDecl int i
            //         Literal 0
            //     cond:
            //         BinaryExpr <
            //         Identifier i
            //         Literal 5
            //     post:
            //         ExprStmt
            //         UnaryExpr postfix ++
            //             Identifier i
            //     body:
            //         Block
            //         PrintStmt
            //             Identifier i
            break;
        }

        case N_RETURN:{ //for the return
            ReturnStmt* s = static_cast<ReturnStmt*>(n);
            printLine(os, prefix, isLast, "ReturnStmt", isRoot); //print the return
            printChild(s->value, os, childPrefix, true); //and then it child which is the value it returns
            break;
        }

        case N_PRINT:{ //for the print
            PrintStmt* s = static_cast<PrintStmt*>(n);
            printLine(os, prefix, isLast, "PrintStmt", isRoot);//the print itself
            printChild(s->value, os, childPrefix, true);//then its child which is the value we are printing 
            break;
        }

        //for the break and continue we only print their kind
        case N_BREAK:
            printLine(os, prefix, isLast, "BreakStmt", isRoot);
            break;
        case N_CONTINUE:
            printLine(os, prefix, isLast, "ContinueStmt", isRoot);
            break;

        case N_LITERAL:{ //for the literal
            Literal* l = static_cast<Literal*>(n);
            std::string value = std::to_string(l->intValue); //the value of the literal

            if(l->isBool){ 
                value = l->boolValue ? "true" : "false"; //if is booleans
            }

            printLine(os, prefix, isLast, "Literal " + value + typeNote(l), isRoot); //print: Literal 5 : int
            break;
        }

        case N_IDENTIFIER:{ //identifiers
            Identifier* id = static_cast<Identifier*>(n);
            printLine(os, prefix, isLast, "Identifier " + id->name + typeNote(id) + symbolNote(id->symbol), isRoot); //print: Identifier x int <variable, scope 1>
            break;
        }

        case N_ARRAYACCESS:{ //for the array access
            ArrayAccess* a = static_cast<ArrayAccess*>(n);
            printLine(os, prefix, isLast, "ArrayAccess " + a->name + typeNote(a) + symbolNote(a->symbol), isRoot); //like ArrayAccess numbers : int <variable, scope 1>
            printChild(a->index, os, childPrefix, true); //print the child which is the index like 1 or i+1

            //print sth like this 
            // ArrayAccess numbers : int <variable, scope 1>
            //     BinaryExpr + : int
            //         Identifier i : int <variable, scope 1>
            //         Literal 1 : int
            break;
        }

        case N_CALL:{ //calling function
            CallExpr* c = static_cast<CallExpr*>(n);
            printLine(os, prefix, isLast, "CallExpr " + c->callee + typeNote(c) + symbolNote(c->symbol), isRoot);
            for (size_t i = 0; i < c->args.size(); i++) {
                printChild(c->args[i], os, childPrefix, i == c->args.size() - 1);
            }
            break;
        }

        case N_UNARY:{ //unary expr
            UnaryExpr* u = static_cast<UnaryExpr*>(n);
            std::string s = "UnaryExpr "; //its type
            if (u->isPostfix){ //if it is postfix or not
                s += "postfix ";
            }

            s += opName(u->op); //name of the operation
            printLine(os, prefix, isLast, s + typeNote(u), isRoot); //then print it
            printChild(u->operand, os, childPrefix, true); //and then its operand as it child
            break;
        }

        case N_BINARY:{ //for binary operations
            BinaryExpr* b = static_cast<BinaryExpr*>(n);
            printLine(os, prefix, isLast, std::string("BinaryExpr ") + opName(b->op) + typeNote(b), isRoot); //type and operand name and info
            printChild(b->lhs, os, childPrefix, false); //operators as it children
            printChild(b->rhs, os, childPrefix, true);
            break;
        }

        case N_INITLIST:{ //list initialing
            InitList* l = static_cast<InitList*>(n);
            printLine(os, prefix, isLast, "InitList", isRoot); //type
            for(size_t i = 0; i < l->elements.size(); i++){ //print all the elements as its children
                printChild(l->elements[i], os, childPrefix, i == l->elements.size() - 1);
            }
            break;
        }
    }
}


void printAST(Node* root, std::ostream& os){ //take the node and print all the nodes
    if(root != NULL){
        printNode(root, os, "", true, true);
    }
}
