// The scanner groups source characters into tokens and reports invalid text.
#include "lexer.h"
#include <iomanip>
#include <sstream>
#include <unordered_map>

using namespace std;

namespace {

bool isDigit(char ch) {
    return ch >= '0' && ch <= '9';
}

bool startsName(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

bool continuesName(char ch) {
    return startsName(ch) || isDigit(ch);
}

bool isLineBreak(char ch) {
    return ch == '\r' || ch == '\n';
}

struct Cursor {
    const string& source;
    size_t index;
    SourcePosition position = {1, 1};

    // Skip the UTF-8 marker without counting it as a source column.
    explicit Cursor(const string& text)
        : source(text), index(text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0) {}

    bool atEnd() const {
        return index == source.size();
    }

    char peek(size_t ahead = 0) const {
        return ahead < source.size() - index ? source[index + ahead] : '\0';
    }

    char take() {
        const char ch = source[index++];
        if (isLineBreak(ch)) {
            // CRLF counts as one line break.
            if (ch == '\r' && peek() == '\n') {
                ++index;
            }
            ++position.line;
            position.column = 1;
        } else {
            ++position.column;
        }
        return ch;
    }
};

void skipComment(Cursor& cursor, LexicalResult& result) {
    const SourcePosition start = cursor.position;
    cursor.take();
    const char second = cursor.take();
    if (second == '/') {
        while (!cursor.atEnd() && !isLineBreak(cursor.peek())) {
            cursor.take();
        }
        return;
    }
    while (!cursor.atEnd()) {
        if (cursor.peek() == '*' && cursor.peek(1) == '/') {
            cursor.take();
            cursor.take();
            return;
        }
        cursor.take();
    }
    result.errors.push_back({start, "Unterminated block comment. Expected */."});
}

TokenKind wordKind(const string& word) {
    // Check for a keyword after reading the whole word.
    static const unordered_map<string, TokenKind> keywords = {
        {"int", TokenKind::IntKeyword}, {"float", TokenKind::FloatKeyword},
        {"if", TokenKind::IfKeyword}, {"else", TokenKind::ElseKeyword},
        {"while", TokenKind::WhileKeyword}, {"print", TokenKind::PrintKeyword}
    };
    const auto found = keywords.find(word);
    return found == keywords.end() ? TokenKind::Identifier : found->second;
}

void scanNumber(Cursor& cursor, LexicalResult& result) {
    const size_t startIndex = cursor.index;
    const SourcePosition start = cursor.position;
    const bool hasWholeDigits = isDigit(cursor.peek());
    while (isDigit(cursor.peek())) {
        cursor.take();
    }
    const bool hasPoint = cursor.peek() == '.';
    bool validFraction = true;
    if (hasPoint) {
        cursor.take();
        validFraction = isDigit(cursor.peek());
        while (isDigit(cursor.peek())) {
            cursor.take();
        }
    }
    const bool hasBadSuffix = continuesName(cursor.peek()) || cursor.peek() == '.';
    // Report a malformed number once, then resume at the next token.
    if (!hasWholeDigits || !validFraction || hasBadSuffix) {
        while (continuesName(cursor.peek()) || cursor.peek() == '.') {
            cursor.take();
        }
        const string text = cursor.source.substr(startIndex, cursor.index - startIndex);
        result.errors.push_back({start, "Invalid number '" + text + "'."});
        return;
    }
    const TokenKind kind = hasPoint ? TokenKind::Float : TokenKind::Integer;
    result.tokens.push_back({kind, cursor.source.substr(startIndex, cursor.index - startIndex), start});
}

void scanString(Cursor& cursor, LexicalResult& result) {
    const size_t startIndex = cursor.index;
    const SourcePosition start = cursor.position;
    bool valid = true;
    cursor.take();
    while (!cursor.atEnd() && !isLineBreak(cursor.peek())) {
        if (cursor.peek() == '"') {
            cursor.take();
            if (valid) {
                result.tokens.push_back({TokenKind::String, cursor.source.substr(startIndex, cursor.index - startIndex), start});
            }
            return;
        }
        if (cursor.peek() == '\\') {
            const SourcePosition escapeStart = cursor.position;
            cursor.take();
            if (cursor.atEnd() || isLineBreak(cursor.peek())) {
                break;
            }
            const char escaped = cursor.take();
            if (escaped != '"' && escaped != '\\' && escaped != 'n' && escaped != 't' && escaped != 'r') {
                result.errors.push_back({escapeStart, "Unknown escape in string. Use \\n, \\t, \\r, \\\\, or \\\"."});
                valid = false;
            }
        } else if (cursor.peek() == '\0') {
            result.errors.push_back({cursor.position, "Unexpected zero byte in string."});
            cursor.take();
            valid = false;
        } else {
            cursor.take();
        }
    }
    result.errors.push_back({start, "Unterminated string. Expected a closing double quote."});
}

TokenKind withOptionalEqual(Cursor& cursor, TokenKind single, TokenKind pair) {
    if (cursor.peek() == '=') {
        cursor.take();
        return pair;
    }
    return single;
}

bool punctuationKind(Cursor& cursor, char ch, TokenKind& kind) {
    switch (ch) {
        case '+': kind = TokenKind::Plus; break;
        case '-': kind = TokenKind::Minus; break;
        case '*': kind = TokenKind::Star; break;
        case '/': kind = TokenKind::Slash; break;
        case '^': kind = TokenKind::Power; break;
        case '=': kind = withOptionalEqual(cursor, TokenKind::Assign, TokenKind::Equal); break;
        case '<': kind = withOptionalEqual(cursor, TokenKind::Less, TokenKind::LessEqual); break;
        case '>': kind = withOptionalEqual(cursor, TokenKind::Greater, TokenKind::GreaterEqual); break;
        case '!':
            if (cursor.peek() != '=') {
                return false;
            }
            cursor.take();
            kind = TokenKind::NotEqual;
            break;
        case '(': kind = TokenKind::LeftParen; break;
        case ')': kind = TokenKind::RightParen; break;
        case '{': kind = TokenKind::LeftBrace; break;
        case '}': kind = TokenKind::RightBrace; break;
        case ';': kind = TokenKind::Semicolon; break;
        default: return false;
    }
    return true;
}

string unexpectedCharacter(char ch) {
    const auto byte = static_cast<unsigned char>(ch);
    if (byte >= 32 && byte <= 126) {
        return string("Unexpected character '") + ch + "'.";
    }
    ostringstream message;
    message << "Unexpected byte 0x" << uppercase << hex << setw(2) << setfill('0') << static_cast<unsigned int>(byte) << '.';
    return message.str();
}

}

LexicalResult scanSource(const string& source) {
    Cursor cursor(source);
    LexicalResult result;
    // Use a hash table for lookup and keep the displayed names in source order.
    unordered_map<string, size_t> nameIndices;
    while (!cursor.atEnd()) {
        const char ch = cursor.peek();
        const SourcePosition start = cursor.position;
        const size_t startIndex = cursor.index;
        if (ch == ' ' || ch == '\t' || ch == '\v' || ch == '\f' || isLineBreak(ch)) {
            cursor.take();
        } else if (ch == '/' && (cursor.peek(1) == '/' || cursor.peek(1) == '*')) {
            skipComment(cursor, result);
        } else if (startsName(ch)) {
            do {
                cursor.take();
            } while (continuesName(cursor.peek()));
            const string word = source.substr(startIndex, cursor.index - startIndex);
            const TokenKind kind = wordKind(word);
            result.tokens.push_back({kind, word, start});
            if (kind == TokenKind::Identifier) {
                const auto inserted = nameIndices.emplace(word, result.identifiers.size());
                if (inserted.second) {
                    result.identifiers.push_back({word, start, 1});
                } else {
                    ++result.identifiers[inserted.first->second].occurrences;
                }
            }
        } else if (isDigit(ch) || (ch == '.' && isDigit(cursor.peek(1)))) {
            scanNumber(cursor, result);
        } else if (ch == '"') {
            scanString(cursor, result);
        } else {
            cursor.take();
            TokenKind kind = TokenKind::EndOfFile;
            if (punctuationKind(cursor, ch, kind)) {
                result.tokens.push_back({kind, source.substr(startIndex, cursor.index - startIndex), start});
            } else {
                result.errors.push_back({start, unexpectedCharacter(ch)});
            }
        }
    }
    result.tokens.push_back({TokenKind::EndOfFile, "", cursor.position});
    return result;
}

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::IntKeyword: return "KW_INT";
        case TokenKind::FloatKeyword: return "KW_FLOAT";
        case TokenKind::IfKeyword: return "KW_IF";
        case TokenKind::ElseKeyword: return "KW_ELSE";
        case TokenKind::WhileKeyword: return "KW_WHILE";
        case TokenKind::PrintKeyword: return "KW_PRINT";
        case TokenKind::Identifier: return "IDENTIFIER";
        case TokenKind::Integer: return "INTEGER";
        case TokenKind::Float: return "FLOAT";
        case TokenKind::String: return "STRING";
        case TokenKind::Plus: return "PLUS";
        case TokenKind::Minus: return "MINUS";
        case TokenKind::Star: return "STAR";
        case TokenKind::Slash: return "SLASH";
        case TokenKind::Power: return "POWER";
        case TokenKind::Assign: return "ASSIGN";
        case TokenKind::Equal: return "EQUAL";
        case TokenKind::NotEqual: return "NOT_EQUAL";
        case TokenKind::Less: return "LESS";
        case TokenKind::LessEqual: return "LESS_EQUAL";
        case TokenKind::Greater: return "GREATER";
        case TokenKind::GreaterEqual: return "GREATER_EQUAL";
        case TokenKind::LeftParen: return "LEFT_PAREN";
        case TokenKind::RightParen: return "RIGHT_PAREN";
        case TokenKind::LeftBrace: return "LEFT_BRACE";
        case TokenKind::RightBrace: return "RIGHT_BRACE";
        case TokenKind::Semicolon: return "SEMICOLON";
        case TokenKind::EndOfFile: return "EOF";
    }
    return "UNKNOWN";
}
