#pragma once

#include <queue>

#include "bst_insert.hpp"

namespace dsal {

inline void visit(const Bst& root, const BstNode* node, std::vector<int>& output, Trace& t) {
    output.push_back(node->key);
    t.after(Op::Read, "Visit " + str(node->key), {tree("Tree", root, {{node, "active"}}), row("Output", output, {{static_cast<int>(output.size()) - 1, "write"}})});
}

inline void preorder(const Bst& root, const BstNode* node, std::vector<int>& output, Trace& t) {
    if (!node) return;
    visit(root, node, output, t);
    preorder(root, node->left.get(), output, t);
    preorder(root, node->right.get(), output, t);
}

inline void inorder(const Bst& root, const BstNode* node, std::vector<int>& output, Trace& t) {
    if (!node) return;
    inorder(root, node->left.get(), output, t);
    visit(root, node, output, t);
    inorder(root, node->right.get(), output, t);
}

inline void postorder(const Bst& root, const BstNode* node, std::vector<int>& output, Trace& t) {
    if (!node) return;
    postorder(root, node->left.get(), output, t);
    postorder(root, node->right.get(), output, t);
    visit(root, node, output, t);
}

inline void levelOrder(const Bst& root, std::vector<int>& output, Trace& t) {
    std::queue<const BstNode*> waiting;
    if (root) waiting.push(root.get());
    while (!waiting.empty()) {
        const BstNode* node = waiting.front();
        waiting.pop();
        visit(root, node, output, t);
        if (node->left) waiting.push(node->left.get());
        if (node->right) waiting.push(node->right.get());
    }
}

}  // namespace dsal
