# 项目文档

这里整理了前期讨论形成的游戏设计和工程方案，供开发参考。架构、接口、类图、算法及任务安排均可根据讨论和实际开发继续完善。

| 文档 | 内容 |
|---|---|
| [游戏设计](game_design.md) | 游戏内容、交互与关卡 |
| [架构](01_architecture.md) | 模块划分和算法思路 |
| [接口](02_api.md) | 前后端联调的初步方案 |
| [类图](03_class_diagram.md) | 核心类及交互关系示意 |
| [项目管理](04_project_management.md) | 分工与开发建议 |
| [测试](05_testing.md) | 可参考、补充的测试用例 |
| [决策](06_decisions.md) | 尚未确定的规则及建议 |

[contract.hpp](../include/gem/contract.hpp) 是当前接口草案，前后端可以共同完善；实现确定后同步更新文档。内部类和算法不必与初始设计完全一致。

图表直接使用 Markdown 中的 Mermaid 代码块，由 GitHub 在线渲染。如需导出图片，可使用 https://mermaid.live/ ，无需额外搭建文档编译环境。
