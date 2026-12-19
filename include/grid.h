#pragma once
#include <cstddef>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

struct Point {
    int r = 0;
    int c = 0;
    bool operator==(const Point& other) const { return r == other.r && c == other.c; }
    bool operator!=(const Point& other) const { return !(*this == other); }
}; //用于描述地图中具体格子

// 全局统一的四邻接遍历顺序：上 -> 右 -> 下 -> 左
inline constexpr int DR[4] = {-1, 0, 1, 0};
inline constexpr int DC[4] = {0, 1, 0, -1};


//读地图
struct GridMap {
    int rows = 0;
    int cols = 0;
    std::vector<std::string> grid; //grid：一个“字符串数组”，grid[i][j] 就是第 i 行第 j 列的那个字符（.、#、S 或 T）。
    Point start{-1, -1};
    Point goal{-1, -1};
    bool has_start = false;
    bool has_goal = false;

    bool inBounds(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }  //判断是否在界内

    // 判断坐标是否合法且不是障碍物（'.'、'S'、'T' 均可通行）
    bool isWalkable(int r, int c) const {
        return inBounds(r, c) && grid[r][c] != '#';
    }

    // 从文件读取地图（若包含 'S' / 'T'，自动记录起终点坐标）
    bool loadFromFile(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) return false;

        int new_rows = 0, new_cols = 0;
        if (!(fin >> new_rows >> new_cols) || new_rows <= 0 || new_cols <= 0) {
            return false;
        }

        std::vector<std::string> new_grid(new_rows);
        Point new_start{-1, -1}, new_goal{-1, -1};
        bool found_start = false, found_goal = false;

        for (int i = 0; i < new_rows; ++i) {
            if (!(fin >> new_grid[i]) || static_cast<int>(new_grid[i].size()) != new_cols) {
                return false;
            }
            for (int j = 0; j < new_cols; ++j) {
                char ch = new_grid[i][j];
                if (ch != '.' && ch != '#' && ch != 'S' && ch != 'T') return false;
                if (ch == 'S') {
                    if (found_start) return false;
                    new_start = {i, j};
                    found_start = true;
                } else if (ch == 'T') {
                    if (found_goal) return false;
                    new_goal = {i, j};
                    found_goal = true;
                }
            }
        }

        rows = new_rows;
        cols = new_cols;
        grid = std::move(new_grid);
        start = new_start;
        goal = new_goal;
        has_start = found_start;
        has_goal = found_goal;
        return true;
    }
};

// 统一的“裁判记分牌”
struct SearchResult {
    bool found = false;                 // 是否找到路径
    std::vector<Point> path;            // 路径坐标（从起点到终点）
    int path_cost = -1;                 // 总步数（无路径时为 -1，起终点相同时为 0）
    std::size_t expanded_nodes = 0;     // 实际扩展次数
    std::size_t peak_frontier_size = 0; // 待扩展队列峰值条目数
    double elapsed_ms = 0.0;            // 运行时间（毫秒）
};
