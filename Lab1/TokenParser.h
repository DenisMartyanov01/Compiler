#pragma once
#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include "ASTType.h"
#include "LexAnalyzer.h"


struct Token {
    TokenType type;
    std::string value;
    int position;
};

class Parser {
    std::vector<Token> tokens;
    int pos = 0;

    Token peek(int offset = 0) const;
    Token next();
    bool match(TokenType type, const std::string& val = "");
    bool check(TokenType type, const std::string& val = "");
    void expect(TokenType type, const std::string& val = "");
    void error(const Token& tok, const std::string& expected);

    void parseParams(std::vector<std::unique_ptr<ASTNode>>& params);

    std::unique_ptr<ASTNode> parseFunction();
    std::unique_ptr<ASTNode> parseBlock();
    std::unique_ptr<ASTNode> parseStmt();
    std::unique_ptr<ASTNode> parseDecl();
    std::unique_ptr<ASTNode> parseAssignOrExpr();
    std::unique_ptr<ASTNode> parseReturn();
    std::unique_ptr<ASTNode> parseIf();
    std::unique_ptr<ASTNode> parseFor();
    std::unique_ptr<ASTNode> parseEquality();
    std::unique_ptr<ASTNode> parseRelational();
    std::unique_ptr<ASTNode> parseAdditive();
    std::unique_ptr<ASTNode> parseMultiplicative();
    std::unique_ptr<ASTNode> parsePrimary();
    std::unique_ptr<ASTNode> parsePostfix();
    std::unique_ptr<ASTNode> parseFunctionCall(const std::string& name);

public:
    Parser(const std::vector<Token>& tokens) : tokens(tokens) {}
    std::unique_ptr<ASTNode> parse();
};
