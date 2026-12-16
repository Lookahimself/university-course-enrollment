#pragma once
// Directed graph with adjacency lists in both directions.
// Edge u -> v means "course u is a prerequisite of course v".
//   addEdge : O(deg)   prerequisitesOf : O(1)   findCycle / topologicalOrder : O(V + E)
#include <algorithm>
#include <cstddef>
#include <vector>

namespace ds {

class Digraph {
public:
    int addVertex() {
        out_.emplace_back();
        in_.emplace_back();
        return static_cast<int>(out_.size()) - 1;
    }
    std::size_t size() const { return out_.size(); }

    bool hasEdge(int u, int v) const { return std::find(out_[u].begin(), out_[u].end(), v) != out_[u].end(); }

    // Returns false when the edge already existed.
    bool addEdge(int u, int v) {
        if (hasEdge(u, v)) return false;
        out_[u].push_back(v);
        in_[v].push_back(u);
        return true;
    }

    const std::vector<int>& prerequisitesOf(int v) const { return in_[v]; }
    const std::vector<int>& unlocks(int u) const { return out_[u]; }

    // Iterative three-colour DFS. When a directed cycle exists, returns true and
    // fills `cycle` with its vertices in edge order.
    bool findCycle(std::vector<int>& cycle) const {
        const std::size_t n = out_.size();
        std::vector<int> color(n, 0), parent(n, -1);
        std::vector<std::size_t> next(n, 0);
        std::vector<int> stack;
        for (std::size_t s = 0; s < n; ++s) {
            if (color[s] != 0) continue;
            stack.push_back(static_cast<int>(s));
            color[s] = 1;
            while (!stack.empty()) {
                int u = stack.back();
                if (next[u] < out_[u].size()) {
                    int v = out_[u][next[u]++];
                    if (color[v] == 0) {
                        parent[v] = u;
                        color[v] = 1;
                        stack.push_back(v);
                    } else if (color[v] == 1) {  // back edge u -> v closes a cycle
                        cycle.clear();
                        for (int x = u; x != v; x = parent[x]) cycle.push_back(x);
                        cycle.push_back(v);
                        std::reverse(cycle.begin(), cycle.end());
                        return true;
                    }
                } else {
                    color[u] = 2;
                    stack.pop_back();
                }
            }
        }
        return false;
    }

    // Kahn's algorithm. Vertices on a cycle are left out.
    std::vector<int> topologicalOrder() const {
        const std::size_t n = out_.size();
        std::vector<int> indeg(n, 0), order;
        for (std::size_t v = 0; v < n; ++v) indeg[v] = static_cast<int>(in_[v].size());
        for (std::size_t v = 0; v < n; ++v)
            if (indeg[v] == 0) order.push_back(static_cast<int>(v));
        for (std::size_t i = 0; i < order.size(); ++i)
            for (int w : out_[order[i]])
                if (--indeg[w] == 0) order.push_back(w);
        return order;
    }

private:
    std::vector<std::vector<int>> out_, in_;
};

}  // namespace ds
