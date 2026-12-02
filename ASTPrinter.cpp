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
static std::string symbolNote(const Symbol* s) {
    if(s == NULL){ 
        return "";
    }

    std::string where = "global"; //scope by default(level = 0)
    if(s->scopeLevel != 0){ 
        where = "scope " + std::to_string(s->scopeLevel);
    }
    
    return std::string(" <") + s->kindName() + ", " + where + ">";
}

static void printLine(std::ostream& os, int depth, const std::string& text){ //this function print the line
    os << std::string(depth * 2, ' ') << text << "\n";
    //os is the output stream we will print
    //depth is the current node depth in the ast
    //text is the text we want to print
    //std::string(depth * 2, ' ') create a string space with length of depth * 2

}

static void printNode(Node* n, std::ostream& os, int depth); //we implement it later

//this function prints a child node one level deeper(does nothing for null)
static void printChild(Node* child, std::ostream& os, int depth){ 
    if (child != NULL){ 
        printNode(child, os, depth + 1); //it calls the print node so we can print it child node
    };
}

static void printNode(Node* n, std::ostream& os, int depth){ //for printing node n, we need a pointer to it and output stream we have and depth of node n
    
    
    switch (n->kind){ //what is the kind of the node, we mentioned in the ast file
        
        case N_PROGRAM:{ //if it is a program node
            Program* p = static_cast<Program*>(n); //convert the node pointer to the proper node pointe(here a program)
            printLine(os, depth, "Program");//print the information of the node
            for(size_t i = 0; i < p->decls.size(); i++){ //then we print its children
                printChild(p->decls[i], os, depth); 
            }
            break;
        }

        case N_VARDECL:{ //for the variable declaration
            VarDecl* v = static_cast<VarDecl*>(n);
            std::string s = std::string("VarDecl ") + typeKindName(v->baseType) + " " + v->name; //string o the  information and its variable type and its name, sth like this => VarDecl int age
            if (v->isArray) s += "[" + std::to_string(v->arraySize) + "]"; //if it was an array we add [arraysize] to it, VarDecl int age[5]
            printLine(os, depth, s); //we print the information
            printChild(v->init, os, depth); //and its child, for printing the inital value of the variable like x = 5
            break;
        }

        case N_CONSTDECL:{ //for constant values declaration
            ConstDecl* c = static_cast<ConstDecl*>(n);
            printLine(os, depth, std::string("ConstDecl ") + typeKindName(c->baseType) + " " + c->name); //its info: constDecl int x
            printChild(c->init, os, depth);//and its child, for printing the inital value of the variable like x = 5
            break;
        }

        case N_PARAM:{ //for function parameters
            Param* p = static_cast<Param*>(n);
            printLine(os, depth, std::string("Param ") + typeKindName(p->baseType) + " " + p->name); //info like: param int x
            break;
        }

        case N_FUNCTION:{//function declaration
            FunctionDecl* f = static_cast<FunctionDecl*>(n);
            printLine(os, depth, std::string("FunctionDecl ") + typeKindName(f->retType) + " " + f->name); //info like FunctionDecl int fun
            for(size_t i = 0; i < f->params.size(); i++){ //here it print all its parameters as its children
                printChild(f->params[i], os, depth);
            }
            printChild(f->body, os, depth);//print its body as its child
            break;
        }

        case N_BLOCK:{//for block declaration
            Block* b = static_cast<Block*>(n);
            printLine(os, depth, "Block");//info 
            for(size_t i = 0; i < b->stmts.size(); i++){ //here we print all its children(statements in that block)
                printChild(b->stmts[i], os, depth);
            }
            break;
        }

        case N_ASSIGN:{//for the assignment
            AssignStmt* a = static_cast<AssignStmt*>(n);
            printLine(os, depth, "AssignStmt"); //info
            printChild(a->target, os, depth);//the left side of the =(target)
            printChild(a->value, os, depth); //the right side of the =(value)
            break;
        }

        case N_EXPRSTMT:{//for expressions statements
            ExprStmt* s = static_cast<ExprStmt*>(n);
            printLine(os, depth, "ExprStmt");//info
            printChild(s->expr, os, depth);//prints its children
            break;
        }
        case N_IF:{ //for the if statement
            IfStmt* s = static_cast<IfStmt*>(n);
            printLine(os, depth, "IfStmt");//first we print if
            printLine(os, depth + 1, "cond:");//then it condition in the next depth
            printChild(s->cond, os, depth + 1);
            printLine(os, depth + 1, "then:"); //then we print the then
            printChild(s->thenBranch, os, depth + 1);
            if(s->elseBranch != NULL){//then else if we have else block
                printLine(os, depth + 1, "else:");
                printChild(s->elseBranch, os, depth + 1);
            }
            break;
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
        }

        case N_WHILE:{//for while block
            WhileStmt* s = static_cast<WhileStmt*>(n);
            printLine(os, depth, "WhileStmt");//print the while node
            printLine(os, depth + 1, "cond:");//then in the next depth the cond
            printChild(s->cond, os, depth + 1);//the as the cond depth we print the condition
            printLine(os, depth + 1, "body:");//then the body
            printChild(s->body, os, depth + 1);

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
            //                 break;
        }

        case N_FOR:{ //declaration of for loop
            ForStmt* s = static_cast<ForStmt*>(n);
            printLine(os, depth, "ForStmt");
            printLine(os, depth + 1, "init:");
            printChild(s->init, os, depth + 1);
            printLine(os, depth + 1, "cond:");
            printChild(s->cond, os, depth + 1);
            printLine(os, depth + 1, "post:");
            printChild(s->post, os, depth + 1);
            printLine(os, depth + 1, "body:");
            printChild(s->body, os, depth + 1);
            break;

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
        }

        case N_RETURN:{ //for the return
            ReturnStmt* s = static_cast<ReturnStmt*>(n);
            printLine(os, depth, "ReturnStmt"); //print the return
            printChild(s->value, os, depth); //and then it child which is the value it returns
            break;
        }

        case N_PRINT:{ //for the print
            PrintStmt* s = static_cast<PrintStmt*>(n);
            printLine(os, depth, "PrintStmt"); //the print itself
            printChild(s->value, os, depth);//then its child which is the value we are printing 
            break;
        }

        //for the break and continue we only print their kind
        case N_BREAK:
            printLine(os, depth, "BreakStmt");
            break;
        case N_CONTINUE:
            printLine(os, depth, "ContinueStmt");
            break;

        case N_LITERAL:{ //for the literal
            Literal* l = static_cast<Literal*>(n);
            std::string value = std::to_string(l->intValue); //the value of the literal

            if(l->isBool){ 
                value = l->boolValue ? "true" : "false"; //if is booleans
            }

            printLine(os, depth, "Literal " + value + typeNote(l)); //print: Literal 5 : int
            break;
        }

        case N_IDENTIFIER:{ //identifiers
            Identifier* id = static_cast<Identifier*>(n);
            printLine(os, depth, "Identifier " + id->name + typeNote(id) + symbolNote(id->symbol)); //print: Identifier x int <variable, scope 1>
            break;
        }


        case N_ARRAYACCESS:{ //for the array access
            ArrayAccess* a = static_cast<ArrayAccess*>(n);
            printLine(os, depth, "ArrayAccess " + a->name + typeNote(a) + symbolNote(a->symbol)); //like ArrayAccess numbers : int <variable, scope 1>
            printChild(a->index, os, depth); //print the child which is the index like 1 or i+1

            //print sth like this 
            // ArrayAccess numbers : int <variable, scope 1>
            //     BinaryExpr + : int
            //         Identifier i : int <variable, scope 1>
            //         Literal 1 : int
            break;
        }

        case N_CALL:{ //calling function
            CallExpr* c = static_cast<CallExpr*>(n);
            printLine(os, depth, "CallExpr " + c->callee + typeNote(c) + symbolNote(c->symbol));
            for (size_t i = 0; i < c->args.size(); i++) printChild(c->args[i], os, depth);
            break;
        }

        case N_UNARY:{ //unary expr
            UnaryExpr* u = static_cast<UnaryExpr*>(n);
            std::string s = "UnaryExpr "; //its type
            if (u->isPostfix){ //if it is postfix or not
                s += "postfix ";
            }

            s += opName(u->op); //name of the operation
            printLine(os, depth, s + typeNote(u)); //then print it
            printChild(u->operand, os, depth); //and then its operand as it child
            break;
        }

        case N_BINARY:{ //for binary operations
            BinaryExpr* b = static_cast<BinaryExpr*>(n);
            printLine(os, depth, std::string("BinaryExpr ") + opName(b->op) + typeNote(b)); //type and operand name and info
            printChild(b->lhs, os, depth); //operators as it children
            printChild(b->rhs, os, depth);
            break;
        }

        case N_INITLIST:{ //list initialing
            InitList* l = static_cast<InitList*>(n);
            printLine(os, depth, "InitList"); //type
            for(size_t i = 0; i < l->elements.size(); i++){ //print all the elements as its children
                printChild(l->elements[i], os, depth);
            }
            break;
        }
    }
}

void printAST(Node* root, std::ostream& os){ //take the node and print all the nodes
    printNode(root, os, 0);
}
