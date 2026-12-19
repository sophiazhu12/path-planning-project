# grid-path-planning-bench

《数据结构》课程大作业——**专题二：路径规划中的队列与优先队列（任务 A：BFS、Dijkstra 与 A* 搜索效率对照）**。

## 目录结构

```text （ABC表示我们的分工，比如【A】表示A同学主要需要修改的文件）
grid-path-planning-bench/
├── CMakeLists.txt           # CMake 构建配置（主程序、测试、基准实验）
├── README.md                # 项目说明、目录用途、分工与实验规范
├── docs/                    # 作业说明与技术报告
│   └── assignment_spec.docx # 课程大作业要求原文
├── include/                 # 头文件（接口声明）
│   ├── grid.h               # [A] 栅格地图结构、文本读写、统一结果结构与四邻接顺序
│   ├── bfs.h                # [A] BFS 算法接口（基于队列）
│   ├── dijkstra.h           # [B] Dijkstra 算法接口（基于优先队列）
│   ├── astar.h              # [C] A* 算法接口（基于优先队列 + 曼哈顿距离）
│   └── path_validator.h     # [C] 路径合法性、代价与算法一致性校验接口
├── src/                     # 源码实现与程序入口
│   ├── bfs.cpp              # [A] BFS 实现
│   ├── dijkstra.cpp         # [B] Dijkstra 实现
│   ├── astar.cpp            # [C] A* 实现
│   ├── path_validator.cpp   # [C] 路径校验实现
│   ├── main.cpp             # [A] 单图调试/演示入口
│   └── benchmark.cpp        # [C] 批量实验入口（统一计时、输出 CSV 至 results/）
├── tests/                   # 正确性测试（正常/无路径/起终点相同/一致性校验）
│   └── test_algorithms.cpp  # [A/C] 三大算法单元测试与结果一致性校验
├── data/                    # 固定栅格地图样本
│   ├── mini/                # [A] 手敲的 2 张 5×5 迷你小图（供三人初期联调）
│   └── bench/               # [B] 脚本生成的正式测试大地图（大中小规模 + 多种地形）
├── scripts/                 # 自动化脚本
│   ├── generate_maps.py     # [B] 固定随机种子批量生成地图至 data/bench/
│   └── plot_results.py      # [C] 读取 results/ 中 CSV 并绘制对比图表
└── results/                 # [C] 实验输出的原始 CSV 数据与生成的图表
```

> 注：如需在后续扩展中手写队列/堆（如对比不同优先队列实现），可在 `include/` 中补充对应头文件；基础实现允许使用 C++ 标准库容器（需自行实现搜索逻辑与统计）。

## 各目录说明

| 目录 / 文件 | 用途说明 |
| --- | --- |
| `CMakeLists.txt` | 管理编译选项、可执行目标（`main` / `benchmark`）与测试目标（`tests`）。 |
| `docs/` | 存放作业说明（`assignment_spec.docx`）及后续技术报告。 |
| `include/` | 存放公共数据结构（栅格地图、搜索结果统计）、三大算法与路径校验的接口声明。 |
| `src/` | 存放核心实现代码，以及单图演示入口（`main.cpp`）和批量基准实验入口（`benchmark.cpp`）。 |
| `tests/` | 存放正确性测试，覆盖正常寻路、无路径、起终点相同、路径合法性及三算法最优代价一致性校验。 |
| `data/mini/` | 存放 2 张手敲的 5×5 迷你小图，用于框架搭建后三人快速联调。 |
| `data/bench/` | 存放由脚本固定随机种子生成的正式评测地图，覆盖大中小规模与空旷/狭窄通道等地形。 |
| `scripts/` | 存放地图生成脚本（`generate_maps.py`）和实验结果绘图脚本（`plot_results.py`）。 |
| `results/` | 存放同一台电脑上跑出的原始 CSV 数据及生成的对比图表。 |

## 地图文本格式约定

`data/mini/` 与 `data/bench/` 下的 `.txt` 地图文件统一采用以下格式：

```text
<rows> <cols>
<row 0>
<row 1>
...
```

