#ifndef SCOREMANAGER_H
#define SCOREMANAGER_H

#include <QtGlobal>
#include <QVector>
#include "matchengine.h"

// 一次关卡结算的结果（实际消除得分达到目标分才算通关，
// 通关后按模式折算奖励——步数模式用剩余步数、限时模式用剩余秒数——最终得分再按目标分倍率评 1~3 星）
struct SettleResult {
    int level = 1;       // 关卡号
    int targetScore = 0; // 本关目标分（步数模式 = levels.targetScore，限时模式 = 步数目标 × 0.85）
    int actualScore = 0; // 实际消除得分（基础消除 + 连击 + 特殊宝石）
    bool passed = false; // 是否通关（actualScore >= targetScore）
    int moveBonus = 0;   // 步数模式：剩余步数奖励（只有通关才有：剩余步数 × 每步奖励）；限时模式恒为 0
    int timeBonus = 0;   // 限时模式：剩余时间奖励（只有通关才有：剩余秒数 × 每秒奖励）；步数模式恒为 0
    int finalScore = 0;  // 最终得分（通关 = 实际消除得分 + 对应模式奖励；失败 = 实际消除得分）
    int stars = 0;       // 星级 0~3（失败为 0；星级只看最终得分相对目标分的倍率）
};

// 计分管理器：纯逻辑，不依赖任何控件，所有分值规则来自 JSON 配置
// （优先读程序目录下的 scoring.json，方便调数值不重编译；没有则读内置资源 :/config/scoring.json）。
// 计分公式：S_final = S_match + S_combo + S_special + S_moveBonus
class ScoreManager {
  public:
    // 单个匹配组的基础分：按颗数和形状区分——
    // 直线 3/4/5 颗为 300/500/800，L/T 形（非直线的交叉组）700，6 颗及以上 1000 起（每多 1 颗 +200）
    static int matchBaseScore(int cellCount, bool straight);
    // 由 MatchEngine::findGroups 返回的一组格子算基础分：全同行或全同列算直线型，否则算 L/T 形
    static int calculateMatchScore(const QVector<CellPos> &group);
    // 连击倍率：combo 从 1 开始（同一次交换引发的第几轮消除），1→1.0、2→1.5、3→2.0、4→2.5、5 及以上→3.0
    static qreal comboMultiplier(int combo);
    // 一轮消除的得分 = 本轮基础分之和 × 连击倍率（四舍五入取整）
    static int calculateComboScore(int baseScore, int combo);
    // 特殊宝石奖励：每额外消除一颗宝石 +50（extraGems 是超出基础匹配统计范围的颗数）
    static int calculateSpecialScore(int extraGems);
    // 两颗特殊宝石组合触发的额外奖励（300 分）
    static int calculateSpecialComboBonus();
    // 剩余步数奖励：剩余步数 × 100（只有通关后才计入）
    static int calculateMoveBonus(int remainingMoves);
    // 星级评定：finalScore ≥ 目标分×1.5 三星、≥×1.2 二星、≥×1.0 一星，否则 0 星
    static int calculateStars(int finalScore, int targetScore);
    // 完整结算：实际消除得分不到目标分一律失败（0 星、无步数奖励，哪怕加上奖励够高）；
    // 达标则通关，加上剩余步数奖励得到最终得分，再用最终得分评星
    static SettleResult settle(int actualScore, int remainingMoves, int level);
    // 关卡配置：目标分与初始步数，来自 JSON 的 levels 表；超出表长的关卡沿用最后一行
    static int targetForLevel(int level);
    static int movesForLevel(int level);

    // 限时模式：每局总秒数（JSON 的 timed.seconds，默认 120）
    static int timedSeconds(int level = 1);
    static void setup(GemBoard &board, int level, unsigned seed = 0);
    static int threshold(int target, int stars);
    // 限时模式目标分 = 步数模式目标分 × timed.targetScale（默认 0.85，即下调 15%）；星级倍率沿用 1.0/1.2/1.5
    static int timedTargetForLevel(int level);
    // 剩余时间奖励：剩余秒数 × timed.bonusPerSecond（默认 20）（只有通关后才计入，与步数奖励互斥）
    static int calculateTimeBonus(int remainingSeconds);
    // 限时模式完整结算：实际消除得分不到限时目标分一律失败（0 星、无时间奖励）；
    // 达标则通关，加上剩余时间奖励得到最终得分，再用最终得分相对限时目标分评星
    static SettleResult settleTimed(int actualScore, int remainingSeconds, int level);
};

#endif // SCOREMANAGER_H
