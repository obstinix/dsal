#pragma once

#include <cctype>
#include <memory>

#include "../trace.hpp"

namespace dsal {

struct ExpressionNode {
    char symbol;
    std::unique_ptr<ExpressionNode> left;
    std::unique_ptr<ExpressionNode> right;

    std::string label() const { return str(symbol); }
};

using Expression = std::unique_ptr<ExpressionNode>;

inline Panel forest(const std::vector<Expression>& stack) {
    return {"{\"type\":\"tree\",\"title\":\"Stack of subtrees, top first\",\"roots\":" +
            jsonArray(std::vector<int>(stack.size()), [&, i = stack.size()](int) mutable { return binaryNodeJson(stack[--i], {}); }) + "}"};
}

// Builds the tree from a prefix expression by reading it from right to left.
inline Expression buildExpression(const std::string& prefix, Trace& t) {
    std::vector<Expression> stack;
    for (int i = static_cast<int>(prefix.size()) - 1; i >= 0; i--) {
        auto node = std::make_unique<ExpressionNode>(ExpressionNode{prefix[i], nullptr, nullptr});
        if (!std::isalnum(static_cast<unsigned char>(prefix[i]))) {
            if (stack.size() < 2) {
                t.fail("'" + str(prefix[i]) + "' at position " + str(i + 1) + " does not have two operands after it");
                return nullptr;
            }
            node->left = std::move(stack.back());
            stack.pop_back();
            node->right = std::move(stack.back());
            stack.pop_back();
        }
        stack.push_back(std::move(node));
        t.after(Op::Write, "Read " + str(prefix[i]) + " and push its subtree", {row("Prefix", prefix, {{i, "active"}}), forest(stack)});
    }
    if (stack.size() != 1) {
        t.fail("The expression has operands left over, so an operator is missing");
        return nullptr;
    }
    return std::move(stack.back());
}

// Postorder without recursion: the second stack receives the nodes in reverse postorder.
inline std::string postorder(const Expression& root, Trace& t) {
    std::vector<const ExpressionNode*> pending{root.get()};
    std::vector<const ExpressionNode*> reversed;
    while (!pending.empty()) {
        const ExpressionNode* node = pending.back();
        pending.pop_back();
        reversed.push_back(node);
        if (node->left) pending.push_back(node->left.get());
        if (node->right) pending.push_back(node->right.get());
    }

    std::string output;
    while (!reversed.empty()) {
        output += reversed.back()->symbol;
        t.after(Op::Read, "Pop " + str(output.back()) + " from the second stack", {tree("Expression tree", root, {{reversed.back(), "active"}}), row("Postfix", output, {{static_cast<int>(output.size()) - 1, "write"}})});
        reversed.pop_back();
    }
    return output;
}

}  // namespace dsal
