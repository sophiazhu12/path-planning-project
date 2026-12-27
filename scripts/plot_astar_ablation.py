#!/usr/bin/env python3
"""Read results/astar_tiebreak_ablation.csv and plot tie-breaking comparison."""

import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


ROOT = Path(__file__).resolve().parent.parent
CSV_PATH = ROOT / "results" / "astar_tiebreak_ablation.csv"
OUT_PNG = ROOT / "results" / "astar_tiebreak_ablation.png"

ALGS = ["BFS_1D", "AStar_NoTB", "AStar_PreferLargeG", "AStar_PreferSmallG"]
LABELS = {
    "BFS_1D": "BFS (1D)",
    "AStar_NoTB": "A* (无 tie-break)",
    "AStar_PreferLargeG": "A* (同 f 选大 g)",
    "AStar_PreferSmallG": "A* (同 f 选小 g)",
}
COLORS = {
    "BFS_1D": "#4C78A8",
    "AStar_NoTB": "#F58518",
    "AStar_PreferLargeG": "#54A24B",
    "AStar_PreferSmallG": "#E45756",
}


def setup_fonts():
    from matplotlib import font_manager
    avail = {f.name for f in font_manager.fontManager.ttflist}
    for font in ["Microsoft YaHei", "SimHei", "Noto Sans CJK SC", "PingFang SC", "DejaVu Sans"]:
        if font in avail:
            plt.rcParams["font.sans-serif"] = [font, "DejaVu Sans"]
            break
    plt.rcParams["axes.unicode_minus"] = False
    plt.rcParams["figure.dpi"] = 150
    plt.rcParams["savefig.dpi"] = 220


def main():
    setup_fonts()
    with CSV_PATH.open("r", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    bad = [r for r in rows if r["found"] != "1" or r["valid"] != "1"]
    print(f"Total rows: {len(rows)}, bad(found/valid): {len(bad)}")

    by_map = defaultdict(set)
    for r in rows:
        by_map[r["map"]].add(int(r["path_cost"]))
    print(f"Path cost mismatches: {sum(len(v) != 1 for v in by_map.values())}")

    grouped = defaultdict(lambda: defaultdict(list))
    for r in rows:
        grouped[(r["layout"], int(r["rows"]), r["algorithm"])][r["map"]].append(r)

    stats = {}
    sizes = [20, 50, 100]
    for layout in ["random", "maze"]:
        for sz in sizes:
            for alg in ALGS:
                md = grouped[(layout, sz, alg)]
                exps = [int(rs[0]["expanded_nodes"]) for rs in md.values()]
                peaks = [int(rs[0]["peak_frontier_size"]) for rs in md.values()]
                meds = [statistics.median(float(r["elapsed_ms"]) for r in rs) for rs in md.values()]
                stats[(layout, sz, alg)] = {
                    "exp": statistics.mean(exps),
                    "exp_sd": statistics.stdev(exps) if len(exps) > 1 else 0.0,
                    "peak": statistics.mean(peaks),
                    "peak_sd": statistics.stdev(peaks) if len(peaks) > 1 else 0.0,
                    "ms": statistics.mean(meds),
                    "ms_sd": statistics.stdev(meds) if len(meds) > 1 else 0.0,
                }

    fig, axes = plt.subplots(2, 3, figsize=(13.2, 7.6))
    x = np.arange(len(sizes))
    width = 0.20

    col_specs = [
        ("exp", "exp_sd", "平均实际扩展次数", "int"),
        ("peak", "peak_sd", "平均队列峰值条目数", "int"),
        ("ms", "ms_sd", "平均运行时间 (ms)", "ms"),
    ]
    layout_titles = {
        "random": "随机障碍地图（obstacle = 18%）",
        "maze": "迷宫地图（狭窄通道）",
    }

    for row_idx, layout in enumerate(["random", "maze"]):
        for col_idx, (mk, sk, ylabel, fmt) in enumerate(col_specs):
            ax = axes[row_idx, col_idx]
            y_max = 0.0
            for idx, alg in enumerate(ALGS):
                means = [stats[(layout, s, alg)][mk] for s in sizes]
                stds = [stats[(layout, s, alg)][sk] for s in sizes]
                offsets = x + (idx - 1.5) * width
                bars = ax.bar(
                    offsets, means, width, yerr=stds, capsize=2.5,
                    label=LABELS[alg], color=COLORS[alg],
                    edgecolor="white", linewidth=0.5,
                    error_kw={"ecolor": "#444444", "elinewidth": 0.8},
                )
                for bar, m, sd in zip(bars, means, stds):
                    y_max = max(y_max, m + sd)
                    txt = f"{m:.0f}" if (fmt == "int" and m >= 100) else (f"{m:.1f}" if fmt == "int" else (f"{m:.2f}" if m >= 0.1 else f"{m:.3f}"))
                    ax.text(
                        bar.get_x() + bar.get_width() / 2, m + sd, txt,
                        ha="center", va="bottom", fontsize=6.5, color="#222222",
                    )
            ax.set_title(f"{layout_titles[layout]} · {ylabel}", fontsize=10.5, fontweight="bold", pad=8)
            ax.set_xticks(x)
            ax.set_xticklabels([f"{s}×{s}" for s in sizes], fontsize=9)
            ax.set_ylabel(ylabel, fontsize=9)
            ax.set_ylim(0, y_max * 1.22 if y_max > 0 else 1)
            ax.grid(axis="y", linestyle="--", alpha=0.35)
            ax.set_axisbelow(True)
            ax.spines["top"].set_visible(False)
            ax.spines["right"].set_visible(False)

    handles, labels = axes[0, 0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="upper center", ncol=4, frameon=False, fontsize=10, bbox_to_anchor=(0.5, 0.94))
    fig.suptitle("消融实验：A* 同 f 值并列规则（Tie-breaking）对搜索效率的影响", fontsize=13.5, fontweight="bold", y=0.985)
    fig.text(
        0.5, 0.012,
        "注：同机 g++ 8.1.0 -O2 测量；每组 5 张固定种子地图 × 3 次独立重复（时间取每图中位数后求均值），误差棒为地图间样本标准差。",
        ha="center", fontsize=8.5, color="#555555",
    )
    fig.tight_layout(rect=[0, 0.03, 1, 0.905])
    fig.savefig(OUT_PNG, bbox_inches="tight")
    plt.close(fig)
    print(f"Saved plot: {OUT_PNG}")


if __name__ == "__main__":
    main()
