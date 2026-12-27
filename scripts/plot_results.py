#!/usr/bin/env python3
"""Read results/benchmark_results.csv, export summary stats, and generate comparison plots."""

import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


ROOT_DIR = Path(__file__).resolve().parent.parent
INPUT_CSV = ROOT_DIR / "results" / "benchmark_results.csv"
BASELINE_2D_CSV = ROOT_DIR / "results" / "benchmark_results_2d_bfs.csv"
OUTPUT_DIR = ROOT_DIR / "results"
SUMMARY_CSV = OUTPUT_DIR / "benchmark_summary.csv"

ALG_ORDER = ["BFS", "Dijkstra", "AStar"]
ALG_LABELS = {
    "BFS": "BFS",
    "Dijkstra": "Dijkstra",
    "AStar": "A*",
}
ALG_COLORS = {
    "BFS": "#4C78A8",
    "Dijkstra": "#F58518",
    "AStar": "#54A24B",
}
LAYOUT_ORDER = ["random", "maze"]
LAYOUT_TITLES = {
    "random": "随机障碍地图（obstacle = 18%）",
    "maze": "迷宫地图（狭窄通道）",
}


def configure_fonts() -> None:
    """Select an available CJK font on Windows/macOS/Linux to avoid missing glyphs."""
    from matplotlib import font_manager

    available = {f.name for f in font_manager.fontManager.ttflist}
    candidates = [
        "Microsoft YaHei",
        "SimHei",
        "Noto Sans CJK SC",
        "PingFang SC",
        "WenQuanYi Zen Hei",
        "DejaVu Sans",
    ]
    for font in candidates:
        if font in available:
            plt.rcParams["font.sans-serif"] = [font, "DejaVu Sans"]
            break
    plt.rcParams["axes.unicode_minus"] = False
    plt.rcParams["figure.dpi"] = 150
    plt.rcParams["savefig.dpi"] = 220


