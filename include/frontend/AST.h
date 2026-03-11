#pragma once
#include <string>
#include <vector>
#include <memory>

class ASTNode
{
public:
    virtual ~ASTNode() = default;
};

class Expr : public ASTNode
{
public:
    virtual ~Expr() = default;
};

class Stmt : public ASTNode
{
public:
    virtual ~Stmt() = default;
};

// ==================== EXPRESSIONS ====================

class NumberExpr : public Expr
{
public:
    int value;
    NumberExpr(int val) : value(val) {}
};

class VariableExpr : public Expr
{
public:
    std::string name;
    VariableExpr(const std::string &n) : name(n) {}
};

class BinaryExpr : public Expr
{
public:
    std::string op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    BinaryExpr(const std::string &operation,
               std::unique_ptr<Expr> lhs,
               std::unique_ptr<Expr> rhs)
        : op(operation),
          left(std::move(lhs)),
          right(std::move(rhs)) {}
};

// ==================== STATEMENTS ====================

// Variable Declaration: int x = expr;
class VarDeclStmt : public Stmt
{
public:
    std::string variableName;
    std::unique_ptr<Expr> initializer;

    VarDeclStmt(const std::string &name,
                std::unique_ptr<Expr> init)
        : variableName(name),
          initializer(std::move(init)) {}
};

// Assignment: x = expr;
class AssignmentStmt : public Stmt
{
public:
    std::string variableName;
    std::unique_ptr<Expr> value;

    AssignmentStmt(const std::string &name,
                   std::unique_ptr<Expr> val)
        : variableName(name),
          value(std::move(val)) {}
};

// Block: { statements }
class BlockStmt : public Stmt
{
public:
    std::vector<std::unique_ptr<Stmt>> statements;
};

// If statement
class IfStmt : public Stmt
{
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<BlockStmt> thenBranch;
    std::unique_ptr<BlockStmt> elseBranch;

    IfStmt(std::unique_ptr<Expr> cond,
           std::unique_ptr<BlockStmt> thenB,
           std::unique_ptr<BlockStmt> elseB = nullptr)
        : condition(std::move(cond)),
          thenBranch(std::move(thenB)),
          elseBranch(std::move(elseB)) {}
};

// While statement
class WhileStmt : public Stmt
{
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<BlockStmt> body;

    WhileStmt(std::unique_ptr<Expr> cond,
              std::unique_ptr<BlockStmt> bdy)
        : condition(std::move(cond)),
          body(std::move(bdy)) {}
};