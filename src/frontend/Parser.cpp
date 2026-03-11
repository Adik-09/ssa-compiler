#include "../../include/frontend/Parser.h"

Parser::Parser(Lexer &lex) : lexer(lex)
{
    advance();
}

void Parser::advance()
{
    currentToken = lexer.getNextToken();
}

void Parser::consume(TokenType expectedType, const std::string &errorMessage)
{
    if (currentToken.type == expectedType)
    {
        advance();
    }
    else
    {
        throw std::runtime_error("Line " + std::to_string(currentToken.line) + ": " + errorMessage);
    }
}

/* ================= PROGRAM ================= */

std::vector<std::unique_ptr<Stmt>> Parser::parseProgram()
{
    std::vector<std::unique_ptr<Stmt>> statements;

    while (currentToken.type != TokenType::EndOfFile)
    {
        statements.push_back(parseStatement());
    }

    return statements;
}

/* ================= STATEMENTS ================= */

std::unique_ptr<Stmt> Parser::parseVarDeclaration()
{
    consume(TokenType::Int, "Expected 'int'");

    std::string varName = currentToken.lexeme;
    consume(TokenType::Identifier, "Expected variable name");

    consume(TokenType::Assign, "Expected '=' in variable declaration");

    auto initializer = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after variable declaration");

    return std::make_unique<VarDeclStmt>(varName, std::move(initializer));
}

std::unique_ptr<Stmt> Parser::parseStatement()
{
    if (currentToken.type == TokenType::Int)
        return parseVarDeclaration();

    if (currentToken.type == TokenType::If)
        return parseIfStatement();

    if (currentToken.type == TokenType::While)
        return parseWhileStatement();

    if (currentToken.type == TokenType::LeftBrace)
        return parseBlock();

    if (currentToken.type == TokenType::Identifier)
        return parseAssignment();

    throw std::runtime_error("Line " + std::to_string(currentToken.line) +
                             ": Unexpected token in statement");
}

std::unique_ptr<BlockStmt> Parser::parseBlock()
{
    consume(TokenType::LeftBrace, "Expected '{' at the start of block");

    auto block = std::make_unique<BlockStmt>();

    while (currentToken.type != TokenType::RightBrace &&
           currentToken.type != TokenType::EndOfFile)
    {
        block->statements.push_back(parseStatement());
    }

    consume(TokenType::RightBrace, "Expected '}' at the end of block");
    return block;
}

std::unique_ptr<Stmt> Parser::parseIfStatement()
{
    consume(TokenType::If, "Expected 'if'");
    consume(TokenType::LeftParen, "Expected '(' after 'if'");

    auto condition = parseExpression();

    consume(TokenType::RightParen, "Expected ')' after condition");

    auto thenBranch = parseBlock();
    std::unique_ptr<BlockStmt> elseBranch = nullptr;

    if (currentToken.type == TokenType::Else)
    {
        advance();
        elseBranch = parseBlock();
    }

    return std::make_unique<IfStmt>(
        std::move(condition),
        std::move(thenBranch),
        std::move(elseBranch));
}

std::unique_ptr<Stmt> Parser::parseWhileStatement()
{
    consume(TokenType::While, "Expected 'while'");
    consume(TokenType::LeftParen, "Expected '(' after 'while'");

    auto condition = parseExpression();

    consume(TokenType::RightParen, "Expected ')' after condition");

    auto body = parseBlock();

    return std::make_unique<WhileStmt>(
        std::move(condition),
        std::move(body));
}

std::unique_ptr<Stmt> Parser::parseAssignment()
{
    std::string varName = currentToken.lexeme;
    consume(TokenType::Identifier, "Expected variable name");
    consume(TokenType::Assign, "Expected '=' in assignment");

    auto valueExpr = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after assignment");

    return std::make_unique<AssignmentStmt>(
        varName,
        std::move(valueExpr));
}

/* ================= EXPRESSIONS ================= */

std::unique_ptr<Expr> Parser::parseExpression()
{
    auto left = parseTerm();

    while (currentToken.type == TokenType::Plus ||
           currentToken.type == TokenType::Minus)
    {
        std::string op = currentToken.lexeme;
        advance();
        auto right = parseTerm();
        left = std::make_unique<BinaryExpr>(
            op,
            std::move(left),
            std::move(right));
    }

    return left;
}

std::unique_ptr<Expr> Parser::parseTerm()
{
    auto left = parseFactor();

    while (currentToken.type == TokenType::Star ||
           currentToken.type == TokenType::Slash)
    {
        std::string op = currentToken.lexeme;
        advance();
        auto right = parseFactor();
        left = std::make_unique<BinaryExpr>(
            op,
            std::move(left),
            std::move(right));
    }

    return left;
}

std::unique_ptr<Expr> Parser::parseFactor()
{
    if (currentToken.type == TokenType::Number)
    {
        int value = std::stoi(currentToken.lexeme);
        advance();
        return std::make_unique<NumberExpr>(value);
    }

    if (currentToken.type == TokenType::Identifier)
    {
        std::string name = currentToken.lexeme;
        advance();
        return std::make_unique<VariableExpr>(name);
    }

    if (currentToken.type == TokenType::LeftParen)
    {
        advance();
        auto expr = parseExpression();
        consume(TokenType::RightParen, "Expected ')' after expression");
        return expr;
    }

    throw std::runtime_error(
        "Line " + std::to_string(currentToken.line) +
        ": Expected number, variable, or '('");
}