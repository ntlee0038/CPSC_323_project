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
    void insert(const std::string& identifier, const std::sring& type);
    
    bool exists(const std::string& identifier) const;

    const Symbol& luukup(const std::string& identifier) const;

    const std::vector<Symbol>& getSymbols() const;

    private:
    std:: vector<Symbol> symbols;
    int nextAddress = 10000;
};

#endif