#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <queue>
#include <tuple>
#include <utility>
#include <vector>

#include "cp/graph/graph.hpp"

namespace cp {

template <class Weight>
std::pair<Weight, std::vector<int>> tree_diameter(const Graph<Weight>& tree) {
    if (tree.size() == 0) {
        return {Weight{}, {}};
    }
    const auto farthest = [&](int source) {
        std::vector<Weight> distance(static_cast<std::size_t>(tree.size()), std::numeric_limits<Weight>::lowest());
        std::vector<int> parent(static_cast<std::size_t>(tree.size()), -1);
        const auto dfs = [&](auto&& self, int vertex, int previous) -> void {
            for (const Edge<Weight>& edge : tree[vertex]) {
                if (edge.to == previous) {
                    continue;
                }
                parent[edge.to] = vertex;
                distance[edge.to] = distance[vertex] + edge.weight;
                self(self, edge.to, vertex);
            }
        };
        distance[source] = Weight{};
        parent[source] = source;
        dfs(dfs, source, -1);
        const int endpoint = static_cast<int>(std::max_element(distance.begin(), distance.end()) - distance.begin());
        return std::tuple{endpoint, std::move(distance), std::move(parent)};
    };
    const int first = std::get<0>(farthest(0));
    const auto [second, distance, parent] = farthest(first);
    std::vector<int> path;
    for (int vertex = second;; vertex = parent[vertex]) {
        path.push_back(vertex);
        if (vertex == first) {
            break;
        }
    }
    std::reverse(path.begin(), path.end());
    return {distance[second], std::move(path)};
}

template <class Weight>
std::vector<int> tree_centers(const Graph<Weight>& tree) {
    if (tree.size() == 0) {
        return {};
    }
    std::vector<int> degree(static_cast<std::size_t>(tree.size()));
    std::queue<int> leaves;
    for (int vertex = 0; vertex < tree.size(); ++vertex) {
        degree[vertex] = static_cast<int>(tree[vertex].size());
        if (degree[vertex] <= 1) {
            leaves.push(vertex);
        }
    }
    int remaining = tree.size();
    while (remaining > 2) {
        const int layer_size = static_cast<int>(leaves.size());
        remaining -= layer_size;
        for (int count = 0; count < layer_size; ++count) {
            const int leaf = leaves.front();
            leaves.pop();
            for (const Edge<Weight>& edge : tree[leaf]) {
                if (--degree[edge.to] == 1) {
                    leaves.push(edge.to);
                }
            }
        }
    }
    std::vector<int> centers;
    while (!leaves.empty()) {
        centers.push_back(leaves.front());
        leaves.pop();
    }
    return centers;
}

}  // namespace cp

