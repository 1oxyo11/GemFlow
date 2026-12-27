#include "scoremanager.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStringList>

namespace {
// 配置表结构：成员默认值与参考文档一致，JSON 里缺哪个字段就保留默认值
struct LevelRule
{
    int targetScore = 0;
    int moves = 0;
    int seconds = 0;
    QJsonArray ice, powers;
};

struct ScoringConfig
{
    int triple = 300;
    int four = 500;
    int five = 800;
    int lt = 700;
    int sixPlusBase = 1000;
    int sixPlusStep = 200;
    QVector<qreal> comboMultipliers = {1.0, 1.5, 2.0, 2.5, 3.0};
    int specialPerExtra = 50;
    int specialComboBonus = 300;
    int moveBonusPerMove = 100;
    int timedSeconds = 120;       // 限时模式每局总秒数
    qreal timedTargetScale = 0.85; // 限时模式目标分 = 步数目标分 × 该系数（下调 15%）
    int timeBonusPerSecond = 20;  // 限时模式通关后每剩余 1 秒的奖励分
    qreal star1 = 1.0;
    qreal star2 = 1.2;
    qreal star3 = 1.5;
    QVector<LevelRule> levels = {
        {3000, 20}, {4000, 20}, {5000, 22}, {6000, 22}, {8000, 24}, {10000, 25}
    };
};

int readInt(const QJsonObject &obj, const char *key, int fallback)
{
    const QJsonValue v = obj.value(QLatin1String(key));
    return v.isDouble() ? v.toInt() : fallback;
}

// 把 JSON 对象解析到 cfg 上：字段缺失或类型不对时保留 cfg 里已有的默认值
void applyJson(const QJsonObject &root, ScoringConfig &cfg)
{
    const QJsonObject ms = root.value(QLatin1String("matchScores")).toObject();
    cfg.triple = readInt(ms, "triple", cfg.triple);
    cfg.four = readInt(ms, "four", cfg.four);
    cfg.five = readInt(ms, "five", cfg.five);
    cfg.lt = readInt(ms, "lt", cfg.lt);
    cfg.sixPlusBase = readInt(ms, "sixPlusBase", cfg.sixPlusBase);
    cfg.sixPlusStep = readInt(ms, "sixPlusStep", cfg.sixPlusStep);

    const QJsonArray combo = root.value(QLatin1String("comboMultipliers")).toArray();
    if (!combo.isEmpty()) {
        cfg.comboMultipliers.clear();
        for (const QJsonValue &v : combo)
            cfg.comboMultipliers.push_back(v.toDouble(1.0));
    }

    cfg.specialPerExtra = readInt(root, "specialGemPerExtra", cfg.specialPerExtra);
    cfg.specialComboBonus = readInt(root, "specialComboBonus", cfg.specialComboBonus);
    cfg.moveBonusPerMove = readInt(root, "moveBonusPerMove", cfg.moveBonusPerMove);

    const QJsonObject timed = root.value(QLatin1String("timed")).toObject();
    cfg.timedSeconds = readInt(timed, "seconds", cfg.timedSeconds);
    const QJsonValue targetScale = timed.value(QLatin1String("targetScale"));
    if (targetScale.isDouble() && targetScale.toDouble() > 0.0)
        cfg.timedTargetScale = targetScale.toDouble();
    cfg.timeBonusPerSecond = readInt(timed, "bonusPerSecond", cfg.timeBonusPerSecond);

    const QJsonArray stars = root.value(QLatin1String("starMultipliers")).toArray();
    if (stars.size() >= 3) {
        cfg.star1 = stars[0].toDouble(1.0);
        cfg.star2 = stars[1].toDouble(1.2);
        cfg.star3 = stars[2].toDouble(1.5);
    }

    const QJsonArray levels = root.value(QLatin1String("levels")).toArray();
    if (!levels.isEmpty()) {
        QVector<LevelRule> parsed;
        for (int i = 0; i < levels.size(); ++i) {
            const QJsonObject o = levels[i].toObject();
            const LevelRule fallback = i < cfg.levels.size() ? cfg.levels[i] : cfg.levels.last();
            parsed.push_back({readInt(o, "targetScore", fallback.targetScore),
                              readInt(o, "moves", fallback.moves), readInt(o, "seconds", cfg.timedSeconds),
                              o["ice"].toArray(), o["powers"].toArray()});
        }
        if (!parsed.isEmpty())
            cfg.levels = parsed;
    }
}

// 读取配置：先找程序目录下的 scoring.json（外部覆盖，改难度不用重新编译），
// 没有再读资源内 :/config/scoring.json；都没有或解析失败就用上面代码里的默认值
ScoringConfig loadConfig()
{
    ScoringConfig cfg;
    QStringList candidates;
    if (QCoreApplication::instance())
        candidates << QCoreApplication::applicationDirPath() + QStringLiteral("/scoring.json");
    candidates << QStringLiteral(":/config/scoring.json");
    for (const QString &path : candidates) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject())
            continue;
        applyJson(doc.object(), cfg);
        break;
    }
    return cfg;
}

