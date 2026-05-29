#pragma once
#include <string>
#include <vector>
#include <memory>
#include <iostream>

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual void print(int indent = 0) const = 0;

protected:
    void printIndent(int indent) const {
        for (int i = 0; i < indent; ++i) std::cout << "  ";
    }
};

struct Program : ASTNode {
    std::vector<std::unique_ptr<ASTNode>> functions;
    void print(int indent = 0) const override;
};

struct Function : ASTNode {
    std::string returnType;
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> params;
    std::unique_ptr<ASTNode> body;
    void print(int indent = 0) const override;
};

struct Param : ASTNode {
    std::string type;
    std::string name;
    void print(int indent = 0) const override;
};

struct Block : ASTNode {
    std::vector<std::unique_ptr<ASTNode>> stmts;
    void print(int indent = 0) const override;
};

struct Decl : ASTNode {
    std::string type;
    std::string name;
    bool isConst = false;
    std::unique_ptr<ASTNode> init;
    void print(int indent = 0) const override;
};

struct Assign : ASTNode {
    std::string left;
    std::string op;
    std::unique_ptr<ASTNode> right;
    void print(int indent = 0) const override;
};

struct Return : ASTNode {
    std::unique_ptr<ASTNode> expr;
    void print(int indent = 0) const override;
};

struct If : ASTNode {
    std::unique_ptr<ASTNode> cond;
    std::unique_ptr<ASTNode> thenStmt;
    std::unique_ptr<ASTNode> elseStmt;
    void print(int indent = 0) const override;
};

struct For : ASTNode {
    std::unique_ptr<ASTNode> init;
    std::unique_ptr<ASTNode> cond;
    std::unique_ptr<ASTNode> inc;
    std::unique_ptr<ASTNode> body;
    void print(int indent = 0) const override;
};

struct Operation : ASTNode {
    std::string op;
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;
    void print(int indent = 0) const override;
};

struct Literal : ASTNode {
    std::string type;
    std::string value;
    void print(int indent = 0) const override;
};

struct Variable : ASTNode {
    std::string name;
    void print(int indent = 0) const override;
};
