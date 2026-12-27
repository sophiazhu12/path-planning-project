# grid-path-planning-bench

《数据结构》课程大作业——**专题二：路径规划中的队列与优先队列（任务 A：BFS、Dijkstra 与 A* 搜索效率对照）**。

## 目录结构

```text
grid-path-planning-bench/
├── README.md                        # 项目说明、目录用途、分工与实验规范
├── docs/                            # 作业说明与技术报告
│   ├── assignment_spec.docx         # 课程大作业要求原文
│   └── report.tex                   # 技术报告 LaTeX 源码
├── include/                         # 头文件（接口声明）
│   ├── grid.h                       # [朱一心] 栅格地图结构、文本读写、统一结果结构与四邻接顺序
│   ├── bfs.h                        # [朱一心] BFS 算法接口（基于队列）
│   ├── dijkstra.h                   # [沈宸萱] Dijkstra 算法接口（基于优先队列）
│   ├── astar.h                      # [何煦晨] A* 算法接口（基于优先队列 + 曼哈顿距离）
│   └── path_validator.h             # [何煦晨] 路径合法性、代价与算法一致性校验接口
├── src/                             # 源码实现与程序入口
│   ├── bfs.cpp                      # [朱一心] BFS 实现
│   ├── dijkstra.cpp                 # [沈宸萱] Dijkstra 实现
│   ├── astar.cpp                    # [何煦晨] A* 实现
│   ├── path_validator.cpp           # [何煦晨] 路径校验实现
│   ├── main.cpp                     # [朱一心] 单图调试/演示入口
│   ├── benchmark.cpp                # [何煦晨] 批量实验入口（统一计时、输出 CSV 至 results/）
│   └── astar_tiebreak_ablation.cpp  # A* 同 f 值并列规则消融实验入口
├── tests/                           # 正确性测试（正常/无路径/起终点相同/一致性校验）
│   └── test_algorithms.cpp          # [朱一心/何煦晨] 三大算法单元测试与结果一致性校验
├── data/                            # 固定栅格地图样本
│   ├── mini/                        # [朱一心] 手敲的 2 张 5×5 迷你小图（供三人初期联调）
│   └── bench/                       # [沈宸萱] 脚本生成的正式测试大地图（大中小规模 + 多种地形）
├── scripts/                         # 自动化脚本
│   ├── generate_maps.py             # [沈宸萱] 固定随机种子批量生成地图至 data/bench/
│   ├── plot_results.py              # [何煦晨] 读取 results/ 中 CSV 并绘制主实验与 BFS 消融图表
│   └── plot_astar_ablation.py       # 读取 astar_tiebreak_ablation.csv 并绘制消融对比图
└── results/                         # [何煦晨] 实验输出的原始 CSV 数据与生成的图表
```

> 注：如需在后续扩展中手写队列/堆（如对比不同优先队列实现），可在 `include/` 中补充对应头文件；基础实现允许使用 C++ 标准库容器（需自行实现搜索逻辑与统计）。

## 各目录说明

