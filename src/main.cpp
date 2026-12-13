#include "ir.h"
#include "lexer.h"
#include "native.h"
#include "optimizer.h"
#include "parser.h"
#include "semantic.h"
#include "target.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

void showUsage(ostream& output) {
    output << "Usage: compiler.exe <source.mc> --lex | --parse | --semantic | --ir | --opt | --target | --all\n";
    output << "       compiler.exe --help\n";
}

void printLexeme(const string& lexeme) {
    cout << '"';
    for (const unsigned char ch : lexeme) {
        if (ch == '"' || ch == '\\') {
            cout << '\\' << static_cast<char>(ch);
        } else if (ch < 32 || ch == 127) {
            cout << "\\x" << hex << setw(2) << setfill('0') << static_cast<unsigned int>(ch);
            cout << dec << setfill(' ');
        } else {
            cout << static_cast<char>(ch);
        }
    }
    cout << '"';
}

void showLexicalResult(const LexicalResult& result) {
    cout << "Phase 1 - Lexical analysis\n\n";
    cout << left << setw(7) << "Line" << setw(8) << "Column" << setw(16) << "Token" << "Lexeme\n";
    for (const Token& token : result.tokens) {
        cout << left << setw(7) << token.position.line << setw(8) << token.position.column;
        cout << setw(16) << tokenKindName(token.kind) << right;
        printLexeme(token.text);
        cout << '\n';
    }
    cout << "\nIdentifier table (lexical)\n";
    if (result.identifiers.empty()) {
        cout << "(empty)\n";
        return;
    }
    cout << left << setw(12) << "First line" << setw(14) << "First column" << setw(8) << "Uses" << "Name\n";
    for (const IdentifierEntry& identifier : result.identifiers) {
        cout << setw(12) << identifier.firstPosition.line << setw(14) << identifier.firstPosition.column;
        cout << setw(8) << identifier.occurrences << identifier.name << '\n';
    }
}

void showSyntaxNode(const SyntaxNode& node, size_t depth) {
    cout << string(depth * 2, ' ');
    if (node.isToken) {
        cout << tokenKindName(node.token.kind) << ' ';
        printLexeme(node.token.text);
        cout << " (" << node.token.position.line << ':' << node.token.position.column << ")\n";
        return;
    }
    cout << node.rule << '\n';
    for (const SyntaxNode& child : node.children) {
        showSyntaxNode(child, depth + 1);
    }
}

void showCheckedTokens(const SyntaxNode& node) {
    if (node.isToken && node.type != ValueType::Unchecked) {
        cout << left << setw(7) << node.token.position.line << setw(8) << node.token.position.column;
        cout << setw(9) << valueTypeName(node.type);
        const string symbol = node.symbolId == 0 ? "-" : "#" + to_string(node.symbolId);
        cout << setw(8) << symbol << right;
        printLexeme(node.token.text);
        cout << '\n';
    }
    for (const SyntaxNode& child : node.children) {
        showCheckedTokens(child);
    }
}

void showSemanticResult(const SemanticResult& result, const SyntaxNode& tree) {
    cout << "Phase 3 - Semantic analysis\n\n";
    cout << "Symbol table (scope 0 is global)\n";
    if (result.symbols.empty()) {
        cout << "(empty)\n";
    } else {
        cout << left << setw(8) << "Symbol" << setw(8) << "Scope";
        cout << setw(9) << "Type" << setw(7) << "Line" << setw(8) << "Column" << "Name\n";
        for (const Symbol& symbol : result.symbols) {
            cout << setw(8) << ("#" + to_string(symbol.id)) << setw(8) << symbol.scope;
            cout << setw(9) << valueTypeName(symbol.type) << setw(7) << symbol.position.line;
            cout << setw(8) << symbol.position.column << symbol.name << '\n';
        }
    }
    cout << "\nChecked values and operators\n";
    cout << left << setw(7) << "Line" << setw(8) << "Column";
    cout << setw(9) << "Type" << setw(8) << "Symbol" << "Text\n";
    showCheckedTokens(tree);
}

void showAddress(const Address& address) {
    if (address.kind == AddressKind::Empty) {
        cout << '-';
    } else if (address.type == ValueType::String) {
        printLexeme(address.text);
    } else {
        cout << address.text;
    }
}

