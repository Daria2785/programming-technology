#include "Utils.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <limits>
#include <ctime>

double measureMs(const std::function<void()>& fn) {
    auto t1 = std::chrono::high_resolution_clock::now();
    fn();
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t2 - t1).count();
}

int readInt(int minVal, int maxVal, const std::string& prompt) {
    while (true) {
        std::cout << prompt << " (от " << minVal << " до " << maxVal << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Ошибка ввода.\n";
            continue;
        }
        size_t b = line.find_first_not_of(" \t\r\n");
        size_t e = line.find_last_not_of(" \t\r\n");
        if (b == std::string::npos) { std::cout << "Пустой ввод.\n"; continue; }
        std::string trimmed = line.substr(b, e - b + 1);
        try {
            size_t pos = 0;
            int value = std::stoi(trimmed, &pos);
            if (pos != trimmed.size()) {
                std::cout << "Ошибка: '" << trimmed << "' — не целое число.\n";
                continue;
            }
            if (value < minVal || value > maxVal) {
                std::cout << "Ошибка: число " << value << " вне диапазона ["
                    << minVal << ", " << maxVal << "].\n";
                continue;
            }
            return value;
        }
        catch (...) {
            std::cout << "Ошибка: '" << trimmed << "' — не число.\n";
        }
    }
}

static std::string currentTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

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
) {
    std::ofstream out(filename, std::ios::app);
    if (!out) { std::cerr << "Ошибка открытия " << filename << "\n"; return; }

    out << "\n==================== " << currentTimestamp() << " ====================\n";
    out << "Вершин: " << vertices << "\n";
    out << "Рёбер: " << edges << "\n";
    out << "Потоков: " << threads << "\n";
    out << "Стартовая вершина: " << start << "\n";
    out << "Целевая вершина: " << target << "\n";
    out << std::fixed << std::setprecision(4);
    out << "Последовательный BFS: " << seq.ms << " мс\n";
    out << "Параллельный BFS:     " << par.ms << " мс\n";
    out << "Ускорение: " << (par.ms > 0 ? seq.ms / par.ms : 0.0) << "x\n";
    out << "Корректность: " << (correct ? "OK" : "FAILED") << "\n";

    out << "\nКратчайший путь из " << start << " в " << target << ":\n";
    if (path.empty()) out << "Путь не найден\n";
    else {
        for (size_t i = 0; i < path.size(); ++i) {
            out << path[i];
            if (i + 1 < path.size()) out << " -> ";
        }
        out << "\nДлина пути: " << path.size() - 1 << "\n";
    }

    out << "\nМассивы расстояний (вершина : seq / par):\n";
    for (size_t i = 0; i < seqDist.size(); ++i)
        out << i << ": " << seqDist[i] << " / " << parDist[i] << "\n";

    out << "====================================================================\n";
}

void saveBFSOnly(
    const std::string& filename,
    const std::string& title,
    int vertices, int edges,
    int start, int threads,
    const BFSResult& res
) {
    std::ofstream out(filename, std::ios::trunc);
    if (!out) { std::cerr << "Ошибка открытия " << filename << "\n"; return; }

    out << "=== " << title << " ===\n";
    out << "Время: " << currentTimestamp() << "\n";
    out << "Вершин: " << vertices << "\n";
    out << "Рёбер: " << edges << "\n";
    out << "Стартовая вершина: " << start << "\n";
    if (threads > 0) out << "Потоков: " << threads << "\n";
    out << "\nМассив расстояний (вершина : расстояние):\n";
    for (size_t i = 0; i < res.dist.size(); ++i)
        out << i << ": " << res.dist[i] << "\n";
}

void printSpeedupTable(const Graph& g, int start, const std::vector<int>& threadCounts) {
    if (g.verticesCount() < 1000) {
        std::cout << "Граф слишком мал для замера ускорения (нужно >= 1000 вершин).\n";
        return;
    }

    std::cout << "\nТаблица ускорения от числа потоков:\n";
    std::cout << "--------------------------------------\n";

    auto seqResult = bfsSequential(g, start);
    double seqTime = measureMs([&]() { bfsSequential(g, start); });
    std::cout << "Последовательный BFS (база): "
        << std::fixed << std::setprecision(3) << seqTime << " мс\n\n";

    std::cout << "Потоки | Время (мс) | Ускорение\n";
    std::cout << "--------------------------------------\n";

    double bestTime = 1e18;
    int bestThreads = 1;

    for (int t : threadCounts) {
        double parTime = measureMs([&]() { bfsParallel(g, start, t); });
        auto parResult = bfsParallel(g, start, t);
        bool ok = (parResult.dist == seqResult.dist);

        if (parTime < bestTime && ok) { bestTime = parTime; bestThreads = t; }

        std::cout << std::setw(6) << t << " | "
            << std::setw(10) << std::fixed << std::setprecision(3) << parTime << " | "
            << std::setw(8) << (seqTime / parTime) << "x"
            << (ok ? "" : " (FAIL)") << "\n";
    }
    std::cout << "--------------------------------------\n";
    std::cout << "Оптимум: " << bestThreads << " потоков ("
        << std::fixed << std::setprecision(3) << bestTime << " мс, ускорение "
        << (seqTime / bestTime) << "x)\n";
}