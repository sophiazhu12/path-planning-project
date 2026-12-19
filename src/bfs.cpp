#include "bfs.h"

#include <algorithm>  // std::reverse
#include <chrono>     // 计时器
#include <queue>      // std::queue
#include <vector>

SearchResult solveBFS(const GridMap& map, Point start, Point goal) {
    // 1. 按下秒表，开始计时
    using Clock = std::chrono::steady_clock;
    auto t_start = Clock::now();

    SearchResult res;

    // 防御检查：如果起点或终点本身不合法（越界或撞墙），直接返回找不到
    if (!map.isWalkable(start.r, start.c) || !map.isWalkable(goal.r, goal.c)) {
        res.elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_start).count();
        return res;
    }

    // 2. 特判：起点和终点是同一个格子（步数为 0，扩展次数为 0）
    if (start == goal) {
        res.found = true;
        res.path = {start};
        res.path_cost = 0;
        res.elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_start).count();
        return res;
    }

    // 3. 准备三个本子：打勾本(visited)、箭头本(parent)、排队本(q)
    int R = map.rows;
    int C = map.cols;
    std::vector<std::vector<bool>> visited(R, std::vector<bool>(C, false));
    std::vector<std::vector<Point>> parent(R, std::vector<Point>(C, {-1, -1}));
    std::queue<Point> q;

    // 起点先打勾、进队
    visited[start.r][start.c] = true;
    q.push(start);
    res.peak_frontier_size = 1;

    // 4. BFS 主循环：只要排队本不空，就继续找
    while (!q.empty()) {
        Point cur = q.front();
        q.pop();

        // 叫出来的队头正好是终点 -> 立刻收工（不看四周，所以不计入 expanded_nodes）
        if (cur == goal) {
            res.found = true;
            break;
        }

        // 准备看当前格子的四周 -> 实际扩展次数 +1
        res.expanded_nodes++;

        // 按全局统一的 上 -> 右 -> 下 -> 左 顺序检查 4 个邻居
        for (int i = 0; i < 4; ++i) {
            int nr = cur.r + DR[i];
            int nc = cur.c + DC[i];

            // 能走且没打过勾 -> 打勾、画箭头、排进队尾
            if (map.isWalkable(nr, nc) && !visited[nr][nc]) {
                visited[nr][nc] = true;
                parent[nr][nc] = cur;
                q.push({nr, nc});

                // 记录排队本历史最多同时装过多少条
                if (q.size() > res.peak_frontier_size) {
                    res.peak_frontier_size = q.size();
                }
            }
        }
    }

    // 5. 如果找到了终点，顺着箭头本从终点倒推回起点
    if (res.found) {
        Point p = goal;
        while (p != start) {
            res.path.push_back(p);
            p = parent[p.r][p.c];
        }
        res.path.push_back(start);

        // 倒推出来的是“终点 -> 起点”，翻个个儿变成“起点 -> 终点”
        std::reverse(res.path.begin(), res.path.end());
        res.path_cost = static_cast<int>(res.path.size()) - 1;
    }

    // 6. 停止计时，返回成绩单
    res.elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_start).count();
    return res;
}
