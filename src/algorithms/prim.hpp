#pragma once

#include "graph.hpp"

namespace dsal {

struct SpanningTree {
    std::vector<int> edges;  // indices into graph.edges
    int cost = 0;
    int reached = 0;
};

// Prim's algorithm. If the graph is not connected, the tree covers only the part reachable from `start`.
inline SpanningTree minimumSpanningTree(const Graph& graph, int start, Trace& t) {
    SpanningTree result;
    std::vector<bool> inTree(graph.size());
    std::vector<int> members{start};
    inTree[start] = true;

    while (true) {
        int best = -1;
        for (int i = 0; i < static_cast<int>(graph.edges.size()); i++) {
            const Edge& edge = graph.edges[i];
            if (inTree[edge.from] == inTree[edge.to]) continue;  // does not cross the border of the tree
            t.before(Op::Compare, graph.names[edge.from] + "-" + graph.names[edge.to] + " costs " + str(edge.weight) + (best < 0 ? ", the first candidate" : ", the best so far costs " + str(graph.edges[best].weight)), {graphPanel(graph, marked(members, "done"), with(marked(result.edges, "done"), {{best, "active"}, {i, "compare"}}), true)});
            if (best < 0 || edge.weight < graph.edges[best].weight) {
                best = i;
            }
        }
        if (best < 0) break;

        int added = inTree[graph.edges[best].from] ? graph.edges[best].to : graph.edges[best].from;
        inTree[added] = true;
        members.push_back(added);
        result.edges.push_back(best);
        result.cost += graph.edges[best].weight;
        t.after(Op::Write, "Take the cheapest edge and add " + graph.names[added] + ". Total cost " + str(result.cost), {graphPanel(graph, with(marked(members, "done"), {{added, "write"}}), with(marked(result.edges, "done"), {{best, "write"}}), true)});
    }
    result.reached = static_cast<int>(members.size());
    return result;
}

}  // namespace dsal
