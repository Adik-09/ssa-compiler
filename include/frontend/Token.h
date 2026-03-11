#pragma once
#include <string>

enum class TokenType
{
    Int,
    If,
    Else,
    While,
    Identifier,
    Number,
    Assign,
    Plus,
    Minus,
    Semicolon,
    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,
    Star,
    Slash,
    EndOfFile,
    Unknown
};

struct Token
{
    TokenType type;
    std::string lexeme;
    int line;
};