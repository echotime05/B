# 2020 数学建模国赛 B 题：穿越沙漠（高性能 C 求解器 + 论文）

本项目针对 2020 年全国大学生数学建模竞赛 B 题“穿越沙漠”建立了一套完整的数学建模与仿真求解方案。项目包含三个子问题的 C 语言求解器、结果分析脚本以及一份完整的 LaTeX 论文工程。

## 🏆 核心特色

- **多阶段决策建模**：将资源受限的路径规划问题转化为马尔可夫决策过程 (MDP)。
- **高效 DP 算法**：采用按天滚动的动态规划 (DP)，并引入 **WF-indexing (水-食物索引) 状态压缩**技术，将 GB 级内存占用压缩至 4GB 以内。
- **鲁棒在线策略**：针对未知天气，构建基于**安全库存 (Safety Stock)** 与**沙暴预算 (Gamma)** 的在线鲁棒优化模型。
- **博弈论分析**：针对多人竞争场景，实现**纳什均衡 (Nash Equilibrium)** 的枚举求解与参数化策略的网格搜索演化。

## 📂 目录结构

```
E:\B
├── build/              # 编译产物（可执行文件）
├── data/               # 配置与地图数据
│   └── config.json     # 结构化全量参数配置
├── docs/               # 建模指南、任务计划与题目原文
├── paper/              # LaTeX 论文工程（含章节正文、图表与成品 PDF）
├── results/            # 仿真运行结果（CSV/TXT）
├── scripts/            # 数据提取与绘图分析脚本 (Python)
└── src/                # C 求解器源码
    ├── common/         # 地图、天气、策略基础库
    ├── game/           # 多人博弈仿真核心
    └── levels/         # 1-6 关具体求解器入口
```

## 🛠️ 环境要求

- **C 编译器**：推荐使用 GCC (MinGW-w64) 并开启 `-O2` 优化。
- **LaTeX 环境**：XeLaTeX (推荐安装 TeX Live)。
- **Python 环境**：Python 3.x (用于绘图与数据分析)。

## 🚀 快速开始

### 1. 编译与运行 C 求解器

在 `src/c_solver` 目录下（或项目根目录）执行：

```bash
# 编译第一关（确定性 DP）
gcc -O2 levels/level_1.c -o ../../build/c_solver/level_1.exe
../../build/c_solver/level_1.exe

# 编译第五关（多人静态博弈）
gcc -O2 levels/level_5_game.c game/game_sim.c common/graph.c -o ../../build/c_solver/level_5_game.exe
../../build/c_solver/level_5_game.exe
```

### 2. 编译 LaTeX 论文

进入 `paper/` 目录：

```bash
xelatex main.tex
xelatex main.tex  # 执行两次以更新交叉引用
```

## 📊 研究成果

| 关卡 | 场景说明 | 核心指标 | 关键结果 |
| :--- | :--- | :--- | :--- |
| **Level 1** | 已知天气，简单地图 | 最优资产 | 10470 元 |
| **Level 2** | 已知天气，大规模地图 | 最优资产 | 12730 元 |
| **Level 3** | 未知天气，鲁棒决策 | 生存率 | 100% |
| **Level 4** | 复杂约束，在线补给 | 生存率 | 91.5% |
| **Level 5** | 多人竞争，完全信息 | 纳什均衡 | (9530.0, 9522.5) 元 |
| **Level 6** | 动态竞争，不完全信息 | 平均生存率 | 99.2% |

## ⚖️ 许可

本项目采用 MIT 许可证。
