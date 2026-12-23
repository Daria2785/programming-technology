#include "BFS.h"
#include <queue>
#include <thread>
#include <atomic>
#include <algorithm>

BFSResult bfsSequential(const Graph& g, int start) {
    const int n = g.verticesCount();
    BFSResult res;
    res.dist.assign(n, -1);
    res.parent.assign(n, -1);

    std::queue<int> q;
    res.dist[start] = 0;
    q.push(start);

    while (!q.empty()) {
        int v = q.front();
        q.pop();

        for (int to : g.neighbors(v)) {
            if (res.dist[to] == -1) {
                res.dist[to] = res.dist[v] + 1;
                res.parent[to] = v;
                q.push(to);
            }
        }
    }
    return res;
}

BFSResult bfsParallel(const Graph& g, int start, int numThreads) {
    const int n = g.verticesCount();
    BFSResult res;
    res.dist.assign(n, -1);
    res.parent.assign(n, -1);

    std::vector<std::atomic<bool>> visited(n);
    for (auto& v : visited) v.store(false);

    std::vector<int> frontier = { start };
    visited[start].store(true);
    res.dist[start] = 0;

    int level = 0;

    while (!frontier.empty()) {
        std::vector<std::vector<int>> localNext(numThreads);
        std::vector<std::thread> threads;
        threads.reserve(numThreads);

        const int total = (int)frontier.size();
        const int chunk = (total + numThreads - 1) / numThreads;

        for (int t = 0; t < numThreads; ++t) {
            int begin = t * chunk;
            int end = std::min(begin + chunk, total);
            if (begin >= end) break;

            threads.emplace_back([&, t, begin, end]() {
                auto& local = localNext[t];
                for (int i = begin; i < end; ++i) {
                    int v = frontier[i];
                    for (int to : g.neighbors(v)) {
                        bool expected = false;
                        if (visited[to].compare_exchange_strong(expected, true)) {
                            res.dist[to] = level + 1;
                            res.parent[to] = v;
                            local.push_back(to);
                        }
                    }
                }
                });
        }

        for (auto& th : threads) th.join();

        std::vector<int> nextFrontier;
        for (auto& buf : localNext)
            nextFrontier.insert(nextFrontier.end(), buf.begin(), buf.end());

        frontier.swap(nextFrontier);
        ++level;
    }

    return res;
}

std::vector<int> reconstructPath(const std::vector<int>& parent, int start, int target) {
    std::vector<int> path;
    for (int v = target; v != -1; v = parent[v]) {
        path.push_back(v);
        if (v == start) break;
    }
    if (path.empty() || path.back() != start) return {};
    std::reverse(path.begin(), path.end());
    return path;
}