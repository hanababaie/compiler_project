//AST.cpp
#include "AST.h"

//every node that is created is stored here, so we can delete them all at the end
//each node is a pointer to a ast node
//we can only access in the file
static std::vector<Node*> allNodes;

void registerNode(Node* n){
    allNodes.push_back(n);//we push the node to the end of the vector(the storage)
}

void freeAllNodes(){ //we delete all the nodes in the allNodes
    for(size_t i = 0; i < allNodes.size(); i++){
        delete allNodes[i];//this delete the object that the pointer points to it(with the virtual ~node we had in the header)
    }

    allNodes.clear();//here we delete the pointers


}

const char* opName(Op op){ //this return a string for the operator
    switch(op){
        case OP_ADD: return "+";
        case OP_SUB: return "-";
        case OP_MUL: return "*";
        case OP_DIV: return "/";
        case OP_MOD: return "%";
        case OP_LT: return "<";
        case OP_GT: return ">";
        case OP_LE: return "<=";
        case OP_GE: return ">=";
        case OP_EQ: return "==";
        case OP_NE: return "!=";
        case OP_AND: return "and";
        case OP_OR: return "or";
        case OP_NOT: return "not";
        case OP_NEG: return "-";
        case OP_INC: return "++";
        case OP_DEC: return "--";
    }
    return "?";
}

const char* typeKindName(TypeKind k){ //this return the types in string format
    switch (k) {
        case T_INT: return "int";
        case T_BOOL: return "bool";
        case T_VOID: return "void";
        default: return "<error>";
    }
}
