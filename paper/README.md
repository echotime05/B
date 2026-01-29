# paper/ - 论文项目目录

> 《穿越沙漠》数学建模论文 LaTeX 项目

## 目录结构

```
paper/
├── main.tex              # 主入口文件（编译起点）
├── preamble.tex          # 导言区配置（宏包、命令定义）
├── README.md             # 本说明文件
│
├── content/              # 章节内容（按需修改）
│   ├── abstract.tex      # 摘要
│   ├── chapter1_problem.tex     # 第1章：问题重述
│   ├── chapter2_assumptions.tex # 第2章：模型假设与符号说明
│   ├── chapter3_problem1.tex    # 第3章：问题一（DP求解）
│   ├── chapter4_problem2.tex    # 第4章：问题二（鲁棒策略）
│   ├── chapter5_problem3.tex    # 第5章：问题三（预留框架）
│   ├── chapter6_evaluation.tex  # 第6章：模型评价
│   │
│   ├── appendix_algorithm.tex   # 附录A：核心算法代码
│   ├── appendix_graph.tex       # 附录B：地图邻接表
│   └── appendix_repo.tex        # 附录C：代码仓库说明
│
├── figures/              # 图片目录
│   ├── level3_graph.png          # 第三关路网图
│   ├── level4_graph.png          # 第四关路网图
│   ├── sensitivity_gamma.png     # Γ敏感性分析图
│   └── assets_distribution.png   # 资产分布直方图
│
└── tables/               # 表格数据目录（可选）
    ├── level_config.csv          # 关卡配置表
    └── mc_results.csv            # 蒙特卡洛结果
```

## 编译方法

### 标准编译（推荐）

```bash
cd paper
xelatex main.tex          # 第一次编译
xelatex main.tex          # 第二次编译（更新引用）
```

### 带shell-escape（支持 minted 等语法高亮）

```bash
xelatex -shell-escape main.tex
```

### 查看结果

```bash
evince main.pdf &        # Linux
start main.pdf           # Windows
```

## 各文件说明

### main.tex
论文入口文件，负责：
- 导入 `\documentclass`
- 包含 `preamble.tex` 配置
- 组装各章节 `\input{content/...}`
- 定义论文元信息（标题、作者等）

**修改时机**：仅需修改论文元信息部分

### preamble.tex
LaTeX 导言区，包含：
- 宏包导入（graphicx, algorithm, booktabs 等）
- 自定义命令（\argmax, \red 等）
- 定理环境定义
- 图表路径配置

**修改时机**：需要添加新宏包或自定义命令时

### content/*.tex
各章节正文内容文件。每个文件独立完整，可单独编译测试。

| 文件 | 章节 | 状态 | 说明 |
|-----|------|------|------|
| abstract.tex | 摘要 | 待填充 | 300字以内，概述方法与结果 |
| chapter1_problem.tex | 问题重述 | 待填充 | 背景、描述、研究意义 |
| chapter2_assumptions.tex | 模型假设 | 待填充 | 基本假设、符号定义 |
| chapter3_problem1.tex | 问题一 | 待填充 | 确定性DP建模与求解 |
| chapter4_problem2.tex | 问题二 | 待填充 | 鲁棒在线策略与验证 |
| chapter5_problem3.tex | 问题三 | 预留 | 待后续研究补充 |
| chapter6_evaluation.tex | 模型评价 | 待填充 | 优点、不足、展望 |

### figures/
存放论文中引用的图片文件。支持格式：`.png`, `.jpg`, `.pdf`, `.eps`

### tables/（可选）
存放表格数据文件（`.csv`, `.dat`），可由 Python 脚本生成后导入。

## 快速开始

1. **修改论文信息**：编辑 `main.tex` 中的 `\title{}`, `\membera{}` 等
2. **填充摘要**：编辑 `content/abstract.tex`
3. **逐章填充**：按 `chapter1` → `chapter6` 顺序
4. **添加图表**：放入 `figures/` 目录，在正文中引用
5. **编译检查**：运行 `xelatex main.tex` 验证

## 参考资源

- 官方模板：`../mcm-cumcm-thesis/cumcmthesis.cls`
- 模板设计文档：`../docs/plans/2026-01-29-论文模板设计.md`
- 撰写计划：`../docs/plans/2026-01-29-论文撰写计划.md`
- 研究报告：`../docs/reports/2020B_穿越沙漠_数学建模论文.md`

## 注意事项

1. **字体问题**：确保系统已安装中文字体（SimSun, SimHei 等）
2. **编译顺序**：修改交叉引用后需要编译两次
3. **图片路径**：建议使用相对路径，相对于 `main.tex` 所在目录
4. **表格溢出**：使用 `\begin{table}[!htbp]` 控制浮动体位置

## 常见问题

| 问题 | 解决方案 |
|-----|---------|
| 编译错误 "File not found" | 检查文件路径是否正确 |
| 中文字体不显示 | 安装 `fonts-wqy-microhei`，或使用系统自带字体 |
| 公式编号错误 | 编译两次，或检查 `\label` 位置 |
| 图表位置不当 | 使用 `[!htbp]` 参数调整 |

\endinput
