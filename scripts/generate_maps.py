
import random
import json
from collections import deque
from pathlib import Path


# ==================== 基本配置 ====================

ROWS_AND_COLS = [20, 50, 100]
MAPS_PER_TYPE = 5
OBSTACLE_RATE = 0.18
BASE_SEED = 20261219

# 项目根目录下的 data/bench 文件夹
OUTPUT_DIR = Path(__file__).resolve().parent.parent / "data" / "bench"


# ==================== 路径连通性检查 ====================

def is_connected(grid, start, goal):
    """使用 BFS 检查起点和终点之间是否存在通路。"""

    rows = len(grid)
    cols = len(grid[0])

    queue = deque([start])
    visited = {start}

    directions = [(-1, 0), (0, 1), (1, 0), (0, -1)]

    while queue:
        r, c = queue.popleft()

        if (r, c) == goal:
            return True

        for dr, dc in directions:
            nr, nc = r + dr, c + dc

            if (0 <= nr < rows and
                0 <= nc < cols and
                grid[nr][nc] != '#' and
                (nr, nc) not in visited):

                visited.add((nr, nc))
                queue.append((nr, nc))

    return False


# ==================== 随机障碍地图 ====================

def generate_random_map(size, rng):
    """生成随机障碍地图，确保起点和终点连通。"""

    rows = cols = size
    start = (0, 0)
    goal = (rows - 1, cols - 1)

    for _ in range(10000):
        grid = [
            [
                '#' if rng.random() < OBSTACLE_RATE else '.'
                for _ in range(cols)
            ]
            for _ in range(rows)
        ]

        # 起点和终点必须可以通行
        grid[start[0]][start[1]] = 'S'
        grid[goal[0]][goal[1]] = 'T'

        if is_connected(grid, start, goal):
            return grid

    raise RuntimeError("Failed to generate a connected random map.")


# ==================== 迷宫地图 ====================

def generate_maze(size, rng):
    """使用随机 DFS 生成具有窄通道结构的迷宫。"""

    rows = cols = size

    # 迷宫的逻辑单元位于实际地图的奇数坐标
    maze_rows = (rows - 1) // 2
    maze_cols = (cols - 1) // 2

    grid = [['#' for _ in range(cols)] for _ in range(rows)]

    visited = set()
    stack = [(0, 0)]
    visited.add((0, 0))

    # 起始单元
    grid[1][1] = '.'

    directions = [(-1, 0), (0, 1), (1, 0), (0, -1)]

    while stack:
        r, c = stack[-1]

        neighbors = []

        for dr, dc in directions:
            nr = r + dr
            nc = c + dc

            if (0 <= nr < maze_rows and
                0 <= nc < maze_cols and
                (nr, nc) not in visited):
                neighbors.append((nr, nc))

        if not neighbors:
            stack.pop()
            continue

        # 随机选择一个尚未访问的邻居
        nr, nc = rng.choice(neighbors)

        # 打通当前单元与邻居之间的墙
        current_r = 1 + 2 * r
        current_c = 1 + 2 * c

        next_r = 1 + 2 * nr
        next_c = 1 + 2 * nc

        wall_r = (current_r + next_r) // 2
        wall_c = (current_c + next_c) // 2

        grid[wall_r][wall_c] = '.'
        grid[next_r][next_c] = '.'

        visited.add((nr, nc))
        stack.append((nr, nc))

    # 起点固定在左上角，终点固定在右下角
    start = (0, 0)
    goal = (rows - 1, cols - 1)

    # 打通角落与迷宫内部的入口
    grid[0][0] = '.'
    grid[0][1] = '.'
    grid[1][0] = '.'

    # 从右下角向迷宫内部打通一条连续通道
    for i in range(rows - 3, rows):
        grid[i][cols - 2] = '.'

    for j in range(cols - 2, cols):
        grid[rows - 3][j] = '.'

    grid[rows - 1][cols - 1] = '.'

    grid[start[0]][start[1]] = 'S'
    grid[goal[0]][goal[1]] = 'T'
    
    if not is_connected(grid, start, goal):
        raise RuntimeError("Generated maze is not connected.")

    return grid


# ==================== 保存地图 ====================

def save_map(grid, filename):
    """按照项目统一的地图格式保存文件。"""

    rows = len(grid)
    cols = len(grid[0])

    path = OUTPUT_DIR / filename

    with open(path, 'w', encoding='utf-8') as file:
        file.write(f"{rows} {cols}\n")

        for row in grid:
            file.write(''.join(row) + '\n')


# ==================== 主程序 ====================

def main():
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    metadata = []

    for size in ROWS_AND_COLS:
        for map_type in ['random', 'maze']:
            for index in range(1, MAPS_PER_TYPE + 1):

                # 每张地图使用独立且可复现的随机种子
                seed = BASE_SEED + size * 1000 + (
                    0 if map_type == 'random' else 500
                ) + index

                rng = random.Random(seed)

                if map_type == 'random':
                    grid = generate_random_map(size, rng)
                else:
                    grid = generate_maze(size, rng)

                filename = (
                    f"{map_type}_{size}x{size}_{index:02d}.txt"
                )

                save_map(grid, filename)

                metadata.append({
                    "filename": filename,
                    "type": map_type,
                    "rows": size,
                    "cols": size,
                    "seed": seed
                })

                print(f"Generated: {filename}")

    # 保存地图生成信息，方便后续复现实验
    metadata_path = OUTPUT_DIR / "metadata.json"

    with open(metadata_path, 'w', encoding='utf-8') as file:
        json.dump(metadata, file, indent=4, ensure_ascii=False)

    print("\nAll maps generated successfully!")
    print(f"Total maps: {len(metadata)}")
    print(f"Output directory: {OUTPUT_DIR}")


if __name__ == "__main__":
    main()
