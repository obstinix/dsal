#pragma once

#include <cstdlib>

#include "../trace.hpp"

namespace dsal {

inline double evaluatePostfix(const std::vector<std::string>& tokens, Trace& t) {
    std::vector<double> stack;
    auto show = [&](int i) { return std::vector<Panel>{row("Postfix", tokens, {{i, "active"}}), row("Stack", stack, {{static_cast<int>(stack.size()) - 1, "write"}})}; };  // trace

    for (int i = 0; i < static_cast<int>(tokens.size()); i++) {
        const std::string& token = tokens[i];
        if (std::string("+-*/^").find(token) == std::string::npos) {
            stack.push_back(std::strtod(token.c_str(), nullptr));
            t.after(Op::Write, "Push " + token, show(i));
            continue;
        }
        if (stack.size() < 2) {
            t.fail("'" + token + "' needs two operands, but only " + str(static_cast<int>(stack.size())) + " available");
            return 0;
        }
        double right = stack.back();
        stack.pop_back();
        double left = stack.back();
        stack.pop_back();
        if (token == "/" && right == 0) {
            t.fail("Division by zero");
            return 0;
        }
        double value = token == "+"   ? left + right
                       : token == "-" ? left - right
                       : token == "*" ? left * right
                       : token == "/" ? left / right
                                      : std::pow(left, right);
        if (!std::isfinite(value)) {
            t.fail(str(left) + " " + token + " " + str(right) + " has no finite real value");
            return 0;
        }
        stack.push_back(value);
        t.after(Op::Write, "Pop two values: " + str(left) + " " + token + " " + str(right) + " = " + str(value), show(i));
    }
    if (stack.size() != 1) {
        t.fail(str(static_cast<int>(stack.size())) + " values are left over, so an operator is missing");
        return 0;
    }
    return stack.back();
}

}  // namespace dsal
