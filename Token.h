// Token.h -- the pieces ("tokens") the Lexer cuts the source text into.
#pragma once
#include <string>

enum TokenType {
    // keywords
    KW_INT, KW_BOOL, KW_VOID, KW_FINAL, KW_IF, KW_ELSE, KW_WHILE, KW_FOR,
    KW_RETURN, KW_PRINT, KW_TRUE, KW_FALSE, KW_AND, KW_OR, KW_NOT,
    KW_BREAK, KW_CONTINUE,
    // names and numbers
    IDENT, INT_LIT,
    // operators
    PLUS, MINUS, STAR, SLASH, PERCENT,
    LT, GT, LE, GE, EQ, NE, ASSIGN, INC, DEC,
    // delimiters
    LPAREN, RPAREN, LBRACK, RBRACK, LBRACE, RBRACE, COMMA, SEMI,
    // end of the input
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string lexeme;   // the exact text, e.g. "while" or "42"
    int line;             // starts at 1
    int col;              // starts at 1
};

// Builds a Token (small helper so the code stays short).
inline Token makeToken(TokenType type, const std::string& lexeme, int line, int col) {
    Token t;
    t.type = type;
    t.lexeme = lexeme;
    t.line = line;
    t.col = col;
    return t;
}

// Name of a token type, used when printing the token table.
const char* tokenTypeName(TokenType t);
