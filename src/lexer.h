// These types are shared by the scanner, its display, and the parser.
#ifndef MINIC_LEXER_H
#define MINIC_LEXER_H

#include <cstddef>
#include <string>
#include <vector>

enum class TokenKind {
    IntKeyword, FloatKeyword, IfKeyword, ElseKeyword, WhileKeyword, PrintKeyword,
    Identifier, Integer, Float, String,
    Plus, Minus, Star, Slash, Power,
    Assign, Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    LeftParen, RightParen, LeftBrace, RightBrace, Semicolon,
    EndOfFile
};

struct SourcePosition {
    std::size_t line;
    std::size_t column;
};

struct Token {
    TokenKind kind;
    std::string text;
    SourcePosition position;
};

struct IdentifierEntry {
    std::string name;
    SourcePosition firstPosition;
    std::size_t occurrences;
};

struct LexicalError {
    SourcePosition position;
    std::string message;
};

struct LexicalResult {
    std::vector<Token> tokens;
    std::vector<IdentifierEntry> identifiers;
    std::vector<LexicalError> errors;
};

LexicalResult scanSource(const std::string& source);

const char* tokenKindName(TokenKind kind);

#endif
