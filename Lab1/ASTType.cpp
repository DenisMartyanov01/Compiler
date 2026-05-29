#include "ASTType.h"

void Program::print(int indent) const {
    printIndent(indent);
    std::cout << "Program\n";
    for (auto& f : functions) f->print(indent + 1);
}

void Function::print(int indent) const {
    printIndent(indent);
    std::cout << "Function " << returnType << " " << name << "\n";
    if (!params.empty()) {
        printIndent(indent);
        std::cout << "Params:\n";
        for (auto& p : params) p->print(indent + 1);
    }
    printIndent(indent);
    std::cout << "Body:\n";
    if (body) body->print(indent + 1);
}

void Param::print(int indent) const {
    printIndent(indent);
    std::cout << type << " " << name << "\n";
}

void Block::print(int indent) const {
    printIndent(indent);
    std::cout << "Block\n";
    for (auto& s : stmts) if (s) s->print(indent + 1);
}

void Decl::print(int indent) const {
    printIndent(indent);
    std::cout << (isConst ? "Const " : "") << type << " " << name;
    if (init) {
        std::cout << " = ";
        init->print(0);
    } else {
        std::cout << "\n";
    }
}

void Assign::print(int indent) const {
    printIndent(indent);
    std::cout << "Assign " << left << " " << op << "\n";
    if (right) {
        printIndent(indent + 1);
        std::cout << "Value:\n";
        right->print(indent + 2);
    }
}

void Return::print(int indent) const {
    printIndent(indent);
    std::cout << "Return\n";
    if (expr) expr->print(indent + 1);
}

void If::print(int indent) const {
    printIndent(indent);
    std::cout << "If\n";
    printIndent(indent + 1);
    std::cout << "Cond:\n";
    if (cond) cond->print(indent + 2);
    printIndent(indent + 1);
    std::cout << "Then:\n";
    if (thenStmt) thenStmt->print(indent + 2);
    if (elseStmt) {
        printIndent(indent + 1);
        std::cout << "Else:\n";
        elseStmt->print(indent + 2);
    }
}

void For::print(int indent) const {
    printIndent(indent);
    std::cout << "For\n";
    if (init) {
        printIndent(indent + 1);
        std::cout << "Init:\n";
        init->print(indent + 2);
    }
    if (cond) {
        printIndent(indent + 1);
        std::cout << "Cond:\n";
        cond->print(indent + 2);
    }
    if (inc) {
        printIndent(indent + 1);
        std::cout << "Inc:\n";
        inc->print(indent + 2);
    }
    printIndent(indent + 1);
    std::cout << "Body:\n";
    if (body) body->print(indent + 2);
}

void Operation::print(int indent) const {
    printIndent(indent);
    std::cout << "Operation " << op << "\n";
    if (left) {
        printIndent(indent + 1);
        std::cout << "Left:\n";
        left->print(indent + 2);
    }
    if (right) {
        printIndent(indent + 1);
        std::cout << "Right:\n";
        right->print(indent + 2);
    }
}

void Literal::print(int indent) const {
    printIndent(indent);
    std::cout << type << " " << value << "\n";
}

void Variable::print(int indent) const {
    printIndent(indent);
    std::cout << "Var " << name << "\n";
}
