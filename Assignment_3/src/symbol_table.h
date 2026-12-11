#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <vector>
#include <ostream>

struct Symbol {
    std::string identifier;
    int memoryAddress;
    std::string type;
};

class SymbolTable {
    public:
    void insert(const std::string& identifier, const std::string& type);
    
    bool exists(const std::string& identifier) const;

    const Symbol& lookup(const std::string& identifier) const;

    const std::vector<Symbol>& getSymbols() const;

    void print(std::ostream& output) const;

    private:
    std:: vector<Symbol> symbols;
    int nextAddress = 10000;
};

#endif