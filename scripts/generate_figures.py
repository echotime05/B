import argparse
import csv
import os
from pathlib import Path
import math

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np


def setup_fonts():
    matplotlib.rcParams['font.sans-serif'] = ['SimHei', 'Microsoft YaHei', 'Noto Sans CJK SC', 'Arial Unicode MS']
    matplotlib.rcParams['axes.unicode_minus'] = False


def load_csv(path):
    assets = []
    success = []
    with open(path, 'r', encoding='utf-8') as f:
        reader = csv.DictReader(f)
        for row in reader:
            success.append(int(row['success']))
            assets.append(int(row['assets']))
    return np.array(success), np.array(assets)


def fig_consumption(outdir):
    weather = ['晴朗', '高温', '沙暴']
    water = [3, 9, 10]
    food = [4, 9, 10]

    x = np.arange(len(weather))
    width = 0.35

    fig, ax = plt.subplots(figsize=(7, 4.5))
    bars1 = ax.bar(x - width/2, water, width, label='水', color='steelblue')
    bars2 = ax.bar(x + width/2, food, width, label='食物', color='coral')

    ax.set_xlabel('天气类型', fontsize=11)
    ax.set_ylabel('日消耗（箱/天）', fontsize=11)
    ax.set_title('不同天气下的资源消耗', fontsize=13)
    ax.set_xticks(x)
    ax.set_xticklabels(weather)
    ax.legend(fontsize=10)
    ax.grid(axis='y', alpha=0.3)

    for bar in list(bars1) + list(bars2):
        h = bar.get_height()
        ax.annotate(f'{h}', xy=(bar.get_x() + bar.get_width()/2, h),
                    xytext=(0, 3), textcoords='offset points',
                    ha='center', va='bottom', fontsize=9)

    fig.tight_layout()
    fig.savefig(Path(outdir) / 'consumption_comparison.png', dpi=200, bbox_inches='tight')


def fig_mc_results(outdir, level3_csv, level4_csv):
    s3, a3 = load_csv(level3_csv)
    s4, a4 = load_csv(level4_csv)

    surv3 = 100.0 * s3.mean() if len(s3) else 0.0
    surv4 = 100.0 * s4.mean() if len(s4) else 0.0

    fig = plt.figure(figsize=(11, 4.8))
    gs = fig.add_gridspec(1, 2, width_ratios=[1, 1.2])

    # left: survival bar
    ax0 = fig.add_subplot(gs[0, 0])
    x = np.arange(2)
    bars = ax0.bar(x, [surv3, surv4], color=['steelblue', 'coral'])
    ax0.set_xticks(x)
    ax0.set_xticklabels(['关3', '关4'])
    ax0.set_ylim(0, 110)
    ax0.set_ylabel('生存率 (%)', fontsize=11)
    ax0.set_title('蒙特卡洛模拟（1000次）', fontsize=12)
    ax0.grid(axis='y', alpha=0.3)
    for bar in bars:
        h = bar.get_height()
        ax0.annotate(f'{h:.1f}%', xy=(bar.get_x() + bar.get_width()/2, h),
                     xytext=(0, 3), textcoords='offset points',
                     ha='center', va='bottom', fontsize=9)

    # right: broken-axis boxplot to avoid compression
    gs_right = gs[0, 1].subgridspec(2, 1, height_ratios=[1, 1], hspace=0.05)
    ax_top = fig.add_subplot(gs_right[0])
    ax_bot = fig.add_subplot(gs_right[1], sharex=ax_top)

    data = [a3, a4]
    labels = ['关3', '关4']
    bp_top = ax_top.boxplot(data, tick_labels=labels, patch_artist=True,
                             medianprops=dict(color='black'))
    bp_bot = ax_bot.boxplot(data, tick_labels=labels, patch_artist=True,
                             medianprops=dict(color='black'))

    for bp in (bp_top, bp_bot):
        for patch, color in zip(bp['boxes'], ['steelblue', 'coral']):
            patch.set_facecolor(color)
            patch.set_alpha(0.6)

    # set y-limits
    top_min = max(0, float(np.percentile(a3, 5)) - 50)
    top_max = float(np.percentile(a3, 95)) + 50
    bot_min = 0
    bot_max = max(100.0, float(np.percentile(a4, 95)) + 100)

    ax_top.set_ylim(top_min, top_max)
    ax_bot.set_ylim(bot_min, bot_max)

    # hide spines between
    ax_top.spines['bottom'].set_visible(False)
    ax_bot.spines['top'].set_visible(False)
    ax_top.tick_params(labelbottom=False)

    # diagonal break marks
    d = 0.015
    kwargs = dict(transform=ax_top.transAxes, color='k', clip_on=False)
    ax_top.plot((-d, +d), (-d, +d), **kwargs)
    ax_top.plot((1 - d, 1 + d), (-d, +d), **kwargs)
    kwargs.update(transform=ax_bot.transAxes)
    ax_bot.plot((-d, +d), (1 - d, 1 + d), **kwargs)
    ax_bot.plot((1 - d, 1 + d), (1 - d, 1 + d), **kwargs)

    ax_bot.set_ylabel('最终资产（元）', fontsize=11)
    ax_top.set_title('资产分布（断轴显示）', fontsize=12)
    ax_top.grid(axis='y', alpha=0.3)
    ax_bot.grid(axis='y', alpha=0.3)

    fig.suptitle('Monte Carlo 结果对比', fontsize=13)
    fig.tight_layout(rect=[0, 0, 1, 0.95])
    fig.savefig(Path(outdir) / 'mc_results_comparison.png', dpi=200, bbox_inches='tight')