- 第一行为地图行数与列数（空格分隔）。
- 接下来 `<rows>` 行，每行 `<cols>` 个字符：
  - `S`：起点（可通行，唯一）
  - `T`：终点（可通行，唯一）
  - `.`：空地（可通行）
  - `#`：障碍物（不可通行）
- 移动规则：四邻接移动，统一遍历顺序为 **上 → 右 → 下 → 左**（见 `include/grid.h` 中 `DR`/`DC`），单位移动代价 `1`；若测试“起终点相同”用例，可直接用命令行/代码传入相同坐标 `(sr, sc) == (tr, tc)` 覆盖。

当前 `data/mini/` 中已提供 2 张 5×5 迷你小图用于联调：
- `data/mini/mini_01_path.txt`：`S=(0,0)`、`T=(4,4)`，存在路径，最短代价为 `8`（含两条等代价最优路径与死胡同区域）
- `data/mini/mini_02_no_path.txt`：`S=(0,0)`、`T=(4,4)`，被障碍完全隔开，无路径

## 成员分工

| 成员 | 负责算法 | 配套任务 | 对应文件 |
| --- | --- | --- | --- |
| **同学 A** | BFS | 定好地图文本格式、搭好基础代码框架，手敲 **2 张 5×5 迷你小图** 上传 GitHub，让大家立刻开工 | `include/grid.h`, `include/bfs.h`, `src/bfs.cpp`, `src/main.cpp`, `data/mini/` |
| **同学 B** | Dijkstra | 按 A 定好的格式，写脚本批量生成**正式测试用大地图**（覆盖大中小规模 + 空旷/狭窄通道等地形，固定随机种子） | `include/dijkstra.h`, `src/dijkstra.cpp`, `scripts/generate_maps.py`, `data/bench/` |
| **同学 C** | A* | 写简单的路径核对代码；等三人算法在小图调通后，在**同一台电脑**上统一用 B 的正式地图跑实验、导数据并画图 | `include/astar.h`, `src/astar.cpp`, `include/path_validator.h`, `src/path_validator.cpp`, `src/benchmark.cpp`, `tests/test_algorithms.cpp`, `scripts/plot_results.py`, `results/` |

## 作业要求关键约束

开发与实验前请三人统一以下口径：

- **地图与移动规则**：统一文本格式（如每行字符串、`#` 表示障碍），四邻接移动、单位移动代价、不可通行障碍；**固定邻居遍历顺序**并明确各算法的**并列优先级规则**。
- **统计口径**：
  - **路径代价**：验证路径合法（不越界、不穿障、连续）且代价最优；允许不同算法返回不同但同样最优的路径。
  - **实际扩展次数**：有效状态出队后执行邻居枚举的次数（未枚举邻居的目标节点不计入，跳过的过期条目不计入，同一状态若再次枚举则再次计数）。
  - **待扩展队列峰值条目数**：队列/优先队列中同时存在的最大条目数（重复入队的多个条目分别计数）。
  - **运行时间**：同一台电脑上至少进行 **3 次独立重复测量** 并汇总结果，明确计时范围与软硬件环境。
- **实验覆盖**：至少覆盖 **3 个地图规模** 和 **2 种障碍布局**（例如开放区域与狭窄通道），每种设置使用多张地图或多个起终点组合，并记录随机种子。
- **正确性测试**：必须覆盖**存在路径**、**无路径**、**起终点相同**以及**三算法结果一致性**校验。
- **报告要求**：A4 排版，正文建议 6—8 页；需包含成员分工、AI 工具使用说明与参考文献。

## 环境依赖与运行说明

> 当前已搭好框架与 `CMakeLists.txt`，各算法 `.cpp` 与脚本待实现后即可按以下流程运行：

- **编译环境**：支持 C++17 及以上的 GCC / Clang / MSVC，CMake 3.16+
- **脚本环境**：Python 3（地图生成与绘图）

```bash
# 1. 配置与编译
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# 2. 运行单图演示 / 批量基准测试（Windows 下在 build/Release 或 build/ 中）
./build/path_planning_main
./build/benchmark

# 3. 运行正确性测试
ctest --test-dir build --output-on-failure

# 4. 生成正式地图与绘图
python scripts/generate_maps.py
python scripts/plot_results.py
```
