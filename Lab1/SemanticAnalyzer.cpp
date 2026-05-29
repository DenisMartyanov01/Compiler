#include "SemanticAnalyzer.h"
#include <iostream>
#include <algorithm>

SemanticAnalyzer::SemanticAnalyzer() : currentScope(0), errorCount(0) {}

void SemanticAnalyzer::analyze(std::unique_ptr<ASTNode>& root) {
    currentScope = 0;
    enterScope(); 
    if (auto prog = dynamic_cast<Program*>(root.get())) {
        visitProgram(prog);
    } else {
        error("Root is not a Program node", -1);
    }
}

int SemanticAnalyzer::emitTriad(const std::string& op, const std::string& arg1, const std::string& arg2) {
    triads.push_back({op, arg1, arg2});
    return triads.size() - 1;
}

void SemanticAnalyzer::error(const std::string& msg, int position) {
    errorCount++;
    if (position >= 0)
        throw std::runtime_error("Semantic error at position " + std::to_string(position) + ": " + msg);
    else
        throw std::runtime_error("Semantic error: " + msg);
}

bool SemanticAnalyzer::addSymbol(const std::string& name, const std::string& type, bool initialized, int position) {
    auto it = nameToIndices.find(name);
    if (it != nameToIndices.end()) {
        for (int idx : it->second) {
            if (symbolTable[idx].scopeLevel == currentScope) {
                error("Redeclaration of variable '" + name + "' in same scope", position);
                return false;
            }
        }
    }
    Symbol sym{name, type, true, initialized, position, currentScope};
    int newIdx = symbolTable.size();
    symbolTable.push_back(sym);
    nameToIndices[name].push_back(newIdx);
    return true;
}

const Symbol* SemanticAnalyzer::lookupSymbol(const std::string& name, int& outIndex) {
    auto it = nameToIndices.find(name);
    if (it == nameToIndices.end()) return nullptr;
    for (int idx : it->second) {
        if (symbolTable[idx].scopeLevel <= currentScope) {
            outIndex = idx;
            return &symbolTable[idx];
        }
    }
    return nullptr;
}

bool SemanticAnalyzer::checkInitialized(const std::string& name, int position) {
    int idx;
    const Symbol* sym = lookupSymbol(name, idx);
    if (!sym) {
        error("Use of undeclared variable '" + name + "'", position);
        return false;
    }
    if (!sym->initialized) {
        error("Variable '" + name + "' is used before initialization", position);
        return false;
    }
    return true;
}

void SemanticAnalyzer::enterScope() {
    currentScope++;
    scopeStack.push_back(symbolTable.size());
}

void SemanticAnalyzer::exitScope() {
    if (!scopeStack.empty()) scopeStack.pop_back();
    if (currentScope > 0) currentScope--;
}


void SemanticAnalyzer::visitProgram(Program* node) {
    for (auto& func : node->functions) {
        if (auto f = dynamic_cast<Function*>(func.get())) {
            visitFunction(f);
        }
    }
}

void SemanticAnalyzer::visitFunction(Function* node) {
    enterScope();
    for (auto& p : node->params) {
        if (auto param = dynamic_cast<Param*>(p.get())) {
            visitParam(param);
        }
    }
    if (node->body) {
        if (auto block = dynamic_cast<Block*>(node->body.get())) {
            visitBlock(block);
        }
    }
    exitScope();
}

void SemanticAnalyzer::visitParam(Param* node) {
    addSymbol(node->name, node->type, true, -1);
}

void SemanticAnalyzer::visitBlock(Block* node) {
    enterScope();
    for (auto& stmt : node->stmts) {
        if (auto decl = dynamic_cast<Decl*>(stmt.get())) visitDecl(decl);
        else if (auto assign = dynamic_cast<Assign*>(stmt.get())) visitAssign(assign);
        else if (auto ret = dynamic_cast<Return*>(stmt.get())) visitReturn(ret);
        else if (auto ifStmt = dynamic_cast<If*>(stmt.get())) visitIf(ifStmt);
        else if (auto forStmt = dynamic_cast<For*>(stmt.get())) visitFor(forStmt);
        else if (auto op = dynamic_cast<Operation*>(stmt.get())) visitOperation(op);
        else if (auto var = dynamic_cast<Variable*>(stmt.get())) visitVariable(var);
        else if (auto block = dynamic_cast<Block*>(stmt.get())) visitBlock(block);
    }
    exitScope();
}

