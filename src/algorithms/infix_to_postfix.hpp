#pragma once

#include "../trace.hpp"

namespace dsal {

inline int precedence(const std::string& op) {
    if (op == "^") return 3;
    if (op == "*" || op == "/") return 2;
    if (op == "+" || op == "-") return 1;
    return 0;
}

// Expects tokens that already form a valid infix expression.
inline std::vector<std::string> infixToPostfix(const std::vector<std::string>& tokens, Trace& t) {
    std::vector<std::string> output;
    std::vector<std::string> stack;
    auto show = [&](int i) { return std::vector<Panel>{row("Infix", tokens, {{i, "active"}}), row("Stack", stack), row("Postfix", output)}; };  // trace

    for (int i = 0; i < static_cast<int>(tokens.size()); i++) {
        const std::string& token = tokens[i];
        if (token == "(") {
            stack.push_back(token);
            t.after(Op::Write, "Push the opening bracket", show(i));
        } else if (token == ")") {
            while (stack.back() != "(") {
                output.push_back(stack.back());
                stack.pop_back();
                t.after(Op::Write, "Pop " + output.back() + " to the output", show(i));
            }
            stack.pop_back();
            t.after(Op::Write, "Discard the opening bracket", show(i));
        } else if (precedence(token) == 0) {
            output.push_back(token);
            t.after(Op::Write, "Operand " + token + " goes straight to the output", show(i));
        } else {
            // ^ groups from the right, so an equal precedence only pops for the other operators.
            while (!stack.empty() && precedence(stack.back()) >= precedence(token) + (token == "^")) {
                output.push_back(stack.back());
                stack.pop_back();
                t.after(Op::Write, output.back() + " binds at least as tightly as " + token + ", pop it", show(i));
            }
            stack.push_back(token);
            t.after(Op::Write, "Push " + token, show(i));
        }
    }
    while (!stack.empty()) {
        output.push_back(stack.back());
        stack.pop_back();
        t.after(Op::Write, "Input is finished, pop " + output.back(), show(-1));
    }
    return output;
}

}  // namespace dsal