// Use the same format before and after optimization so the rows are easy to compare.
void showQuadruples(const vector<Quadruple>& code, const string& heading) {
    cout << heading << "\n\n";
    cout << "(operation, first input, second input, result)\n";
    for (const Quadruple& instruction : code) {
        cout << '(' << instruction.operation << ", ";
        showAddress(instruction.first);
        cout << ", ";
        showAddress(instruction.second);
        cout << ", ";
        showAddress(instruction.result);
        cout << ")\n";
    }
    if (code.empty()) {
        cout << "(no instructions)\n";
    }
}

}

int main(int argc, char* argv[]) {
    if (argc == 2 && string(argv[1]) == "--help") {
        showUsage(cout);
        return 0;
    }
    if (argc != 3) {
        showUsage(cerr);
        return 2;
    }
    const string flag = argv[2];
    const bool showLex = flag == "--lex" || flag == "--all";
    const bool showParse = flag == "--parse" || flag == "--all";
    const bool showSemantic = flag == "--semantic" || flag == "--all";
    const bool showIr = flag == "--ir" || flag == "--all";
    const bool showOpt = flag == "--opt" || flag == "--all";
    const bool showTarget = flag == "--target" || flag == "--all";
    if (!showLex && !showParse && !showSemantic && !showIr && !showOpt && !showTarget) {
        showUsage(cerr);
        return 2;
    }
    const string path = argv[1];
    ifstream input(path, ios::binary);
    if (!input) {
        cerr << "Could not open source file: " << path << '\n';
        return 2;
    }
    string source;
    char buffer[4096];
    // The final read can contain bytes even when it fills only part of the buffer.
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        source.append(buffer, static_cast<size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        cerr << "Could not read source file: " << path << '\n';
        return 2;
    }
    const LexicalResult lexical = scanSource(source);
    if (showLex) {
        showLexicalResult(lexical);
        cout.flush();
    }
    if (!lexical.errors.empty()) {
        for (const LexicalError& error : lexical.errors) {
            cerr << path << ':' << error.position.line << ':' << error.position.column << ": lexical error: " << error.message << '\n';
        }
        return 1;
    }

    SyntaxResult syntax = parseTokens(lexical.tokens);
    if (showParse) {
        cout << (showLex ? "\n" : "") << "Phase 2 - Syntax analysis\n\n";
        showSyntaxNode(syntax.tree, 0);
        cout.flush();
    }
    if (!syntax.errors.empty()) {
        for (const SyntaxError& error : syntax.errors) {
            cerr << path << ':' << error.position.line << ':' << error.position.column << ": syntax error: " << error.message << '\n';
        }
        return 1;
    }

    const SemanticResult semantic = checkSemantics(syntax.tree);
    if (showSemantic) {
        if (showLex || showParse) {
            cout << '\n';
        }
        showSemanticResult(semantic, syntax.tree);
        cout.flush();
    }
    for (const SemanticError& error : semantic.errors) {
        cerr << path << ':' << error.position.line << ':' << error.position.column << ": semantic error: " << error.message << '\n';
    }
    if (!semantic.errors.empty()) {
        return 1;
    }

    // Run this phase for every valid program. The flag only decides what to show.
    const vector<Quadruple> code = generateIntermediateCode(syntax.tree);
    if (showIr) {
        if (showLex || showParse || showSemantic) {
            cout << '\n';
        }
        showQuadruples(code, "Phase 4 - Intermediate code generation");
    }

    // Keep both lists so --all can show what the optimizer changed.
    const vector<Quadruple> optimized = optimizeIntermediateCode(code);
    if (showOpt) {
        if (showIr) {
            cout << '\n';
        }
        showQuadruples(optimized, "Phase 5 - Optimization");
    }
    // Every flag builds and runs the program. The flag only controls the phase details.
    try {
        const string target = generateTargetCode(optimized);
        if (showTarget) {
            cout << (showOpt ? "\n" : "") << "Phase 6 - Target code generation\n\n";
            cout << target << '\n';
        }
        cout.flush();

        const NativeProgram program = buildNativeProgram(target);
        if (showTarget) {
            cout << "Generated C++: " << program.sourcePath << '\n';
            cout << "Executable: " << program.executablePath << '\n';
        }
        cout << "\nProgram output\n";
        cout.flush();
        return runNativeProgram(program);
    } catch (const invalid_argument& error) {
        cerr << path << ": target code error: " << error.what() << '\n';
        return 1;
    } catch (const exception& error) {
        cerr << path << ": build error: " << error.what() << '\n';
        return 2;
    }
}
