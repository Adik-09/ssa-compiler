#pragma once
#include "Lexer.h"
#include "AST.h"
#include <memory>
#include <stdexcept>

class Parser
{
private:
    Lexer &lexer;
    Token currentToken;

    void advance();
    void consume(TokenType expectedType, const std::string &errorMessage);

public:
    Parser(Lexer &lex);

    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<BlockStmt> parseBlock();
    std::unique_ptr<Stmt> parseIfStatement();
    std::unique_ptr<Stmt> parseWhileStatement();
    std::unique_ptr<Stmt> parseAssignment();

    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseTerm();
    std::unique_ptr<Expr> parseFactor();
    std::vector<std::unique_ptr<Stmt>> parseProgram();
    std::unique_ptr<Stmt> parseVarDeclaration();
};