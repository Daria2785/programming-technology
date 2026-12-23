#ifdef _WIN32
#include <windows.h>
#endif
#include "Graph.h"
#include "BFS.h"
#include "Utils.h"
#include <iostream>
#include <vector>
#include <thread>
#include <sstream>

void printMenu() {
    std::cout << "\n===== Меню =====\n";
    std::cout << "1. Ввести граф вручную с консоли\n";
    std::cout << "2. Сгенерировать случайный граф\n";
    std::cout << "3. Запустить последовательный BFS\n";
    std::cout << "4. Запустить параллельный BFS\n";
    std::cout << "5. Сравнить и сохранить результаты в файл\n";
    std::cout << "6. Таблица ускорения от числа потоков\n";
    std::cout << "0. Выход\n";
    std::cout << "Ваш выбор: ";
}

static std::pair<int, int> readEdge(int maxVertex) {
    while (true) {
        std::cout << "  Ребро (u v, от 0 до " << maxVertex << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }
        std::istringstream iss(line);
        std::string su, sv, extra;
        if (!(iss >> su >> sv)) {
            std::cout << "  Ошибка: нужно два числа через пробел, например: 0 1\n";
            continue;
        }
        if (iss >> extra) {
            std::cout << "  Ошибка: лишние данные в строке.\n";
            continue;
        }
        try {
            size_t pu = 0, pv = 0;
            int u = std::stoi(su, &pu);
            int v = std::stoi(sv, &pv);
            if (pu != su.size() || pv != sv.size()) {
                std::cout << "  Ошибка: '" << su << "' или '" << sv << "' — не целое число.\n";
                continue;
            }
            if (u < 0 || u > maxVertex || v < 0 || v > maxVertex) {
                std::cout << "  Ошибка: вершины должны быть в диапазоне [0, " << maxVertex << "].\n";
                continue;
            }
            return { u, v };
        }
        catch (...) {
            std::cout << "  Ошибка: не числа.\n";
        }
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif
    setlocale(LC_ALL, "Russian");

    Graph g;
    int start = 0, target = 0, threads = 4;

    while (true) {
        printMenu();
        std::string line;
        if (!std::getline(std::cin, line)) break;
        int choice;
        try { choice = std::stoi(line); }
        catch (...) { std::cout << "Ошибка: введите число от 0 до 6.\n"; continue; }
        if (choice == 0) break;

        try {
            switch (choice) {
            case 1: {
                int n = readInt(2, 1000000, "Количество вершин");
                g = Graph(n);
                int m = readInt(1, 5000000, "Количество рёбер");
                std::cout << "Вводите рёбра по одному в строке, например: 0 1\n";
                for (int i = 0; i < m; ++i) {
                    auto [u, v] = readEdge(n - 1);
                    if (!g.addEdge(u, v))
                        std::cout << "  Петля или дубликат — пропущено\n";
                }
                std::cout << "Граф введён. Вершин: " << g.verticesCount()
                    << ", рёбер: " << g.edgesCount() << "\n";
                break;
            }
            case 2: {
                int n = readInt(2, 1000000, "Вершин");
                int m = readInt(1, 5000000, "Рёбер");
                g = Graph(n);
                if (!g.generateRandom(m))
                    std::cout << "Не удалось сгенерировать ровно " << m << " рёбер\n";
                else
                    std::cout << "Сгенерирован граф: " << g.verticesCount()
                    << " вершин, " << g.edgesCount() << " рёбер\n";
                break;
            }
            case 3: {
                if (g.verticesCount() == 0) { std::cout << "Сначала задайте граф.\n"; break; }
                start = readInt(0, g.verticesCount() - 1, "Стартовая вершина");
                auto res = bfsSequential(g, start);
                saveBFSOnly("bfs_sequential.txt", "Последовательный BFS",
                    g.verticesCount(), g.edgesCount(), start, 0, res);
                std::cout << "Результат в bfs_sequential.txt\n";
                break;
            }
            case 4: {
                if (g.verticesCount() == 0) { std::cout << "Сначала задайте граф.\n"; break; }
                start = readInt(0, g.verticesCount() - 1, "Стартовая вершина");
                threads = readInt(1, 64, "Потоков");
                auto res = bfsParallel(g, start, threads);
                saveBFSOnly("bfs_parallel.txt", "Параллельный BFS",
                    g.verticesCount(), g.edgesCount(), start, threads, res);
                std::cout << "Результат в bfs_parallel.txt\n";
                break;
            }
            case 5: {
                if (g.verticesCount() == 0) { std::cout << "Сначала задайте граф.\n"; break; }
                start = readInt(0, g.verticesCount() - 1, "Стартовая вершина");
                target = readInt(0, g.verticesCount() - 1, "Целевая вершина");
                threads = readInt(1, 64, "Потоков (рекомендуется 4)");

                auto seqRes = bfsSequential(g, start);
                auto parRes = bfsParallel(g, start, threads);
                double seqMs = measureMs([&]() { bfsSequential(g, start); });
                double parMs = measureMs([&]() { bfsParallel(g, start, threads); });

                bool ok = (seqRes.dist == parRes.dist);
                auto path = reconstructPath(seqRes.parent, start, target);

                std::cout << "\nПоследовательно: " << seqMs << " мс\n";
                std::cout << "Параллельно (" << threads << " потоков): " << parMs << " мс\n";
                std::cout << "Ускорение: " << (seqMs / parMs) << "x\n";
                std::cout << "Корректность: " << (ok ? "OK" : "FAILED") << "\n";
                std::cout << "Путь " << start << " -> " << target << ": ";
                if (path.empty()) std::cout << "не найден\n";
                else {
                    for (size_t i = 0; i < path.size(); ++i) {
                        std::cout << path[i];
                        if (i + 1 < path.size()) std::cout << " -> ";
                    }
                    std::cout << "\n";
                }

                saveResultsToFile("results.txt", g.verticesCount(), g.edgesCount(),
                    threads, { seqMs }, { parMs },
                    seqRes.dist, parRes.dist, ok, path, start, target);
                std::cout << "Результаты сохранены в results.txt\n";
                break;
            }
            case 6: {
                if (g.verticesCount() == 0) { std::cout << "Сначала задайте граф.\n"; break; }
                start = readInt(0, g.verticesCount() - 1, "Стартовая вершина");
                printSpeedupTable(g, start, { 1, 2, 4, 8, 16 });
                break;
            }
            default:
                std::cout << "Неверный выбор\n";
            }
        }
        catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << "\n";
        }
    }
    return 0;
}