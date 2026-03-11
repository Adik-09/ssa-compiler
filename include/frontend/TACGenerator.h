#pragma once
#include "AST.h"
#include "IR.h"
#include <string>

class TACGenerator
{
private:
    TACProgram program;
    int tempCounter = 0;
    int labelCounter = 0;

    std::string newLabel();
    std::string newTemp();

    std::string generateExpr(const Expr *expr);
    void generateStmt(const Stmt *stmt);

public:
    TACProgram generate(const std::vector<std::unique_ptr<Stmt>> &ast);
};