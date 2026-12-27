#pragma once
#include "scoremanager.h"
#include <optional>

enum class ModeId {
    Moves,
    Timed,
    Casual
};
struct Snapshot {
    GemBoard board;
    ModeId mode;
    int level, score;
    qint64 budget;
};

// 游标左右分别是已经执行、可重做的状态。回放只读此序列。
struct History {
    QVector<Snapshot> states;
    int cursor = -1;
    void record(Snapshot s) {
        states.resize(cursor + 1);
        states.append(s);
        if (states.size() > 256)
            states.removeFirst();
        cursor = states.size() - 1;
    }
};
namespace Session {
QString path(ModeId mode);
bool save(const Snapshot &s);
std::optional<Snapshot> load(ModeId mode);
} // namespace Session
