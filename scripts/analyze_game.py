import argparse
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd


def setup_fonts():
    matplotlib.rcParams['font.sans-serif'] = [
        'SimHei',
        'Microsoft YaHei',
        'Noto Sans CJK SC',
        'Arial Unicode MS'
    ]
    matplotlib.rcParams['axes.unicode_minus'] = False


def plot_level5_equilibria(nash_df, outdir):
    x = nash_df['p1_payoff'].to_numpy()
    y = nash_df['p2_payoff'].to_numpy()
    is_nash = (nash_df['is_nash'] == 1).to_numpy()

    def padded_range(vals, pad=150):
        if vals.size == 0:
            return (-1, 1)
        vmin = float(np.min(vals))
        vmax = float(np.max(vals))
        if vmin == vmax:
            vmin -= 1
            vmax += 1
        return (vmin - pad, vmax + pad)

    x_pos = x[x > 0]
    y_pos = y[y > 0]
    x_neg = x[x < 0]
    y_neg = y[y < 0]

    x_pos_range = padded_range(x_pos, pad=120)
    y_pos_range = padded_range(y_pos, pad=120)
    x_neg_range = padded_range(x_neg, pad=300)
    y_neg_range = padded_range(y_neg, pad=300)

    mask_pos = (x > 0) & (y > 0)
    mask_neg = (x < 0) & (y < 0)
    mask_xneg_ypos = (x < 0) & (y > 0)
    mask_xpos_yneg = (x > 0) & (y < 0)

    fig = plt.figure(figsize=(8.2, 7.0), constrained_layout=True)
    gs = fig.add_gridspec(2, 2, width_ratios=[1, 3], height_ratios=[1, 3], wspace=0.05, hspace=0.05)
    ax_tl = fig.add_subplot(gs[0, 0])  # x-, y+
    ax_tr = fig.add_subplot(gs[0, 1])  # x+, y+
    ax_bl = fig.add_subplot(gs[1, 0])  # x-, y-
    ax_br = fig.add_subplot(gs[1, 1])  # x+, y-

    def scatter(ax, mask, label=None, color='gray', size=10, alpha=0.2):
        ax.scatter(x[mask], y[mask], s=size, alpha=alpha, color=color, label=label)

    for ax, mask in [
        (ax_tr, mask_pos),
        (ax_bl, mask_neg),
        (ax_tl, mask_xneg_ypos),
        (ax_br, mask_xpos_yneg),
    ]:
        scatter(ax, mask & ~is_nash, label='非均衡' if ax is ax_tr else None, color='gray', size=10, alpha=0.25)
        scatter(ax, mask & is_nash, label='纳什均衡' if ax is ax_tr else None, color='crimson', size=45, alpha=0.9)

    ax_tr.set_xlim(x_pos_range)
    ax_tr.set_ylim(y_pos_range)
    ax_tl.set_xlim(x_neg_range)
    ax_tl.set_ylim(y_pos_range)
    ax_bl.set_xlim(x_neg_range)
    ax_bl.set_ylim(y_neg_range)
    ax_br.set_xlim(x_pos_range)
    ax_br.set_ylim(y_neg_range)

    ax_tr.set_title('第五关策略收益散点（断轴展示）', fontsize=12)
    ax_bl.set_xlabel('玩家1收益（元）', fontsize=11)
    ax_br.set_xlabel('玩家1收益（元）', fontsize=11)
    ax_tl.set_ylabel('玩家2收益（元）', fontsize=11)
    ax_bl.set_ylabel('玩家2收益（元）', fontsize=11)

    for ax in [ax_tl, ax_tr]:
        ax.tick_params(labelbottom=False)
    for ax in [ax_tr, ax_br]:
        ax.tick_params(labelleft=False)

    for ax in [ax_tl, ax_tr, ax_bl, ax_br]:
        ax.grid(alpha=0.2)

    if is_nash.any():
        ne = nash_df.loc[is_nash].copy()
        ne['sum'] = ne['p1_payoff'] + ne['p2_payoff']
        best = ne.loc[ne['sum'].idxmax()]
        bx = float(best['p1_payoff'])
        by = float(best['p2_payoff'])
        if bx > 0 and by > 0:
            ax_anno = ax_tr
        elif bx < 0 and by < 0:
            ax_anno = ax_bl
        elif bx < 0 and by > 0:
            ax_anno = ax_tl
        else:
            ax_anno = ax_br
        ax_anno.annotate('最优均衡',
                         xy=(bx, by),
                         xytext=(6, 6),
                         textcoords='offset points',
                         fontsize=9,
                         color='crimson')

    # break marks
    d = 0.015
    kwargs = dict(transform=ax_tr.transAxes, color='k', clip_on=False, linewidth=0.8)
    ax_tr.plot((-d, +d), (-d, +d), **kwargs)
    ax_tr.plot((-d, +d), (1 - d, 1 + d), **kwargs)
    kwargs = dict(transform=ax_br.transAxes, color='k', clip_on=False, linewidth=0.8)
    ax_br.plot((-d, +d), (-d, +d), **kwargs)
    ax_br.plot((-d, +d), (1 - d, 1 + d), **kwargs)
    kwargs = dict(transform=ax_tl.transAxes, color='k', clip_on=False, linewidth=0.8)
    ax_tl.plot((1 - d, 1 + d), (-d, +d), **kwargs)
    ax_tl.plot((1 - d, 1 + d), (1 - d, 1 + d), **kwargs)
    kwargs = dict(transform=ax_bl.transAxes, color='k', clip_on=False, linewidth=0.8)
    ax_bl.plot((1 - d, 1 + d), (-d, +d), **kwargs)
    ax_bl.plot((1 - d, 1 + d), (1 - d, 1 + d), **kwargs)

    ax_tr.legend(fontsize=9, loc='lower right')
    fig.savefig(Path(outdir) / 'level5_equilibria.png', dpi=200, bbox_inches='tight')


