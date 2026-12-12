#include "parser.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <iterator>
#include <stdexcept>



Parser::Parser(std::ifstream& inputFile, std::ostream& outputFile, bool trace)
: input(inputFile), output(outputFile), showRules(trace) {
     // Keep a copy of the source for accurate line numbers, without changing
    input.clear();
    input.seekg(0, std::ios::beg);
    source.assign(std::istreambuf_iterator<char>(input),
                 std::istreambuf_iterator<char>());
    for (std::size_t i = 0; i < source.size(); ++i) {
        if (source[i] == '\n') newlineOffsets.push_back(i);
    }

input.clear();
input.seekg(0, std::ios::beg);
advance();
}
// gets the net token from lexer. it will give the line nnumber and writes the token to output
void Parser::advance() {
    current = lexer(input);
    const std::streampos pos = input.tellg();
    const std:: size_t end = (pos == std::streampos(-1))
        ? source.size() : static_cast<std::size_t>(pos);
    const std::size_t begin = (end >= current.lexeme.size())
        ? end - current.lexeme.size() : 0;
    currentLine = 1 + static_cast<std::size_t>(
        std:: lower_bound(newlineOffsets.begin(), newlineOffsets.end(), begin)
    - newlineOffsets.begin());

    if (current.token == "unknown") error("a recognized Rat26F token");


//checks the ine number and checks for unknown tokens
// will print each token as it is retrieved from lexer. 
    if (!isType("EOF")) {
    output << "Token: " << current.token
           << " Lexeme: " << current.lexeme
           << '\n';
}
}
//checks the current lexeme matches
bool Parser::is(const std::string& value) const {
    return current.lexeme == value;
}

//checks whether the tokens match
bool Parser:: isType(const std::string& type) const {
    return current.token == type;
}

void Parser::rule(const std::string& production) {
    if (showRules) output << production << '\n';
}

[[noreturn]] void Parser::error(const std::string& expected) const {
    const std::string found = 
    isType("EOF") ? "end of the file" : current.lexeme;

    
    const std::string message =
        "Syntax Error at line " + std::to_string(currentLine) +
        ", expected " + expected +
        ", found '" + found +
        "' (token: " + current.token + ")";

    output << message << '\n';

    throw std::runtime_error(message);
}

void Parser::match(const std::string& value) {
    if (!is(value)) error("'" + value + "'");
    advance();
}

void Parser::matchType(const std::string& type) {
    if (!isType(type)) error("token type " + type);
    advance();
}

bool Parser::startsQualifier() const {
    return is("integer") || is("boolean");
}

bool Parser::startsStatement() const {
    return isType("identifier") || is("{") || is ("if") || is("return") || is("put") || is("get") || is("while");
}

bool Parser::startsExpression() const {
    return isType("identifier") || isType("integer") || isType("real") || is("(") || is("-") || is("true") || is("false");
}

void Parser::parse() {
    rat26F();
    
    if (!isType("EOF")) {
        error("end of file");
    }

    printInstructions();
    symbolTable.print(output);

    output << "\nCompilation completed sucessfully.\n";
}

void Parser::rat26F()      {
rule("<Rat26F> -> <Opt Function Definitions> @ <Opt Declaration List> @ <Statement List>");
    optFunctionDefinitions();
    match("@");
    optDeclarationList();
    match("@");
    statementList();
}

void Parser::optFunctionDefinitions() {
    if (is("function")) {
        error("no function definitions allowed in Assignment 3");
    }

    rule("<Opt Function Definitions> -> epsilon");
}



void Parser::functionDefinitions() {
    rule("<Function> -> function <Identifiers> (Opt Parameter List> ) <Opt Declaration List> <Body>");
    match("function");
    matchType("identifier");
    match("(");
    optParameterList();
    match(")");
    optDeclarationList();
    body();
}

