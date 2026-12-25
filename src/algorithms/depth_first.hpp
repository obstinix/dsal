#pragma once

#include "graph.hpp"

namespace dsal {

inline void depthFirst(const Graph& graph, const std::vector<std::vector<bool>>& connected, int node,
                       std::vector<bool>& seen, std::vector<int>& path, std::vector<int>& order, Trace& t) {
    auto show = [&](int other) { return std::vector<Panel>{graphPanel(graph, with(with(marked(order, "done"), marked(path, "active")), {{other, "compare"}})), row("Call stack", graph.namesOf(path)), row("Visited", graph.namesOf(order))}; };  // trace

    seen[node] = true;
    order.push_back(node);
    path.push_back(node);
    t.after(Op::Write, "Visit " + graph.names[node], show(-1));
    for (int next = 0; next < graph.size(); next++) {
        if (!connected[node][next]) continue;
        t.before(Op::Compare, "Has " + graph.names[next] + " been visited?", show(next));
        if (!seen[next]) {
            depthFirst(graph, connected, next, seen, path, order, t);
        }
    }
    path.pop_back();
    t.after(Op::Done, graph.names[node] + " has no unvisited neighbours left, go back", show(-1));
}

inline std::vector<int> depthFirst(const Graph& graph, int start, Trace& t) {
    std::vector<bool> seen(graph.size());
    std::vector<int> path;
    std::vector<int> order;
    depthFirst(graph, graph.adjacencyMatrix(), start, seen, path, order, t);
    return order;
}

}  // namespace dsal
