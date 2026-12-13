#include "ir.h"
#include <utility>

using namespace std;

namespace {

// The symbol ID keeps two variables with the same name separate.
Address variable(const SyntaxNode& token) {
    return {AddressKind::Variable, "v" + to_string(token.symbolId), token.type};
}

class IntermediateGenerator {
public:
    vector<Quadruple> generate(const SyntaxNode& tree);

private:
    vector<Quadruple> code;
    size_t nextTemporary = 1;
    size_t nextLabel = 1;

    Address temporary(ValueType type);
    Address label();
    void emit(const string& operation, const Address& first = {},
              const Address& second = {}, const Address& result = {});
    Address widen(const Address& value);
    Address expression(const SyntaxNode& node);
    void statements(const SyntaxNode& list);
    void statement(const SyntaxNode& node);
    void controlFlow(const SyntaxNode& node);
};

Address IntermediateGenerator::temporary(ValueType type) {
    return {AddressKind::Temporary, "t" + to_string(nextTemporary++), type};
}

Address IntermediateGenerator::label() {
    return {AddressKind::Label, "L" + to_string(nextLabel++), ValueType::Unchecked};
}

void IntermediateGenerator::emit(const string& operation, const Address& first,
                                 const Address& second, const Address& result) {
    code.push_back({operation, first, second, result});
}

Address IntermediateGenerator::widen(const Address& value) {
    if (value.type == ValueType::Float) {
        return value;
    }
    const Address result = temporary(ValueType::Float);
    emit("int_to_float", value, {}, result);
    return result;
}

Address IntermediateGenerator::expression(const SyntaxNode& node) {
    if (node.isToken) {
        if (node.token.kind == TokenKind::Identifier) {
            return variable(node);
        }
        return {AddressKind::Literal, node.token.text, node.type};
    }

    const auto& parts = node.children;
    // The middle child is the expression inside the parentheses.
    if (node.rule == "Primary" && parts.size() == 3) {
        return expression(parts[1]);
    }
    if (node.rule == "Unary" && parts.size() == 2) {
        const Address input = expression(parts[1]);
        const Address result = temporary(parts[0].type);
        emit(parts[0].token.text == "-" ? "neg" : "pos", input, {}, result);
        return result;
    }

    Address left = expression(parts[0]);
    for (size_t i = 1; i < parts.size(); i += 2) {
        const SyntaxNode& operation = parts[i];
        Address right = expression(parts[i + 1]);
        // A comparison returns an int, even when its inputs are floats.
        const bool compare = node.rule == "Expression";
        const bool useFloat = compare ? (left.type == ValueType::Float || right.type == ValueType::Float)
                                      : operation.type == ValueType::Float;
        if (useFloat) {
            left = widen(left);
            right = widen(right);
        }
        const Address result = temporary(operation.type);
        emit(operation.token.text, left, right, result);
        // For 9 - 3 - 2, the second minus uses the result of 9 - 3.
        left = result;
    }
    return left;
}

void IntermediateGenerator::controlFlow(const SyntaxNode& node) {
    const auto& parts = node.children;
    const bool loop = node.rule == "While statement";
    Address start;
    if (loop) {
        start = label();
        emit("label", {}, {}, start);
    }
    const Address condition = expression(parts[2]);
    const Address skip = label();
    emit("if_false", condition, {}, skip);
    statements(parts[4].children[1]);

    if (loop) {
        // Go back before the condition so the loop checks it again.
        emit("goto", {}, {}, start);
    } else if (parts.size() == 7) {
        const Address end = label();
        // Skip the else block if the first block ran.
        emit("goto", {}, {}, end);
        emit("label", {}, {}, skip);
        statements(parts[6].children[1]);
        emit("label", {}, {}, end);
        return;
    }
    emit("label", {}, {}, skip);
}

void IntermediateGenerator::statement(const SyntaxNode& node) {
    const auto& parts = node.children;
    if (node.rule == "Print statement") {
        emit("print", expression(parts[2]));
        return;
    }
    if (node.rule == "If statement" || node.rule == "While statement") {
        controlFlow(node);
        return;
    }

    const bool declaration = node.rule == "Declaration";
    const Address target = variable(parts[declaration ? 1 : 0]);
    const bool noInitializer = declaration && parts.size() == 3;
    Address value;
    if (noInitializer) {
        value = {AddressKind::Literal, target.type == ValueType::Float ? "0.0" : "0", target.type};
    } else {
        value = expression(parts[declaration ? 3 : 2]);
    }
    if (target.type == ValueType::Float) {
        value = widen(value);
    }
    emit("=", value, {}, target);
}

void IntermediateGenerator::statements(const SyntaxNode& list) {
    for (const SyntaxNode& node : list.children) {
        statement(node);
    }
}

vector<Quadruple> IntermediateGenerator::generate(const SyntaxNode& tree) {
    statements(tree.children[0]);
    return move(code);
}

}

vector<Quadruple> generateIntermediateCode(const SyntaxNode& tree) {
    return IntermediateGenerator().generate(tree);
}
