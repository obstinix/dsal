#pragma once

#include <algorithm>
#include <memory>

#include "../trace.hpp"

namespace dsal {

// A dictionary kept in a height-balanced search tree.
class AvlDictionary {
public:
    struct Node {
        std::string word;
        std::string meaning;
        int height = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        std::string label() const { return word; }
    };
    using Link = std::unique_ptr<Node>;

    bool insert(const std::string& word, const std::string& meaning, Trace& t) {
        return insert(root_, word, meaning, t);
    }

    bool remove(const std::string& word, Trace& t) { return remove(root_, word, t); }

    // Returns the node, so the caller can read or change its meaning.
    Node* find(const std::string& word, Trace& t) const {
        Node* node = root_.get();
        while (node) {
            t.before(Op::Compare, "Compare '" + word + "' with '" + node->word + "'", show(node, "compare"));
            if (word == node->word) {
                return node;
            }
            if (word < node->word) {
                node = node->left.get();
            } else {
                node = node->right.get();
            }
        }
        return nullptr;
    }

    std::vector<std::string> ascending() const {
        std::vector<std::string> out;
        collect(root_, out);
        return out;
    }

    const Link& root() const { return root_; }
    int height() const { return height(root_); }

private:
    static int height(const Link& node) { return node ? node->height : 0; }
    static int balance(const Link& node) { return height(node->left) - height(node->right); }
    static void refresh(const Link& node) { node->height = 1 + std::max(height(node->left), height(node->right)); }

    static void rotateRight(Link& link) {
        Link lifted = std::move(link->left);
        link->left = std::move(lifted->right);
        refresh(link);
        lifted->right = std::move(link);
        link = std::move(lifted);
        refresh(link);
    }

    static void rotateLeft(Link& link) {
        Link lifted = std::move(link->right);
        link->right = std::move(lifted->left);
        refresh(link);
        lifted->left = std::move(link);
        link = std::move(lifted);
        refresh(link);
    }

    void rebalance(Link& link, Trace& t) {
        refresh(link);
        if (balance(link) > 1) {
            t.before(Op::Compare, "'" + link->word + "' is left-heavy", show(link.get(), "compare"));
            if (balance(link->left) < 0) {
                rotateLeft(link->left);
                t.after(Op::Write, "Rotate its left child left first", show(link->left.get(), "write"));
            }
            rotateRight(link);
            t.after(Op::Write, "Rotate right, '" + link->word + "' moves up", show(link.get(), "write"));
        } else if (balance(link) < -1) {
            t.before(Op::Compare, "'" + link->word + "' is right-heavy", show(link.get(), "compare"));
            if (balance(link->right) > 0) {
                rotateRight(link->right);
                t.after(Op::Write, "Rotate its right child right first", show(link->right.get(), "write"));
            }
            rotateLeft(link);
            t.after(Op::Write, "Rotate left, '" + link->word + "' moves up", show(link.get(), "write"));
        }
    }

    bool insert(Link& link, const std::string& word, const std::string& meaning, Trace& t) {
        if (!link) {
            link = std::make_unique<Node>();
            link->word = word;
            link->meaning = meaning;
            t.after(Op::Write, "Attach '" + word + "'", show(link.get(), "write"));
            return true;
        }
        t.before(Op::Compare, "Compare '" + word + "' with '" + link->word + "'", show(link.get(), "compare"));
        if (word == link->word) return false;
        bool inserted = insert(word < link->word ? link->left : link->right, word, meaning, t);
        rebalance(link, t);
        return inserted;
    }

    bool remove(Link& link, const std::string& word, Trace& t) {
        if (!link) return false;
        t.before(Op::Compare, "Compare '" + word + "' with '" + link->word + "'", show(link.get(), "compare"));
        bool removed = true;
        if (word < link->word) {
            removed = remove(link->left, word, t);
        } else if (word > link->word) {
            removed = remove(link->right, word, t);
        } else if (link->left && link->right) {
            // Two children: take over the smallest word on the right, then remove that word there.
            const Node* next = link->right.get();
            while (next->left) next = next->left.get();
            link->word = next->word;
            link->meaning = next->meaning;
            t.after(Op::Write, "Replace '" + word + "' with its successor '" + link->word + "'", show(link.get(), "write"));
            remove(link->right, std::string(link->word), t);
        } else {
            Link child = std::move(link->left ? link->left : link->right);
            link = std::move(child);
            t.after(Op::Write, "Unlink the node", show(link.get(), "write"));
        }
        if (link) rebalance(link, t);
        return removed;
    }

    static void collect(const Link& node, std::vector<std::string>& out) {
        if (!node) return;
        collect(node->left, out);
        out.push_back(node->word + " = " + node->meaning);
        collect(node->right, out);
    }

    std::vector<Panel> show(const Node* node, const char* kind) const {
        return {tree("Dictionary", root_, {{node, kind}})};
    }

    Link root_;
};

}  // namespace dsal
