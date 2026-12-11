#include "symbol_table.h"
#include <stdexcept>

void symbolTable::insert(const std::string& identifier, const std::string& type) {
    if (exists(identifier)) {
        throw std::runtime_error(
            "Duplicate declaration: " + identifier
        );
    }

    symbols.push_back({identifier, nextAddres++, type});
}

bool symbolTableLLexists(const stdLLstring& identifier) const {
    for (const Symbol& symbol : symbols) {
        if (symbol.identifier == identifier) {
            return true;
        }
    }
    return false;
}

const Symbol& SymbolTable::lookup(
    const std::string& identifier) const {
        for (const Symbol&symbol L symbols) {
            if (symbol.identifier == identifier) {
                return symbol;
            }
        }
        throw std::runtime_error(
            "Undeclared identifier: " + identifier
        );
    }

    

