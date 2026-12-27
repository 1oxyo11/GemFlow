#include "session.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QSaveFile>
#include <sstream>

QString Session::path(ModeId mode) {
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
           QString("/game-%1.json").arg(int(mode));
}

bool Session::save(const Snapshot &s) {
    QJsonArray cells;
    for (int i = 0; i < 64; i++)
        cells.append(QJsonArray{int(s.board.color(i)), int(s.board.power[i]), s.board.ice[i]});
    std::ostringstream stream;
    stream << s.board.rng;
    QJsonObject o{{"version", 1},     {"mode", int(s.mode)}, {"level", s.level},
                  {"score", s.score}, {"budget", s.budget},  {"rng", QString::fromStdString(stream.str())},
                  {"cells", cells}};
    auto bytes = QJsonDocument(o).toJson(QJsonDocument::Compact);
    QSaveFile file(path(s.mode));
    return QDir().mkpath(QFileInfo(file.fileName()).absolutePath()) && file.open(QIODevice::WriteOnly) &&
           file.write(bytes) == bytes.size() && file.commit();
}

std::optional<Snapshot> Session::load(ModeId mode) {
    QFile file(path(mode));
    if (!file.open(QIODevice::ReadOnly) || file.size() > 65536)
        return {};
    auto o = QJsonDocument::fromJson(file.readAll()).object();
    auto cells = o["cells"].toArray();
    if (o["version"].toInt() != 1 || o["mode"].toInt(-1) != int(mode) || cells.size() != 64)
        return {};
    Snapshot s{{}, mode, o["level"].toInt(), o["score"].toInt(-1), o["budget"].toInt(-1)};
    if (s.level < 1 || s.level > 6 || s.score < 0 || s.score > 1000000000 || s.budget < 0)
        return {};
    if (mode == ModeId::Casual) {
        if (s.budget || s.level != 1)
            return {};
    } else {
        bool timed = mode == ModeId::Timed;
        if (!s.budget ||
            s.budget > (timed ? ScoreManager::timedSeconds(s.level) * 1000LL
                              : ScoreManager::movesForLevel(s.level)) ||
            s.score >=
                (timed ? ScoreManager::timedTargetForLevel(s.level) : ScoreManager::targetForLevel(s.level)))
            return {};
    }
    bool ok = false;
    auto seed = o["rng"].toString().toUInt(&ok);
    if (!ok || seed < 1 || seed > std::minstd_rand::max())
        return {};
    s.board.rng.seed(seed);
    for (int i = 0; i < 64; i++) {
        auto cell = cells[i].toArray();
        if (cell.size() != 3)
            return {};
        int color = cell[0].toInt(-1), power = cell[1].toInt(-1), ice = cell[2].toInt(-1);
        if (color < 0 || color > 5 || power < 0 || power > 4 || ice < 0 || ice > 2)
            return {};
        s.board.put(i, GemType(color), Power(power));
        s.board.ice[i] = ice;
    }
    if (MatchEngine::hasMatch(s.board) || !MatchEngine::hasPossibleMove(s.board))
        return {};
    return s;
}
