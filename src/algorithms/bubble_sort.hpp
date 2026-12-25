#pragma once

#include "../trace.hpp"

namespace dsal {

inline std::vector<int> bubbleSort(std::vector<int> a, Trace& t) {
    int unsorted = static_cast<int>(a.size());
    while (unsorted > 1) {
        int lastSwap = 0;
        for (int j = 1; j < unsorted; j++) {
            t.before(Op::Compare, "Is " + str(a[j - 1]) + " greater than " + str(a[j]) + "?", {row("Array", a, {{j - 1, "compare"}, {j, "compare"}}, {{"unsorted", unsorted - 1}})});
            if (a[j - 1] > a[j]) {
                std::swap(a[j - 1], a[j]);
                t.after(Op::Write, "Swap them", {row("Array", a, {{j - 1, "write"}, {j, "write"}}, {{"unsorted", unsorted - 1}})});
                lastSwap = j;
            }
        }
        unsorted = lastSwap;
        t.after(Op::Done, "Everything after the last swap is in place", {row("Array", a, range(unsorted, a.size(), "done"))});
    }
    return a;
}

}  // namespace dsal
