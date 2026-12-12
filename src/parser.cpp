#include "parser.h"
#include <utility>

using namespace std;

namespace {

SyntaxNode branch(const string& rule) {
    SyntaxNode node;
    node.rule = rule;
    return node;
}

bool startsStatement(TokenKind kind) {
    return kind == TokenKind::IntKeyword || kind == TokenKind::FloatKeyword ||
           kind == TokenKind::Identifier || kind == TokenKind::IfKeyword ||
           kind == TokenKind::WhileKeyword || kind == TokenKind::PrintKeyword;
}

bool isComparison(TokenKind kind) {
    return kind == TokenKind::Equal || kind == TokenKind::NotEqual ||
           kind == TokenKind::Less || kind == TokenKind::LessEqual ||
           kind == TokenKind::Greater || kind == TokenKind::GreaterEqual;
}

class Parser {
public:
    explicit Parser(const vector<Token>& input) : tokens(input) {}
    SyntaxResult parse();

private:
    const vector<Token>& tokens;
    size_t position = 0;
    vector<SyntaxError> errors;

    TokenKind kind() const { return tokens[position].kind; }
    bool at(TokenKind expected) const { return kind() == expected; }
    SyntaxNode take();
    SyntaxNode expect(TokenKind expected, const string& description);
    void report(const string& message);
    void recoverStatement(bool inBlock);

