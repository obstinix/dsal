#pragma once

#include "graph.hpp"

namespace dsal {

inline std::vector<int> breadthFirst(const Graph& graph, int start, Trace& t) {
    std::vector<std::vector<int>> neighbours = graph.adjacencyList();
    std::vector<bool> seen(graph.size());
    std::vector<int> order;
    std::vector<int> queue{start};  // kept whole so it can be shown; `front` is the next node to take
    std::size_t front = 0;
    seen[start] = true;

    auto show = [&](int node, int other) { return std::vector<Panel>{graphPanel(graph, with(marked(order, "done"), {{node, "active"}, {other, "compare"}})), row("Queue, front first", graph.namesOf({queue.begin() + front, queue.end()})), row("Visited", graph.namesOf(order))}; };  // trace

    while (front < queue.size()) {
        int node = queue[front++];
        order.push_back(node);
        t.after(Op::Read, "Take " + graph.names[node] + " from the front and visit it", show(node, -1));
        for (int next : neighbours[node]) {
            t.before(Op::Compare, "Has " + graph.names[next] + " been seen before?", show(node, next));
            if (!seen[next]) {
                seen[next] = true;
                queue.push_back(next);
                t.after(Op::Write, "No, so add " + graph.names[next] + " to the queue", show(node, next));
            }
        }
    }
    return order;
}

}  // namespace dsal
