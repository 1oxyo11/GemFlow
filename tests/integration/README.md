当前验收见 [迭代测试记录](../../docs/05_testing.md)。新增 gem_wave 与扩展 GUI 测试，正式玩法见游戏设计。

---

> 以下为迭代前的历史说明，保留当时的范围和结论。

# 正式游戏接入与复用主程序测试

原参考自检和固定棋盘留在原目录；`real_logic_test.cpp` 与 `real_gui_test.cpp` 是这次加入的真实产品接入测试。**默认主程序和游戏逻辑、资源、配置不改；真实测试在 `tests/` 根 CMake 中单独构建。**

## 构建与运行

在根目录配置并构建真实游戏所需的 Windows + Qt 6.5+（Qt Widgets/Test、编译器匹配）之后：

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt kit> # 第一次配置
cmake --build build --config Debug
ctest --test-dir build -C Debug -L real --output-on-failure
ctest --test-dir build -C Debug --output-on-failure   # 也包含原 5 项参考/历史检查
```

`tests/` 单独配置仍不需要 Qt，只构建原参考自检与历史接口检查。只有根 `GemFlow` 工程传入 `GEMFLOW_BUILD_REAL_TESTS=OFF` 时，才关闭真实目标。Windows 上 GUI 目标的后构建仅向 GUI 测试私有输出目录复制 Qt 运行时和插件，不改变生产 `GemFlow.exe` 的依赖/输出；无 Qt Test 时只配置真实逻辑目标（只链接 Qt Core 与真实逻辑源）。该分支的完整实测仅在 Windows / Qt 6.8.3 / MinGW-w64 GCC 13.1.0 / CMake 4.4.3 完成，其他平台未实测。

- `gem_real_logic`：调用真实 `MatchEngine`、`ScoreManager`、`ProgressStore`；参考算法只生成期望值。输入盘固定/局部随机仅用于选样本；补子仍由真实全局随机源产生。
- `gem_real_gui`：编译真实页面与 `BoardWidget`，由 QtTest 发鼠标事件；真实时间轴完成动画。测试专用 `gui_observation.hpp` 只在测试二进制读取页面/棋盘私有状态及准备固定盘面，生产目标不包含 private 改写。实际交换、动画、计分、结算钩子都由游戏自己触发。

## 适配要点与边界

- `game_adapter.hpp`：参考 `0=空、1..6=颜色` 与真实 `Empty/0..5=颜色` 是不同编码。参考 `(x,y)` 转为真实 `(row=y,col=x)`；不要把不同枚举直接重解释。
- `findGroups` 对拍原始每组坐标：空位不可命中，重复/越界坐标不能算已去重；`hasPossibleMove` 对稳定满盘与参考全盘枚举比较，调用不修改原棋盘。
- `dropAndRefill` 同时随机补色：检查原宝石列内保序、补齐位置与 `FallMove`，不能把随机补子的盘与纯下落结果作全盘等值。`shuffle` 正常允许重排 50 次失败后重新生成；实测中该分支发生，不能把每次颜色数量不变当永久不变量。
- 测试在构建目录内隔离运行。GUI 输出在自己的 `tests/real_gui/`，其中的 `scoring.json` 是测试专用外部配置覆盖（可降低目标验证通关、可提高目标/减少步数验证失败）；`progress.json` 由测试页面真实读写，验收结束删除。游戏原配置/用户存档未改。
- 真实 GUI 断言固定首轮分、实际事件累计、扣步次数、状态锁与弹窗文字；补子后的轮数/总分是当前随机运行结果。超时用例只缩短隔离试玩剩余预算至 0.9 秒，靠真实定时器判负；默认 120 秒全程、动画中超时、20 轮上限/洗牌失败 UI、限时通关 UI 等尚未实测。不把参考通过或本接入样本写成全量游戏通过。

新增测试不篡改原参考源码和证据；后续正式算法补测、缺陷记录和意见见 [真实接入后的审核意见](../REVIEW_AND_NEXT_STEPS.md)。本目录不再代表“未接入/未运行”的旧状态；原规划仅作历史交接参考。
