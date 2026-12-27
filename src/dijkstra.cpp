
#include "dijkstra.h"

#include <algorithm>
#include <chrono>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

SearchResult solveDijkstra(const GridMap& map, Point start, Point goal) {
    SearchResult result;

    // 记录算法开始时间
    const auto time_start = std::chrono::steady_clock::now();

    // 检查起点和终点是否合法
    if (!map.isWalkable(start.r, start.c) ||
        !map.isWalkable(goal.r, goal.c)) {
        const auto time_end = std::chrono::steady_clock::now();
        result.elapsed_ms =
            std::chrono::duration<double, std::milli>(
                time_end - time_start
            ).count();
        return result;
    }

    // 特判：起点和终点相同（与 BFS / A* 口径保持一致）
    if (start == goal) {
        result.found = true;
        result.path = {start};
        result.path_cost = 0;
        const auto time_end = std::chrono::steady_clock::now();
        result.elapsed_ms =
            std::chrono::duration<double, std::milli>(
                time_end - time_start
            ).count();
        return result;
    }

    // 将二维坐标转换为一维编号
    // id = 行号 * 列数 + 列号
    const int total = map.rows * map.cols;

    auto getId = [&](int r, int c) {
        return r * map.cols + c;
    };

    auto getPoint = [&](int id) {
        return Point{id / map.cols, id % map.cols};
    };

    const int start_id = getId(start.r, start.c);
    const int goal_id = getId(goal.r, goal.c);

    // 初始化距离数组和前驱节点数组
    const int INF = std::numeric_limits<int>::max();

    std::vector<int> dist(total, INF);
    std::vector<int> parent(total, -1);

    // 优先队列：优先弹出距离较小的节点
    // 距离相同时，优先弹出编号较小的节点
    using State = std::pair<int, int>;
    std::priority_queue<
        State,
        std::vector<State>,
        std::greater<State>
    > pq;

    dist[start_id] = 0;
    pq.push({0, start_id});

    // 初始队列中有一个节点
    result.peak_frontier_size = 1;

    // Dijkstra 主循环
    while (!pq.empty()) {
        State current = pq.top();
        pq.pop();

        int current_dist = current.first;
        int u = current.second;

        // 跳过已经过期的队列条目
        if (current_dist != dist[u]) {
            continue;
        }

        // 到达终点，不再枚举它的邻居
        if (u == goal_id) {
            break;
        }

        // 当前节点正式开始枚举邻居，计入扩展次数
        result.expanded_nodes++;

        Point p = getPoint(u);

        // 按照统一顺序：上、右、下、左
        for (int k = 0; k < 4; ++k) {
            int nr = p.r + DR[k];
            int nc = p.c + DC[k];

            // 越界或障碍物不能通过
            if (!map.isWalkable(nr, nc)) {
                continue;
            }

            int v = getId(nr, nc);

            // 每移动一格，代价增加 1
            int new_dist = current_dist + 1;

            // 发现更短的路径时，更新距离和前驱节点
            if (new_dist < dist[v]) {
                dist[v] = new_dist;
                parent[v] = u;

                pq.push({new_dist, v});

                // 记录队列峰值（按队列条目数量计算）
                result.peak_frontier_size = std::max(
                    result.peak_frontier_size,
                    pq.size()
                );
            }
        }
    }

    // 判断是否找到终点
    if (dist[goal_id] != INF) {
        result.found = true;
        result.path_cost = dist[goal_id];

        // 从终点沿着前驱节点反向恢复路径
        std::vector<Point> reversed_path;

        int current = goal_id;
        while (current != -1) {
            reversed_path.push_back(getPoint(current));

            if (current == start_id) {
                break;
            }

            current = parent[current];
        }

        // 反转路径，使其从起点指向终点
        std::reverse(reversed_path.begin(), reversed_path.end());
        result.path = std::move(reversed_path);
    }

    // 记录算法运行时间
    const auto time_end = std::chrono::steady_clock::now();
    result.elapsed_ms =
        std::chrono::duration<double, std::milli>(
            time_end - time_start
        ).count();

    return result;
}