def load_rows(csv_path: Path) -> list[dict]:
    if not csv_path.exists():
        raise FileNotFoundError(f"找不到基准实验结果文件: {csv_path}")
    with csv_path.open("r", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        raise ValueError(f"CSV 文件为空: {csv_path}")
    return rows


def aggregate_data(rows: list[dict]) -> tuple[list[int], dict]:
    """
    Aggregate rows by (layout, size, algorithm).
    - expanded_nodes & peak_frontier_size are deterministic per map;
      aggregate across maps (mean & sample std).
    - elapsed_ms is measured across 3 trials per map;
      report both raw mean/std/median and per-map median mean/std.
    """
    grouped = defaultdict(lambda: defaultdict(list))
    sizes_set = set()

    for r in rows:
        layout = r["layout"]
        size = int(r["rows"])
        alg = r["algorithm"]
        map_name = r["map"]
        sizes_set.add(size)
        grouped[(layout, size, alg)][map_name].append(r)

    sizes = sorted(sizes_set)
    stats = {}

    for layout in LAYOUT_ORDER:
        for size in sizes:
            bfs_ref = None
            for alg in ALG_ORDER:
                map_dict = grouped.get((layout, size, alg), {})
                if not map_dict:
                    continue

                costs = [int(rs[0]["path_cost"]) for rs in map_dict.values()]
                exps = [int(rs[0]["expanded_nodes"]) for rs in map_dict.values()]
                peaks = [int(rs[0]["peak_frontier_size"]) for rs in map_dict.values()]
                all_ms = [float(r["elapsed_ms"]) for rs in map_dict.values() for r in rs]
                map_med_ms = [
                    statistics.median(float(r["elapsed_ms"]) for r in rs)
                    for rs in map_dict.values()
                ]

                entry = {
                    "layout": layout,
                    "size": size,
                    "algorithm": alg,
                    "n_maps": len(map_dict),
                    "n_runs": len(all_ms),
                    "mean_cost": statistics.mean(costs),
                    "mean_expanded": statistics.mean(exps),
                    "std_expanded": statistics.stdev(exps) if len(exps) > 1 else 0.0,
                    "mean_peak_frontier": statistics.mean(peaks),
                    "std_peak_frontier": statistics.stdev(peaks) if len(peaks) > 1 else 0.0,
                    "mean_elapsed_ms": statistics.mean(all_ms),
                    "std_elapsed_ms": statistics.stdev(all_ms) if len(all_ms) > 1 else 0.0,
                    "median_elapsed_ms": statistics.median(all_ms),
                    "mean_map_median_ms": statistics.mean(map_med_ms),
                    "std_map_median_ms": statistics.stdev(map_med_ms) if len(map_med_ms) > 1 else 0.0,
                }

                if alg == "BFS":
                    bfs_ref = entry
                if bfs_ref:
                    entry["expanded_ratio_vs_bfs"] = entry["mean_expanded"] / bfs_ref["mean_expanded"]
                    entry["time_ratio_vs_bfs"] = (
                        entry["mean_map_median_ms"] / bfs_ref["mean_map_median_ms"]
                    )
                    entry["frontier_ratio_vs_bfs"] = (
                        entry["mean_peak_frontier"] / bfs_ref["mean_peak_frontier"]
                    )
                else:
                    entry["expanded_ratio_vs_bfs"] = float("nan")
                    entry["time_ratio_vs_bfs"] = float("nan")
                    entry["frontier_ratio_vs_bfs"] = float("nan")

                stats[(layout, size, alg)] = entry

    return sizes, stats


def write_summary_csv(sizes: list[int], stats: dict, out_path: Path) -> None:
    fieldnames = [
        "layout",
        "size",
        "algorithm",
        "n_maps",
        "n_runs",
        "mean_cost",
        "mean_expanded",
        "std_expanded",
        "mean_peak_frontier",
        "std_peak_frontier",
        "mean_elapsed_ms",
        "std_elapsed_ms",
        "median_elapsed_ms",
        "mean_map_median_ms",
        "std_map_median_ms",
        "expanded_ratio_vs_bfs",
        "time_ratio_vs_bfs",
        "frontier_ratio_vs_bfs",
    ]
    with out_path.open("w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for layout in LAYOUT_ORDER:
            for size in sizes:
                for alg in ALG_ORDER:
                    entry = stats.get((layout, size, alg))
                    if entry is None:
                        continue
                    row = {}
                    for k in fieldnames:
                        v = entry[k]
                        if isinstance(v, float):
                            row[k] = f"{v:.4f}"
                        else:
                            row[k] = v
                    writer.writerow(row)


def _format_value(val: float, fmt: str) -> str:
    if fmt == "int":
        return f"{val:.0f}" if val >= 100 else f"{val:.1f}"
    if fmt == "ms":
        return f"{val:.2f}" if val >= 0.1 else f"{val:.3f}"
    return f"{val:.1f}"


def plot_metric_bars(
    sizes: list[int],
    stats: dict,
    mean_key: str,
    std_key: str,
    ylabel: str,
    title: str,
    out_path: Path,
    value_fmt: str = "int",
    note: str = "",
) -> None:
    fig, axes = plt.subplots(1, 2, figsize=(11.5, 4.8), sharey=False)
    x = np.arange(len(sizes))
    width = 0.25

    for ax, layout in zip(axes, LAYOUT_ORDER):
        y_max = 0.0
        for idx, alg in enumerate(ALG_ORDER):
            means = [stats[(layout, s, alg)][mean_key] for s in sizes]
            stds = [stats[(layout, s, alg)][std_key] for s in sizes]
            offsets = x + (idx - 1) * width
            bars = ax.bar(
                offsets,
                means,
                width,
                yerr=stds,
                capsize=3,
                label=ALG_LABELS[alg],
                color=ALG_COLORS[alg],
                edgecolor="white",
                linewidth=0.6,
                error_kw={"ecolor": "#444444", "elinewidth": 0.9},
            )
            for bar, m, sd in zip(bars, means, stds):
                y_max = max(y_max, m + sd)
                ax.text(
                    bar.get_x() + bar.get_width() / 2,
                    m + sd,
                    _format_value(m, value_fmt),
                    ha="center",
                    va="bottom",
                    fontsize=7.5,
                    color="#222222",
                    rotation=0,
                )

        ax.set_title(LAYOUT_TITLES[layout], fontsize=11.5, fontweight="bold", pad=10)
        ax.set_xticks(x)
        ax.set_xticklabels([f"{s}×{s}" for s in sizes], fontsize=10)
        ax.set_xlabel("地图规模", fontsize=10)
        ax.set_ylabel(ylabel, fontsize=10)
        ax.set_ylim(0, y_max * 1.18 if y_max > 0 else 1)
        ax.grid(axis="y", linestyle="--", alpha=0.4)
        ax.set_axisbelow(True)
        ax.spines["top"].set_visible(False)
        ax.spines["right"].set_visible(False)
        ax.legend(frameon=False, fontsize=9, loc="upper left")

    fig.suptitle(title, fontsize=13, fontweight="bold", y=0.98)
    if note:
        fig.text(0.5, 0.01, note, ha="center", fontsize=8.5, color="#555555")
        fig.tight_layout(rect=[0, 0.035, 1, 0.93])
    else:
        fig.tight_layout(rect=[0, 0, 1, 0.93])

    fig.savefig(out_path, bbox_inches="tight")
    plt.close(fig)


def plot_astar_relative_efficiency(sizes: list[int], stats: dict, out_path: Path) -> None:
    fig, axes = plt.subplots(1, 2, figsize=(11.5, 5.0), sharey=False)
    x = np.arange(len(sizes))
    width = 0.25

    metrics = [
        ("expanded_ratio_vs_bfs", "实际扩展次数", "#4C78A8"),
        ("time_ratio_vs_bfs", "运行时间（中位数）", "#F58518"),
        ("frontier_ratio_vs_bfs", "队列峰值条目数", "#E45756"),
    ]

    for ax, layout in zip(axes, LAYOUT_ORDER):
        y_max = 120.0
        for idx, (ratio_key, label, color) in enumerate(metrics):
            vals = [stats[(layout, s, "AStar")][ratio_key] * 100.0 for s in sizes]
            y_max = max(y_max, max(vals) * 1.18)
            offsets = x + (idx - 1) * width
            bars = ax.bar(
                offsets,
                vals,
                width,
                label=label,
                color=color,
                edgecolor="white",
                linewidth=0.6,
            )
            for bar, v in zip(bars, vals):
                ax.text(
                    bar.get_x() + bar.get_width() / 2,
                    v,
                    f"{v:.0f}%",
                    ha="center",
                    va="bottom",
                    fontsize=7.8,
                    color="#222222",
                )

        ax.axhline(
            100,
            color="#333333",
            linestyle="--",
            linewidth=1.1,
            alpha=0.85,
            label="BFS 基准 (100%)",
        )
        ax.set_title(LAYOUT_TITLES[layout], fontsize=11.5, fontweight="bold", pad=10)
        ax.set_xticks(x)
        ax.set_xticklabels([f"{s}×{s}" for s in sizes], fontsize=10)
        ax.set_xlabel("地图规模", fontsize=10)
        ax.set_ylabel("A* 相对 BFS 比例 (%)", fontsize=10)
        ax.set_ylim(0, y_max * (1.12 if layout == "maze" else 1.0))
        ax.grid(axis="y", linestyle="--", alpha=0.4)
        ax.set_axisbelow(True)
        ax.spines["top"].set_visible(False)
        ax.spines["right"].set_visible(False)
        ax.legend(
            frameon=False,
            fontsize=8.6,
            loc="upper left" if layout == "random" else "upper center",
            ncol=1 if layout == "random" else 2,
        )

    fig.suptitle("A* 相对 BFS 的三项指标变化比例（<100% 表示低于 BFS）", fontsize=13, fontweight="bold", y=0.98)
    fig.text(
        0.5,
        0.01,
        "注：两幅子图采用各自纵轴范围；随机地图中因大量节点 f = g + h 并列且未加二级 tie-breaking，A* 队列峰值显著高于 BFS。",
        ha="center",
        fontsize=8.5,
        color="#555555",
    )
    fig.tight_layout(rect=[0, 0.035, 1, 0.93])
    fig.savefig(out_path, bbox_inches="tight")
    plt.close(fig)


def plot_scaling_curves(sizes: list[int], stats: dict, out_path: Path) -> None:
    """2x2 overview panel: expanded nodes & runtime scaling across map sizes."""
    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.6))
    markers = {"BFS": "o", "Dijkstra": "s", "AStar": "^"}
    linestyles = {"BFS": "-", "Dijkstra": "--", "AStar": "-"}
    zorders = {"BFS": 3, "Dijkstra": 4, "AStar": 5}
    msizes = {"BFS": 7.5, "Dijkstra": 5.5, "AStar": 6.5}

    row_specs = [
        ("mean_expanded", "std_expanded", "实际扩展次数"),
        ("mean_map_median_ms", "std_map_median_ms", "运行时间 (ms)"),
    ]

    for row_idx, (mean_key, std_key, ylabel) in enumerate(row_specs):
        for col_idx, layout in enumerate(LAYOUT_ORDER):
            ax = axes[row_idx, col_idx]
            for alg in ALG_ORDER:
                means = [stats[(layout, s, alg)][mean_key] for s in sizes]
                stds = [stats[(layout, s, alg)][std_key] for s in sizes]
                ax.errorbar(
                    sizes,
                    means,
                    yerr=stds,
                    marker=markers[alg],
                    linestyle=linestyles[alg],
                    linewidth=2.0,
                    markersize=msizes[alg],
                    capsize=3.5,
                    label=ALG_LABELS[alg],
                    color=ALG_COLORS[alg],
                    zorder=zorders[alg],
                )
            if row_idx == 0:
                ax.set_title(LAYOUT_TITLES[layout], fontsize=11.5, fontweight="bold", pad=8)
            if col_idx == 0:
                ax.set_ylabel(ylabel, fontsize=10)
            if row_idx == 1:
                ax.set_xlabel("地图边长 N（规模 N×N）", fontsize=10)
            ax.set_xticks(sizes)
            ax.set_xticklabels([f"{s}×{s}" for s in sizes], fontsize=9.5)
            ax.grid(True, linestyle="--", alpha=0.4)
            ax.set_axisbelow(True)
            ax.spines["top"].set_visible(False)
            ax.spines["right"].set_visible(False)
            ax.legend(frameon=False, fontsize=9, loc="upper left")

    fig.suptitle("不同地图规模下的扩展次数与运行时间趋势", fontsize=13, fontweight="bold", y=0.98)
    fig.text(
        0.5,
        0.01,
        "注：误差棒表示同规模 5 张地图间的样本标准差；每张地图运行时间取 3 次独立测量的中位数。",
        ha="center",
        fontsize=8.5,
        color="#555555",
    )
    fig.tight_layout(rect=[0, 0.03, 1, 0.94])
    fig.savefig(out_path, bbox_inches="tight")
    plt.close(fig)


