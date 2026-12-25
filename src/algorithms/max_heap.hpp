#pragma once

#include "../trace.hpp"

namespace dsal {

inline std::string heapNodeJson(const std::vector<int>& a, int i, int size, const std::vector<Mark>& marks) {
    if (i >= size) return "null";
    std::string kind;
    for (const Mark& mark : marks) {
        if (mark.index == i) kind = mark.kind;
    }
    std::string children = 2 * i + 1 < size ? "[" + heapNodeJson(a, 2 * i + 1, size, marks) + "," + heapNodeJson(a, 2 * i + 2, size, marks) + "]" : "[]";
    return "{\"label\":" + quote(str(a[i])) + ",\"mark\":" + quote(kind) + ",\"children\":" + children + "}";
}

inline std::vector<Panel> showHeap(const std::vector<int>& a, int size, const std::vector<Mark>& marks) {
    return {row("Array", a, with(range(size, a.size(), "done"), marks)),
            {"{\"type\":\"tree\",\"title\":\"The same values as a heap\",\"roots\":[" + (size ? heapNodeJson(a, 0, size, marks) : "") + "]}"}};
}

// Moves the value at `i` down until neither child is larger. Children of i are 2i + 1 and 2i + 2.
inline void siftDown(std::vector<int>& a, int i, int size, Trace& t) {
    while (2 * i + 1 < size) {
        int child = 2 * i + 1;
        if (child + 1 < size) {
            t.before(Op::Compare, "Which child is larger, " + str(a[child]) + " or " + str(a[child + 1]) + "?", showHeap(a, size, {{child, "compare"}, {child + 1, "compare"}}));
            if (a[child + 1] > a[child]) child++;
        }
        t.before(Op::Compare, "Is the parent " + str(a[i]) + " at least " + str(a[child]) + "?", showHeap(a, size, {{i, "compare"}, {child, "compare"}}));
        if (a[i] >= a[child]) return;
        std::swap(a[i], a[child]);
        t.after(Op::Write, "Swap them", showHeap(a, size, {{i, "write"}, {child, "write"}}));
        i = child;
    }
}

inline void buildMaxHeap(std::vector<int>& a, Trace& t) {
    int size = static_cast<int>(a.size());
    for (int i = size / 2 - 1; i >= 0; i--) {
        siftDown(a, i, size, t);
    }
}

}  // namespace dsal
