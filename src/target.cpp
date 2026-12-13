#include "target.h"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

using namespace std;

namespace {

// Keep the checks in the generated program so they run only on the path it takes.
const char* runtime = R"cpp(#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

std::int32_t checkedInt(long long value) {
    if (value < std::numeric_limits<std::int32_t>::min() ||
        value > std::numeric_limits<std::int32_t>::max()) {
        throw std::runtime_error("integer overflow");
    }
    return static_cast<std::int32_t>(value);
}

double checkedFloat(double value) {
    if (!std::isfinite(value)) {
        throw std::runtime_error("floating-point result is out of range");
    }
    return value;
}

template <typename Number>
Number divide(Number left, Number right) {
    if (right == 0) {
        throw std::runtime_error("division by zero");
    }
    return left / right;
}

int main() {
    try {
        std::cout << std::setprecision(std::numeric_limits<double>::digits10);
)cpp";

// Keep MiniC escapes and encode other bytes that could be read as C++ syntax.
string stringLiteral(const string& literal) {
    string result = "\"";
    for (size_t index = 1; index + 1 < literal.size(); ++index) {
        const auto byte = static_cast<unsigned char>(literal[index]);
        if (byte == '\\') {
            result += '\\';
            result += literal[++index];
        } else if (byte < 32 || byte >= 127 || byte == '?') {
            result += '\\';
            result += static_cast<char>('0' + (byte >> 6));
            result += static_cast<char>('0' + ((byte >> 3) & 7));
            result += static_cast<char>('0' + (byte & 7));
        } else {
            result += static_cast<char>(byte);
        }
    }
    return result + '"';
}

// Write integers in decimal, even when the MiniC source used leading zeros.
// Unary minus also accepts the magnitude needed to write the smallest int.
string integerLiteral(const string& literal, bool negated) {
    const char* start = literal.c_str();
    char* end = nullptr;
    const long long value = strtoll(start, &end, 10);
    const long long min = numeric_limits<int32_t>::min();
    const long long max = negated ? -min : numeric_limits<int32_t>::max();
    if (end == start || *end != '\0' || value < min || value > max) {
        throw invalid_argument("int literal is out of range: " + literal);
    }
    return to_string(value) + "LL";
}

// Keep enough digits to write the same double back out as a C++ literal.
string floatLiteral(const string& literal) {
    const char* start = literal.c_str();
    char* end = nullptr;
    const double value = strtod(start, &end);
    if (end == start || *end != '\0' || !isfinite(value)) {
        throw invalid_argument("float literal is out of range: " + literal);
    }
    ostringstream formatted;
    formatted << showpoint << setprecision(numeric_limits<double>::max_digits10) << value;
    return formatted.str();
}

string operand(const Address& address, bool negated = false) {
    if (address.kind != AddressKind::Literal) {
        return address.text;
    }
    if (address.type == ValueType::String) {
        return stringLiteral(address.text);
    }
    if (address.type == ValueType::Int) {
        return integerLiteral(address.text, negated);
    }
    return floatLiteral(address.text);
}

// Promote integer inputs before doing arithmetic so the overflow check can see the result.
string calculation(const Quadruple& instruction) {
    const string& op = instruction.operation;
    const bool integer = instruction.result.type == ValueType::Int;
    string left = operand(instruction.first, op == "neg");
    if (op == "=" || op == "pos") {
        return left;
    }
    if (op == "int_to_float") {
        return "static_cast<double>(" + left + ")";
    }

    string right = operand(instruction.second);
    if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
        return left + " " + op + " " + right;
    }
    if (integer) {
        left = "static_cast<long long>(" + left + ")";
        if (op == "/") {
            right = "static_cast<long long>(" + right + ")";
        }
    }

    string expression;
    if (op == "neg") {
        expression = "-(" + left + ")";
    } else if (op == "^") {
        expression = "std::pow(" + left + ", " + right + ")";
    } else if (op == "/") {
        expression = "divide(" + left + ", " + right + ")";
    } else if (op == "+" || op == "-" || op == "*") {
        expression = left + " " + op + " " + right;
    } else {
        throw logic_error("unknown intermediate instruction: " + op);
    }
    return (integer ? "checkedInt(" : "checkedFloat(") + expression + ")";
}

// Declare storage before the first label so a jump never skips a C++ declaration.
void writeDeclarations(ostream& output, const vector<Quadruple>& code) {
    unordered_set<string> declared;
    for (const Quadruple& instruction : code) {
        const Address& result = instruction.result;
        if ((result.kind == AddressKind::Variable || result.kind == AddressKind::Temporary) &&
            declared.insert(result.text).second) {
            const char* type = result.type == ValueType::Int ? "std::int32_t" : "double";
            output << "        " << type << ' ' << result.text << " = 0;\n";
        }
    }
}

// Keep each quadruple visible as one statement or label in the generated source.
void writeInstruction(ostream& output, const Quadruple& instruction) {
    const string& op = instruction.operation;
    const string& result = instruction.result.text;
    if (op == "label") {
        output << "    " << result << ":;\n";
    } else if (op == "goto") {
        output << "        goto " << result << ";\n";
    } else if (op == "if_false") {
        output << "        if (" << operand(instruction.first) << " == 0) goto " << result << ";\n";
    } else if (op == "print") {
        output << "        std::cout << " << operand(instruction.first) << " << '\\n';\n";
    } else {
        output << "        " << result << " = " << calculation(instruction) << ";\n";
    }
}

}

string generateTargetCode(const vector<Quadruple>& code) {
    ostringstream output;
    output << runtime;
    writeDeclarations(output, code);
    for (const Quadruple& instruction : code) {
        writeInstruction(output, instruction);
    }
    output << R"cpp(    } catch (const std::runtime_error& error) {
        std::cerr << "Runtime error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
)cpp";
    return output.str();
}
