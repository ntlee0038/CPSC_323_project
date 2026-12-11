#include "symbol_table.h"
#include <stdexcept>

void SymbolTable::insert(const std::string& identifier, const std::string& type) {
    if (exists(identifier)) {
        throw std::runtime_error(
            "Duplicate declaration: " + identifier
        );
    }

    symbols.push_back({identifier, nextAddress++, type});
}

bool SymbolTable::exists(const std::string& identifier) const {
    for (const Symbol& symbol : symbols) {
        if (symbol.identifier == identifier) {
            return true;
        }
    }
    return false;
}

const Symbol& SymbolTable::lookup(
    const std::string& identifier) const {
        for (const Symbol& symbol : symbols) {
            if (symbol.identifier == identifier) {
                return symbol;
            }
        }
        throw std::runtime_error(
            "Undeclared identifier: " + identifier
        );
    }

    const std::vector<Symbol>& SymbolTable::getSymbols() const {
        return symbols;
    }


    //prints all declared ids, their memory addresses and data types

    void SymbolTable::print(std::ostream& output) const {
        output <<"\nSymbol Table\n";
        output <<"Identifier\tMemoryLocation\tType\n";

        for (const Symbol& symbol : symbols) {
            output <<symbol.identifier << "\t\t"
                    <<symbol.memoryAddress << "\t\t"
                    <<symbol.type << '\n';
        }
    }