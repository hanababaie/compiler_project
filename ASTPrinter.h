//this prints the AST as an indented tree
#pragma once
#include <iostream>
#include "AST.h"

void printAST(Node* root, std::ostream& os); //its only function 
//this function takes the pointer to the root of the tree and with std::ostream& os	it prints the  output stream 
