#include "TokenParser.h"
#include <iostream>
#include <stdexcept>

Token Parser::peek(int offset) const {
    if (pos + offset >= (int)tokens.size()) {
        Token eof;
        eof.type = TokenType::DELIMITER;
        eof.value = "";
        eof.position = -1;
        return eof;
    }
    return tokens[pos + offset];
}

Token Parser::next() {
    return tokens[pos++];
}

bool Parser::match(TokenType type, const std::string& val) {
    if (check(type, val)) {
        pos++;
        return true;
    }
    return false;
}

bool Parser::check(TokenType type, const std::string& val) {
    return pos < (int)tokens.size() && peek().type == type &&
           (val.empty() || peek().value == val);
}

void Parser::expect(TokenType type, const std::string& val) {
    if (!check(type, val)) {
        error(peek(), val);
        throw std::runtime_error("Syntax error");
    }
    pos++;
}

void Parser::error(const Token& tok, const std::string& expected) {

    throw std::runtime_error(    "Syntax error at position " + std::to_string(tok.position)
                                 + " near token '" + tok.value
                                 + "': expected " + expected);


}

std::unique_ptr<ASTNode> Parser::parse() {
    auto prog = std::make_unique<Program>();
    while (pos < (int)tokens.size()) {
        prog->functions.push_back(parseFunction());
    }
    return prog;
}

std::unique_ptr<ASTNode> Parser::parseFunction() {
    auto func = std::make_unique<Function>();

    func->returnType = next().value;

    if (!check(TokenType::IDENTIFIER)) {
        error(peek(), "function name");
        return nullptr;
    }
    func->name = next().value;

    expect(TokenType::DELIMITER, "(");

    if (!check(TokenType::DELIMITER, ")")) {
        parseParams(func->params);
    }

    expect(TokenType::DELIMITER, ")");
    func->body = parseBlock();

    return func;
}

void Parser::parseParams(std::vector<std::unique_ptr<ASTNode>>& params) {
    do {
        auto param = std::make_unique<Param>();

        if (!check(TokenType::KEYWORD)) {
            error(peek(), "parameter type");
            return;
        }
        param->type = next().value;

        if (!check(TokenType::IDENTIFIER)) {
            error(peek(), "parameter name");
            return;
        }
        param->name = next().value;

        params.push_back(std::move(param));
    } while (match(TokenType::DELIMITER, ","));
}

std::unique_ptr<ASTNode> Parser::parseBlock() {
    auto block = std::make_unique<Block>();

    expect(TokenType::DELIMITER, "{");

    while (!check(TokenType::DELIMITER, "}") && pos < (int)tokens.size()) {
        auto stmt = parseStmt();
        if (stmt) block->stmts.push_back(std::move(stmt));
    }

    if (!check(TokenType::DELIMITER, "}")) {
        error(peek(), "}");
    } else {
        pos++;
    }

    return block;
}

std::unique_ptr<ASTNode> Parser::parseStmt() {
    if (check(TokenType::KEYWORD, "return")) return parseReturn();
    if (check(TokenType::KEYWORD, "if")) return parseIf();
    if (check(TokenType::KEYWORD, "for")) return parseFor();
    if (check(TokenType::KEYWORD, "const") ||
        check(TokenType::KEYWORD, "int") ||
        check(TokenType::KEYWORD, "char") ||
        check(TokenType::KEYWORD, "float")) return parseDecl();
    if (check(TokenType::DELIMITER, "{")) return parseBlock();
    if (check(TokenType::IDENTIFIER)) return parseAssignOrExpr();

    error(peek(), "statement");
    return nullptr;
}

std::unique_ptr<ASTNode> Parser::parseDecl() {
    auto decl = std::make_unique<Decl>();

    decl->isConst = match(TokenType::KEYWORD, "const");

    if (!check(TokenType::KEYWORD)) {
        error(peek(), "type");
    }
    decl->type = next().value;

    if (!check(TokenType::IDENTIFIER)) {
        error(peek(), "variable name");
    }
    decl->name = next().value;

    if (match(TokenType::OPERATOR, "=")) {
        decl->init = parseEquality();
    }

    expect(TokenType::DELIMITER, ";");

    return decl;
}

std::unique_ptr<ASTNode> Parser::parseAssignOrExpr() {
    std::string name = next().value;

    if (check(TokenType::OPERATOR) &&
        (peek().value == "=" || peek().value == "+=" || peek().value == "-=")) {
        auto assign = std::make_unique<Assign>();
        assign->left = name;
        assign->op = next().value;
        assign->right = parseEquality();
        expect(TokenType::DELIMITER, ";");
        return assign;
    }

    auto expr = parsePostfix();
    expect(TokenType::DELIMITER, ";");
    return expr;
}

std::unique_ptr<ASTNode> Parser::parseReturn() {
    auto ret = std::make_unique<Return>();
    next();

    if (!check(TokenType::DELIMITER, ";")) {
        ret->expr = parseEquality();
    }

    expect(TokenType::DELIMITER, ";");
    return ret;
}

