#pragma once

#include "../trace.hpp"

namespace dsal {

inline bool contains(const std::vector<int>& set, int value) {
    for (int member : set) {
        if (member == value) return true;
    }
    return false;
}

// Combines two sets of unique values. `operation` is "union", "intersection" or "difference".
inline std::vector<int> setOperation(const std::string& operation, const std::vector<int>& a,
                                     const std::vector<int>& b, Trace& t) {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(a.size()); i++) {
        bool shared = contains(b, a[i]);
        t.after(Op::Compare, str(a[i]) + (shared ? " is" : " is not") + " in B", {row("A", a, {{i, "compare"}}), row("B", b), row("Result", result)});
        if (operation == "union" || shared == (operation == "intersection")) {
            result.push_back(a[i]);
            t.after(Op::Write, "Keep " + str(a[i]), {row("A", a, {{i, "active"}}), row("B", b), row("Result", result, {{static_cast<int>(result.size()) - 1, "write"}})});
        }
    }
    if (operation != "union") return result;

    for (int i = 0; i < static_cast<int>(b.size()); i++) {
        bool shared = contains(a, b[i]);
        t.after(Op::Compare, str(b[i]) + (shared ? " is" : " is not") + " in A", {row("A", a), row("B", b, {{i, "compare"}}), row("Result", result)});
        if (!shared) {
            result.push_back(b[i]);
            t.after(Op::Write, "Keep " + str(b[i]), {row("A", a), row("B", b, {{i, "active"}}), row("Result", result, {{static_cast<int>(result.size()) - 1, "write"}})});
        }
    }
    return result;
}

}  // namespace dsal
