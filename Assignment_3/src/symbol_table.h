#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <vector>

struct Symbol {
    std::string identifier;
    int memoryAddress;
    std::string type;
};

class SymbolTable {
    public:
    
};