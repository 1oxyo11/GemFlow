# GemFlow · 宝石流动

北京交通大学数据结构综合实训小组项目。一款基于 C++ / Qt 6 Widgets 的单机三消游戏，8×8 棋盘、六种宝石，支持步数、限时和休闲三模式、六关布局、特殊连锁、冰层、点击与拖拽、提示、洗牌、历史回放、分模式存档、全界面水彩手绘着色与响应式棋盘缩放。

[玩法与配置](docs/game_design.md) · [本次开发清单](docs/iteration.md) · [验证结果](docs/05_testing.md) · [音效接入](docs/02_api.md)

## 项目结构

```text
core/       窗口框架、公共布局与弹窗
game/       棋盘、匹配算法、计分、存储、棋盘控件
pages/      菜单、选关、对局及其他页面
assets/     美术与资源
config/     游戏计分及关卡配置
docs/       游戏设计、架构、接口、分工与原始材料
tests/      参考算法、测试用例、真实接入及实验记录
```

- [工程文档](docs/README.md)：实际架构、规则、类图及协作。
- [游戏开发说明](docs/implementation.md)：原开发者的详细玩法、构建和技术说明（迁移时保留）。
- [测试工作区](tests/README.md)：独立运行方式、测试进度和证据。
- [原始工程资料](docs/original/ARCHIVE.md)：原设计与开发前期工程草案，不是当前强制接口。

## 构建与运行

当前 GUI 面向 Windows，需 Qt 6.5+（Core、Widgets）、匹配的 C++ 工具链与 CMake 3.19+。Qt Creator 打开根目录 CMakeLists.txt，选择 Qt Kit 构建运行；也可按[开发说明](docs/implementation.md)使用 CMake。根工程默认注册独立参考测试，可用 `-DBUILD_TESTING=OFF` 仅构建游戏。

仅运行参考测试时无需 Qt：

```sh
cmake -S tests -B build/tests
cmake --build build/tests --config Debug
ctest --test-dir build/tests -C Debug --output-on-failure
```

独立 tests 目录只有参考算法和历史契约。根工程搭配 Qt Test 执行八个目标，含三项正式模块测试。

Windows 发布示例（Qt、匹配的 MinGW 与 Ninja 已加入 PATH，CMAKE_PREFIX_PATH 指向 Qt Kit）

~~~sh
cmake -S . -B build/Release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release -j6
ctest --test-dir build/Release --output-on-failure
cmake -E make_directory out
cmake -E copy build/Release/GemFlow.exe out/
windeployqt --release --compiler-runtime --no-translations out/GemFlow.exe
~~~

解压整个目录后从可写位置启动 GemFlow.exe。资源和默认配置已嵌入。程序旁的 scoring.json 优先于内置配置，旧配置可能缺失冰层与特殊布局。进度文件 progress.json 沿用原路径。当前局需点击保存退出，三种模式分别保留最近一次手动检查点。

## 协作

开发者自由选择合适的内部架构。共同规则、接口与测试口径及时沟通。建议通过分支和 PR 提交，由组员审查后合并。文档随实际实现维护，不要求提前确定所有设计细节。
