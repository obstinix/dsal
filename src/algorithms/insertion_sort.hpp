#pragma once

#include "../trace.hpp"

namespace dsal {

inline std::vector<int> insertionSort(std::vector<int> a, Trace& t) {
    int n = static_cast<int>(a.size());
    for (int i = 1; i < n; i++) {
        int key = a[i];
        t.after(Op::Read, "Take " + str(key) + " out of the array", {row("Array", a, {{i, "active"}}, {{"i", i}})});
        int j = i - 1;
        while (j >= 0) {
            t.before(Op::Compare, "Is " + str(a[j]) + " greater than " + str(key) + "?", {row("Array", a, {{j, "compare"}}, {{"j", j}}), row("Key", std::vector<int>{key}, {{0, "active"}})});
            if (a[j] <= key) break;
            a[j + 1] = a[j];
            t.after(Op::Write, "Shift " + str(a[j]) + " one place right", {row("Array", a, {{j + 1, "write"}}, {{"j", j}}), row("Key", std::vector<int>{key}, {{0, "active"}})});
            j--;
        }
        a[j + 1] = key;
        t.after(Op::Write, "Place " + str(key) + " at position " + str(j + 1), {row("Array", a, with(range(0, i + 1, "done"), {{j + 1, "write"}}))});
    }
    return a;
}

}  // namespace dsal
