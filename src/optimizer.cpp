#include "optimizer.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <unordered_map>
#include <unordered_set>

using namespace std;

namespace {

bool fitsInt(long long number) {
    return number >= numeric_limits<int32_t>::min() &&
           number <= numeric_limits<int32_t>::max();
}

// Read decimal integers only. A number outside the int range stays in the original code.
bool readInteger(const Address& address, long long& value) {
    if (address.kind != AddressKind::Literal || address.type != ValueType::Int) {
        return false;
    }
    const char* start = address.text.c_str();
    char* end = nullptr;
    value = strtoll(start, &end, 10);
    return end != start && *end == '\0' && fitsInt(value);
}

// Use a wider number for the calculation so we can check the result before folding.
bool calculate(const string& op, long long left, long long right, long long& result) {
    if (op == "+") {
        result = left + right;
    } else if (op == "-") {
        result = left - right;
    } else if (op == "*") {
        result = left * right;
    } else if (op == "/") {
        // Leave a division by zero for the original execution path.
        if (right == 0) {
            return false;
        }
        result = left / right;
    } else if (op == "==") {
        result = left == right;
    } else if (op == "!=") {
        result = left != right;
    } else if (op == "<") {
        result = left < right;
    } else if (op == "<=") {
        result = left <= right;
    } else if (op == ">") {
        result = left > right;
    } else if (op == ">=") {
        result = left >= right;
    } else {
        return false;
    }
    return fitsInt(result);
}

// Turn a calculation with known integer inputs into a copy of its answer.
void foldInteger(Quadruple& instruction) {
    long long left = 0;
    if (instruction.result.kind != AddressKind::Temporary ||
        instruction.result.type != ValueType::Int ||
        !readInteger(instruction.first, left)) {
        return;
    }

    long long result = left;
    if (instruction.operation == "neg") {
        result = -left;
        if (!fitsInt(result)) {
            return;
        }
    } else if (instruction.operation != "pos") {
        long long right = 0;
        if (!readInteger(instruction.second, right) ||
            !calculate(instruction.operation, left, right, result)) {
            return;
        }
    }

    instruction.operation = "=";
    instruction.first = {AddressKind::Literal, to_string(result), ValueType::Int};
    instruction.second = {};
}

// Replace a temporary input when its value is already known.
void replaceKnown(Address& input, const unordered_map<string, Address>& known) {
    if (input.kind == AddressKind::Temporary) {
        const auto found = known.find(input.text);
        if (found != known.end()) {
            input = found->second;
        }
    }
}

bool copiesInteger(const Quadruple& instruction) {
    long long value = 0;
    return instruction.operation == "=" && instruction.result.kind == AddressKind::Temporary &&
           readInteger(instruction.first, value);
}

// A copy of a known constant can go away once no instruction reads its temporary.
void removeUnusedConstants(vector<Quadruple>& code) {
    unordered_set<string> used;
    for (const Quadruple& instruction : code) {
        if (instruction.first.kind == AddressKind::Temporary) {
            used.insert(instruction.first.text);
        }
        if (instruction.second.kind == AddressKind::Temporary) {
            used.insert(instruction.second.text);
        }
    }
    code.erase(remove_if(code.begin(), code.end(), [&used](const Quadruple& instruction) {
        return copiesInteger(instruction) && used.count(instruction.result.text) == 0;
    }), code.end());
}

}

vector<Quadruple> optimizeIntermediateCode(const vector<Quadruple>& code) {
    vector<Quadruple> optimized = code;
    unordered_map<string, Address> known;

    // Remember temporary values only within a straight run of instructions.
    // A label can be reached from another path, so restart there and after jumps.
    for (Quadruple& instruction : optimized) {
        if (instruction.operation == "label") {
            known.clear();
        }

        replaceKnown(instruction.first, known);
        replaceKnown(instruction.second, known);
        foldInteger(instruction);

        if (instruction.result.kind == AddressKind::Temporary) {
            if (copiesInteger(instruction)) {
                known[instruction.result.text] = instruction.first;
            } else {
                known.erase(instruction.result.text);
            }
        }
        if (instruction.operation == "goto" || instruction.operation == "if_false") {
            known.clear();
        }
    }

    removeUnusedConstants(optimized);
    return optimized;
}