def plot_bfs_ablation(
    sizes: list[int],
    stats_1d: dict,
    stats_2d: dict,
    out_path: Path,
) -> None:
    """Compare BFS 2D vector<vector<bool>> vs BFS 1D uint8_t vs Dijkstra on the same machine."""
    fig, axes = plt.subplots(1, 2, figsize=(11.5, 4.9), sharey=False)
    x = np.arange(len(sizes))
    width = 0.25

    series = [
        ("BFS_2D", "BFS（二维 vector<bool>）", "#9ECAE1", stats_2d, "BFS"),
        ("BFS_1D", "BFS（一维 uint8_t）", "#4C78A8", stats_1d, "BFS"),
        ("Dijkstra", "Dijkstra（一维 int + 堆）", "#F58518", stats_1d, "Dijkstra"),
    ]

    for ax, layout in zip(axes, LAYOUT_ORDER):
        y_max = 0.0
        for idx, (_, label, color, src_stats, alg_key) in enumerate(series):
            means = [src_stats[(layout, s, alg_key)]["mean_map_median_ms"] for s in sizes]
            stds = [src_stats[(layout, s, alg_key)]["std_map_median_ms"] for s in sizes]
            offsets = x + (idx - 1) * width
            bars = ax.bar(
                offsets,
                means,
                width,
                yerr=stds,
                capsize=3,
                label=label,
                color=color,
                edgecolor="white",
                linewidth=0.6,
                error_kw={"ecolor": "#444444", "elinewidth": 0.9},
            )
            for bar, m, sd in zip(bars, means, stds):
                y_max = max(y_max, m + sd)
                ax.text(
                    bar.get_x() + bar.get_width() / 2,
                    m + sd,
                    _format_value(m, "ms"),
                    ha="center",
                    va="bottom",
                    fontsize=7.5,
                    color="#222222",
                )

        ax.set_title(LAYOUT_TITLES[layout], fontsize=11.5, fontweight="bold", pad=10)
        ax.set_xticks(x)
        ax.set_xticklabels([f"{s}×{s}" for s in sizes], fontsize=10)
        ax.set_xlabel("地图规模", fontsize=10)
        ax.set_ylabel("平均运行时间 (ms)", fontsize=10)
        ax.set_ylim(0, y_max * 1.18 if y_max > 0 else 1)
        ax.grid(axis="y", linestyle="--", alpha=0.4)
        ax.set_axisbelow(True)
        ax.spines["top"].set_visible(False)
        ax.spines["right"].set_visible(False)
        ax.legend(frameon=False, fontsize=8.8, loc="upper left")

    fig.suptitle("消融验证：将 BFS 辅助数组从二维 vector<bool> 改为一维连续数组", fontsize=13, fontweight="bold", y=0.98)
    fig.text(
        0.5,
        0.01,
        "注：两组实验均在同一台机器上使用相同编译器与 -O2 参数运行；每张地图取 3 次独立测量的中位数，柱高为 5 张地图均值。",
        ha="center",
        fontsize=8.5,
        color="#555555",
    )
    fig.tight_layout(rect=[0, 0.035, 1, 0.93])
    fig.savefig(out_path, bbox_inches="tight")
    plt.close(fig)


