#pragma once

#include "../trace.hpp"

namespace dsal {

inline int partition(std::vector<int>& a, int low, int high, Trace& t) {
    // The middle element as pivot avoids quadratic time on input that is already sorted.
    std::swap(a[low + (high - low) / 2], a[high]);
    int pivot = a[high];
    t.after(Op::Read, "Use " + str(pivot) + " as the pivot and park it at the end", {row("Array", a, {{high, "active"}}, {{"low", low}, {"pivot", high}})});
    int boundary = low;
    for (int j = low; j < high; j++) {
        t.before(Op::Compare, "Is " + str(a[j]) + " less than " + str(pivot) + "?", {row("Array", a, {{j, "compare"}, {high, "active"}}, {{"boundary", boundary}, {"j", j}, {"pivot", high}})});
        if (a[j] < pivot) {
            std::swap(a[boundary], a[j]);
            t.after(Op::Write, "Move " + str(a[boundary]) + " to the smaller side", {row("Array", a, {{boundary, "write"}, {j, "write"}, {high, "active"}}, {{"boundary", boundary}, {"j", j}, {"pivot", high}})});
            boundary++;
        }
    }
    std::swap(a[boundary], a[high]);
    t.after(Op::Done, "The pivot " + str(pivot) + " is in its final position", {row("Array", a, {{boundary, "done"}}, {{"pivot", boundary}})});
    return boundary;
}

inline void quickSort(std::vector<int>& a, int low, int high, Trace& t) {
    if (low >= high) return;
    int pivot = partition(a, low, high, t);
    quickSort(a, low, pivot - 1, t);
    quickSort(a, pivot + 1, high, t);
}

inline std::vector<int> quickSort(std::vector<int> a, Trace& t) {
    quickSort(a, 0, static_cast<int>(a.size()) - 1, t);
    return a;
}

}  // namespace dsal
