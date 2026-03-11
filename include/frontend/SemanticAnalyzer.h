#pragma once
#include "AST.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <stdexcept>

class SemanticAnalyzer
{
private:
    // Stack of scopes (each block creates a new scope)
    std::vector<std::unordered_map<std::string, std::string>> scopes;

    void enterScope();
    void exitScope();

    bool isDeclared(const std::string &name) const;
    void declare(const std::string &name);

    void analyzeStatement(const Stmt *stmt);
    void analyzeExpression(const Expr *expr);

public:
    void analyze(const std::vector<std::unique_ptr<Stmt>> &program);
};