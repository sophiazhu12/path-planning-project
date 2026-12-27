#include "astar.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <limits>
#include <queue>
#include <vector>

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

}  // namespace

SearchResult solveAStar(const GridMap &map, Point start, Point goal){
	SearchResult result;
	
	//开始计时
	const auto time_start = std::chrono::steady_clock::now();
	
	//防御检查 
	if (!map.isWalkable(start.r, start.c) || !map.isWalkable(goal.r, goal.c)) {
        const auto time_end = std::chrono::steady_clock::now();
        result.elapsed_ms = std::chrono::duration<double, std::milli>( time_end - time_start).count();
        return result;
    }
    
	if (start == goal) {//特例 
        result.found = true;
        result.path = {start};
        result.path_cost = 0;
        const auto time_end = std::chrono::steady_clock::now();
        result.elapsed_ms = std::chrono::duration<double, std::milli>(time_end - time_start).count();
        return result;
    }
    
    //测试
/*    long long push_count = 0;
    long long pop_count = 0;
    long long stale_count = 0;
*/

    //转换 
	const int start_id=getId(map, start.r, start.c);
	const int goal_id=getId(map, goal.r, goal.c);
	
	//初始化 
	const int INF = std::numeric_limits<int>::max();
	const int total = map.rows * map.cols;
	std::vector<int> dist(total, INF);
    std::vector<int> parent(total, -1);
    
    struct State {
        int f;
        int g;
        int id;
    };
    struct StateCompare {
        // 仅按 f = g + h 升序弹出；若 f 相同则按堆内默认顺序（未加 g/h 二级 tie-breaking）
        bool operator()(const State& a, const State& b) const {
            return a.f > b.f;
        }
    };
    std::priority_queue<
        State,
        std::vector<State>,
        StateCompare
    > pq;

    dist[start_id] = 0;
    pq.push({manhattan(start.r, start.c, goal.r, goal.c), 0, start_id});
    result.peak_frontier_size = 1;
	
	
	while (!pq.empty()) {
        State current = pq.top();
        pq.pop();

        //测试
        //++pop_count;

        int current_g = current.g;
        int current_id = current.id;    

        // 跳过已经过期的队列条目
        if (current_g != dist[current_id]) {
            //测试
            //++stale_count;

            continue;
        }

        // 到达终点，不再枚举它的邻居
        if (current_id == goal_id) {
            break;
        }

        // 当前节点正式开始枚举邻居，计入扩展次数
        result.expanded_nodes++;

        Point p = getPoint(map, current_id);

        // 按照统一顺序：上、右、下、左
        for (int k = 0; k < 4; ++k) {
            int nr = p.r + DR[k];
            int nc = p.c + DC[k];

            // 越界或障碍物不能通过
            if (!map.isWalkable(nr, nc)) {
                continue;
            }

            int v = getId(map, nr, nc);

            // 每移动一格，代价增加 1
            int new_dist = current_g + 1;

            // 发现更短的路径时，更新距离和前驱节点
            if (new_dist < dist[v]) {
                dist[v] = new_dist;
                parent[v] = current_id;

                pq.push({new_dist + manhattan(nr, nc, goal.r, goal.c), new_dist, v});

                //测试
                //++push_count;


                // 记录队列峰值（按队列条目数量计算）
                result.peak_frontier_size = std::max(result.peak_frontier_size, pq.size());
            }
        }
    }

    // 判断是否找到终点
    if (dist[goal_id] != INF) {
        result.found = true;
        result.path_cost = dist[goal_id];

        // 从终点沿着前驱节点反向恢复路径
        std::vector<Point> reversed_path;

        int tmp = goal_id;
        while (tmp != -1) {
            reversed_path.push_back(getPoint(map, tmp));

            if (tmp == start_id) {
                break;
            }

            tmp = parent[tmp];
        }

        // 反转路径，使其从起点指向终点
        std::reverse(reversed_path.begin(), reversed_path.end());
        result.path = std::move(reversed_path);
    }

    // 记录算法运行时间
    const auto time_end = std::chrono::steady_clock::now();
    result.elapsed_ms = std::chrono::duration<double, std::milli>(
            time_end - time_start
        ).count();

    //测试
/*	std::cout << "A* push=" << push_count
          << " pop=" << pop_count
          << " stale=" << stale_count
          << " expanded=" << result.expanded_nodes
          << "\n";
*/
    return result;
	
	
}
