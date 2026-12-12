#ifndef MINIC_PARSER_H
#define MINIC_PARSER_H

#include "lexer.h"

// A branch holds a rule and its children. A leaf holds one source token.
struct SyntaxNode {
    std::string rule;
    Token token{};
    bool isToken = false;
    std::vector<SyntaxNode> children;
};

struct SyntaxError {
    SourcePosition position;
    std::string message;
};

// Keep the partial tree so the user can see what parsed before and after an error.
struct SyntaxResult {
    SyntaxNode tree;
    std::vector<SyntaxError> errors;
};

SyntaxResult parseTokens(const std::vector<Token>& tokens);

#endif