void SemanticAnalyzer::visitDecl(Decl* node) {
    bool initialized = (node->init != nullptr);
    if (node->isConst && !initialized) {
        error("Const variable '" + node->name + "' must be initialized", -1);
    }
    if (!addSymbol(node->name, node->type, initialized, -1)) return;
    if (node->init) {
        ExprResult initRes;
        if (auto op = dynamic_cast<Operation*>(node->init.get())) {
            initRes = visitOperation(op);
        } else if (auto lit = dynamic_cast<Literal*>(node->init.get())) {
            initRes = visitLiteral(lit);
        } else if (auto var = dynamic_cast<Variable*>(node->init.get())) {
            initRes = visitVariable(var);
        } else {
            error("Invalid initializer for variable '" + node->name + "'", -1);
            return;
        }
        if (!typesCompatible(node->type, initRes.type)) {
            error("Type mismatch in initialization of '" + node->name + "': expected " + node->type + ", got " + initRes.type, -1);
        }
        std::string rightStr = (initRes.triadIndex >= 0) ? "^" + std::to_string(initRes.triadIndex) : initRes.value;
        emitTriad(":=", node->name, rightStr);
        int symIdx;
        lookupSymbol(node->name, symIdx);
        symbolTable[symIdx].initialized = true;
    }
}

void SemanticAnalyzer::visitAssign(Assign* node) {
    int leftIdx;
    const Symbol* leftSym = lookupSymbol(node->left, leftIdx);
    if (!leftSym) {
        error("Assignment to undeclared variable '" + node->left + "'", -1);
        return;
    }

    if (node->op != "=" && !leftSym->initialized) {
        error("Variable '" + node->left + "' is used in '" + node->op + "' before initialization", -1);
        return;
    }

    ExprResult rightRes;
    if (auto op = dynamic_cast<Operation*>(node->right.get())) {
        rightRes = visitOperation(op);
    } else if (auto lit = dynamic_cast<Literal*>(node->right.get())) {
        rightRes = visitLiteral(lit);
    } else if (auto var = dynamic_cast<Variable*>(node->right.get())) {
        rightRes = visitVariable(var);
    } else {
        error("Invalid right-hand side in assignment", -1);
        return;
    }

    if (!typesCompatible(leftSym->type, rightRes.type)) {
        error("Type mismatch in assignment: left is " + leftSym->type + ", right is " + rightRes.type, -1);
    }

    std::string rightStr = (rightRes.triadIndex >= 0) ? "^" + std::to_string(rightRes.triadIndex) : rightRes.value;

    if (node->op == "+=" || node->op == "-=") {
        std::string binaryOp = (node->op == "+=") ? "+" : "-";
        int tempTriad = emitTriad(binaryOp, node->left, rightStr);
        emitTriad(":=", node->left, "^" + std::to_string(tempTriad));
    } else {
        emitTriad(":=", node->left, rightStr);
        if (!leftSym->initialized) {
            symbolTable[leftIdx].initialized = true;
        }
    }
}

void SemanticAnalyzer::visitReturn(Return* node) {
    if (node->expr) {
        ExprResult res;
        if (auto op = dynamic_cast<Operation*>(node->expr.get())) {
            res = visitOperation(op);
        } else if (auto lit = dynamic_cast<Literal*>(node->expr.get())) {
            res = visitLiteral(lit);
        } else if (auto var = dynamic_cast<Variable*>(node->expr.get())) {
            res = visitVariable(var);
        } else {
            error("Invalid return expression", -1);
            return;
        }
        emitTriad("return", "", "");
    } else {
        emitTriad("return", "", "");
    }
}

void SemanticAnalyzer::visitIf(If* node) {
    if (auto condOp = dynamic_cast<Operation*>(node->cond.get())) {
        ExprResult condRes = visitOperation(condOp);
        if (!isArithmeticType(condRes.type)) {
            error("Condition in if must be arithmetic type", -1);
        }
    } else {
        error("Condition in if must be an expression", -1);
    }
    if (node->thenStmt) {
        if (auto block = dynamic_cast<Block*>(node->thenStmt.get())) visitBlock(block);
    }
    if (node->elseStmt) {
        if (auto block = dynamic_cast<Block*>(node->elseStmt.get())) visitBlock(block);
    }
}

void SemanticAnalyzer::visitFor(For* node) {
    enterScope();
    if (node->init) {
        if (auto decl = dynamic_cast<Decl*>(node->init.get())) visitDecl(decl);
        else if (auto assign = dynamic_cast<Assign*>(node->init.get())) visitAssign(assign);
    }
    if (node->cond) {
        if (auto condOp = dynamic_cast<Operation*>(node->cond.get())) {
            visitOperation(condOp);
        }
    }
    if (node->inc) {
        if (auto incOp = dynamic_cast<Operation*>(node->inc.get())) {
            visitOperation(incOp);
        }
    }
    if (node->body) {
        if (auto block = dynamic_cast<Block*>(node->body.get())) visitBlock(block);
    }
    exitScope();
}

