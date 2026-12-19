#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "bfs.h"
#include "grid.h"
// 等同学 B / C 实现后取消注释，并与对应 .cpp 一起编译：
// #include "dijkstra.h"
// #include "astar.h"

namespace {

// 在终端打印带路径标记的地图（'*' 表示路径，保留 'S' 与 'T'）
void printMapWithPath(const GridMap& map, const std::vector<Point>& path) {
    std::vector<std::string> canvas = map.grid;
    for (const Point& p : path) {
        if (map.inBounds(p.r, p.c) && canvas[p.r][p.c] == '.') {
            canvas[p.r][p.c] = '*';
        }
    }
    for (const std::string& row : canvas) {
        std::cout << row << '\n';
    }
}

void printResult(const std::string& name, const GridMap& map, const SearchResult& res) {
    std::cout << "=== " << name << " ===\n";
    std::cout << "found:              " << (res.found ? "true" : "false") << '\n';
    std::cout << "path_cost:          " << res.path_cost << '\n';
    std::cout << "expanded_nodes:     " << res.expanded_nodes << '\n';
    std::cout << "peak_frontier_size: " << res.peak_frontier_size << '\n';
    std::cout << "elapsed_ms:         " << res.elapsed_ms << '\n';

    if (res.found && !res.path.empty()) {
        std::cout << "path_len (nodes):   " << res.path.size() << '\n';
        printMapWithPath(map, res.path);
    }
    std::cout << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
    // 默认读取 mini_01，也可通过命令行传入地图路径和可选的起终点坐标：
    //   ./main [map_file]
    //   ./main [map_file] [sr] [sc] [gr] [gc]
    const std::string map_path = (argc >= 2) ? argv[1] : "data/mini/mini_01_path.txt";

    GridMap map;
    if (!map.loadFromFile(map_path)) {
        std::cerr << "Error: failed to load map from '" << map_path << "'\n";
        return 1;
    }

    Point start = map.start;
    Point goal = map.goal;
    if (argc == 6) {
        start = {std::atoi(argv[2]), std::atoi(argv[3])};
        goal = {std::atoi(argv[4]), std::atoi(argv[5])};
    } else if (argc != 1 && argc != 2) {
        std::cerr << "Usage: " << argv[0] << " [map_file] [sr sc gr gc]\n";
        return 1;
    } else if (!map.has_start || !map.has_goal) {
        std::cerr << "Error: map lacks 'S' or 'T', please pass start/goal coordinates.\n";
        return 1;
    }

    if (!map.isWalkable(start.r, start.c) || !map.isWalkable(goal.r, goal.c)) {
        std::cerr << "Error: start or goal is out of bounds or blocked.\n";
        return 1;
    }

    std::cout << "Map: " << map_path << " (" << map.rows << "x" << map.cols << ")\n";
    std::cout << "Start: (" << start.r << ", " << start.c << "), "
              << "Goal: (" << goal.r << ", " << goal.c << ")\n\n";

    printResult("BFS", map, solveBFS(map, start, goal));

    // 等同学 B / C 写好 dijkstra.cpp 和 astar.cpp 后取消下面注释：
    // printResult("Dijkstra", map, solveDijkstra(map, start, goal));
    // printResult("A*", map, solveAStar(map, start, goal));

    return 0;
}
