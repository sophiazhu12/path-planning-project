#include "bfs.h"

#include <algorithm>  // std::reverse
#include <chrono>     // 计时器
#include <cstdint>    // std::uint8_t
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

    // 3. 将二维坐标展平为一维编号（与 Dijkstra / A* 内存布局保持一致）
    const int total = map.rows * map.cols;
    auto getId = [&](int r, int c) {
        return r * map.cols + c;
    };
    auto getPoint = [&](int id) {
        return Point{id / map.cols, id % map.cols};
    };

    const int start_id = getId(start.r, start.c);
    const int goal_id = getId(goal.r, goal.c);

    // 准备一维连续数组：访问标记(visited)、前驱节点(parent)、排队队列(q)
    // 使用 uint8_t 而非 vector<bool>，避免位压缩代理带来的读写开销
    std::vector<std::uint8_t> visited(total, 0);
    std::vector<int> parent(total, -1);
    std::queue<int> q;

    // 起点先标记、进队
    visited[start_id] = 1;
    q.push(start_id);
    res.peak_frontier_size = 1;

    // 4. BFS 主循环：只要队列不空，就继续找
    while (!q.empty()) {
        int cur = q.front();
        q.pop();

        // 队头正好是终点 -> 立刻收工（不枚举邻居，所以不计入 expanded_nodes）
        if (cur == goal_id) {
            res.found = true;
            break;
        }

        // 准备枚举当前格子的四周 -> 实际扩展次数 +1
        res.expanded_nodes++;

        Point p = getPoint(cur);

        // 按全局统一的 上 -> 右 -> 下 -> 左 顺序检查 4 个邻居
        for (int i = 0; i < 4; ++i) {
            int nr = p.r + DR[i];
            int nc = p.c + DC[i];

            if (!map.isWalkable(nr, nc)) {
                continue;
            }

            int next_id = getId(nr, nc);

            // 未访问 -> 标记、记录前驱、入队尾
            if (!visited[next_id]) {
                visited[next_id] = 1;
                parent[next_id] = cur;
                q.push(next_id);

                // 记录队列历史最多同时装过多少条
                if (q.size() > res.peak_frontier_size) {
                    res.peak_frontier_size = q.size();
                }
            }
        }
    }

    // 5. 如果找到了终点，顺着前驱数组从终点倒推回起点
    if (res.found) {
        int cur = goal_id;
        while (cur != -1) {
            res.path.push_back(getPoint(cur));
            if (cur == start_id) {
                break;
            }
            cur = parent[cur];
        }

        // 倒推出来的是“终点 -> 起点”，反转为“起点 -> 终点”
        std::reverse(res.path.begin(), res.path.end());
        res.path_cost = static_cast<int>(res.path.size()) - 1;
    }

    // 6. 停止计时，返回结果
    res.elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_start).count();
    return res;
}