    SyntaxNode parseStatements(bool inBlock);
    SyntaxNode parseStatement();
    SyntaxNode parseDeclaration();
    SyntaxNode parseAssignment();
    SyntaxNode parseControlFlow();
    SyntaxNode parseBlock();
    SyntaxNode parsePrint();
    SyntaxNode parseExpression();
    SyntaxNode parseSum();
    SyntaxNode parseProduct();
    SyntaxNode parseUnary();
    SyntaxNode parsePower();
    SyntaxNode parsePrimary();
};

SyntaxNode Parser::take() {
    SyntaxNode node;
    node.token = tokens[position];
    node.isToken = true;
    if (!at(TokenKind::EndOfFile)) {
        ++position;
    }
    return node;
}

SyntaxNode Parser::expect(TokenKind expected, const string& description) {
    if (at(expected)) {
        return take();
    }
    // Leave the current token in place. It might start the next part of the program.
    report("Expected " + description + ".");
    return branch("Missing " + description);
}

void Parser::report(const string& message) {
    const Token& token = tokens[position];
    // Several rules can fail at the same token. Show the first error there.
    if (!errors.empty()) {
        const SourcePosition last = errors.back().position;
        if (last.line == token.position.line && last.column == token.position.column) {
            return;
        }
    }
    errors.push_back({token.position, message + " Found " + tokenKindName(token.kind) + "."});
}

// Resume at a semicolon, the next statement, or the current block's closing brace.
void Parser::recoverStatement(bool inBlock) {
    while (!at(TokenKind::EndOfFile) && !startsStatement(kind())) {
        if (inBlock && at(TokenKind::RightBrace)) {
            return;
        }
        if (at(TokenKind::Semicolon)) {
            ++position;
            return;
        }
        ++position;
    }
}

SyntaxResult Parser::parse() {
    SyntaxNode program = branch("Program");
    program.children.push_back(parseStatements(false));
    program.children.push_back(take());
    return {move(program), move(errors)};
}

SyntaxNode Parser::parseStatements(bool inBlock) {
    SyntaxNode list = branch("Statements");
    // A block stops at its closing brace. The program stops at the end of the file.
    while (!at(TokenKind::EndOfFile) && !(inBlock && at(TokenKind::RightBrace))) {
        if (!startsStatement(kind())) {
            report("Expected a statement.");
            list.children.push_back(branch("Invalid statement"));
            if (!at(TokenKind::Semicolon)) {
                ++position;
            }
            recoverStatement(inBlock);
            continue;
        }
        const size_t previousErrors = errors.size();
        list.children.push_back(parseStatement());
        if (errors.size() != previousErrors) {
            recoverStatement(inBlock);
        }
    }
    return list;
}

SyntaxNode Parser::parseStatement() {
    // The first token tells us which kind of statement to read.
    switch (kind()) {
        case TokenKind::IntKeyword:
        case TokenKind::FloatKeyword: return parseDeclaration();
        case TokenKind::IfKeyword:
        case TokenKind::WhileKeyword: return parseControlFlow();
        case TokenKind::PrintKeyword: return parsePrint();
        default: return parseAssignment();
    }
}

SyntaxNode Parser::parseDeclaration() {
    SyntaxNode node = branch("Declaration");
    node.children.push_back(take());
    node.children.push_back(expect(TokenKind::Identifier, "a variable name"));
    // The value is optional. Read one when the declaration contains an equals sign.
    if (at(TokenKind::Assign)) {
        node.children.push_back(take());
        node.children.push_back(parseExpression());
    }
    node.children.push_back(expect(TokenKind::Semicolon, "';' after the declaration"));
    return node;
}

SyntaxNode Parser::parseAssignment() {
    SyntaxNode node = branch("Assignment");
    node.children.push_back(take());
    node.children.push_back(expect(TokenKind::Assign, "'=' after the variable name"));
    node.children.push_back(parseExpression());
    node.children.push_back(expect(TokenKind::Semicolon, "';' after the assignment"));
    return node;
}

SyntaxNode Parser::parseControlFlow() {
    const bool isIf = at(TokenKind::IfKeyword);
    SyntaxNode node = branch(isIf ? "If statement" : "While statement");
    node.children.push_back(take());
    node.children.push_back(expect(TokenKind::LeftParen, "'(' before the condition"));
    node.children.push_back(parseExpression());
    node.children.push_back(expect(TokenKind::RightParen, "')' after the condition"));
    node.children.push_back(parseBlock());

    // An else belongs to the if whose block we just finished reading.
    if (isIf && at(TokenKind::ElseKeyword)) {
        node.children.push_back(take());
        node.children.push_back(parseBlock());
    }
    return node;
}

SyntaxNode Parser::parseBlock() {
    SyntaxNode node = branch("Block");
    if (!at(TokenKind::LeftBrace)) {
        node.children.push_back(expect(TokenKind::LeftBrace, "'{' to start the block"));
        return node;
    }
    node.children.push_back(take());
    node.children.push_back(parseStatements(true));
    node.children.push_back(expect(TokenKind::RightBrace, "'}' to close the block"));
    return node;
}

SyntaxNode Parser::parsePrint() {
    SyntaxNode node = branch("Print statement");
    node.children.push_back(take());
    node.children.push_back(expect(TokenKind::LeftParen, "'(' after 'print'"));
    // Read either one quoted string or an expression inside print's parentheses.
    node.children.push_back(at(TokenKind::String) ? take() : parseExpression());
    node.children.push_back(expect(TokenKind::RightParen, "')' after the print value"));
    node.children.push_back(expect(TokenKind::Semicolon, "';' after the print statement"));
    return node;
}

SyntaxNode Parser::parseExpression() {
    SyntaxNode node = branch("Expression");
    node.children.push_back(parseSum());
    // Read an optional comparison after reading the arithmetic on the left.
    if (isComparison(kind())) {
        node.children.push_back(take());
        node.children.push_back(parseSum());
    }
    return node;
}

// A sum contains products, so multiplication and division group first.
SyntaxNode Parser::parseSum() {
    SyntaxNode node = branch("Sum");
    node.children.push_back(parseProduct());
    while (at(TokenKind::Plus) || at(TokenKind::Minus)) {
        node.children.push_back(take());
        node.children.push_back(parseProduct());
    }
    return node;
}

SyntaxNode Parser::parseProduct() {
    SyntaxNode node = branch("Product");
    node.children.push_back(parseUnary());
    while (at(TokenKind::Star) || at(TokenKind::Slash)) {
        node.children.push_back(take());
        node.children.push_back(parseUnary());
    }
    return node;
}

SyntaxNode Parser::parseUnary() {
    SyntaxNode node = branch("Unary");
    // A leading sign applies to the whole operand, including any power inside it.
    if (at(TokenKind::Plus) || at(TokenKind::Minus)) {
        node.children.push_back(take());
        node.children.push_back(parseUnary());
    } else {
        node.children.push_back(parsePower());
    }
    return node;
}

// The right operand can contain another power, so 2 ^ 3 ^ 2 groups on the right.
SyntaxNode Parser::parsePower() {
    SyntaxNode node = branch("Power");
    node.children.push_back(parsePrimary());
    if (at(TokenKind::Power)) {
        node.children.push_back(take());
        node.children.push_back(parseUnary());
    }
    return node;
}

SyntaxNode Parser::parsePrimary() {
    SyntaxNode node = branch("Primary");
    if (at(TokenKind::Identifier) || at(TokenKind::Integer) || at(TokenKind::Float)) {
        node.children.push_back(take());
    } else if (at(TokenKind::LeftParen)) {
        // Start a new expression inside the parentheses so its operators stay grouped.
        node.children.push_back(take());
        node.children.push_back(parseExpression());
        node.children.push_back(expect(TokenKind::RightParen, "')' after the expression"));
    } else {
        report("Expected an expression.");
        node.children.push_back(branch("Missing expression"));
    }
    return node;
}

}

SyntaxResult parseTokens(const vector<Token>& tokens) {
    return Parser(tokens).parse();
}
