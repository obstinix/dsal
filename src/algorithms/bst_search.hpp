#pragma once

#include "bst_insert.hpp"

namespace dsal {

inline const BstNode* search(const Bst& root, int key, Trace& t) {
    const BstNode* node = root.get();
    while (node) {
        t.before(Op::Compare, "Compare " + str(key) + " with " + str(node->key), {tree("Tree", root, {{node, "compare"}})});
        if (key == node->key) {
            return node;
        }
        if (key < node->key) {
            node = node->left.get();
        } else {
            node = node->right.get();
        }
    }
    return nullptr;
}

}  // namespace dsal
