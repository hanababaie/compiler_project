//ErrorReporter.h -- collects every error and warning found by all compiler phases.
#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <utility>
#include "Token.h"

enum ErrorKind { //this stores the different kinds of errors that can be reported
    ERR_LEXICAL, ERR_SYNTAX, ERR_SEMANTIC 
};

struct Diagnostic { //this stores the information about one error or warning
    ErrorKind kind;
    int line;
    int col;
    std::string message;
    bool isWarning;
};

class ErrorReporter {
public:
    
    void report(ErrorKind kind, int line, int col, const std::string& msg) { //this reports an error
        add(kind, line, col, msg, false);
    }

    void warning(ErrorKind kind, int line, int col, const std::string& msg) { //this reports a warning that does not make the compilation fail
        add(kind, line, col, msg, true);
    }

    int errorCount() const { //this counts the errors that have been reported
        int n = 0;
        for (size_t i = 0; i < diags.size(); i++) {
            if (!diags[i].isWarning) n++;
        }
        return n;
    }

    int warningCount() const { //this counts the warnings that have been reported
        return (int)diags.size() - errorCount();
    }

    //these function count each error type alone
    int lexicalErrorCount() const{
        int n = 0;
        for(size_t i = 0; i < diags.size(); i++){
            if (diags[i].kind == ERR_LEXICAL && !diags[i].isWarning){
                n++;
            }
        }
        return n;
    }

    int syntaxErrorCount() const{
        int n = 0;
        for(size_t i = 0; i < diags.size(); i++){
            if(diags[i].kind == ERR_SYNTAX && !diags[i].isWarning){
                n++;
            }
        }
        return n;
    }

    int semanticErrorCount() const {
        int n = 0;
        for(size_t i = 0; i < diags.size(); i++){
            if(diags[i].kind == ERR_SEMANTIC && !diags[i].isWarning){
                n++;
            }
        }
        return n;
    }

    bool hasErrors() const{ //this checks if any errors have been reported
        return errorCount() > 0; 
    }

    //the lexer reports an invalid character(like as @) or an out of range number and then throws it away, so the parser only sees the remaining tokens. sometimes that removal makes the parser report a bogus syntax error whose only cause is the dropped character. 
    //this function removes exactly that bogus error from the list of diagnostics
    void removeSyntaxErrorsCausedByLexicalErrors(const std::vector<Token>& tokens) {
        //we collect the positions where a error would be reported
        std::vector<std::pair<int,int> > bogus;
        for(size_t j = 0; j < diags.size(); j++){
            if(diags[j].kind != ERR_LEXICAL || diags[j].isWarning){
                continue;
            }

            //end of the last token before the lexical error
            bool sameLine = false; //is there a token after the bad character on the same line?
            for(size_t t = 0; t < tokens.size(); t++){
                bool after = tokens[t].line > diags[j].line || (tokens[t].line == diags[j].line && tokens[t].col > diags[j].col);
                if(after){
                    sameLine = tokens[t].line == diags[j].line;
                    bogus.push_back(std::make_pair(tokens[t].line, tokens[t].col));
                    break;
                }
            }

            //end of the last token before the lexical error
            for(size_t t = tokens.size(); sameLine && t > 0; t--){
                const Token& pt = tokens[t - 1];
                bool before = pt.line < diags[j].line || (pt.line == diags[j].line && pt.col < diags[j].col);
                if(before){
                    bogus.push_back(std::make_pair(pt.line, pt.col + (int)pt.lexeme.size()));
                    break;
                }
            }

            //start of the first token after the lexical error
            for(size_t t = 0; t < tokens.size(); t++){
                bool after = tokens[t].line > diags[j].line || (tokens[t].line == diags[j].line && tokens[t].col > diags[j].col);
                if(after){
                    bogus.push_back(std::make_pair(tokens[t].line, tokens[t].col));
                    break;
                }
            }
        }

        //drop the syntax errors reported exactly at one of those positions
        std::vector<Diagnostic> kept;
        for(size_t i = 0; i < diags.size(); i++){
            bool drop = false;
            if(diags[i].kind == ERR_SYNTAX && !diags[i].isWarning){
                for(size_t k = 0; k < bogus.size(); k++){
                    if (bogus[k].first == diags[i].line && bogus[k].second == diags[i].col)
                        drop = true;
                }
            }
            if(!drop){
                kept.push_back(diags[i]);
            }
        }


        diags = kept;
    }

    //prints everything in source order (sorted by line, then column)
    void printAll(std::ostream& os, const std::string& file) const {
        //make a copy so the original diagnostics stay in their report order
        std::vector<Diagnostic> sorted = diags;

        //insertion sort: simple, and it keeps equal positions in report order
        for (size_t i = 1; i < sorted.size(); i++) {
            Diagnostic current = sorted[i];
            size_t j = i;
            while (j > 0 && comesAfter(sorted[j - 1], current)) { //move diagnostics that come after the current one to the right
                sorted[j] = sorted[j - 1];
                j--;
            }
            sorted[j] = current; //put the current diagnostic in its sorted position
        }
        //print each diagnostic with its location and type
        for (size_t i = 0; i < sorted.size(); i++) {
            const Diagnostic& d = sorted[i];

            //print the file name if one was provided
            if (file != "") 
                os << file << ":";
            os << d.line << ":" << d.col << ": ";

            //warnings have their own label; errors use their kind
            if (d.isWarning) 
                os << "Semantic Warning";
            else 
                os << kindName(d.kind);
            os << ": " << d.message << "\n";
        }
    }

private:
    //this stores all reported errors and warnings
    std::vector<Diagnostic> diags;

    void add(ErrorKind kind, int line, int col, const std::string& msg, bool isWarning) { //this adds an error or warning to the diagnostics list
        Diagnostic d;
        d.kind = kind;
        d.line = line;
        d.col = col;
        d.message = msg;
        d.isWarning = isWarning;
        diags.push_back(d); //add the new diagnostic to the list
    }

    static bool comesAfter(const Diagnostic& a, const Diagnostic& b) { //this checks if diagnostic a comes after diagnostic b in source order
        if (a.line != b.line) //compare line numbers first, then column numbers
            return a.line > b.line;
        return a.col > b.col;
    }

    static const char* kindName(ErrorKind k) { //this returns the name of an error kind
        if (k == ERR_LEXICAL) return "Lexical Error";
        if (k == ERR_SYNTAX) return "Syntax Error";
        return "Semantic Error";
    }
};
