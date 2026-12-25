#pragma once

#include "bst_insert.hpp"

namespace dsal {

// Swaps the children of every node. The result is ordered from largest to smallest, so an ordinary
// BST search no longer works on it.
inline void mirror(const Bst& root, BstNode* node, Trace& t) {
    if (!node) return;
    std::swap(node->left, node->right);
    t.after(Op::Write, "Swap the children of " + str(node->key), {tree("Tree", root, {{node, "write"}})});
    mirror(root, node->left.get(), t);
    mirror(root, node->right.get(), t);
}

}  // namespace dsal
