#pragma once

#include "../trace.hpp"

namespace dsal {

struct Edge {
    int from;
    int to;
    int weight = 1;
};

// An undirected graph.
struct Graph {
    std::vector<std::string> names;
    std::vector<Edge> edges;

    int size() const { return static_cast<int>(names.size()); }

    std::vector<std::vector<int>> adjacencyList() const {
        std::vector<std::vector<int>> list(size());
        for (const Edge& edge : edges) {
            list[edge.from].push_back(edge.to);
            list[edge.to].push_back(edge.from);
        }
        return list;
    }

    std::vector<std::vector<bool>> adjacencyMatrix() const {
        std::vector<std::vector<bool>> matrix(size(), std::vector<bool>(size()));
        for (const Edge& edge : edges) matrix[edge.from][edge.to] = matrix[edge.to][edge.from] = true;
        return matrix;
    }

    std::vector<std::string> namesOf(const std::vector<int>& nodes) const {
        std::vector<std::string> out;
        for (int node : nodes) out.push_back(names[node]);
        return out;
    }
};

inline Panel graphPanel(const Graph& graph, const std::vector<Mark>& nodes, const std::vector<Mark>& edges = {},
                        bool weighted = false) {
    return {"{\"type\":\"graph\",\"title\":\"Graph\",\"weighted\":" + std::string(weighted ? "true" : "false") +
            ",\"nodes\":" + jsonArray(graph.names, quote) + ",\"edges\":" + jsonArray(graph.edges, [](const Edge& e) {
                return "[" + str(e.from) + "," + str(e.to) + "," + str(e.weight) + "]";
            }) + ",\"nodeMarks\":" + marksJson(nodes) + ",\"edgeMarks\":" + marksJson(edges) + "}"};
}

inline std::vector<Mark> marked(const std::vector<int>& indices, const char* kind) {
    std::vector<Mark> marks;
    for (int index : indices) marks.push_back({index, kind});
    return marks;
}

}  // namespace dsal
