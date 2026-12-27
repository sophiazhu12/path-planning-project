#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "grid.h"
#include "bfs.h"
#include "dijkstra.h"
#include "astar.h"
#include "path_validator.h"

namespace fs = std::filesystem;

namespace {

struct MapInfo {
    std::string filename;
    std::string layout;
    int size;
    int index;
    long long seed;
};

struct BenchmarkRecord {
    std::string algorithm;
    std::string map_name;
    std::string layout;
    int rows;
    int cols;
    int map_index;
    long long seed;
    int start_r;
    int start_c;
    int goal_r;
    int goal_c;
    int trial;
    bool found;
    int path_cost;
    double elapsed_ms;
    long long expanded_nodes;
    long long peak_frontier_size;
    bool valid;
};

bool parseMapFilename(
    const std::string& filename,
    MapInfo& info
) {
    // 去掉 .txt
    std::string name = filename.substr(0, filename.size() - 4);

    // random_20x20_01
    std::vector<std::string> parts;
    std::string current;
    std::stringstream ss(name);

    while (std::getline(ss, current, '_')) {
        parts.push_back(current);
    }

    if (parts.size() != 3) {
        return false;
    }

    info.filename = filename;
    info.layout = parts[0];

    // 解析 20x20
    std::string size_text = parts[1];
    size_t x_position = size_text.find('x');

    if (x_position == std::string::npos) {
        return false;
    }

    info.size = std::stoi(
        size_text.substr(0, x_position)
    );

    info.index = std::stoi(parts[2]);

    const long long BASE_SEED = 20261219;

    long long type_offset = 0;
    if (info.layout == "maze") {
        type_offset = 500;
    }

    info.seed =
        BASE_SEED
        + static_cast<long long>(info.size) * 1000
        + type_offset
        + info.index;

    return true;
}

template <typename Solver>
void runBenchmark(
    std::vector<BenchmarkRecord>& records,
    const std::string& algorithm,
    const MapInfo& map_info,
    const GridMap& map,
    const Point& start,
    const Point& goal,
    int trial_count,
    Solver solver
) {
    for (int trial = 0; trial < trial_count; ++trial) {
        const auto t_start = std::chrono::steady_clock::now();

        SearchResult result = solver(map, start, goal);

        const auto t_end = std::chrono::steady_clock::now();
        const double outer_elapsed_ms =
            std::chrono::duration<double, std::milli>(
                t_end - t_start
            ).count();

        bool valid = false;

        if (result.found && !result.path.empty()) {
            valid = validatePath(
                map, result.path, start, goal
            );
        }

        BenchmarkRecord record;
        record.algorithm = algorithm;
        record.map_name = map_info.filename;
        record.layout = map_info.layout;
        record.rows = map.rows;
        record.cols = map.cols;
        record.map_index = map_info.index;
        record.seed = map_info.seed;
        record.start_r = start.r;
        record.start_c = start.c;
        record.goal_r = goal.r;
        record.goal_c = goal.c;
        record.trial = trial;
        record.found = result.found;
        record.path_cost = result.path_cost;

        record.elapsed_ms =
            result.elapsed_ms > 0.0
                ? result.elapsed_ms
                : outer_elapsed_ms;

        record.expanded_nodes = result.expanded_nodes;
        record.peak_frontier_size = result.peak_frontier_size;
        record.valid = valid;

        records.push_back(record);
    }
}

void writeCsv(
    const std::string& filename,
    const std::vector<BenchmarkRecord>& records
) {
    std::ofstream out(filename);

    if (!out.is_open()) {
        std::cerr << "Failed to open output file: "
                  << filename << "\n";
        return;
    }

    out << "algorithm,map,layout,rows,cols,map_index,seed,"
           "start_r,start_c,goal_r,goal_c,trial,found,"
           "path_cost,elapsed_ms,expanded_nodes,"
           "peak_frontier_size,valid\n";

    for (const BenchmarkRecord& r : records) {
        out << r.algorithm << ","
            << r.map_name << ","
            << r.layout << ","
            << r.rows << ","
            << r.cols << ","
            << r.map_index << ","
            << r.seed << ","
            << r.start_r << ","
            << r.start_c << ","
            << r.goal_r << ","
            << r.goal_c << ","
            << r.trial << ","
            << (r.found ? 1 : 0) << ","
            << r.path_cost << ","
            << r.elapsed_ms << ","
            << r.expanded_nodes << ","
            << r.peak_frontier_size << ","
            << (r.valid ? 1 : 0) << "\n";
    }
}

}  // namespace

int main() {
    const std::string map_dir = "data/bench";
    const std::string output_path =
        "results/benchmark_results.csv";
    const int trial_count = 3;

    std::vector<MapInfo> maps;

    if (!fs::exists(map_dir)) {
        std::cerr << "Map directory does not exist: "
                  << map_dir << "\n";
        return 1;
    }

    for (const fs::directory_entry& entry :
         fs::directory_iterator(map_dir)) {

        if (!entry.is_regular_file()) {
            continue;
        }

        std::string filename =
            entry.path().filename().string();

        if (filename.size() < 4 ||
            filename.substr(filename.size() - 4) != ".txt") {
            continue;
        }

        MapInfo info;

        if (!parseMapFilename(filename, info)) {
            std::cerr << "Skip invalid map filename: "
                      << filename << "\n";
            continue;
        }

        maps.push_back(info);
    }

    if (maps.empty()) {
        std::cerr << "No map files found in "
                  << map_dir << "\n";
        return 1;
    }

    // 按 (layout, size, index) 排序，保证 CSV 输出顺序稳定易读
    std::sort(maps.begin(), maps.end(), [](const MapInfo& a, const MapInfo& b) {
        if (a.layout != b.layout) return a.layout < b.layout;
        if (a.size != b.size) return a.size < b.size;
        return a.index < b.index;
    });

    //int tested=0;

    std::vector<BenchmarkRecord> records;

    for (const MapInfo& map_info : maps) {
        
        std::string map_path =
            map_dir + "/" + map_info.filename;

        GridMap map;

        if (!map.loadFromFile(map_path)) {
            std::cerr << "Failed to load map: "
                      << map_path << "\n";
            continue;
        }

        //测试
/*        if (tested >= 3) {
            break;
        }
        tested++;
*/
        Point start = map.start;
        Point goal = map.goal;

        std::cout << "Running " << map_info.filename
                  << " [" << map_info.layout
                  << " " << map_info.size << "x"
                  << map_info.size << "]\n";

        runBenchmark(
            records,
            "BFS",
            map_info,
            map,
            start,
            goal,
            trial_count,
            solveBFS
        );

        runBenchmark(
            records,
            "Dijkstra",
            map_info,
            map,
            start,
            goal,
            trial_count,
            solveDijkstra
        );

        runBenchmark(
            records,
            "AStar",
            map_info,
            map,
            start,
            goal,
            trial_count,
            solveAStar
        );

//        std::cout<<"\n";

    }

    writeCsv(output_path, records);

    std::cout << "Benchmark finished. "
              << records.size()
              << " records written to "
              << output_path << "\n";

    return 0;
}
