#include "../../include/frontend/Lexer.h"
#include <cctype>

Lexer::Lexer(const std::string &sourceCode)
    : source(sourceCode), position(0), currentLine(1)
{
    keywords = {
        {"int", TokenType::Int},
        {"if", TokenType::If},
        {"else", TokenType::Else},
        {"while", TokenType::While}};
}

char Lexer::peek() const
{
    if (position >= source.length())
        return '\0';
    return source[position];
}

char Lexer::advance()
{
    char current = peek();
    position++;

    if (current == '\n')
        currentLine++;

    return current;
}

Token Lexer::getNextToken()
{
    // Skip whitespace
    while (std::isspace(static_cast<unsigned char>(peek())))
    {
        advance();
    }

    if (position >= source.length())
    {
        return {TokenType::EndOfFile, "", currentLine};
    }

    char c = peek();

    /* ===== IDENTIFIERS / KEYWORDS ===== */
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_')
    {
        std::string text;

        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')
        {
            text += advance();
        }

        auto it = keywords.find(text);
        if (it != keywords.end())
        {
            return {it->second, text, currentLine};
        }

        return {TokenType::Identifier, text, currentLine};
    }

    /* ===== NUMBERS ===== */
    if (std::isdigit(static_cast<unsigned char>(c)))
    {
        std::string num;

        while (std::isdigit(static_cast<unsigned char>(peek())))
        {
            num += advance();
        }

        return {TokenType::Number, num, currentLine};
    }

    /* ===== SINGLE CHARACTER TOKENS ===== */
    advance();

    switch (c)
    {
    case '=':
        return {TokenType::Assign, "=", currentLine};
    case '+':
        return {TokenType::Plus, "+", currentLine};
    case '-':
        return {TokenType::Minus, "-", currentLine};
    case '*':
        return {TokenType::Star, "*", currentLine};
    case '/':
        return {TokenType::Slash, "/", currentLine};
    case ';':
        return {TokenType::Semicolon, ";", currentLine};
    case '(':
        return {TokenType::LeftParen, "(", currentLine};
    case ')':
        return {TokenType::RightParen, ")", currentLine};
    case '{':
        return {TokenType::LeftBrace, "{", currentLine};
    case '}':
        return {TokenType::RightBrace, "}", currentLine};
    default:
        return {TokenType::Unknown, std::string(1, c), currentLine};
    }
}