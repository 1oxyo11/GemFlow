# 测试子工程

这是数据结构综合实训的测试与集成工作区。目标是把游戏规则、核心算法、可复现的测试联系起来，方便课程汇报，而不是搭建复杂的测试平台。

接手项目的同学或 Agent 请先阅读 [AGENTS.md](AGENTS.md) 和 [STATUS.md](STATUS.md)。测试顺序见[方案](PLAN.md)，全量验收清单见 [05_testing.md](../docs/05_testing.md)，规则见 [游戏设计](../docs/game_design.md) 与 [待定事项](../docs/06_decisions.md)。

## 核心方法

| 方法 | 具体做法 |
|---|---|
| 固定用例 | 手工设计可解释的棋盘，验证无效交换、交叉匹配、连续级联、边界格 |
| 性质检查 | 检查无效交换不变、下落保序、覆盖去重、稳定性、撤销与复现 |
| 独立参考算法 | 用简单直观的实现验证普通匹配和下落，接入现有 MatchEngine 后对拍 |
| 随机测试 | 固定种子，生成不同棋盘和操作，失败时保存反例 |
| 性能实验 | 后期测量真实算法耗时与级联开销，结合复杂度解释 |

重点是性质检查与对拍，其余服务于实际验证。不要求研究完整形式化系统、变异测试或复杂框架。

## 目录

```text
tests/
  AGENTS.md                 接手指引
  PLAN.md                   测试方案与实施顺序
  STATUS.md                 当前进度和下一步
  CMakeLists.txt             独立构建
  contract_check.cpp         历史接口草案编译检查
  reference/plain_rules.hpp 普通匹配、下落和有效交换参考算法
  fixtures/plain_cases.hpp  固定测试棋盘
  unit/reference_smoke.cpp  参考算法自检
  unit/board_checks.hpp     双向计数、保序判断与盘面输出
  unit/reference_exhaustive.cpp  局部穷举
  randomized/reference_swaps.cpp  六色棋盘交换检查
  randomized/reference_gravity.cpp  固定种子下落性质自检
  integration/README.md     正式后端接入说明
  evidence/README.md        测试证据与缺陷记录模板
```

## 运行

在仓库根目录执行，需 CMake 与 C++17 编译器，不依赖 Qt 或第三方测试库。

```sh
cmake -S tests -B build/tests
cmake --build build/tests --config Debug
ctest --test-dir build/tests -C Debug --output-on-failure
```

根工程启用 BUILD_TESTING 时注册同一组参考测试；游戏构建需要 Qt。独立构建不需要 Qt。CTest 可用 -L contract 单跑历史接口检查，或用 -L reference 单跑参考自检。两类都不调用正式游戏。

## 四类固定案例

坐标从左上角 (0,0) 开始，写作 (x,y)，数组访问顺序为 [y][x]。见[固定棋盘](fixtures/plain_cases.hpp)与[自检代码](unit/reference_smoke.cpp)。

| 案例 | 输入及检查 |
|---|---|
| B03 无效交换 | cascadeStart 左上角 (0,0) 与 (1,0) 互换，无三连。回弹、状态和随机数是否不变留给后端验证。 |
| B07 交叉 | cross 的横纵三连共用 (3,3)，集合恰有 5 格。square 仅连通，不能消除。 |
| B05 两轮级联 | cascadeStart 交换 (1,7) 与 (0,7)，先消左列 y=5..7 的三个 6。原 (0,4) 的 5 落至 (0,7)，和右边两颗 5 形成第二轮，消除后补齐即稳定。 |
| 边界 | edgeRun 覆盖末行 x=3..7，另测最右列带空位的保序下落。 |

B05 每轮先比较补充前的整盘，再按坐标填入指定颜色。第一轮左列从上到下填 3、4、5，第二轮顶行从左到右填 1、2、3。固定补充便于手算，不限定正式随机数的生成顺序。对接后若只能指定种子，应按实际补充另选可复现用例。

## 同一次交换，三种结果

在 cascadeStart 中只改 (0,4)，交换和第一轮补充保持不变。最左列的三个 6 消失后，这颗宝石落到左下角。[自检](unit/reference_smoke.cpp)会检查第一轮下落和以下差异。

| (0,4) | 第一轮补齐后末行前三格 | 判断 |
|---|---|---|
| 2 | 2 5 5 | B04，到此稳定。唯一有效交换为 (0,5) 与 (1,5) |
| 4 | 4 5 5 | H01，没有三连，112 对相邻格也没有有效交换，属于死盘 |
| 5 | 5 5 5 | B05，继续第二轮。补齐后稳定，唯一有效交换为 (2,2) 与 (3,2) |

稳定只说明没有待消的匹配，还需要判断下一步能否操作。正式算法接入后，分别核对 B04、B05 的默认普通消除分 300、750，以及 H01 的死盘检测与洗牌时机。当前仅手动清除给定坐标、指定补充并验证盘面，未运行正式游戏。

## 算法自检

- [局部穷举](unit/reference_exhaustive.cpp)把编号展开为三进制或四进制。三种颜色逐一填满首行、末列和左下 3×3，其余位置留空。参考函数枚举三格窗口，独立检查从每颗宝石向两侧数同色邻居，横向或纵向合计至少两个即匹配。比较全部 64 个位置，含不应命中的空位。
- 普通下落穷举最左列，四种取值为 0、1、2、3。自下而上核对每颗非空宝石和顶端空位，并检查再次下落不变。只覆盖这组输入，不代表穷举了六色整盘。
- [随机与交换](randomized/README.md)补充六色整盘检查。legalSwaps 只用于填满且无初始三连的普通棋盘，返回从 0 开始、按行编号的无向坐标对。特殊交换的方向和效果另测。
- [检错实验](evidence/README.md)可选，需要 Python 3 和 g++。常规 CTest 无此依赖。