| 目录 / 文件 | 用途说明 |
| --- | --- |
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
| **朱一心** | BFS | 负责仓库框架与统一接口设计（include/grid.h）、调试小图构造（data/mini/）、BFS算
法实现与单图演示入口（src/bfs.cpp、src/main.cpp）、消融实验实现与分析，以及报告撰写。 | `include/grid.h`, `include/bfs.h`, `src/bfs.cpp`, `src/main.cpp`, `data/mini/` |
| **沈宸萱** | Dijkstra | 负责Dijkstra 算法与优先队列实现（src/dijkstra.cpp）、正式地图批量生成脚本
（scripts/generate_maps.py）与 30 张测试地图制作，以及报告撰写。 | `include/dijkstra.h`, `src/dijkstra.cpp`, `scripts/generate_maps.py`, `data/bench/` |
| **何煦晨** | A* | 负责A*算法（src/astar.cpp）、路径合法性与一致性校验（src/path_validator.cpp)、
(tests/test_algorithms.cpp）、批量实验入口与绘图脚本（src/benchmark.cpp)、
(scripts/plot_results.py），以及报告撰写 | `include/astar.h`, `src/astar.cpp`, `include/path_validator.h`, `src/path_validator.cpp`, `src/benchmark.cpp`, `tests/test_algorithms.cpp`, `scripts/plot_results.py`, `results/` |

## 要求关键约束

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

## 实验结果概览

当前仓库中的基准实验数据均在**同一台机器**上使用 `g++ 8.1.0 -std=c++17 -O2` 重新测得（已替换原不同机器的旧数据），并保留了一组二维 `vector<vector<bool>>` BFS 对照数据用于消融验证：

- 主实验数据：[`results/benchmark_results.csv`](results/benchmark_results.csv)（`BFS`、`Dijkstra`、`A*` 均采用一维连续数组内存布局）
- 消融对照数据：[`results/benchmark_results_2d_bfs.csv`](results/benchmark_results_2d_bfs.csv)（仅 `BFS` 使用旧版二维 `std::vector<std::vector<bool>>`）
- 两者均为 **270 条记录**（30 张地图 × 3 种算法 × 3 次独立重复；`found=1` 与 `valid=1` 均为 **270/270**，同一地图下三算法最优代价 **0 偏差**，重复测量间扩展次数与队列峰值 **0 偏差**）。

### 主实验汇总数据（一维统一布局，每组 5 张固定种子地图）

运行时间口径：先对每张地图的 3 次独立测量取**中位数**以削弱冷启动抖动，再对同组 5 张地图求均值。完整统计表见 [`results/benchmark_summary.csv`](results/benchmark_summary.csv)。

| 地形 | 规模 | 算法 | 平均最优代价 | 平均实际扩展次数 | 平均队列峰值 | 运行时间均值 (ms) | 扩展/BFS | 时间/BFS | 峰值/BFS |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `random` | 20×20 | BFS | 38.0 | 321.8 | 19.8 | 0.0071 | 100.0% | 100.0% | 100.0% |
| `random` | 20×20 | Dijkstra | 38.0 | 322.0 | 19.4 | 0.0134 | 100.1% | 189.5% | 98.0% |
| `random` | 20×20 | A* | 38.0 | 144.0 | 57.0 | 0.0082 | 44.8% | 115.6% | 287.9% |
| `random` | 50×50 | BFS | 98.0 | 2047.6 | 49.4 | 0.0348 | 100.0% | 100.0% | 100.0% |
| `random` | 50×50 | Dijkstra | 98.0 | 2047.6 | 49.2 | 0.0934 | 100.0% | 268.2% | 99.6% |
| `random` | 50×50 | A* | 98.0 | 661.0 | 252.8 | 0.0399 | 32.3% | 114.5% | 511.7% |
| `random` | 100×100 | BFS | 198.0 | 8172.0 | 100.8 | 0.1455 | 100.0% | 100.0% | 100.0% |
| `random` | 100×100 | Dijkstra | 198.0 | 8172.0 | 101.0 | 0.4169 | 100.0% | 286.5% | 100.2% |
| `random` | 100×100 | A* | 198.0 | 2005.0 | 649.2 | 0.1524 | 24.5% | 104.7% | 644.1% |
| `maze` | 20×20 | BFS | 90.8 | 122.8 | 4.4 | 0.0035 | 100.0% | 100.0% | 100.0% |
| `maze` | 20×20 | Dijkstra | 90.8 | 123.2 | 4.2 | 0.0045 | 100.3% | 126.7% | 95.5% |
| `maze` | 20×20 | A* | 90.8 | 104.8 | 5.0 | 0.0036 | 85.3% | 102.3% | 113.6% |
| `maze` | 50×50 | BFS | 361.2 | 554.4 | 5.8 | 0.0117 | 100.0% | 100.0% | 100.0% |
| `maze` | 50×50 | Dijkstra | 361.2 | 556.0 | 5.8 | 0.0162 | 100.3% | 138.9% | 100.0% |
| `maze` | 50×50 | A* | 361.2 | 492.8 | 5.6 | 0.0128 | 88.9% | 109.4% | 96.6% |
| `maze` | 100×100 | BFS | 1649.2 | 3297.4 | 9.4 | 0.1125 | 100.0% | 100.0% | 100.0% |
| `maze` | 100×100 | Dijkstra | 1649.2 | 3299.6 | 9.6 | 0.1544 | 100.1% | 137.3% | 102.1% |
| `maze` | 100×100 | A* | 1649.2 | 3054.4 | 10.2 | 0.1146 | 92.6% | 101.9% | 108.5% |

### 消融验证：BFS 二维 `vector<bool>` vs 一维 `uint8_t`（同机 `-O2`）

| 地形 | 规模 | BFS 二维 (ms) | BFS 一维 (ms) | 一维加速比 | Dijkstra (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| `random` | 20×20 | 0.0072 | 0.0071 | 1.02× | 0.0134 |
| `random` | 50×50 | 0.0527 | 0.0348 | 1.51× | 0.0934 |
| `random` | 100×100 | 0.1537 | 0.1455 | 1.06× | 0.4169 |
| `maze` | 20×20 | 0.0068 | 0.0035 | **1.92×** | 0.0045 |
| `maze` | 50×50 | 0.0181 | 0.0117 | **1.55×** | 0.0162 |
| `maze` | 100×100 | 0.1125 | 0.1125 | 1.00× | 0.1544 |

### 主要结论

- **同数据结构下，启发式大幅加速 A*（vs Dijkstra）**：在同样使用一维数组与二叉堆 `std::priority_queue` 的前提下，`100×100` 随机图上 A* 将实际扩展次数降到 Dijkstra 的 **24.5%**（`2005` vs `8172`），运行时间快了 **2.74 倍**（`0.1524 ms` vs `0.4169 ms`）；迷宫 `100×100` 上因墙体绕路削弱启发式，仅减少 **7.4%** 扩展、提速 **1.35 倍**。
- **单位边权下，A* 的节点减少并未跑赢一维 BFS 的时间**：虽然随机图 `100×100` 上 A* 少扩展了 **75.5%**，但开启 `-O2` 并统一为一维数组后，BFS 的 `O(1)` 队列操作极其廉价，而 A* 的二叉堆维护成本叠加无 tie-breaking 导致的 `f` 并列堆积（队列峰值高达 BFS 的 **6.4 倍**，`649.2` vs `100.8`），使 A* 耗时（`0.1524 ms`）与 BFS（`0.1455 ms`）几乎持平甚至略慢。
- **消融验证实锤了“内存布局影响迷宫排名”**：旧版 BFS（二维 `vector<vector<bool>>`）在 `maze 20×20`（`0.0068` vs `0.0045 ms`）和 `maze 50×50`（`0.0181` vs `0.0162 ms`）上确实慢于 Dijkstra；仅将 BFS 改为一维连续 `uint8_t` 数组后，分别提速 **1.92×** 与 **1.55×**，在全部 6 组设置上均快于 Dijkstra。
- **对比图表**（由 `scripts/plot_results.py` 生成）：
  - `results/expanded_nodes_comparison.png`（实际扩展次数对比）
  - `results/elapsed_time_comparison.png`（运行时间对比）
  - `results/peak_frontier_comparison.png`（待扩展队列峰值条目数对比）
  - `results/astar_relative_efficiency.png`（A* 相对 BFS 三项指标比例）
  - `results/scaling_overview.png`（2×2 规模增长曲线总览）
  - `results/bfs_2d_vs_1d_ablation.png`（BFS 二维 `vector<bool>` vs 一维 `uint8_t` 消融对照）

## 环境依赖与运行说明

- **编译环境**：支持 C++17 及以上的 GCC / Clang（本仓库直接使用 `g++` 编译）
- **脚本环境**：Python 3（`generate_maps.py` 仅依赖标准库；`plot_results.py` 额外依赖 `matplotlib` 与 `numpy`）

### 各程序所需输入

| 程序 | 输入方式 / 命令行参数 | 默认行为与输出 |
| --- | --- | --- |
| `main.exe` | **无参数**、`[map_file]`，或 `[map_file] [sr] [sc] [gr] [gc]`（坐标从 `0` 开始，先 `行` 后 `列`） | 无参数默认读 `data/mini/mini_01_path.txt` 并使用图中 `S`/`T`；若传入的地图不含 `S`/`T`，则必须补齐 4 个坐标。在终端输出三算法统计结果与带 `*` 路径的地图。 |
| `test_algorithms.exe` | 无参数 | 自动读取 `data/mini/mini_01_path.txt` 与 `mini_02_no_path.txt`，校验正常路径、无路径、起终点相同、起点为障碍物 4 类用例。 |
| `scripts/generate_maps.py` | 无参数（如需改规模/障碍率/种子，直接编辑脚本顶部常量） | 使用固定基础种子 `20261219`、`OBSTACLE_RATE = 0.18`、规模 `[20, 50, 100]`，向 `data/bench/` 输出 30 张 `.txt` 地图和 `metadata.json`。 |
| `benchmark.exe` | 无参数 | 自动扫描 `data/bench/` 中符合 `<layout>_<N>x<N>_<idx>.txt` 命名的地图，对每张地图按 `S`→`T` 跑三算法各 **3 次**，写入 `results/benchmark_results.csv`。 |
| `scripts/plot_results.py` | 无参数 | 读取 `results/benchmark_results.csv`（及可选的 `benchmark_results_2d_bfs.csv`），导出 `results/benchmark_summary.csv` 与主实验/BFS 消融共 6 张 PNG 图。 |
| `astar_tiebreak_ablation.exe` | 无参数 | 对比 `BFS_1D` 与 A* 三种并列规则，写入 `results/astar_tiebreak_ablation.csv`。 |
| `scripts/plot_astar_ablation.py` | 无参数 | 读取 `results/astar_tiebreak_ablation.csv`，生成 `results/astar_tiebreak_ablation.png`。 |

### 运行命令

> 请在**项目根目录**下执行以下命令，确保相对路径 `data/`、`results/` 正确解析。

```bash
# 1. 编译并运行单图演示
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/main.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp -o main.exe
./main.exe                                 # 默认跑 data/mini/mini_01_path.txt
./main.exe data/bench/random_20x20_01.txt  # 指定地图，使用图内 S/T
./main.exe data/mini/mini_01_path.txt 0 0 0 0  # 指定地图与起终点坐标（示例：起终点相同）

# 2. 编译并运行正确性测试
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude tests/test_algorithms.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp src/path_validator.cpp -o test_algorithms.exe
./test_algorithms.exe

# 3. 生成正式地图至 data/bench/（已生成 30 张，固定种子 20261219；不重跑可跳过）
python scripts/generate_maps.py

# 4. 编译并运行批量基准实验（输出至 results/benchmark_results.csv）
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/benchmark.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp src/path_validator.cpp -o benchmark.exe
./benchmark.exe

# 5. 根据 results/benchmark_results.csv 生成汇总表与对比图表（需 matplotlib、numpy）
python scripts/plot_results.py
# 若默认 python 未安装 matplotlib（如本机），可改用带 matplotlib 的环境，例如：
# D:\Anaconda\python.exe scripts/plot_results.py

# 6. 复现 A* 同 f 值并列规则消融实验（可选）
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/astar_tiebreak_ablation.cpp src/bfs.cpp src/path_validator.cpp -o astar_tiebreak_ablation.exe
./astar_tiebreak_ablation.exe
python scripts/plot_astar_ablation.py
```

> 备注：自定义测试地图只要满足上文的文本格式约定（第一行 `<rows> <cols>`，后续行使用 `S`、`T`、`.`、`#`）即可传给 `main.exe` 运行；若要被 `benchmark.exe` 批量读取，则需放入 `data/bench/` 并按 `<layout>_<N>x<N>_<idx>.txt` 命名。
>
> 编译提示：若在 Windows 上使用较旧的 MinGW `g++ 8.1.0`，编译 `src/benchmark.cpp` 时 `<filesystem>` 可能报模板错误，可升级至 GCC 9+ / Clang，或将目录遍历替换为 `<dirent.h>`。
