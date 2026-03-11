#pragma once
#include "Token.h"
#include <string>
#include <unordered_map>

class Lexer
{
private:
    std::string source;
    size_t position;
    int currentLine;
    std::unordered_map<std::string, TokenType> keywords;

    char peek() const;
    char advance();
    void skipWhitespace();

public:
    Lexer(const std::string &sourceCode);
    Token getNextToken();
};