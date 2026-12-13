#ifndef MINIC_IR_H
#define MINIC_IR_H

#include "parser.h"

enum class AddressKind { Empty, Literal, Variable, Temporary, Label };

struct Address {
    AddressKind kind = AddressKind::Empty;
    std::string text;
    ValueType type = ValueType::Unchecked;
};

// A jump uses the result slot for its destination label.
struct Quadruple {
    std::string operation;
    Address first;
    Address second;
    Address result;
};

std::vector<Quadruple> generateIntermediateCode(const SyntaxNode& tree);

#endif
