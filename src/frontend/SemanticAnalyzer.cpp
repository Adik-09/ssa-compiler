#include "../../include/frontend/SemanticAnalyzer.h"

/* ================= Scope Management ================= */

void SemanticAnalyzer::enterScope()
{
    scopes.push_back({});
}

void SemanticAnalyzer::exitScope()
{
    scopes.pop_back();
}

bool SemanticAnalyzer::isDeclared(const std::string &name) const
{
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it)
    {
        if (it->find(name) != it->end())
            return true;
    }
    return false;
}

void SemanticAnalyzer::declare(const std::string &name)
{
    if (scopes.empty())
        throw std::runtime_error("Internal error: no scope available");

    auto &currentScope = scopes.back();

    if (currentScope.find(name) != currentScope.end())
    {
        throw std::runtime_error("Semantic Error: Variable '" + name + "' already declared in this scope");
    }

    currentScope[name] = "int"; // Only int supported
}

/* ================= Program Entry ================= */

void SemanticAnalyzer::analyze(const std::vector<std::unique_ptr<Stmt>> &program)
{
    enterScope(); // global scope

    for (const auto &stmt : program)
    {
        analyzeStatement(stmt.get());
    }

    exitScope();
}

/* ================= Statement Analysis ================= */

void SemanticAnalyzer::analyzeStatement(const Stmt *stmt)
{
    if (auto varDecl = dynamic_cast<const VarDeclStmt *>(stmt))
    {
        declare(varDecl->variableName);

        if (varDecl->initializer)
            analyzeExpression(varDecl->initializer.get());
    }
    else if (auto assign = dynamic_cast<const AssignmentStmt *>(stmt))
    {
        if (!isDeclared(assign->variableName))
        {
            throw std::runtime_error("Semantic Error: Variable '" +
                                     assign->variableName + "' not declared");
        }

        analyzeExpression(assign->value.get());
    }
    else if (auto block = dynamic_cast<const BlockStmt *>(stmt))
    {
        enterScope();

        for (const auto &innerStmt : block->statements)
        {
            analyzeStatement(innerStmt.get());
        }

        exitScope();
    }
    else if (auto ifStmt = dynamic_cast<const IfStmt *>(stmt))
    {
        analyzeExpression(ifStmt->condition.get());

        analyzeStatement(ifStmt->thenBranch.get());

        if (ifStmt->elseBranch)
            analyzeStatement(ifStmt->elseBranch.get());
    }
    else if (auto whileStmt = dynamic_cast<const WhileStmt *>(stmt))
    {
        analyzeExpression(whileStmt->condition.get());
        analyzeStatement(whileStmt->body.get());
    }
}

/* ================= Expression Analysis ================= */

void SemanticAnalyzer::analyzeExpression(const Expr *expr)
{
    if (dynamic_cast<const NumberExpr *>(expr))
    {
        return;
    }
    else if (auto var = dynamic_cast<const VariableExpr *>(expr))
    {
        if (!isDeclared(var->name))
        {
            throw std::runtime_error("Semantic Error: Variable '" +
                                     var->name + "' not declared");
        }
    }
    else if (auto bin = dynamic_cast<const BinaryExpr *>(expr))
    {
        analyzeExpression(bin->left.get());
        analyzeExpression(bin->right.get());
    }
}