def bfs_path(start, goal, nrows=5, ncols=5):
    def neighbors(node):
        r = (node - 1) // ncols
        c = (node - 1) % ncols
        for dr, dc in [(0, 1), (1, 0), (0, -1), (-1, 0)]:  # right, down, left, up
            nr, nc = r + dr, c + dc
            if 0 <= nr < nrows and 0 <= nc < ncols:
                yield nr * ncols + nc + 1

    from collections import deque
    prev = {start: None}
    q = deque([start])
    while q:
        u = q.popleft()
        if u == goal:
            break
        for v in neighbors(u):
            if v not in prev:
                prev[v] = u
                q.append(v)

    if goal not in prev:
        return []
    path = []
    cur = goal
    while cur is not None:
        path.append(cur)
        cur = prev[cur]
    return list(reversed(path))


def fig_level4_path(outdir):
    nrows, ncols = 5, 5
    nodes = list(range(1, 26))
    pos = {n: ((n - 1) % ncols, -(n - 1) // ncols) for n in nodes}

    # edges grid
    edges = []
    for n in nodes:
        r = (n - 1) // ncols
        c = (n - 1) % ncols
        if c + 1 < ncols:
            edges.append((n, n + 1))
        if r + 1 < nrows:
            edges.append((n, n + ncols))

    start, village, mine, end = 1, 14, 18, 25
    p1 = bfs_path(start, village)
    p2 = bfs_path(village, mine)
    p3 = bfs_path(mine, end)

    fig, ax = plt.subplots(figsize=(7.5, 6.5))

    # draw edges
    for u, v in edges:
        x1, y1 = pos[u]
        x2, y2 = pos[v]
        ax.plot([x1, x2], [y1, y2], color='lightgray', linewidth=1)

    # draw nodes
    for n in nodes:
        x, y = pos[n]
        if n == start:
            color = 'lightgreen'
        elif n == village:
            color = 'lightblue'
        elif n == mine:
            color = 'gold'
        elif n == end:
            color = 'lightcoral'
        else:
            color = 'white'
        ax.scatter(x, y, s=350, color=color, edgecolor='gray', zorder=3)
        ax.text(x, y, str(n), ha='center', va='center', fontsize=9)

    def draw_path(path, color, style='-'):
        for u, v in zip(path, path[1:]):
            x1, y1 = pos[u]
            x2, y2 = pos[v]
            ax.plot([x1, x2], [y1, y2], color=color, linewidth=2.5, linestyle=style, zorder=4)

    draw_path(p1, 'blue')
    draw_path(p2, 'green')
    draw_path(p3, 'red', '--')

    ax.set_title('关4 三阶段策略路径（示意）', fontsize=13)
    ax.set_axis_off()

    # legend
    ax.plot([], [], color='blue', label='阶段1：起点→村庄')
    ax.plot([], [], color='green', label='阶段2：村庄→矿山')
    ax.plot([], [], color='red', linestyle='--', label='阶段3：矿山→终点')
    ax.legend(loc='lower left', fontsize=9)

    fig.tight_layout()
    fig.savefig(Path(outdir) / 'level4_path.png', dpi=200, bbox_inches='tight')


def fig_gamma_sweep(outdir, gamma_files):
    gammas = []
    survs = []
    means = []
    for g, path in gamma_files:
        s, a = load_csv(path)
        gammas.append(g)
        survs.append(100.0 * s.mean())
        means.append(float(a.mean()))

    fig, ax = plt.subplots(figsize=(7.5, 5.2))

    # jitter on x to avoid overlap for close survival rates
    g_mean = float(np.mean(gammas))
    jitter = [(g - g_mean) * 0.4 for g in gammas]
    xj = [x + j for x, j in zip(survs, jitter)]

    sc = ax.scatter(xj, means, c=gammas, cmap='viridis', s=130, edgecolors='black')

    # line on original (non-jittered) values for trend
    order = np.argsort(survs)
    ax.plot(np.array(survs)[order], np.array(means)[order], '--', color='gray', alpha=0.7)

    for x, y, g, j in zip(survs, means, gammas, jitter):
        ax.annotate(f'Γ={g}', xy=(x + j, y), xytext=(x + j + 0.6, y + 35), fontsize=9)

    ax.set_xlabel('生存率 (%)', fontsize=11)
    ax.set_ylabel('平均资产（元）', fontsize=11)
    ax.set_title('关4 生存率-资产权衡', fontsize=12)
    ax.set_xlim(min(xj) - 2, max(xj) + 2)
    ax.grid(alpha=0.3)

    cbar = plt.colorbar(sc, ax=ax)
    cbar.set_label('Γ', fontsize=10)

    fig.tight_layout()
    fig.savefig(Path(outdir) / 'pareto_frontier.png', dpi=200, bbox_inches='tight')




def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--outdir', required=True)
    parser.add_argument('--level3', required=True)
    parser.add_argument('--level4', required=True)
    parser.add_argument('--gamma-dir', required=True)
    args = parser.parse_args()

    setup_fonts()
    os.makedirs(args.outdir, exist_ok=True)

    fig_consumption(args.outdir)
    fig_mc_results(args.outdir, args.level3, args.level4)
    fig_level4_path(args.outdir)

    # gamma sweep if files exist
    gamma_files = []
    for g in range(3, 9):
        p = Path(args.gamma_dir) / f'level4_constrained_g{g}.csv'
        if p.exists():
            gamma_files.append((g, str(p)))
    if gamma_files:
        fig_gamma_sweep(args.outdir, gamma_files)


if __name__ == '__main__':
    main()
