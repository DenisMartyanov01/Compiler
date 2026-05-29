#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include "ASTType.h"

struct ExprResult {
    std::string type;    
    int triadIndex;      
    std::string value;
};

struct Triad {
    std::string op;
    std::string arg1;
    std::string arg2;
};

struct Symbol {
    std::string name;
    std::string type;
    bool declared;
    bool initialized;
    int position;
    int scopeLevel;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();
    void analyze(std::unique_ptr<ASTNode>& root);

    const std::vector<Symbol>& getSymbolTable() const { return symbolTable; }
    const std::vector<Triad>& getTriads() const { return triads; }

private:
    std::vector<Symbol> symbolTable;
    std::unordered_map<std::string, std::vector<int>> nameToIndices;
    std::vector<int> scopeStack;
    int currentScope;
    std::vector<Triad> triads;
    int errorCount;

    int emitTriad(const std::string& op, const std::string& arg1, const std::string& arg2);
    void error(const std::string& msg, int position);
    bool addSymbol(const std::string& name, const std::string& type, bool initialized, int position);
    const Symbol* lookupSymbol(const std::string& name, int& outIndex);
    bool checkInitialized(const std::string& name, int position);
    void enterScope();
    void exitScope();

    void visitProgram(Program* node);
    void visitFunction(Function* node);
    void visitParam(Param* node);
    void visitBlock(Block* node);
    void visitDecl(Decl* node);
    void visitAssign(Assign* node);
    void visitReturn(Return* node);
    void visitIf(If* node);
    void visitFor(For* node);
    ExprResult visitOperation(Operation* node);
    ExprResult visitLiteral(Literal* node);
    ExprResult visitVariable(Variable* node);

    bool isArithmeticType(const std::string& type);
    bool typesCompatible(const std::string& left, const std::string& right);
    std::string commonType(const std::string& a, const std::string& b);
};