def main() -> None:
    configure_fonts()
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    rows = load_rows(INPUT_CSV)
    sizes, stats = aggregate_data(rows)
    write_summary_csv(sizes, stats, SUMMARY_CSV)

    plot_metric_bars(
        sizes,
        stats,
        mean_key="mean_expanded",
        std_key="std_expanded",
        ylabel="平均实际扩展次数",
        title="BFS / Dijkstra / A* 实际扩展次数对比",
        out_path=OUTPUT_DIR / "expanded_nodes_comparison.png",
        value_fmt="int",
        note="注：每组统计 5 张固定种子地图的均值 ± 样本标准差（目标节点出队与过期条目不计入扩展次数）。",
    )

    plot_metric_bars(
        sizes,
        stats,
        mean_key="mean_map_median_ms",
        std_key="std_map_median_ms",
        ylabel="平均运行时间 (ms)",
        title="BFS / Dijkstra / A* 运行时间对比",
        out_path=OUTPUT_DIR / "elapsed_time_comparison.png",
        value_fmt="ms",
        note="注：每张地图取 3 次独立测量的中位数以降低冷启动波动，柱高与误差棒为 5 张地图的均值 ± 样本标准差。",
    )

    plot_metric_bars(
        sizes,
        stats,
        mean_key="mean_peak_frontier",
        std_key="std_peak_frontier",
        ylabel="平均队列峰值条目数",
        title="BFS / Dijkstra / A* 待扩展队列峰值条目数对比",
        out_path=OUTPUT_DIR / "peak_frontier_comparison.png",
        value_fmt="int",
        note="注：队列峰值按同时存在的最大条目数统计（重复入队的多个条目分别计数），误差棒为 5 张地图样本标准差。",
    )

    plot_astar_relative_efficiency(
        sizes,
        stats,
        out_path=OUTPUT_DIR / "astar_relative_efficiency.png",
    )

    plot_scaling_curves(
        sizes,
        stats,
        out_path=OUTPUT_DIR / "scaling_overview.png",
    )

    generated = [
        "expanded_nodes_comparison.png",
        "elapsed_time_comparison.png",
        "peak_frontier_comparison.png",
        "astar_relative_efficiency.png",
        "scaling_overview.png",
    ]

    if BASELINE_2D_CSV.exists():
        rows_2d = load_rows(BASELINE_2D_CSV)
        _, stats_2d = aggregate_data(rows_2d)
        plot_bfs_ablation(
            sizes,
            stats,
            stats_2d,
            out_path=OUTPUT_DIR / "bfs_2d_vs_1d_ablation.png",
        )
        generated.append("bfs_2d_vs_1d_ablation.png")

    print(f"Loaded {len(rows)} rows from {INPUT_CSV}")
    print(f"Saved summary CSV: {SUMMARY_CSV}")
    for name in generated:
        print(f"Saved plot: {OUTPUT_DIR / name}")


if __name__ == "__main__":
    main()
