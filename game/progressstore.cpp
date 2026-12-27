#include "progressstore.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSaveFile>

namespace {
struct LevelRecord {
    int stars = 0;
    int bestScore = 0;
};

struct Store {
    bool loaded = false;
    // 下标 = ProgressStore::Mode 的值：0 步数模式、1 限时模式；只存已通关的关卡（未通关等于没有记录）
    QMap<int, LevelRecord> cleared[2];
};

Store &store() {
    static Store s;
    return s;
}

int modeIndex(ProgressStore::Mode mode) {
    return mode == ProgressStore::Mode::Timed ? 1 : 0;
}

// 解析 progress.json 里某一节的关卡表（"levels" 或 "timedLevels"），任何非法项直接跳过
void loadSection(const QJsonObject &root, const char *key, QMap<int, LevelRecord> &cleared) {
    cleared.clear();
    const QJsonObject levels = root.value(QLatin1String(key)).toObject();
    for (auto it = levels.constBegin(); it != levels.constEnd(); ++it) {
        bool ok = false;
        const int level = it.key().toInt(&ok);
        if (!ok || level < 1)
            continue;
        const QJsonObject obj = it.value().toObject();
        if (!obj.value(QStringLiteral("cleared")).toBool(false))
            continue;
        LevelRecord rec;
        rec.stars = qBound(0, obj.value(QStringLiteral("stars")).toInt(0), 3);
        rec.bestScore = qMax(0, obj.value(QStringLiteral("bestScore")).toInt(0));
        cleared.insert(level, rec);
    }
}

// 从 progress.json 重新构建内存表：清空后分两节解析
void load(Store &s) {
    s.cleared[0].clear();
    s.cleared[1].clear();
    s.loaded = true;
    QFile file(ProgressStore::filePath());
    if (!file.open(QIODevice::ReadOnly))
        return; // 还没有 progress.json：当作一关都没过
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    loadSection(doc.object(), "levels", s.cleared[0]);
    loadSection(doc.object(), "timedLevels", s.cleared[1]);
}

void ensureLoaded() {
    if (!store().loaded)
        load(store());
}

// 一节的关卡表转 JSON 对象（没通关的一节就是空对象）
QJsonObject sectionToJson(const QMap<int, LevelRecord> &cleared) {
    QJsonObject levels;
    for (auto it = cleared.constBegin(); it != cleared.constEnd(); ++it) {
        QJsonObject rec;
        rec.insert(QStringLiteral("cleared"), true);
        rec.insert(QStringLiteral("stars"), it->stars);
        rec.insert(QStringLiteral("bestScore"), it->bestScore);
        levels.insert(QString::number(it.key()), rec);
    }
    return levels;
}

// 全量写回（两节都写）：QSaveFile 先写临时文件再原子替换，写一半崩了也不会留下半截 JSON
bool save() {
    const Store &s = store();
    QJsonObject root;
    root.insert(QStringLiteral("levels"), sectionToJson(s.cleared[0]));
    root.insert(QStringLiteral("timedLevels"), sectionToJson(s.cleared[1]));
    QSaveFile file(ProgressStore::filePath());
    auto bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
} // namespace

QString ProgressStore::filePath() {
    return QCoreApplication::applicationDirPath() + QStringLiteral("/progress.json");
}

void ProgressStore::reload() {
    load(store());
}

bool ProgressStore::isCleared(Mode mode, int level) {
    ensureLoaded();
    return store().cleared[modeIndex(mode)].contains(level);
}

bool ProgressStore::isUnlocked(Mode mode, int level) {
    if (level == 1)
        return true; // 第一关永远可玩
    return level > 1 && isCleared(mode, level - 1);
}

bool ProgressStore::markCleared(Mode mode, int level, int stars, int finalScore) {
    if (level < 1)
        return false;
    ensureLoaded();
    LevelRecord &rec = store().cleared[modeIndex(mode)][level]; // 首次通关默认 0 星 0 分
    rec.stars = qMax(rec.stars, qBound(0, stars, 3));           // 重玩同一关只升不降
    rec.bestScore = qMax(rec.bestScore, finalScore);
    return save();
}

ProgressStore::Result ProgressStore::result(Mode mode, int level) {
    ensureLoaded();
    const auto record = store().cleared[modeIndex(mode)].value(level);
    return {record.stars, record.bestScore};
}