// 全局唯一配置：首次使用时加载一次，之后所有计分函数共用同一份
const ScoringConfig &config()
{
    static const ScoringConfig cfg = loadConfig();
    return cfg;
}

// 关卡号从 1 开始，映射到 levels 下标；超出表长沿用最后一行
int levelIndex(int level)
{
    const QVector<LevelRule> &levels = config().levels;
    return qBound(0, level - 1, levels.size() - 1);
}
}

// 作用：单个匹配组的基础分，按"颗数 + 是否直线"区分。
// 实现思路：6 颗及以上不区分形状统一 1000 起、每多一颗 +200；不足 6 颗时非直线（横竖交叉）
//           即 L/T 形给 700；直线型按 3/4/5 颗对应 300/500/800。
int ScoreManager::matchBaseScore(int cellCount, bool straight)
{
    const ScoringConfig &cfg = config();
    if (cellCount < 3)
        return 0;
    if (cellCount >= 6)
        return cfg.sixPlusBase + (cellCount - 6) * cfg.sixPlusStep;
    if (!straight)
        return cfg.lt;
    if (cellCount == 3)
        return cfg.triple;
    if (cellCount == 4)
        return cfg.four;
    return cfg.five; // cellCount == 5
}

// 作用：由 MatchEngine::findGroups 返回的一组格子算基础分。
// 实现思路：findGroups 已经把横段纵段合并成组，这里只需判断是不是直线：
//           所有格子同一行（横消）或同一列（纵消）就是直线型，否则是 L/T/十字交叉型；
//           然后交给 matchBaseScore 按颗数和形状取分。
int ScoreManager::calculateMatchScore(const QVector<CellPos> &group)
{
    if (group.isEmpty())
        return 0;
    bool sameRow = true;
    bool sameCol = true;
    for (const CellPos &p : group) {
        if (p.row != group.first().row)
            sameRow = false;
        if (p.col != group.first().col)
            sameCol = false;
    }
    return matchBaseScore(group.size(), sameRow || sameCol);
}

// 作用：连击倍率。combo 是"同一次玩家交换引发的第几轮消除"，从 1 开始。
// 实现思路：查配置表 comboMultipliers：下标 = combo - 1，超出表长一直取最后一档（×3.0 封顶）；
//           下一次玩家主动交换时 BoardWidget 会把轮数清零，倍率自然回到 ×1.0。
qreal ScoreManager::comboMultiplier(int combo)
{
    const QVector<qreal> &table = config().comboMultipliers;
    if (table.isEmpty())
        return 1.0;
    return table.at(qBound(0, combo - 1, table.size() - 1));
}

// 作用：一轮消除（同一轮的所有匹配组）的最终得分 = 本轮基础分之和 × 连击倍率。
// 实现思路：先求和再乘倍率统一取整，避免每组各自四舍五入造成零头误差。
int ScoreManager::calculateComboScore(int baseScore, int combo)
{
    return qRound(baseScore * comboMultiplier(combo));
}

// 作用：特殊宝石（直线消除器/彩虹/炸弹）的额外得分：每额外消除一颗宝石 +50。
// 实现思路：纯乘法；extraGems 指超出基础匹配得分统计范围的宝石颗数，避免和基础分重复计。
// 注意：目前引擎只有六种普通宝石，此接口为后续实装特殊棋子预留，暂时没有调用路径。
int ScoreManager::calculateSpecialScore(int extraGems)
{
    return extraGems > 0 ? extraGems * config().specialPerExtra : 0;
}

// 作用：两颗特殊宝石组合触发时的额外奖励（300 分），同样为后续特殊棋子预留。
int ScoreManager::calculateSpecialComboBonus()
{
    return config().specialComboBonus;
}

// 作用：剩余步数奖励 = 剩余步数 × 每步奖励（100）。
// 实现思路：纯乘法；是否发放由 settle 控制——只有通关才计入，失败时一律为 0。
int ScoreManager::calculateMoveBonus(int remainingMoves)
{
    return remainingMoves > 0 ? remainingMoves * config().moveBonusPerMove : 0;
}


// 其实如果你要调整这个得星得容易度，你需要去config/scoring.json中调整那三个值

// 作用：按最终得分评定星级（0~3 星）。
// 实现思路：与目标分的倍率比较，从高到低依次判断：≥×1.5 三星、≥×1.2 二星、≥×1.0 一星；
//           倍率来自配置表 starMultipliers，比较用浮点乘法避免整数除法截断。
int ScoreManager::calculateStars(int finalScore, int targetScore)
{
    if (targetScore <= 0)
        return 0;
    const ScoringConfig &cfg = config();
    if (finalScore >= targetScore * cfg.star3)
        return 3;
    if (finalScore >= targetScore * cfg.star2)
        return 2;
    if (finalScore >= targetScore * cfg.star1)
        return 1;
    return 0;
}