void Parser::parameterList() {
    rule("<Parameter List> -> <Parameter> <Parameter List Prime>");
    parameter();
    while (is(",") || isType("identifier")) {
        rule("<Parameter List Prime> -> , <Parameter> <Parameter List Prime>");
        if (is(",")) match(",");
        parameter();
}
rule("<Parameter List Prime> -> epsilon");
}

void Parser::parameter() {
    rule("<Parameter> -> <IDs> <Qualifier>");
    ids();
    qualifier();
}

void Parser::statement() {
    if (isType("identifier")) {
        rule("<Statement> -> <Assign>");
        assign();
    } else if (is("{")) {
        rule("<Statement> -> <Compound>");
        compound();
    } else if (is("if")) {
        rule("<Statement> -> <If>");
        ifStatement();
    } else if (is("return")) {
        rule("<Statement> -> <Return>");
        returnStatement();
    } else if (is("put")) {
        rule("<Statement> -> <Print>");
        printStatement();
    } else if (is("get")) {
        rule("<Statement> -> <Scan>");
        scanStatement();
    } else if (is("while")) {
        rule("<Statement> -> <While>");
        whileStatement();
    } else {
        error("a statement");
    }
}




void Parser::compound() {
    rule("<Compound> -> { <Statement List> }");
    match("{"); statementList(); match("}");
}
//parses an assignment statement
void Parser::assign() {
    rule("<Assign> -> <Identifier> = <Expression> ;");

    std::string name = current.lexeme;

    // Verify that the variable exists.
    const Symbol& symbol = symbolTable.lookup(name);

    matchType("identifier");
    match("=");

    // Evaluate the expression.
    expression();

    // Check assignment type compatibility.
    if (symbol.type != expressionType) {
        throw std::runtime_error(
            "Type mismatch: cannot assign " + expressionType +
            " to " + symbol.type + " variable '" + name + "'"
        );
    }

    match(";");

    // Store the result.
    emit("POPM " + std::to_string(symbol.memoryAddress));
}

void Parser::ifStatement() {
    rule("<If> -> if ( <Condition> ) <Statement> <If Prime>");

    match("if");
    match("(");

    // Generate instructions for the condition.
    condition();

    match(")");

    // Placeholder jump if the condition is false.
    int jumpZIndex = static_cast<int>(instructions.size());
    emit("JUMPZ 0");

    // Generate the true branch.
    statement();

    if (is("else")) {
        rule("<If Prime> -> else <Statement> fi");

        // Skip the else branch after executing the true branch.
        int jumpIndex = static_cast<int>(instructions.size());
        emit("JUMP 0");

        // Backpatch JUMPZ to the beginning of the else branch.
        int elseStart = static_cast<int>(instructions.size()) + 1;
        instructions[jumpZIndex] =
            "JUMPZ " + std::to_string(elseStart);

        match("else");
        statement();
        match("fi");

        // Backpatch JUMP to the instruction after the if statement.
        int ifEnd = static_cast<int>(instructions.size()) + 1;
        instructions[jumpIndex] =
            "JUMP " + std::to_string(ifEnd);

    } else {
        rule("<If Prime> -> fi");
        match("fi");

        // No else branch: jump directly past the true branch.
        int ifEnd = static_cast<int>(instructions.size()) + 1;
        instructions[jumpZIndex] =
            "JUMPZ " + std::to_string(ifEnd);
    }
}

void Parser::returnStatement() {
    match("return");
    if (is(";")) {
        rule("<Return> -> return ;");
    } else {
        if (!startsExpression()) error("an expression or ';'");
        rule("<Return> -> return <Expression> ;");
        expression();
    }
    match(";");
}

void Parser::printStatement() {
    rule("<Print> -> put ( <Expression> ) ;");

    match("put");
    match("(");


    //evaluates the expression
    expression();

    match(")");
    match(";");

    emit("STDOUT");
}

