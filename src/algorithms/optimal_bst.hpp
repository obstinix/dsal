#pragma once

#include <limits>

#include "../trace.hpp"

namespace dsal {

struct OptimalBst {
    double cost;
    std::vector<std::vector<int>> root;  // root[i][j]: best root for keys i to j, counted from 1
};

inline std::vector<std::vector<std::string>> costRows(const std::vector<std::vector<double>>& cost, int n) {
    std::vector<std::vector<std::string>> rows;
    for (int i = 1; i <= n; i++) {
        rows.push_back({"from k" + str(i)});
        for (int j = 1; j <= n; j++) rows.back().push_back(j < i ? "" : str(cost[i][j]));
    }
    return rows;
}

// `p` holds the access probability of each key, in key order. Unsuccessful searches are not weighted.
inline OptimalBst optimalBst(const std::vector<double>& p, Trace& t) {
    int n = static_cast<int>(p.size());
    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<std::vector<double>> cost(n + 2, std::vector<double>(n + 1, 0));
    std::vector<std::vector<double>> weight = cost;
    std::vector<std::vector<int>> root(n + 2, std::vector<int>(n + 1, 0));
    std::vector<std::string> columns{""};
    for (int j = 1; j <= n; j++) columns.push_back("to k" + str(j));

    for (int length = 1; length <= n; length++) {
        for (int i = 1; i + length - 1 <= n; i++) {
            int j = i + length - 1;
            weight[i][j] = weight[i][j - 1] + p[j - 1];
            cost[i][j] = infinity;
            for (int r = i; r <= j; r++) {
                double candidate = cost[i][r - 1] + cost[r + 1][j] + weight[i][j];
                t.after(Op::Compare, "Keys k" + str(i) + " to k" + str(j) + " with root k" + str(r) + " cost " + str(candidate), {table("Lowest expected cost", columns, costRows(cost, n), {{i - 1, j, "compare"}})});
                if (candidate < cost[i][j]) {
                    cost[i][j] = candidate;
                    root[i][j] = r;
                    t.after(Op::Write, "Best so far: root k" + str(r), {table("Lowest expected cost", columns, costRows(cost, n), {{i - 1, j, "write"}})});
                }
            }
        }
    }
    return {cost[1][n], root};
}

}  // namespace dsal
