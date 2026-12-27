#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <queue>
#include <sstream>
#include <string>
#include <vector>

#include "bfs.h"
#include "grid.h"
#include "path_validator.h"

namespace {

int getId(const GridMap& map, int r, int c) {
    return r * map.cols + c;
}

Point getPoint(const GridMap& map, int id) {
    return Point{id / map.cols, id % map.cols};
}

int manhattan(int r1, int c1, int r2, int c2) {
    return std::abs(r1 - r2) + std::abs(c1 - c2);
}

struct State {
    int f;
    int g;
    int id;
};

struct CompareNoTB {
    bool operator()(const State& a, const State& b) const {
        return a.f > b.f;
    }
};

struct ComparePreferG {
    bool operator()(const State& a, const State& b) const {
        if (a.f != b.f) return a.f > b.f;
        if (a.g != b.g) return a.g < b.g;  // f 相同时优先选 g 更大（h 更小、更靠近终点）
        return a.id > b.id;                // 再相同时按编号升序保证确定性
    }
};

struct ComparePreferSmallG {
    bool operator()(const State& a, const State& b) const {
        if (a.f != b.f) return a.f > b.f;
        if (a.g != b.g) return a.g > b.g;  // 对照：f 相同时优先选 g 较小（类似广搜倾向）
        return a.id > b.id;
    }
};

template <typename Comp>
SearchResult solveAStarWithComp(const GridMap& map, Point start, Point goal) {
    SearchResult result;
    const auto time_start = std::chrono::steady_clock::now();

    if (!map.isWalkable(start.r, start.c) || !map.isWalkable(goal.r, goal.c)) {
        result.elapsed_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - time_start).count();
        return result;
    }

    if (start == goal) {
        result.found = true;
        result.path = {start};
        result.path_cost = 0;
        result.elapsed_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - time_start).count();
        return result;
    }

    const int start_id = getId(map, start.r, start.c);
    const int goal_id = getId(map, goal.r, goal.c);
    const int INF = std::numeric_limits<int>::max();
    const int total = map.rows * map.cols;
    std::vector<int> dist(total, INF);
    std::vector<int> parent(total, -1);

    std::priority_queue<State, std::vector<State>, Comp> pq;
    dist[start_id] = 0;
    pq.push({manhattan(start.r, start.c, goal.r, goal.c), 0, start_id});
    result.peak_frontier_size = 1;

    while (!pq.empty()) {
        State current = pq.top();
        pq.pop();

        int current_g = current.g;
        int current_id = current.id;

        if (current_g != dist[current_id]) continue;
        if (current_id == goal_id) break;

        result.expanded_nodes++;
        Point p = getPoint(map, current_id);

        for (int k = 0; k < 4; ++k) {
            int nr = p.r + DR[k];
            int nc = p.c + DC[k];
            if (!map.isWalkable(nr, nc)) continue;

            int v = getId(map, nr, nc);
            int new_dist = current_g + 1;
            if (new_dist < dist[v]) {
                dist[v] = new_dist;
                parent[v] = current_id;
                pq.push({new_dist + manhattan(nr, nc, goal.r, goal.c), new_dist, v});
                result.peak_frontier_size = std::max(result.peak_frontier_size, pq.size());
            }
        }
    }

    if (dist[goal_id] != INF) {
        result.found = true;
        result.path_cost = dist[goal_id];
        std::vector<Point> reversed_path;
        int tmp = goal_id;
        while (tmp != -1) {
            reversed_path.push_back(getPoint(map, tmp));
            if (tmp == start_id) break;
            tmp = parent[tmp];
        }
        std::reverse(reversed_path.begin(), reversed_path.end());
        result.path = std::move(reversed_path);
    }

    result.elapsed_ms = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - time_start).count();
    return result;
}

struct MapInfo {
    std::string filename;
    std::string layout;
    int size;
    int index;
    long long seed;
};

bool parseMapFilename(const std::string& filename, MapInfo& info) {
    std::string name = filename.substr(0, filename.size() - 4);
    std::vector<std::string> parts;
    std::string current;
    std::stringstream ss(name);
    while (std::getline(ss, current, '_')) parts.push_back(current);
    if (parts.size() != 3) return false;
    info.filename = filename;
    info.layout = parts[0];
    size_t x_pos = parts[1].find('x');
    if (x_pos == std::string::npos) return false;
    info.size = std::stoi(parts[1].substr(0, x_pos));
    info.index = std::stoi(parts[2]);
    const long long BASE_SEED = 20261219;
    info.seed = BASE_SEED + static_cast<long long>(info.size) * 1000 + (info.layout == "maze" ? 500 : 0) + info.index;
    return true;
}

}  // namespace

int main() {
    const std::string map_dir = "data/bench";
    const std::string out_path = "results/astar_tiebreak_ablation.csv";
    const int trial_count = 3;

    std::vector<MapInfo> maps;
    DIR* dir = opendir(map_dir.c_str());
    if (!dir) return 1;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string fn = entry->d_name;
        if (fn.size() < 4 || fn.substr(fn.size() - 4) != ".txt") continue;
        MapInfo info;
        if (parseMapFilename(fn, info)) maps.push_back(info);
    }
    closedir(dir);

    std::sort(maps.begin(), maps.end(), [](const MapInfo& a, const MapInfo& b) {
        if (a.layout != b.layout) return a.layout < b.layout;
        if (a.size != b.size) return a.size < b.size;
        return a.index < b.index;
    });

    std::ofstream out(out_path);
    out << "algorithm,map,layout,rows,cols,map_index,seed,trial,found,path_cost,elapsed_ms,expanded_nodes,peak_frontier_size,valid\n";

    auto run = [&](const std::string& name, const MapInfo& m, const GridMap& map, auto fn) {
        for (int t = 0; t < trial_count; ++t) {
            SearchResult r = fn(map, map.start, map.goal);
            bool ok = r.found && validatePath(map, r.path, map.start, map.goal);
            out << name << "," << m.filename << "," << m.layout << "," << map.rows << "," << map.cols << ","
                << m.index << "," << m.seed << "," << t << "," << (r.found ? 1 : 0) << ","
                << r.path_cost << "," << r.elapsed_ms << "," << r.expanded_nodes << ","
                << r.peak_frontier_size << "," << (ok ? 1 : 0) << "\n";
        }
    };

    for (const MapInfo& m : maps) {
        GridMap map;
        if (!map.loadFromFile(map_dir + "/" + m.filename)) continue;
        run("BFS_1D", m, map, solveBFS);
        run("AStar_NoTB", m, map, solveAStarWithComp<CompareNoTB>);
        run("AStar_PreferLargeG", m, map, solveAStarWithComp<ComparePreferG>);
        run("AStar_PreferSmallG", m, map, solveAStarWithComp<ComparePreferSmallG>);
    }

    std::cout << "A* tie-breaking ablation finished -> " << out_path << "\n";
    return 0;
}
