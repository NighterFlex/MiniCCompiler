#ifndef MINIC_SEMANTIC_H
#define MINIC_SEMANTIC_H

#include "parser.h"

// Each declaration gets an ID so variables with the same name stay distinct.
struct Symbol {
    std::size_t id;
    std::string name;
    ValueType type;
    std::size_t scope;
    SourcePosition position;
};

struct SemanticError {
    SourcePosition position;
    std::string message;
};

struct SemanticResult {
    std::vector<Symbol> symbols;
    std::vector<SemanticError> errors;
};

// Check a valid parse tree and mark its tokens with types and symbol IDs.
SemanticResult checkSemantics(SyntaxNode& tree);
const char* valueTypeName(ValueType type);

#endif