std::unique_ptr<ASTNode> Parser::parseIf() {
    auto ifStmt = std::make_unique<If>();
    next();

    expect(TokenType::DELIMITER, "(");
    ifStmt->cond = parseEquality();
    expect(TokenType::DELIMITER, ")");

    ifStmt->thenStmt = parseStmt();

    if (match(TokenType::KEYWORD, "else")) {
        ifStmt->elseStmt = parseStmt();
    }

    return ifStmt;
}

std::unique_ptr<ASTNode> Parser::parseFor() {
    auto forStmt = std::make_unique<For>();
    next();

    expect(TokenType::DELIMITER, "(");

    if (!check(TokenType::DELIMITER, ";")) {
        if (check(TokenType::KEYWORD, "int") || check(TokenType::KEYWORD, "char") ||
            check(TokenType::KEYWORD, "float") || check(TokenType::KEYWORD, "const")) {
            forStmt->init = parseDecl();
        } else {
            forStmt->init = parseAssignOrExpr();
        }
    } else {
        next();
    }

    if (!check(TokenType::DELIMITER, ";")) {
        forStmt->cond = parseEquality();
    }
    expect(TokenType::DELIMITER, ";");

    if (!check(TokenType::DELIMITER, ")")) {
        forStmt->inc = parseEquality();
    }
    expect(TokenType::DELIMITER, ")");

    forStmt->body = parseStmt();

    return forStmt;
}

std::unique_ptr<ASTNode> Parser::parseEquality() {
    auto left = parseRelational();

    while (match(TokenType::OPERATOR, "==") || match(TokenType::OPERATOR, "!=")) {
        auto op = std::make_unique<Operation>();
        op->op = tokens[pos - 1].value;
        op->left = std::move(left);
        op->right = parseRelational();
        left = std::move(op);
    }

    return left;
}

std::unique_ptr<ASTNode> Parser::parseRelational() {
    auto left = parseAdditive();

    while (match(TokenType::OPERATOR, "<") || match(TokenType::OPERATOR, ">") ||
           match(TokenType::OPERATOR, "<=") || match(TokenType::OPERATOR, ">=")) {
        auto op = std::make_unique<Operation>();
        op->op = tokens[pos - 1].value;
        op->left = std::move(left);
        op->right = parseAdditive();
        left = std::move(op);
    }

    return left;
}


std::unique_ptr<ASTNode> Parser::parseAdditive() {
    auto left = parseMultiplicative();

    while (match(TokenType::OPERATOR, "+") || match(TokenType::OPERATOR, "-")) {
        auto op = std::make_unique<Operation>();
        op->op = tokens[pos - 1].value;
        op->left = std::move(left);
        op->right = parseMultiplicative();
        left = std::move(op);
    }

    return left;
}

std::unique_ptr<ASTNode> Parser::parseMultiplicative() {
    auto left = parsePrimary();

    while (match(TokenType::OPERATOR, "*") || match(TokenType::OPERATOR, "/") ||
           match(TokenType::OPERATOR, "%")) {
        auto op = std::make_unique<Operation>();
        op->op = tokens[pos - 1].value;
        op->left = std::move(left);
        op->right = parsePrimary();
        left = std::move(op);
    }

    return left;
}

std::unique_ptr<ASTNode> Parser::parsePostfix() {
    auto expr = parsePrimary();

    if (match(TokenType::OPERATOR, "++")) {
        auto op = std::make_unique<Operation>();
        op->op = "postinc";
        op->left = std::move(expr);
        return op;
    }

    if (match(TokenType::OPERATOR, "--")) {
        auto op = std::make_unique<Operation>();
        op->op = "postdec";
        op->left = std::move(expr);
        return op;
    }

    return expr;
}

std::unique_ptr<ASTNode> Parser::parsePrimary() {
    if (match(TokenType::INTEGER, "")) {
        auto lit = std::make_unique<Literal>();
        lit->type = "int";
        lit->value = tokens[pos - 1].value;
        return lit;
    }

    if (match(TokenType::FLOAT_POINT, "")) {
        auto lit = std::make_unique<Literal>();
        lit->type = "float";
        lit->value = tokens[pos - 1].value;
        return lit;
    }

    if (match(TokenType::STRING, "")) {
        auto lit = std::make_unique<Literal>();
        lit->type = "string";
        lit->value = tokens[pos - 1].value;
        return lit;
    }

    if (match(TokenType::IDENTIFIER, "")) {
        std::string name = tokens[pos - 1].value;

        if (check(TokenType::DELIMITER, "(")) {
            return parseFunctionCall(name);
        }

        auto var = std::make_unique<Variable>();
        var->name = name;
        return var;
    }

    if (match(TokenType::DELIMITER, "(")) {
        auto expr = parseEquality();
        expect(TokenType::DELIMITER, ")");
        return expr;
    }

    error(peek(), "expression");
    return nullptr;
}

std::unique_ptr<ASTNode> Parser::parseFunctionCall(const std::string& name) {
    auto call = std::make_unique<Operation>();
    call->op = "call";

    auto var = std::make_unique<Variable>();
    var->name = name;
    call->left = std::move(var);

    expect(TokenType::DELIMITER, "(");

    if (!check(TokenType::DELIMITER, ")")) {
        call->right = parseEquality();

        while (match(TokenType::DELIMITER, ",")) {
            parseEquality();
        }
    }

    expect(TokenType::DELIMITER, ")");

    return call;
}
