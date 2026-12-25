#pragma once

#include "../trace.hpp"

namespace dsal {

// Returns the position of the first bracket that breaks the balance, or -1 if the text is balanced.
inline int firstUnbalanced(const std::string& text, Trace& t) {
    const std::string openers = "([{";
    const std::string closers = ")]}";
    std::vector<char> stack;
    std::vector<int> positions;

    for (int i = 0; i < static_cast<int>(text.size()); i++) {
        char c = text[i];
        if (openers.find(c) != std::string::npos) {
            stack.push_back(c);
            positions.push_back(i);
            t.after(Op::Write, "Push " + str(c), {row("Input", text, {{i, "active"}}), row("Stack", stack, {{static_cast<int>(stack.size()) - 1, "write"}})});
        } else if (closers.find(c) != std::string::npos) {
            char expected = openers[closers.find(c)];
            t.after(Op::Compare, "Does " + str(c) + " close the top of the stack?", {row("Input", text, {{i, "compare"}}), row("Stack", stack, {{static_cast<int>(stack.size()) - 1, "compare"}})});
            if (stack.empty() || stack.back() != expected) {
                return i;
            }
            stack.pop_back();
            positions.pop_back();
            t.after(Op::Write, "It matches, pop " + str(expected), {row("Input", text, {{i, "active"}}), row("Stack", stack)});
        }
    }
    return positions.empty() ? -1 : positions.back();
}

}  // namespace dsal
