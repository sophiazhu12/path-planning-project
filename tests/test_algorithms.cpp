#include <iostream>
#include <string>
#include <vector>

#include "grid.h"
#include "bfs.h"
#include "dijkstra.h"
#include "astar.h"
#include "path_validator.h"

namespace {

int failedCount = 0;

void check(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "[PASS] " << message << "\n";
    } else {
        std::cerr << "[FAIL] " << message << "\n";
        ++failedCount;
    }
}

bool loadMap(const std::string& path, GridMap& map) {
    return map.loadFromFile(path);
}

void testNormalPath() {
    GridMap map;
    check(loadMap("data/mini/mini_01_path.txt", map),
        "load mini_01_path.txt");

    Point start = map.start;
    Point goal = map.goal;

    SearchResult bfs = solveBFS(map, start, goal);
    SearchResult dijkstra = solveDijkstra(map, start, goal);
    SearchResult astar = solveAStar(map, start, goal);

    check(bfs.found, "BFS finds path");
    check(dijkstra.found, "Dijkstra finds path");
    check(astar.found, "A* finds path");

    check(bfs.path_cost == 8, "BFS path cost is 8");
    check(dijkstra.path_cost == 8, "Dijkstra path cost is 8");
    check(astar.path_cost == 8, "A* path cost is 8");

    check(validatePath(map, bfs.path, start, goal),
        "BFS path is valid");
    check(validatePath(map, dijkstra.path, start, goal),
        "Dijkstra path is valid");
    check(validatePath(map, astar.path, start, goal),
        "A* path is valid");

    check(astar.path.size() == static_cast<size_t>(astar.path_cost + 1),
        "A* path node count equals cost + 1");
}

void testNoPath() {
    GridMap map;
    check(loadMap("data/mini/mini_02_no_path.txt", map),
          "load mini_02_no_path.txt");

    Point start = map.start;
    Point goal = map.goal;

    SearchResult bfs = solveBFS(map, start, goal);
    SearchResult dijkstra = solveDijkstra(map, start, goal);
    SearchResult astar = solveAStar(map, start, goal);

    check(!bfs.found, "BFS reports no path");
    check(!dijkstra.found, "Dijkstra reports no path");
    check(!astar.found, "A* reports no path");

    check(bfs.path.empty(), "BFS path is empty");
    check(dijkstra.path.empty(), "Dijkstra path is empty");
    check(astar.path.empty(), "A* path is empty");
}

void testStartEqualsGoal() {
    GridMap map;
    check(loadMap("data/mini/mini_01_path.txt", map),
        "load mini_01_path.txt for start == goal");

    Point start = map.start;

    SearchResult bfs = solveBFS(map, start, start);
    SearchResult dijkstra = solveDijkstra(map, start, start);
    SearchResult astar = solveAStar(map, start, start);

    check(bfs.found, "BFS handles start == goal");
    check(dijkstra.found, "Dijkstra handles start == goal");
    check(astar.found, "A* handles start == goal");

    check(bfs.path_cost == 0, "BFS cost is 0");
    check(dijkstra.path_cost == 0, "Dijkstra cost is 0");
    check(astar.path_cost == 0, "A* cost is 0");

    check(bfs.path.size() == 1, "BFS path has one node");
    check(dijkstra.path.size() == 1, "Dijkstra path has one node");
    check(astar.path.size() == 1, "A* path has one node");

    check(validatePath(map, bfs.path, start, start),
          "BFS start==goal path is valid");
    check(validatePath(map, dijkstra.path, start, start),
          "Dijkstra start==goal path is valid");
    check(validatePath(map, astar.path, start, start),
          "A* start==goal path is valid");

    check(bfs.peak_frontier_size == 0, "BFS start==goal peak frontier is 0");
    check(dijkstra.peak_frontier_size == 0, "Dijkstra start==goal peak frontier is 0");
    check(astar.peak_frontier_size == 0, "A* start==goal peak frontier is 0");
}

void testInvalidStartOrGoal() {
    GridMap map;
    check(loadMap("data/mini/mini_01_path.txt", map),
        "load mini_01_path.txt for invalid start/goal");

    Point blocked{0, 3};
    Point goal = map.goal;

    check(!map.isWalkable(blocked.r, blocked.c),
        "test coordinate is blocked");

    SearchResult bfs = solveBFS(map, blocked, goal);
    SearchResult dijkstra = solveDijkstra(map, blocked, goal);
    SearchResult astar = solveAStar(map, blocked, goal);

    check(!bfs.found, "BFS rejects blocked start");
    check(!dijkstra.found, "Dijkstra rejects blocked start");
    check(!astar.found, "A* rejects blocked start");
}

}  // namespace

int main() {
    testNormalPath();
    testNoPath();
    testStartEqualsGoal();
    testInvalidStartOrGoal();

    if (failedCount == 0) {
        std::cout << "\nAll tests passed.\n";
        return 0;
    }

    std::cerr << "\n" << failedCount << " test(s) failed.\n";
    return 1;
}
