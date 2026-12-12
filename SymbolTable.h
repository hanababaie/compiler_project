
// we use it to remember every declared name(variable, constant, function, parameter)
//it store information for each declared name, information like type,scope, is a function or a const or a var ,...
//scopes work like a stack: entering a block pushes a new scope, leaving it pops it
//looking a name up starts in the innermost scope and goes outwards


#pragma once
#include <iomanip>
#include <map>
#include <ostream>
#include <string>
#include <vector>
#include "AST.h"

enum SymbolKind{  //this tell what kind of symbols we are working with
    SYM_VARIABLE, //a variable
    SYM_CONSTANT, //a const value
    SYM_FUNCTION, //a function 
    // a parameter for a function
    SYM_PARAMETER 
};

struct Symbol{ //this is the structure of the symbol
    std::string name; //its name
    SymbolKind kind; //its kind
    Type type; //type of a variable and for a function the type of thing it returns
    int scopeLevel; //which scoope it belongs to and for 0 = global
    //and like 1 is the first nested scope

    int line; // where it was declared(its line and col)
    int col;              
    bool hasInit;  //is it declared with an initial value
    bool hasConstValue; //if the initial value known at compile time
    long long constValue;//that know value in compile time
    std::vector<Type> paramTypes; //this is for functions only, and it store the parameter of a functions

    Symbol(){ //constructor with default values
        kind = SYM_VARIABLE;
        scopeLevel = 0;
        line = 0;
        col = 0;
        hasInit = false;
        hasConstValue = false;
        constValue = 0;
    }

    const char* kindName() const{ //this function return the kind names as a string
        if(kind == SYM_VARIABLE){ 
            return "variable";
        }
        if(kind == SYM_CONSTANT){ 
            return "constant";
        }
        if(kind == SYM_FUNCTION){ 
            return "function";
        }

        return "parameter";
    }
};

class SymbolTable{ //this class manage all the symbols and scopes
public:
    SymbolTable(){ //constructor
        enterScope();   //scope 0 = the global scope
        //when we create a symbol table, it creates the global scope
    }

    ~SymbolTable(){ //this is the deconstructor and it is run when we delete the table
        for(size_t i = 0; i < allSymbols.size(); i++){ //we delete all the symbols 
            delete allSymbols[i];
        }
    }

    void enterScope(){ //this function creates a new scope and push to the stack
        std::map<std::string, Symbol*> emptyScope;
        //this map store two things: a key which is the var or function name and a value that is the pointer to its symbol
        scopes.push_back(emptyScope);
    }

    void exitScope(){ //we use this when we wont get out of a scope and it pop it from the stack
        if(scopes.size() > 1){ 
            scopes.pop_back();
        }
    }

    int level() const { //this return the current level of the scope
         return (int)scopes.size() - 1; //we minus one cause vector are 0 based indexed
        }

    bool inGlobalScope() const{//here we check if we are in the global scope(level 0)
        return level() == 0; 
    }

    //we declares a name in the current scope and it add it to the current scope. it returns null if the name already exists in this same scope(redefinition)
    //a name from an outer scope may be hidden (shadow) without any problem
    Symbol* declare(const Symbol& proto) {
        std::map<std::string, Symbol*>& current = scopes.back(); //back() gives us the last element of the vector, which is the current scope
        //& means that current is a reference to the map
        if(current.find(proto.name) != current.end()){ //here we check if the name we want to add was already in the scope or not
            return NULL; //if we had that name in the scope
        }
        Symbol* s = new Symbol(proto);//here we create a new symbol
        s->scopeLevel = level();//set the symbol's scope level to the current level
        allSymbols.push_back(s);//we save its pointer to the symbol table
        current[s->name] = s; //for accessing it
        return s;//return the pointer to the symbol we create
    }

    //searches from the innermost scope outwards. it returns null if it is not found(top to bottom) so that it finds the declaration in the nearest active scope
    Symbol* lookup(const std::string& name) const{
        for(int i = (int)scopes.size() - 1; i >= 0; i--){
            std::map<std::string, Symbol*>::const_iterator it = scopes[i].find(name); //it iterator
            if(it != scopes[i].end()){ 
                return it->second;
                //it returns its symbol*
                //(it->first is the name)
            }
        }
        return NULL;
    }

    //here we ony search the current scope
    Symbol* lookupCurrentScope(const std::string& name) const{
        std::map<std::string, Symbol*>::const_iterator it = scopes.back().find(name);
        if (it == scopes.back().end()){ 
            return NULL;
        }
        return it->second;
    }

    //we print information of every symbol that was ever declared
    void dump(std::ostream& os) const{
        //this is forprinting the table header(make it clean)
        os << std::left << std::setw(14) << "NAME" 
        << std::setw(14) << "KIND"
        << std::setw(14) << "TYPE"
        << std::setw(14) << "SCOPE"
        << std::setw(14) << "LINE"
        << "INFO\n";


        for(size_t i = 0; i < allSymbols.size(); i++){
            const Symbol* s = allSymbols[i]; //take the pointer to it
            std::string type = s->type.toString();//take the string form of the type

            if(s->type.isArray){ //if it was array
                type = std::string(typeKindName(s->type.kind)) + "[" + std::to_string(s->type.arraySize) + "]"; //to have a string the is like int[5] (5 is the array size)
            }

            std::string info; //for information

            if(s->kind == SYM_FUNCTION){ //if it was a function
                info = "params: ("; //print its parameter like this (a,b)
                for(size_t k = 0; k < s->paramTypes.size(); k++){
                    if(k > 0){ 
                        info += ", ";
                    }

                    info += s->paramTypes[k].toString();
                }

                info += ")";


            } 
            else if(s->hasConstValue){//if the value is known in the compile time
                info = "value = " + std::to_string(s->constValue); //have it like value = 5
            } 
            else if(s->hasInit){ //if we have initial value
                info = "initialized";
            }


            std::string scope = "global";
            if(s->scopeLevel != 0){  //check the level,for 0 it is global
                scope = std::to_string(s->scopeLevel);
            }


            os << std::setw(14) << s->name << std::setw(14) << s->kindName()
               << std::setw(14) << type << std::setw(14) << scope
               << std::setw(14) << s->line << info << "\n";
        }
    }

private:
//scopes contains the currently active scopes.it is used for searching
//allSymbols contains every Symbol ever created. it is used for memory management and printing
    std::vector< std::map<std::string, Symbol*> > scopes;   //the stack of scopes
    std::vector<Symbol*> allSymbols;                        //stores every Symbol

};
