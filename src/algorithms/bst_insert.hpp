#pragma once

#include <memory>

#include "../trace.hpp"

namespace dsal {

struct BstNode {
    int key;
    std::unique_ptr<BstNode> left;
    std::unique_ptr<BstNode> right;

    std::string label() const { return str(key); }
};

using Bst = std::unique_ptr<BstNode>;

// Smaller keys go left; equal and larger keys go right.
inline void insert(Bst& root, int key, Trace& t) {
    Bst* link = &root;
    while (*link) {
        t.before(Op::Compare, "Is " + str(key) + " less than " + str((*link)->key) + "?", {tree("Tree", root, {{link->get(), "compare"}})});
        if (key < (*link)->key) {
            link = &(*link)->left;
        } else {
            link = &(*link)->right;
        }
    }
    *link = std::make_unique<BstNode>(BstNode{key, nullptr, nullptr});
    t.after(Op::Write, "Free position found, attach " + str(key), {tree("Tree", root, {{link->get(), "write"}})});
}

inline int height(const Bst& node) {
    return node ? 1 + std::max(height(node->left), height(node->right)) : 0;
}

inline int minimum(const Bst& root) {
    const BstNode* node = root.get();
    while (node->left) node = node->left.get();
    return node->key;
}

}  // namespace dsal
