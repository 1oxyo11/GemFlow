# 设计文稿与项目架构 v5.0（基线 main@aefc44b）

本目录存放 GemFlow《宝石消消乐·设计文稿与项目架构》v5.0 定稿，以 `main@aefc44b`（2026-12-22）的源码与 `config/scoring.json` 为基线，与仓库现有 `docs/` 的实现说明互相校对。

## 文件

- `宝石消消乐_设计文稿与项目架构_v5.0.docx` —— 主文档（23 页，5 图 10 表，6 段源码节选）
- `宝石消消乐_设计文稿与项目架构_v5.0.pdf` —— 同版 PDF 预览
- `预览_缩略总览.png` —— 23 页缩略总览
- `diagrams/` —— 五张图的 1900px PNG、SVG 源与 HTML 包装
- `source/` —— 生成图表与文档的 Python 源码（`gen_diagrams_v5.py`、`render_doc_v5.py`、`build_doc.py`）

## 图号与文件

| 图号 | 文件 | 图题 |
|---|---|---|
| 图 1 | `01_datastructures` | 数据结构与算法对应（当前实现） |
| 图 2 | `02_architecture` | 软件架构与模块依赖 |
| 图 3 | `03_class_diagram` | 核心类图 |
| 图 4 | `04_sequence` | 一次有效交换的时序 |
| 图 5 | `05_state_machine` | BoardWidget 动画状态机（Phase） |

## 本版的主要更新

- 按 main@aefc44b 对齐类名、模块边界、计分规则、星级、限时目标与关卡数值。
- v4.0 中未实装的 GameController / BoardModel / 事件队列 / 撤销栈 / BFS / 特殊棋子 / 冰块 / 拖拽等，改为「后续规划」，并在 7.7 节逐项对照。
- 新增核心类图、软件架构图、时序图、状态机图、数据结构对应图，以及来自当前头文件和配置的源码节选。

## 备注

- 这是文档投稿：仅新增本目录，不改 `game/`、`core/`、`pages/`、`config/`、`tests/` 与既有 docs。
- 当前开放中的 PR #3（`feat/gemflow-gameplay-polish`）尚未合入 main；本稿的基线仍是 main@aefc44b，若 #3 先合并，文中规则与 7.7 对照需随合并后的实现再同步。
- 本稿未收录原始 v4.0 文件；v4.0 是历史草案，不作现行实现依据。

## 重生成

    python source/gen_diagrams_v5.py   # 写 diagrams/*.svg/*.html 并调用 Microsoft Edge 输出 PNG
    python source/render_doc_v5.py     # 读取 diagrams/*.png 生成 v5.0 docx

依赖：Python 3、python-docx、Pillow 与 Microsoft Edge（headless 截图）。
