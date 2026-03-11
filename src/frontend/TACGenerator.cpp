#include "../../include/frontend/TACGenerator.h"

/* ================= TEMP ================= */

std::string TACGenerator::newTemp()
{
    return "t" + std::to_string(++tempCounter);
}

std::string TACGenerator::newLabel()
{
    return "L" + std::to_string(++labelCounter);
}

/* ================= ENTRY ================= */

TACProgram TACGenerator::generate(
    const std::vector<std::unique_ptr<Stmt>> &ast)
{
    for (const auto &stmt : ast)
    {
        generateStmt(stmt.get());
    }
    return program;
}

/* ================= STATEMENTS ================= */

void TACGenerator::generateStmt(const Stmt *stmt)
{
    if (auto varDecl = dynamic_cast<const VarDeclStmt *>(stmt))
    {
        std::string value = generateExpr(varDecl->initializer.get());
        program.add(TACType::Assign, varDecl->variableName, value);
    }

    else if (auto assign = dynamic_cast<const AssignmentStmt *>(stmt))
    {
        std::string value = generateExpr(assign->value.get());
        program.add(TACType::Assign, assign->variableName, value);
    }

    else if (auto block = dynamic_cast<const BlockStmt *>(stmt))
    {
        for (const auto &s : block->statements)
            generateStmt(s.get());
    }

    else if (auto ifStmt = dynamic_cast<const IfStmt *>(stmt))
    {
        std::string cond = generateExpr(ifStmt->condition.get());

        std::string trueLabel = newLabel();
        std::string endLabel = newLabel();

        program.add(TACType::IfGoto, "", cond, "", trueLabel);
        program.add(TACType::Goto, "", "", "", endLabel);

        program.add(TACType::Label, trueLabel);

        generateStmt(ifStmt->thenBranch.get());

        program.add(TACType::Label, endLabel);
    }

    else if (auto whileStmt = dynamic_cast<const WhileStmt *>(stmt))
    {
        std::string startLabel = newLabel();
        std::string bodyLabel = newLabel();
        std::string endLabel = newLabel();

        program.add(TACType::Label, startLabel);

        std::string cond = generateExpr(whileStmt->condition.get());

        program.add(TACType::IfGoto, "", cond, "", bodyLabel);
        program.add(TACType::Goto, "", "", "", endLabel);

        program.add(TACType::Label, bodyLabel);

        generateStmt(whileStmt->body.get());

        program.add(TACType::Goto, "", "", "", startLabel);

        program.add(TACType::Label, endLabel);
    }
}

/* ================= EXPRESSIONS ================= */

std::string TACGenerator::generateExpr(const Expr *expr)
{
    if (auto num = dynamic_cast<const NumberExpr *>(expr))
    {
        return std::to_string(num->value);
    }

    else if (auto var = dynamic_cast<const VariableExpr *>(expr))
    {
        return var->name;
    }

    else if (auto bin = dynamic_cast<const BinaryExpr *>(expr))
    {
        std::string left = generateExpr(bin->left.get());
        std::string right = generateExpr(bin->right.get());

        std::string temp = newTemp();
        program.add(TACType::Binary, temp, left, bin->op, right);

        return temp;
    }

    return "";
}