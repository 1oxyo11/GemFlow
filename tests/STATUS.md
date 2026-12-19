# 测试进度与交接

## 工程迁移记录

游戏基线：`af5944c2cd32ab4df97d362865d361b85eca6950`；旧测试来源：`1f2a1181e84f77ace12d50075e5e92366478f1e4`。现有 GemBoard、MatchEngine、ScoreManager 已具备独立调用基础；完整回合由 BoardWidget 动画信号驱动。历史测试代码及证据保留，旧接口仅作历史自检。迁移本身没有新增真实游戏测试结果；参见 [接入计划](integration/README.md)。当前默认三连300、两轮普通三连750，特殊宝石、冰块和历史功能未实现。下方是原仓库历史记录，不是新仓库运行结果；最早 GCC14.2 自检描述缺少独立日志，本次未复核。

更新于 2026-12-18，基于 main 的 b1e9aae，测试分支 test/plain-fixtures。

## 当前状态

| 工作 | 状态 |
|---|---|
| 测试思路与接手指引 | 已建立 |
| 普通匹配、下落、可行交换 | 局部穷举与六色参考自检通过 |
| 测试检错能力 | 6 种指定人工错误全部检出 |
| 固定棋盘与参考自检 | 四类棋盘已准备，参考自检通过 |
| 随机对拍与性质测试正式后端 | 待接入 |
| 最低测试集（真实程序） | 未执行 |
| 特殊机制、模式、存档、GUI 集成 | 待后端及规则确认 |
| 性能实验、真实测试报告 | 待执行 |

## 2026-12-18 第一阶段完成

已检查 origin/main，仍为 b1e9aae，src/core 仅有 README。按[测试方案](PLAN.md)先核对答案，再检验测试能否识别错误。

| 实测范围 | 结果 |
|---|---|
| 公共接口 | inRange 对棋盘内 64 个坐标与外圈 36 个坐标判断正确，不含实际交换调用 |
| 固定棋盘 | 24 项检查通过。[只改一颗宝石](README.md#同一次交换三种结果)可分别得到一轮可继续、稳定死盘和两轮级联 |
| 匹配自检 | 首行 6,561、末列 6,561、左下 3×3 共 19,683 种三色排列，窗口扫描与双向计数的匹配集合一致 |
| 下落自检 | 左列 65,536 种排列及 100 张随机整盘通过，检查保序、空位、数量和幂等性 |
| 交换自检 | 种子 20261218，100 张无初始匹配的满盘逐盘试换 112 对。1,402 次有效，9,798 次无效，两种方法判断一致。每个位置均出现两种结果 |
| [检错实验](evidence/README.md#检错实验) | [6/6 检出](evidence/faults.txt)。例如 M6 在第 2 号盘遗漏末行交换。实验只改参考副本，不能计作游戏缺陷 |

修改前重跑根工程 Debug 3/3 通过。修改后从干净构建目录执行，Windows、MinGW-w64 GCC 16.2.0、CMake/CTest 4.4.3、Python 3.13.14。以下为本地仓库根目录下实际命令。

```sh
cmake -S . -B ../../work/check-Debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_CXX_FLAGS=-Wall -Wextra -pedantic"
cmake --build ../../work/check-Debug -j 4
ctest --test-dir ../../work/check-Debug -V
cmake -S tests -B ../../work/check-Release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -pedantic"
cmake --build ../../work/check-Release -j 4
ctest --test-dir ../../work/check-Release -V
python tests/evidence/check_faults.py
```

[根工程 Debug](evidence/phase1-Debug.txt) 与 [独立工程 Release](evidence/phase1-Release.txt) 均 5/5 通过，两次运行的是同一组测试。1 项接口、4 项参考自检。正式最低集仍为 0/4 执行，真实算法、整局稳定性和效率没有实测结论。

### 下一步

1. 获取最新后端后检查 [接入要求](integration/README.md)。优先接正式匹配与下落函数，复用同一批输入，先比较坐标集合和完整棋盘。不能向正式接口传空格时，局部匹配用例需设置不会干扰的满盘背景。
2. 用固定盘面或可复现种子验证 B03、B07、B05 和四边交换。对照 B04/H01/B05 的逐轮消除、计分及洗牌状态。不要拿参考坐标集合推断实际事件中没有重复。
3. 逐项落实模式和随机状态约定后，再做连续操作、历史和计时测试。记录失败版本、盘面、种子与操作。早期状态见下方。

## 早期记录

初始骨架历史记录（上次交接）：本地独立测试构建使用 GCC 14.2.0 / CMake 3.31.6；参考自检 CTest 1/1 通过（6 个固定检查和 100 个固定种子的下落幂等检查）。这次只构建了参考代码及自检，不含正式后端。仓库已有 contract_check，完整检出后可随测试子工程运行。没有实际游戏测试结果。

## 2026-12-18 工程集成与固定案例

Windows、MinGW-w64 GCC 16.2.0、CMake/CTest 4.4.3。在仓库根目录执行，每行配置后对相应目录运行下方构建和测试命令。

| 配置命令 | 结果 |
|---|---|
| `cmake -S tests -B ../../work/base -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug` | 修改前 2/2 通过，含接口检查 |
| `cmake -S . -B ../../work/root -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug` | 修改后 [3/3 通过](evidence/debug.txt) |
| `cmake -S tests -B ../../work/release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release` | 修改后 [3/3 通过](evidence/release.txt) |

`cmake --build <构建目录>` 和 `ctest --test-dir <构建目录> --output-on-failure`，修改后使用 -j 4 构建、-V 记录测试输出。两种构建运行相同的 3 项，含 1 项公共接口、2 项参考自检。

- 根工程复用 tests 子目录，保留独立构建。未改公共接口，未引入 Qt 或测试框架。
- [固定用例](README.md#四类固定案例)共 13 项检查。B03 确认交换不形成三连，B05 用指定补充核对两轮盘面。交叉只验证匹配集合，不能推断实际事件去重或计分正确。
- [随机自检](randomized/README.md)保留种子 20261218 的 100 盘，新增逐列保序、无悬空、无丢失检查。本次未发现自检失败。
- src/core 仅有 README。IGameController::start 可传种子，swap 可返回事件和快照，尚无具体控制器、固定盘面或指定补充入口。真实最低集 0/4 已执行，无法判断游戏缺陷。未验证分数、扣步、随机状态或 GUI。

## 待确认

- 最新 README 的限时/休闲与旧设计的步数模式存在差异。
- 特殊生成、冰块、计分、时间与保护上限以团队最终决定为准。
- 后端内部结构及测试适配层尚未确定。当前参考算法仅支持普通颜色，不含特殊棋子、冰、随机补充、计分或完整回合。

## 后续记录格式

日期 / 提交或 PR / 完成的测试 / 实际运行命令与结果 / 缺陷证据 / 阻塞与下一步。失败与未执行同样记录，不只记成功。
