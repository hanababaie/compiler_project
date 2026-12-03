// This file runs all phases of the compiler and prints their results
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "AST.h"
#include "ASTPrinter.h"
#include "ErrorReporter.h"
#include "Lexer.h"
#include "Parser.h"
#include "SymbolTable.h"
#include "TypeChecker.h"

int main(int argc, char** argv) {
    // Check that the source file name was given
    if (argc < 2) {
        std::cerr << "usage: " << argv[0]
                  << " <file.mc | -> [--tokens] [--symbols] [--no-ast]\n";
        return 2;
    }

    // These options control which extra information is printed
    bool showTokens = false;
    bool showSymbols = false;
    bool showAst = true;

    // Read the options written after the file name
    for (int i = 2; i < argc; i++) {
        std::string option = argv[i];

        if (option == "--tokens") showTokens = true;
        else if (option == "--symbols") showSymbols = true;
        else if (option == "--no-ast") showAst = false;
        else {
            std::cerr << "unknown option: " << option << "\n";
            return 2;
        }
    }

    // Read the source code from a file or from standard input.
    std::string fileName = argv[1];
    std::stringstream buffer;

    if (fileName == "-") {
        // The dash means that the program reads code from standard input
        buffer << std::cin.rdbuf();
        fileName = "<stdin>";
    } else {
        // Open the source file
        std::ifstream in(fileName.c_str(), std::ios::binary);

        if (!in) {
            std::cerr << "cannot open " << fileName << "\n";
            return 2;
        }

        buffer << in.rdbuf();
    }

    // get all source code as one string
    std::string source = buffer.str();

    // This object stores errors and warnings from all compiler phases
    ErrorReporter errors;

    std::cout << "========================================\n";
    std::cout << "       MINIC COMPILER - PHASE 1\n";
    std::cout << "========================================\n\n";

    // 1. Lexical Analysis
    // The lexer reads the source code and creates tokens
    std::cout << "[LEXICAL ANALYSIS]\n";

    Lexer lexer(source, errors);
    std::vector<Token> tokens = lexer.tokenize(); // get all tokens from the lexer

    std::cout << "Tokens generated: " << tokens.size() << "\n";
    std::cout << "Lexical errors: " << errors.lexicalErrorCount() << "\n";

    if (errors.lexicalErrorCount() == 0)
        std::cout << "Status: PASSED\n\n";
    else
        std::cout << "Status: FAILED\n\n";

    // Print the tokens only when the --tokens option was given
    if (showTokens) {
        std::cout << "Tokens:\n";
        std::cout << std::left << std::setw(9) << "LINE:COL"
                  << std::setw(14) << "TYPE" << "LEXEME\n";

        for (size_t i = 0; i < tokens.size(); i++) {
            std::string position =
                std::to_string(tokens[i].line) + ":" +
                std::to_string(tokens[i].col);

            std::cout << std::setw(9) << position
                      << std::setw(14) << tokenTypeName(tokens[i].type)
                      << tokens[i].lexeme << "\n";
        }

        std::cout << "\n";
    }

    // 2. Syntax Analysis
    // The parser uses the tokens to build the program AST
    std::cout << "[SYNTAX ANALYSIS]\n";

    Parser parser(tokens, &errors);
    Program* program = parser.parseProgram(); // Build the AST

    // Do not show extra syntax errors on lines that already have lexical errors
    errors.removeSyntaxErrorsOnLexicalLines();

    std::cout << "Syntax errors: " << errors.syntaxErrorCount() << "\n";

    if (errors.syntaxErrorCount() == 0) {
        std::cout << "Parsing completed successfully.\n";
        std::cout << "Status: PASSED\n\n";
    } else {
        std::cout << "Status: FAILED\n\n";
    }

    // 3. Semantic Analysis
    // Run type checking only if no earlier errors were found
    SymbolTable symbols;
    bool semanticAnalysisRan = false;

    std::cout << "[SEMANTIC ANALYSIS]\n";

    // Run semantic analysis only if the previous phases have no errors.
    if (!errors.hasErrors()) {
        TypeChecker checker(&symbols, &errors);
        checker.check(program);// check types and other semantic rules
        semanticAnalysisRan = true;

        std::cout << "Type checking completed.\n";
    } else {
        std::cout << "Type checking skipped because earlier errors were found.\n";
    }

    std::cout << "Semantic errors: " << errors.semanticErrorCount() << "\n";

    if (semanticAnalysisRan && errors.semanticErrorCount() == 0) {
        std::cout << "Status: PASSED\n\n";
    } else if (!semanticAnalysisRan) {
        std::cout << "Status: SKIPPED\n\n";
    } else {
        std::cout << "Status: FAILED\n\n";
    }

    // 4. Symbol Table
    // Print the symbol table only when requested and semantic analysis ran
    if (showSymbols && semanticAnalysisRan) {
        std::cout << "[SYMBOL TABLE]\n";
        symbols.dump(std::cout);
        std::cout << "\n";
    }

    // 5. Abstract Syntax Tree
    // Print the AST when it is enabled and the program has no errors
    if(showAst && program != nullptr && !errors.hasErrors()){
        std::cout << "[ABSTRACT SYNTAX TREE]\n";
        printAST(program, std::cout);
        std::cout << "\n";
    }

    // 6. Error Report
    // show all errors and warnings found during compilation
    if (errors.errorCount() + errors.warningCount() > 0) {
        std::cout << "[ERROR REPORT]\n";
        errors.printAll(std::cout, fileName);

        std::cout << "Total errors: " << errors.errorCount() << "\n";
        std::cout << "Total warnings: " << errors.warningCount() << "\n\n";
    }

    // 7. Final Result
    // Print whether the compilation was successful or failed
    std::cout << "[FINAL RESULT]\n";

    if (!errors.hasErrors()) {
        std::cout << "COMPILATION SUCCESSFUL\n";
        std::cout << "Annotated AST generated successfully.\n";
    } else {
        std::cout << "COMPILATION FAILED\n";
    }

    // Delete all AST nodes that were created during parsing
    freeAllNodes();
    
    // return 1 if there were errors, otherwise return 0
    return errors.hasErrors() ? 1 : 0;
}