void Parser::scanStatement() {
    rule("<Scan> -> get ( <IDs> ) ;");
    match("get");
    match("(");

    while (true) {
        if(!isType("identifier")) {
            error("identifier");
        }

        std::string name = current.lexeme;

        const Symbol& symbol = symbolTable.lookup(name);

        matchType("identifier");

        emit("STDIN");
        emit("POPM " + std::to_string(symbol.memoryAddress));

        if (!is(",")) {
            break;
        }
        match(",");
    }
    match(")");
    match(";");
}
// parses a while loop bu checking the conditions then parses the statement inside the loop
void Parser::whileStatement() {
    rule("<While> -> while ( <Condition> ) <Statement>");

    match("while");
    match("(");

    // Remembers where the loop begins.
    int loopStart = static_cast<int>(instructions.size()) + 1;

    emit("LABEL");

    // Evaluates the loop condition.
    condition();

    match(")");

    // Saves the location of JUMPZ for backpatching.
    int jumpZIndex = static_cast<int>(instructions.size());
    emit("JUMPZ 0");

    // Generates instructions for the loop body.
    statement();

    // Jump back to the beginning of the loop.
    emit("JUMP " + std::to_string(loopStart));

    // Update JUMPZ with the instruction after the loop.
    int loopEnd = static_cast<int>(instructions.size()) + 1;

    instructions[jumpZIndex] = "JUMPZ " + std::to_string(loopEnd);
}

void Parser::condition() {
    rule("<Condition> -> <Expression> <Relop> <Expression>");
    expression();
    
    std::string op = current.lexeme;
    relop();

    expression();

    if (op == "==") {
        emit("EQU");
    } else if (op == "!=") {
        emit("NEQ");
    } else if (op == ">") {
        emit("GRT");
    } else if (op == "<") {
        emit("LES");
    } else if (op == ">=") {
        emit("GEQ");
    } else if (op == "<=") {
        emit("LEQ");
    }
}

void Parser::relop() {
    if (is("==") || is("!=") || is(">") || is("<") ||
        is("<=") || is(">=")) {

        rule("<Relop> -> " + current.lexeme);
        advance();

    } else {
        error("relational operator");
    }
}

void Parser::expression() {
    rule("<Expression> -> <Term> <Expression Prime>");
    term(); expressionPrime();
}


void Parser::expressionPrime() {
    while (is("+") || is("-")) {
        const std::string op = current.lexeme;

        // Save the type of the left operand.
        std::string leftType = expressionType;

        rule("<Expression Prime> -> " + op + " <Term> <Expression Prime>");

        match(op);
        term();

        // Both operands must be integers.
        if (leftType != "integer" || expressionType != "integer") {
            throw std::runtime_error(
                "Type error: arithmetic requires integer operands"
            );
        }

        expressionType = "integer";

        if (op == "+") {
            emit("ADD");
        } else {
            emit("SUB");
        }
    }

    rule("<Expression Prime> -> epsilon");
}


void Parser::term() {
    rule("<Term> -> <Factor> <Term Prime>");
    factor(); termPrime();
}


void Parser::termPrime() {
    while (is("*") || is("/")) {
        const std::string op = current.lexeme;

        // Save the type of the left operand.
        std::string leftType = expressionType;

        rule("<Term Prime> -> " + op + " <Factor> <Term Prime>");

        match(op);
        factor();

        // Both operands must be integers.
        if (leftType != "integer" || expressionType != "integer") {
            throw std::runtime_error(
                "Type error: arithmetic requires integer operands"
            );
        }

        expressionType = "integer";

        if (op == "*") {
            emit("MUL");
        } else {
            emit("DIV");
        }
    }

    rule("<Term Prime> -> epsilon");
}



void Parser::factor() {
    if (is("-")) {
        rule("<Factor> -> - <Primary>");
        match("-");

        // Calculate 0 minus the number.
        emit("PUSHI 0");
        primary();

        // Negative values must be integers.
        if (expressionType != "integer") {
            throw std::runtime_error(
                "Type error: cannot negate a boolean"
            );
        }

        emit("SUB");
        expressionType = "integer";

    } else {
        rule("<Factor> -> <Primary>");
        primary();
    }
}