def plot_level6_sensitivity(df, outdir):
    fig, axes = plt.subplots(1, 3, figsize=(13.5, 4.2))

    alpha_stats = df.groupby('alpha')[['survival_rate', 'avg_assets']].mean().reset_index()
    beta_stats = df.groupby('beta')[['survival_rate', 'avg_assets']].mean().reset_index()
    gamma_stats = df.groupby('gamma')[['avg_congestion', 'success_rate']].mean().reset_index()

    ax = axes[0]
    ax.plot(alpha_stats['alpha'], alpha_stats['survival_rate'] * 100, marker='o', color='steelblue')
    ax.set_xlabel('拥挤规避 α')
    ax.set_ylabel('平均生存率（%）')
    ax.set_title('α 对生存率的影响')
    ax.grid(alpha=0.3)

    ax = axes[1]
    ax.plot(beta_stats['beta'], beta_stats['avg_assets'], marker='o', color='coral')
    ax.set_xlabel('挖矿阈值 β')
    ax.set_ylabel('平均收益（元）')
    ax.set_title('β 对收益的影响')
    ax.grid(alpha=0.3)

    ax = axes[2]
    ax.plot(gamma_stats['gamma'], gamma_stats['avg_congestion'], marker='o', color='seagreen', label='拥挤度')
    ax.set_xlabel('错峰购买 γ')
    ax.set_ylabel('平均拥挤度')
    ax.set_title('γ 对拥挤度的影响')
    ax.grid(alpha=0.3)

    fig.tight_layout()
    fig.savefig(Path(outdir) / 'level6_sensitivity.png', dpi=200, bbox_inches='tight')


def plot_level6_tradeoff(df, outdir):
    fig, ax = plt.subplots(figsize=(6.6, 5.2))

    sc = ax.scatter(df['avg_congestion'],
                    df['survival_rate'] * 100,
                    c=df['alpha'], cmap='viridis', alpha=0.7, s=35)
    ax.set_xlabel('平均拥挤度')
    ax.set_ylabel('生存率（%）')
    ax.set_title('拥挤度-生存率权衡（颜色为α）')
    ax.grid(alpha=0.3)
    cbar = fig.colorbar(sc, ax=ax)
    cbar.set_label('α')

    fig.tight_layout()
    fig.savefig(Path(outdir) / 'level6_tradeoff.png', dpi=200, bbox_inches='tight')


def generate_summary(level5_eq, level6_df, table_outdir):
    level5_eq = level5_eq.copy()
    level5_eq['sum'] = level5_eq['p1_payoff'] + level5_eq['p2_payoff']
    best_eq = level5_eq.loc[level5_eq['sum'].idxmax()]

    score = level6_df['survival_rate'] * 10000 + level6_df['avg_assets'] * 0.1
    best_l6 = level6_df.loc[score.idxmax()]

    summary = pd.DataFrame([
        {
            'level': '5 (2-player)',
            'equilibrium': f"{best_eq['s1']} vs {best_eq['s2']}",
            'p1_payoff': f"{best_eq['p1_payoff']:.1f}",
            'p2_payoff': f"{best_eq['p2_payoff']:.1f}",
            'notes': '最佳均衡（总收益最高）'
        },
        {
            'level': '6 (3-player)',
            'equilibrium': f"α={best_l6['alpha']:.2f}, β={best_l6['beta']:.2f}, γ={best_l6['gamma']:.2f}",
            'p1_payoff': f"{best_l6['avg_assets']:.1f}",
            'p2_payoff': f"生存率 {best_l6['survival_rate']*100:.1f}%",
            'notes': f"成功率 {best_l6['success_rate']*100:.1f}%"
        }
    ])

    summary.to_csv(Path(table_outdir) / 'summary_table.csv', index=False, encoding='utf-8')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--level5', default='results/runs/level5_nash_results.csv')
    parser.add_argument('--level5-eq', default='results/runs/level5_equilibrium.csv')
    parser.add_argument('--level6', default='results/runs/level6_mc_results.csv')
    parser.add_argument('--outdir', default='results/figures')
    parser.add_argument('--table-outdir', default='results/tables')
    args = parser.parse_args()

    setup_fonts()
    outdir = Path(args.outdir)
    outdir.mkdir(parents=True, exist_ok=True)

    level5 = pd.read_csv(args.level5)
    level5_eq = pd.read_csv(args.level5_eq)
    level6 = pd.read_csv(args.level6)

    plot_level5_equilibria(level5, outdir)
    plot_level6_sensitivity(level6, outdir)
    plot_level6_tradeoff(level6, outdir)
    table_outdir = Path(args.table_outdir)
    table_outdir.mkdir(parents=True, exist_ok=True)
    generate_summary(level5_eq, level6, table_outdir)

    print(f"Figures saved to {outdir}")
    print(f"Summary table saved to {table_outdir}")


if __name__ == '__main__':
    main()
