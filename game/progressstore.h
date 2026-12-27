#ifndef PROGRESSSTORE_H
#define PROGRESSSTORE_H

#include <QString>

// 本地通关进度存取：exe 同目录的 progress.json（纯文本 JSON，运行中可手动查看/修改）。
// 步数模式和限时模式各记各的进度，互不影响。文件结构（只记录已通关的关卡）：
// {
//     "levels": {
//         "1": { "cleared": true, "stars": 2, "bestScore": 4200 }
//     },
//     "timedLevels": {
//         "1": { "cleared": true, "stars": 3, "bestScore": 4800 }
//     }
// }
// "levels" 是步数模式（旧进度文件只有这一节，照常读取），"timedLevels" 是限时模式。
// 解锁规则：第 1 关恒可玩；第 N 关（N>1）需要同模式的第 N-1 关已通关。
// 首次运行没有文件 = 一关未过；文件缺失、内容损坏或字段非法都退回默认值，不会崩。
class ProgressStore
{
public:
    // 模式：决定读写 progress.json 里的哪一节进度
    enum class Mode
    {
        Moves, // 步数模式 → "levels"
        Timed  // 限时模式 → "timedLevels"
    };

    struct Result {
        int stars = 0, bestScore = 0;
    };
    static Result result(Mode mode, int level);
    static bool isCleared(Mode mode, int level);   // 第 level 关是否已通关
    static bool isUnlocked(Mode mode, int level);  // 第 level 关是否可选（第 1 关恒解锁，其余要同模式前一关已通关）
    static bool markCleared(Mode mode, int level, int stars,
                            int finalScore); // 记录通关（同一关保留更高的星数与最高分）并立刻写盘
    static void reload();             // 丢弃内存缓存，重新从 progress.json 读取
    static QString filePath();        // progress.json 完整路径（exe 同目录）
};
#endif // PROGRESSSTORE_H
