#pragma once
#include "BFS.h"
#include <string>
#include <vector>
#include <chrono>
#include <functional>

struct Timing { double ms = 0.0; };

double measureMs(const std::function<void()>& fn);
int readInt(int minVal, int maxVal, const std::string& prompt);

void saveResultsToFile(
    const std::string& filename,
    int vertices, int edges,
    int threads,
    const Timing& seq, const Timing& par,
    const std::vector<int>& seqDist,
    const std::vector<int>& parDist,
    bool correct,
    const std::vector<int>& path,
    int start, int target
);

void saveBFSOnly(
    const std::string& filename,
    const std::string& title,
    int vertices, int edges,
    int start, int threads,
    const BFSResult& res
);

void printSpeedupTable(
    const Graph& g, int start,
    const std::vector<int>& threadCounts
);