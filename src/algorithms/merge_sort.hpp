#pragma once

#include <algorithm>

#include "../trace.hpp"

namespace dsal {

inline void mergeSort(std::vector<int>& a, int low, int high, Trace& t) {
    if (high - low < 2) return;
    int middle = low + (high - low) / 2;
    t.after(Op::Read, "Split positions " + str(low) + " to " + str(high - 1) + " at " + str(middle), {row("Array", a, range(low, high, "active"), {{"low", low}, {"middle", middle}})});
    mergeSort(a, low, middle, t);
    mergeSort(a, middle, high, t);

    std::vector<int> merged;
    int left = low;
    int right = middle;
    while (left < middle && right < high) {
        t.before(Op::Compare, "Is " + str(a[left]) + " at most " + str(a[right]) + "?", {row("Array", a, {{left, "compare"}, {right, "compare"}}, {{"left", left}, {"right", right}}), row("Merged", merged)});
        if (a[left] <= a[right]) {
            merged.push_back(a[left++]);
        } else {
            merged.push_back(a[right++]);
        }
    }
    merged.insert(merged.end(), a.begin() + left, a.begin() + middle);
    merged.insert(merged.end(), a.begin() + right, a.begin() + high);
    std::copy(merged.begin(), merged.end(), a.begin() + low);
    t.after(Op::Write, "Copy the merged run back", {row("Array", a, range(low, high, "write")), row("Merged", merged)});
}

inline std::vector<int> mergeSort(std::vector<int> a, Trace& t) {
    mergeSort(a, 0, static_cast<int>(a.size()), t);
    return a;
}

}  // namespace dsal
