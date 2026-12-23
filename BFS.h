#pragma once
#include "Graph.h"
#include <vector>

struct BFSResult {
    std::vector<int> dist;
    std::vector<int> parent;
};

BFSResult bfsSequential(const Graph& g, int start);
BFSResult bfsParallel(const Graph& g, int start, int numThreads);
std::vector<int> reconstructPath(const std::vector<int>& parent, int start, int target);