void Parser::primary() {
    if (isType("identifier")) {
        std::string name = current.lexeme;

        const Symbol& symbol = symbolTable.lookup(name);
        expressionType = symbol.type;

        rule("<Primary> -> <Identifier>");
        matchType("identifier");

        emit("PUSHM " + std::to_string(symbol.memoryAddress));

    } else if (isType("integer")) {
        std::string value = current.lexeme;
        expressionType = "integer";

        rule("<Primary> -> <Integer>");
        matchType("integer");

        emit("PUSHI " + value);

    } else if (is("true") || is("false")) {
        std::string value = current.lexeme;
        expressionType = "boolean";

        rule("<Primary> -> " + value);
        advance();

        if (value == "true") {
            emit("PUSHI 1");
        } else {
            emit("PUSHI 0");
        }

    } else if (is("(")) {
        rule("<Primary> -> ( <Expression> )");
        match("(");
        expression();
        match(")");

    } else {
        error("an identifier, integer, boolean, or '('");
    }
}

void Parser::qualifier() {
    if (!is("integer") && !is("boolean")) {
        error("'integer' or 'boolean'");
    }

    rule("<Qualifier> -> " + current.lexeme);
    advance();
}

void Parser::ids() {
    rule("<IDs> -> <Identifier> <IDs Prime>");
    matchType("identifier");

    while (is(",")) {
        rule("<IDs Prime> -> , <Identifier> <IDs Prime>");
        match(",");
        matchType("identifier");
    }

    rule("<IDs Prime> -> epsilon");
}

void Parser::statementList() {
    if (!startsStatement()) {
        error("a statement");
    }

    rule("<Statement List> -> <Statement> <Statement List Prime>");
    statement();

    while (startsStatement()) {
        rule("<Statement List Prime> -> <Statement> <Statement List Prime>");
        statement();
    }

    rule("<Statement List Prime> -> epsilon");
}

void Parser::optParameterList() {
    if (isType("identifier")) {
        rule("<Opt Parameter List> -> <Parameter List>");
        parameterList();
    } else {
        rule("<Opt Parameter List> -> epsilon");
    }
}

void Parser::optDeclarationList() {
    if (startsQualifier()) {
        rule("<Opt Declaration List> -> <Declaration List>");
        declarationList();
    } else {
        rule("<Opt Declaration List> -> epsilon");
    }
}

void Parser::body() {
    rule("<Body> -> { <Statement List> }");
    match("{");
    statementList();
    match("}");
}

void Parser::declarationList() {
    rule("<Declaration List> -> <Declaration> ;");
    declaration();
    match(";");

    while (startsQualifier()) {
        rule("<Declaration List> -> <Declaration> ; <Declaration List>");
        declaration();
        match(";");
    }
}
//parses variable declarations and stores the identifiers
void Parser::declaration(){
    rule("<Declaration> -> <Qualifier> <IDs>");

    std::string type = current.lexeme;
    qualifier();

    //inserts the first identifier
    std::string name = current.lexeme;
    matchType("identifier");
    symbolTable.insert(name, type);

    //inserts additional comma separated identifiers
    while (is(",")) {
        match(",");

        name = current.lexeme;
        matchType("identifier");
        symbolTable.insert(name, type);
    }
}

void Parser::emit(const std::string& instruction) {
    if (instruction.size() >= 1000) {
        error("assembly instruction limit not exceeded");
    }

    instructions.push_back(instruction);
}

void Parser::printInstructions() {
    output << "\nAssembly Code\n";

    for (std::size_t i  = 0; i < instructions.size(); ++i) {
        output << (i + 1) << " " << instructions[i] << '\n';
    }
}
