#pragma once

#include "../trace.hpp"

namespace dsal {

inline std::vector<int> selectionSort(std::vector<int> a, Trace& t) {
    int n = static_cast<int>(a.size());
    for (int i = 0; i < n - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < n; j++) {
            t.before(Op::Compare, "Is " + str(a[j]) + " smaller than " + str(a[smallest]) + "?", {row("Array", a, with(range(0, i, "done"), {{j, "compare"}, {smallest, "compare"}}), {{"i", i}, {"smallest", smallest}, {"j", j}})});
            if (a[j] < a[smallest]) {
                smallest = j;
            }
        }
        std::swap(a[i], a[smallest]);
        t.after(Op::Write, "Put " + str(a[i]) + " at position " + str(i), {row("Array", a, with(range(0, i, "done"), {{smallest, "write"}, {i, "write"}}))});
    }
    return a;
}

}  // namespace dsal
