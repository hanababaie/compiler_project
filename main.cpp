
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
    if (argc < 2) {
        std::cerr << "usage: " << argv[0]
                  << " <file.mc | -> [--tokens] [--symbols] [--no-ast]\n";
        return 2;
    }

    bool showTokens = false;
    bool showSymbols = false;
    bool showAst = true;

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

    std::string fileName = argv[1];
    std::stringstream buffer;

    if (fileName == "-") {
        buffer << std::cin.rdbuf();
        fileName = "<stdin>";
    } else {
        std::ifstream in(fileName.c_str(), std::ios::binary);

        if (!in) {
            std::cerr << "cannot open " << fileName << "\n";
            return 2;
        }

        buffer << in.rdbuf();
    }

    std::string source = buffer.str();

    ErrorReporter errors;

    std::cout << "========================================\n";
    std::cout << "       MINIC COMPILER - PHASE 1\n";
    std::cout << "========================================\n\n";

    // 1. Lexical Analysis
    std::cout << "[LEXICAL ANALYSIS]\n";

    Lexer lexer(source, errors);
    std::vector<Token> tokens = lexer.tokenize();

    std::cout << "Tokens generated: " << tokens.size() << "\n";
    std::cout << "Lexical errors: " << errors.lexicalErrorCount() << "\n";

    if (errors.lexicalErrorCount() == 0)
        std::cout << "Status: PASSED\n\n";
    else
        std::cout << "Status: FAILED\n\n";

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
    std::cout << "[SYNTAX ANALYSIS]\n";

    Parser parser(tokens, &errors);
    Program* program = parser.parseProgram();

    errors.removeSyntaxErrorsCausedByLexicalErrors(tokens);

    std::cout << "Syntax errors: " << errors.syntaxErrorCount() << "\n";

    if (errors.syntaxErrorCount() == 0) {
        std::cout << "Parsing completed successfully.\n";
        std::cout << "Status: PASSED\n\n";
    } else {
        std::cout << "Status: FAILED\n\n";
    }

    // 3. Semantic Analysis
    SymbolTable symbols;
    bool semanticAnalysisRan = false;

    std::cout << "[SEMANTIC ANALYSIS]\n";

    if (!errors.hasErrors()) {
        TypeChecker checker(&symbols, &errors);
        checker.check(program);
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
    if (showSymbols && semanticAnalysisRan) {
        std::cout << "[SYMBOL TABLE]\n";
        symbols.dump(std::cout);
        std::cout << "\n";
    }

    // 5. Abstract Syntax Tree
    if(showAst && program != nullptr && !errors.hasErrors()){
        std::cout << "[ABSTRACT SYNTAX TREE]\n";
        printAST(program, std::cout);
        std::cout << "\n";
    }

    // 6. Error Report
    if (errors.errorCount() + errors.warningCount() > 0) {
        std::cout << "[ERROR REPORT]\n";
        errors.printAll(std::cout, fileName);

        std::cout << "Total errors: " << errors.errorCount() << "\n";
        std::cout << "Total warnings: " << errors.warningCount() << "\n\n";
    }

    // 7. Final Result
    std::cout << "[FINAL RESULT]\n";

    if (!errors.hasErrors()) {
        std::cout << "COMPILATION SUCCESSFUL\n";
        std::cout << "Annotated AST generated successfully.\n";
    } else {
        std::cout << "COMPILATION FAILED\n";
    }

    freeAllNodes();

    return errors.hasErrors() ? 1 : 0;
}
