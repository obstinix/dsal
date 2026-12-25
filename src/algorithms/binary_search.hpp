#pragma once

#include "../trace.hpp"

namespace dsal {

inline int binarySearch(const std::vector<int>& a, int target, Trace& t) {
    int low = 0;
    int high = static_cast<int>(a.size()) - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        t.after(Op::Compare, "Compare the middle value " + str(a[middle]) + " with " + str(target), {row("Array", a, with(outside(low, high, a.size()), {{middle, "compare"}}), {{"low", low}, {"middle", middle}, {"high", high}})});
        if (a[middle] == target) {
            return middle;
        }
        if (a[middle] < target) {
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }
    return -1;
}

}  // namespace dsal
