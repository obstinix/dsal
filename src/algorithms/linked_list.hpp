#pragma once

#include <memory>

#include "../trace.hpp"

namespace dsal {

class LinkedList {
    struct Node {
        int value;
        std::unique_ptr<Node> next;
    };

public:
    void prepend(int value, Trace& t) {
        head_ = std::make_unique<Node>(Node{value, std::move(head_)});
        t.after(Op::Write, "New head " + str(value) + " points at the old head", show({{0, "write"}}));
    }

    void append(int value, Trace& t) {
        std::unique_ptr<Node>* link = &head_;
        int position = 0;
        while (*link) {
            t.before(Op::Read, "Walk past " + str((*link)->value), show({{position, "active"}}));
            link = &(*link)->next;
            position++;
        }
        *link = std::make_unique<Node>(Node{value, nullptr});
        t.after(Op::Write, "Link " + str(value) + " at the tail", show({{position, "write"}}));
    }

    bool remove(int value, Trace& t) {
        std::unique_ptr<Node>* link = &head_;
        int position = 0;
        while (*link) {
            t.before(Op::Compare, "Is " + str((*link)->value) + " the value to remove?", show({{position, "compare"}}));
            if ((*link)->value == value) {
                *link = std::move((*link)->next);
                t.after(Op::Write, "Point the previous link past " + str(value), show({}));
                return true;
            }
            link = &(*link)->next;
            position++;
        }
        return false;
    }

    void reverse(Trace& t) {
        std::unique_ptr<Node> reversed;
        while (head_) {
            std::unique_ptr<Node> rest = std::move(head_->next);
            head_->next = std::move(reversed);
            reversed = std::move(head_);
            head_ = std::move(rest);
            t.after(Op::Write, "Move " + str(reversed->value) + " to the front of the reversed list", {row("Remaining", values(head_), {}, {}, true), row("Reversed", values(reversed), {{0, "write"}}, {}, true)});
        }
        head_ = std::move(reversed);
    }

    std::vector<int> values() const { return values(head_); }

private:
    static std::vector<int> values(const std::unique_ptr<Node>& head) {
        std::vector<int> out;
        for (const Node* node = head.get(); node; node = node->next.get()) out.push_back(node->value);
        return out;
    }

    std::vector<Panel> show(const std::vector<Mark>& marks) const {
        return {row("List, head first", values(), marks, {}, true)};
    }

    std::unique_ptr<Node> head_;
};

}  // namespace dsal
