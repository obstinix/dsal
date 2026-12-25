#pragma once

#include "../trace.hpp"

namespace dsal {

inline int linearSearch(const std::vector<int>& a, int target, Trace& t) {
    for (int i = 0; i < static_cast<int>(a.size()); i++) {
        t.before(Op::Compare, "Is " + str(a[i]) + " equal to " + str(target) + "?", {row("Array", a, with(range(0, i, "muted"), {{i, "compare"}}), {{"i", i}})});
        if (a[i] == target) {
            return i;
        }
    }
    return -1;
}

}  // namespace dsal
