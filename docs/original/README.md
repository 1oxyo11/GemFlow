# 宝石流动

北京交通大学数据结构综合实训小组项目。

一款完整、好玩的单机三消游戏。在经典宝石交换与消除的基础上，加入特殊宝石、冰块、连续消除以及不同的模式（限时，休闲）和关卡，BJTU DS综合实训项目。

## 项目资料

- [游戏设计](docs/game_design.md)：游戏怎么玩、有哪些功能。
- [工程文档](docs/README.md)：架构、接口、类图及测试参考。
- [分工与协作](docs/04_project_management.md)：目前的分工和开发建议。

## 开发

目前大致分为游戏逻辑、界面与交互、文档与测试集成三个方向。仓库里放了一些初步设计和工程框架，方便大家开始开发，不是最终方案。

各自负责的部分可以根据实际情况调整，类的划分、数据结构、界面风格、动画和具体实现都欢迎有自己的想法。涉及共同规则和前后端接口时，大家提前沟通即可。

```text
docs/       设计与工程文档
include/    公共接口
src/        游戏源码
assets/     图片、音效等资源
config/     关卡配置
tests/      测试
```

建议在自己的分支上开发，通过 Pull Request 提交和合并。文档使用 Markdown 和 Mermaid，GitHub 可以直接渲染图表。

## 运行

目前还在开发初期，CMake 工程可检查 C++17 公共接口并运行[普通棋盘参考自检](tests/README.md)，暂时没有可玩的游戏。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
```

完整的构建和运行说明后续随项目完善。
