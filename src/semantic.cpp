#include "semantic.h"
#include <unordered_map>
#include <utility>

using namespace std;

namespace {

// Each block has its own table of variable names.
struct Scope {
    size_t id;
    unordered_map<string, size_t> names;
};

class SemanticChecker {
public:
    SemanticResult check(SyntaxNode& tree);

private:
    SemanticResult result;
    vector<Scope> scopes{{0, {}}};
    size_t nextScope = 1;

    void report(const SyntaxNode& name, const string& message);
    ValueType resolve(SyntaxNode& name);
    void checkStore(const SyntaxNode& name, ValueType target, ValueType value);
    void checkStatements(SyntaxNode& statements);
    void checkBlock(SyntaxNode& block);
    void checkDeclaration(SyntaxNode& declaration);
    void checkAssignment(SyntaxNode& assignment);
    ValueType checkExpression(SyntaxNode& expression);
    ValueType checkValue(SyntaxNode& value);
};

void SemanticChecker::report(const SyntaxNode& name, const string& message) {
    result.errors.push_back({name.token.position, message});
}

ValueType SemanticChecker::resolve(SyntaxNode& name) {
    // Start with the current block so a local name can hide an outer name.
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
        const auto found = scope->names.find(name.token.text);
        if (found != scope->names.end()) {
            name.symbolId = found->second;
            name.type = result.symbols[name.symbolId - 1].type;
            return name.type;
        }
    }
    report(name, "Variable '" + name.token.text + "' is not declared here.");
    name.type = ValueType::Invalid;
    return name.type;
}

// An int fits in a float. A float could lose its fraction in an int.
void SemanticChecker::checkStore(const SyntaxNode& name, ValueType target, ValueType value) {
    if (target == ValueType::Int && value == ValueType::Float) {
        report(name, "Cannot store a float in int variable '" + name.token.text + "'.");
    }
}

void SemanticChecker::checkDeclaration(SyntaxNode& declaration) {
    auto& parts = declaration.children;
    SyntaxNode& name = parts[1];
    Scope& scope = scopes.back();
    const ValueType declared = parts[0].token.kind == TokenKind::IntKeyword
        ? ValueType::Int : ValueType::Float;
    const bool duplicate = scope.names.count(name.token.text) != 0;
    if (duplicate) {
        report(name, "Variable '" + name.token.text + "' is already declared in this scope.");
    }

    // Check the initializer before making the new name visible.
    if (parts.size() == 5) {
        const ValueType value = checkExpression(parts[3]);
        if (!duplicate) {
            checkStore(name, declared, value);
        }
    }
    if (duplicate) {
        name.type = ValueType::Invalid;
        return;
    }

    name.type = declared;
    name.symbolId = result.symbols.size() + 1;
    scope.names.emplace(name.token.text, name.symbolId);
    result.symbols.push_back({name.symbolId, name.token.text, declared, scope.id, name.token.position});
}

void SemanticChecker::checkAssignment(SyntaxNode& assignment) {
    auto& parts = assignment.children;
    SyntaxNode& name = parts[0];
    const ValueType target = resolve(name);
    const ValueType value = checkExpression(parts[2]);
    checkStore(name, target, value);
}

// Open a scope for this block and close it after checking its statements.
void SemanticChecker::checkBlock(SyntaxNode& block) {
    scopes.push_back({nextScope++, {}});
    checkStatements(block.children[1]);
    scopes.pop_back();
}

void SemanticChecker::checkStatements(SyntaxNode& statements) {
    for (SyntaxNode& statement : statements.children) {
        if (statement.rule == "Declaration") {
            checkDeclaration(statement);
        } else if (statement.rule == "Assignment") {
            checkAssignment(statement);
        } else if (statement.rule == "Print statement") {
            checkExpression(statement.children[2]);
        } else if (statement.rule == "If statement" || statement.rule == "While statement") {
            checkExpression(statement.children[2]);
            checkBlock(statement.children[4]);
            if (statement.children.size() == 7) {
                checkBlock(statement.children[6]);
            }
        }
    }
}

ValueType SemanticChecker::checkValue(SyntaxNode& value) {
    switch (value.token.kind) {
        case TokenKind::Identifier: return resolve(value);
        case TokenKind::Integer: value.type = ValueType::Int; break;
        case TokenKind::Float: value.type = ValueType::Float; break;
        case TokenKind::String: value.type = ValueType::String; break;
        default: value.type = ValueType::Invalid;
    }
    return value.type;
}

// Pick the result type from the operator and its two input types.
ValueType binaryType(TokenKind operation, ValueType left, ValueType right) {
    // An operand already has an error, so skip the type rule for this operator.
    if (left == ValueType::Invalid || right == ValueType::Invalid) {
        return ValueType::Invalid;
    }
    switch (operation) {
        case TokenKind::Equal:
        case TokenKind::NotEqual:
        case TokenKind::Less:
        case TokenKind::LessEqual:
        case TokenKind::Greater:
        case TokenKind::GreaterEqual:
            return ValueType::Int;
        case TokenKind::Power:
            return ValueType::Float;
        default:
            return left == ValueType::Float || right == ValueType::Float
                ? ValueType::Float : ValueType::Int;
    }
}

ValueType SemanticChecker::checkExpression(SyntaxNode& expression) {
    if (expression.isToken) {
        return checkValue(expression);
    }

    auto& parts = expression.children;
    // The middle child holds the expression inside parentheses.
    if (expression.rule == "Primary" && parts.size() == 3) {
        return checkExpression(parts[1]);
    }
    if (expression.rule == "Unary" && parts.size() == 2) {
        parts[0].type = checkExpression(parts[1]);
        return parts[0].type;
    }

    // In a sum or product, each operator uses the result to its left.
    ValueType type = checkExpression(parts[0]);
    for (size_t i = 1; i < parts.size(); i += 2) {
        SyntaxNode& operation = parts[i];
        const ValueType right = checkExpression(parts[i + 1]);
        operation.type = binaryType(operation.token.kind, type, right);
        type = operation.type;
    }
    return type;
}

SemanticResult SemanticChecker::check(SyntaxNode& tree) {
    checkStatements(tree.children[0]);
    return move(result);
}

}

SemanticResult checkSemantics(SyntaxNode& tree) {
    return SemanticChecker().check(tree);
}

const char* valueTypeName(ValueType type) {
    switch (type) {
        case ValueType::Int: return "int";
        case ValueType::Float: return "float";
        case ValueType::String: return "string";
        case ValueType::Invalid: return "invalid";
        default: return "unchecked";
    }
}