ExprResult SemanticAnalyzer::visitOperation(Operation* node) {
    if (node->op == "call") {
        std::string funcName;
        if (auto var = dynamic_cast<Variable*>(node->left.get())) {
            funcName = var->name;
        } else {
            error("Invalid function call: left side is not an identifier", -1);
            return {"error", -1, ""};
        }
        ExprResult argRes;
        if (node->right) {
            if (auto argOp = dynamic_cast<Operation*>(node->right.get())) {
                argRes = visitOperation(argOp);
            } else if (auto argLit = dynamic_cast<Literal*>(node->right.get())) {
                argRes = visitLiteral(argLit);
            } else if (auto argVar = dynamic_cast<Variable*>(node->right.get())) {
                argRes = visitVariable(argVar);
            } else {
                error("Invalid function argument", -1);
                return {"error", -1, ""};
            }
        }
        int triadIdx = emitTriad("call", funcName, (argRes.triadIndex >= 0 ? "^" + std::to_string(argRes.triadIndex) : argRes.value));
        return {"int", triadIdx, ""};
    }

    if (node->op == "postinc") {
        if (!node->left) {
            error("Postfix increment requires operand", -1);
            return {"error", -1, ""};
        }
        ExprResult leftRes;
        if (auto leftVar = dynamic_cast<Variable*>(node->left.get())) {
            leftRes = visitVariable(leftVar);
        } else {
            error("Postfix increment can only be applied to variable", -1);
            return {"error", -1, ""};
        }
        int tempTriad = emitTriad("+", leftRes.value, "1");
        emitTriad(":=", leftRes.value, "^" + std::to_string(tempTriad));
        return {leftRes.type, tempTriad, ""};
    }

    if (!node->left || !node->right) {
        error("Binary operation '" + node->op + "' has missing operand(s)", -1);
        return {"error", -1, ""};
    }

    ExprResult leftRes, rightRes;
    if (auto leftOp = dynamic_cast<Operation*>(node->left.get())) {
        leftRes = visitOperation(leftOp);
    } else if (auto leftLit = dynamic_cast<Literal*>(node->left.get())) {
        leftRes = visitLiteral(leftLit);
    } else if (auto leftVar = dynamic_cast<Variable*>(node->left.get())) {
        leftRes = visitVariable(leftVar);
    } else {
        error("Invalid left operand in '" + node->op + "'", -1);
        return {"error", -1, ""};
    }

    if (auto rightOp = dynamic_cast<Operation*>(node->right.get())) {
        rightRes = visitOperation(rightOp);
    } else if (auto rightLit = dynamic_cast<Literal*>(node->right.get())) {
        rightRes = visitLiteral(rightLit);
    } else if (auto rightVar = dynamic_cast<Variable*>(node->right.get())) {
        rightRes = visitVariable(rightVar);
    } else {
        error("Invalid right operand in '" + node->op + "'", -1);
        return {"error", -1, ""};
    }

    if (!typesCompatible(leftRes.type, rightRes.type)) {
        error("Type mismatch in '" + node->op + "': left " + leftRes.type + ", right " + rightRes.type, -1);
    }
    std::string resType = commonType(leftRes.type, rightRes.type);
    std::string leftStr = (leftRes.triadIndex >= 0) ? "^" + std::to_string(leftRes.triadIndex) : leftRes.value;
    std::string rightStr = (rightRes.triadIndex >= 0) ? "^" + std::to_string(rightRes.triadIndex) : rightRes.value;
    int triadIdx = emitTriad(node->op, leftStr, rightStr);
    return {resType, triadIdx, ""};
}

ExprResult SemanticAnalyzer::visitLiteral(Literal* node) {
    return {node->type, -1, node->value};
}

ExprResult SemanticAnalyzer::visitVariable(Variable* node) {
    int idx;
    const Symbol* sym = lookupSymbol(node->name, idx);
    if (!sym) {
        error("Use of undeclared variable '" + node->name + "'", -1);
        return {"error", -1, ""};
    }
    if (!sym->initialized) {
        error("Variable '" + node->name + "' is used before initialization", -1);
        return {"error", -1, ""};
    }
    return {sym->type, -1, node->name};
}


bool SemanticAnalyzer::isArithmeticType(const std::string& type) {
    return type == "int" || type == "char" || type == "float";
}

bool SemanticAnalyzer::typesCompatible(const std::string& left, const std::string& right) {
    if (left == right) return true;
    if (isArithmeticType(left) && isArithmeticType(right)) return true;
    return false;
}

std::string SemanticAnalyzer::commonType(const std::string& a, const std::string& b) {
    if (a == b) return a;
    if (a == "float" || b == "float") return "float";
    return "int";
}
