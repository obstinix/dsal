#pragma once

#include "max_heap.hpp"

namespace dsal {

inline std::vector<int> heapSort(std::vector<int> a, Trace& t) {
    buildMaxHeap(a, t);
    for (int size = static_cast<int>(a.size()) - 1; size > 0; size--) {
        std::swap(a[0], a[size]);
        t.after(Op::Write, "Move the largest value, " + str(a[size]) + ", behind the heap", showHeap(a, size, {{0, "write"}}));
        siftDown(a, 0, size, t);
    }
    return a;
}

}  // namespace dsal