// 作用：一次完整的关卡结算，产出星级、奖励和最终得分。
// 实现思路：
//   1. 先过"通关门槛"：实际消除得分 < 目标分 → 直接失败，步数奖励 0、星级 0，
//      最终得分就等于实际得分（即使加上奖励能到三星也不给）；
//   2. 达标即通关：剩余步数 × 100 作为奖励，最终得分 = 实际得分 + 奖励；
//   3. 用最终得分对目标分评星
SettleResult ScoreManager::settle(int actualScore, int remainingMoves, int level)
{
    SettleResult result;
    result.level = level;
    result.targetScore = targetForLevel(level);
    result.actualScore = actualScore;
    if (actualScore < result.targetScore) {
        result.passed = false;
        result.finalScore = actualScore;
        return result;
    }
    result.passed = true;
    result.moveBonus = calculateMoveBonus(remainingMoves);
    result.finalScore = actualScore + result.moveBonus;
    result.stars = calculateStars(result.finalScore, result.targetScore);
    return result;
}

// 作用：查某关的目标分 / 初始步数。
// 实现思路：关卡号减一当坐下标，qBound 夹在 [0, 表长-1]：配置表只有 6 行时，7 关以后沿用最后一行，
//           想扩关直接在 JSON 的 levels 数组后面加行即可。
int ScoreManager::targetForLevel(int level)
{
    return config().levels.at(levelIndex(level)).targetScore;
}

int ScoreManager::movesForLevel(int level)
{
    return config().levels.at(levelIndex(level)).moves;
}

// 作用：限时模式每局的总秒数（配置 timed.seconds，默认 120）。
int ScoreManager::timedSeconds(int level) {
    int seconds = config().levels.at(levelIndex(level)).seconds;
    return seconds > 0 ? seconds : config().timedSeconds;
}

// 作用：限时模式某关的目标分 = 步数模式目标分 × timed.targetScale（默认 0.85，即下调 15%）。
// 实现思路：基于同一张 levels 表做缩放，不在 JSON 里另抄一份目标分；
//           qRound 取整后正好是文档里的 2550/3400/4250/5100/6800/8500。
int ScoreManager::timedTargetForLevel(int level)
{
    return qRound(targetForLevel(level) * config().timedTargetScale);
}

// 作用：剩余时间奖励 = 剩余秒数 × 每秒奖励（timed.bonusPerSecond，默认 20）。
// 实现思路：纯乘法；是否发放由 settleTimed 控制——只有通关才计入，失败时一律为 0（与步数奖励互斥）。
int ScoreManager::calculateTimeBonus(int remainingSeconds)
{
    return remainingSeconds > 0 ? remainingSeconds * config().timeBonusPerSecond : 0;
}

// 作用：限时模式一次完整的关卡结算，产出星级、时间奖励和最终得分。
// 实现思路：与 settle 同一套流程，只把"目标分"换成限时目标分、"步数奖励"换成时间奖励：
//   1. 实际消除得分 < 限时目标分 → 失败，时间奖励 0、星级 0，最终得分 = 实际得分；
//   2. 达标即通关：剩余秒数 × 20 作为奖励（moveBonus 恒为 0），最终得分 = 实际得分 + 时间奖励；
//   3. 用最终得分对限时目标分评星（1.0 / 1.2 / 1.5 倍，与步数模式共用 calculateStars）。
SettleResult ScoreManager::settleTimed(int actualScore, int remainingSeconds, int level)
{
    SettleResult result;
    result.level = level;
    result.targetScore = timedTargetForLevel(level);
    result.actualScore = actualScore;
    if (actualScore < result.targetScore) {
        result.passed = false;
        result.finalScore = actualScore;
        return result;
    }
    result.passed = true;
    result.timeBonus = calculateTimeBonus(remainingSeconds);
    result.finalScore = actualScore + result.timeBonus;
    result.stars = calculateStars(result.finalScore, result.targetScore);
    return result;
}

void ScoreManager::setup(GemBoard &b, int level, unsigned seed) {
    auto rule = config().levels.at(levelIndex(level));
    b.generate(seed);
    for (auto item : rule.ice) {
        auto pair = item.toArray();
        int i = pair.at(0).toInt(-1);
        if (i >= 0 && i < 64)
            b.ice[i] = qBound(0, pair.at(1).toInt(), 2);
    }
    for (auto item : rule.powers) {
        auto pair = item.toArray();
        int i = pair.at(0).toInt(-1);
        if (i >= 0 && i < 64 && !b.ice[i])
            b.power[i] = Power(qBound(0, pair.at(1).toInt(), 4));
    }
    if (!MatchEngine::hasPossibleMove(b) && !MatchEngine::shuffle(b))
        b.generate();
}

int ScoreManager::threshold(int target, int stars) {
    auto &cfg = config();
    return qCeil(target * (stars == 3 ? cfg.star3 : stars == 2 ? cfg.star2 : cfg.star1));
}
