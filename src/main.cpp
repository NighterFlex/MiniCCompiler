// The command-line interface reads a source file and shows the selected compiler phase.
#include "lexer.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

namespace {

void showUsage(ostream& output) {
    output << "Usage: compiler.exe <source.mc> --lex\n";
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

}

int main(int argc, char* argv[]) {
    if (argc == 2 && string(argv[1]) == "--help") {
        showUsage(cout);
        return 0;
    }
    if (argc != 3 || string(argv[2]) != "--lex") {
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
    // The last read can contain bytes even when it fills only part of the buffer.
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        source.append(buffer, static_cast<size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        cerr << "Could not read source file: " << path << '\n';
        return 2;
    }
    const LexicalResult result = scanSource(source);
    showLexicalResult(result);
    cout.flush();
    for (const LexicalError& error : result.errors) {
        cerr << path << ':' << error.position.line << ':' << error.position.column << ": lexical error: " << error.message << '\n';
    }
    return result.errors.empty() ? 0 : 1;
}
