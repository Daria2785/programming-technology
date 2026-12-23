#pragma once
#include <vector>
#include <string>

class Graph {
public:
    explicit Graph(int vertices = 0);

    bool addEdge(int u, int v);
    bool generateRandom(int edgesCount, unsigned seed = 42);

    int verticesCount() const { return (int)adj_.size(); }
    int edgesCount() const { return edges_; }
    const std::vector<int>& neighbors(int v) const { return adj_[v]; }

private:
    std::vector<std::vector<int>> adj_;
    int edges_ = 0;
};