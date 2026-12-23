#include "Graph.h"
#include <stdexcept>
#include <random>
#include <unordered_set>
#include <algorithm>
#include <cstdint>

Graph::Graph(int vertices) {
    if (vertices < 0) {
        throw std::invalid_argument("Vertices must be non-negative");
    }
    adj_.resize(static_cast<size_t>(vertices));
}

bool Graph::addEdge(int u, int v) {
    if (u == v) return false;
    if (u < 0 || v < 0 || u >= verticesCount() || v >= verticesCount())
        throw std::out_of_range("Vertex index out of range");

    // Проверка на дубликат
    const auto& nbrs = adj_[u];
    if (std::find(nbrs.begin(), nbrs.end(), v) != nbrs.end())
        return false;

    adj_[u].push_back(v);
    adj_[v].push_back(u);
    ++edges_;
    return true;
}

bool Graph::generateRandom(int edgesCount, unsigned seed) {
    const int n = verticesCount();
    edges_ = 0;
    for (auto& v : adj_) v.clear();

    if (n <= 1 || edgesCount <= 0) return false;

    const long long maxPossible = 1LL * n * (n - 1) / 2;
    if (edgesCount > maxPossible) return false;

    std::mt19937 rng(seed);

    auto key = [](int a, int b) -> uint64_t {
        if (a > b) std::swap(a, b);
        return (uint64_t(uint32_t(a)) << 32) | uint32_t(b);
        };

    std::unordered_set<uint64_t> used;
    used.reserve(size_t(edgesCount) * 2);

    // Сначала формируем связующее дерево.
    for (int i = 1; i < n && edges_ < edgesCount; ++i) {
        int parent = std::uniform_int_distribution<int>(0, i - 1)(rng);
        uint64_t k = key(i, parent);
        if (used.insert(k).second) addEdge(i, parent);
    }

    // Добавляем уникальные рёбра до заданного количества.
    std::uniform_int_distribution<int> dist(0, n - 1);
    int attempts = 0;
    const int maxAttempts = edgesCount * 20 + 1000;
    while (edges_ < edgesCount && attempts < maxAttempts) {
        int u = dist(rng);
        int v = dist(rng);
        ++attempts;
        if (u == v) continue;
        uint64_t k = key(u, v);
        if (used.insert(k).second) addEdge(u, v);
    }

    return edges_ == edgesCount;
}