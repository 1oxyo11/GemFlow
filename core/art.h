#pragma once
#include <QPixmap>
#include <QPixmapCache>
#include <QImage>
#include <QPolygonF>
#include <cmath>
#include <QPushButton>

// 灰度线稿作为明度蒙版。纸、金属和珐琅分别着色，透明轮廓仍由原稿决定。
namespace Art {
inline void styleAction(QPushButton *button, QString title, bool primary) {
    button->setIcon({});
    button->setText(title);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedSize(104, 33);
    button->setStyleSheet(QString("QPushButton{background:%1;color:%2;border:2px solid "
                                  "#c89341;border-radius:12px;font-size:16px;font-weight:bold;} "
                                  "QPushButton:hover,QPushButton:focus{border-color:#ffbc44;} "
                                  "QPushButton:pressed{padding-top:3px;}")
                              .arg(primary ? "#146364" : "#fff0c5", primary ? "#fff6d4" : "#593715"));
}
inline QImage render(QImage source, const QString &name) {
    auto image = source.convertToFormat(QImage::Format_ARGB32);
    const bool board = name.contains("/board."), result = name.contains("result_");
    const bool lock = name.contains("locked") && !name.contains("unlocked");
    const bool unlocked = name.contains("unlocked");
    const bool mode = name.contains("mode_");
    const bool coin = lock || name.contains("unlocked") || name.contains("/icons/");
    const bool hud = name.contains("hud_plate");
    const bool banner = name.contains("banner"), dialog = name.contains("dialog");
    int stars = result ? name.section('_', -1).left(1).toInt() : 0;
    QColor accent("#219c9b");
    if (name.contains("timed") || name.contains("cancel"))
        accent = QColor("#da6052");
    if (name.contains("casual") || name.contains("fnq"))
        accent = QColor("#9364c7");
    if (name.contains("moves") || name.contains("back"))
        accent = QColor("#4187c1");
    if (lock)
        accent = QColor("#8188a4");
    // 三张结算稿共用 288×384 的设计坐标。按五角星和底座轮廓分色。
    const QPolygonF star{{0, -29}, {9, -11},  {29, -8}, {14, 6},   {19, 27},
                         {0, 17},  {-19, 27}, {-15, 6}, {-29, -8}, {-9, -11}};
    const QColor gold("#eaaa40"), paper("#fff1d3"), ink("#38263b");
    for (int y = 0; y < image.height(); ++y) {
        auto row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            auto pixel = row[x];
            if (!qAlpha(pixel))
                continue;
            double u = (x + .5) / image.width(), v = (y + .5) / image.height();
            double dx = std::abs(u - .5), dy = std::abs(v - .5);
            double radius = std::hypot(dx, dy);
            double light = qGray(pixel) / 255.;
            QColor dye = paper;
            // 圆角外框采用连续过渡；稿件中的阴影保留少量暖色反光。
            auto blend = [](QColor a, QColor b, double weight) {
                double t = qBound(0., weight, 1.);
                return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t,
                                        a.greenF() * (1 - t) + b.greenF() * t,
                                        a.blueF() * (1 - t) + b.blueF() * t);
            };
            if (hud) {
                double rim = std::hypot(qMax(0., dx - .326) * 3.5, dy);
                dye = blend(paper, gold, (rim - .32) * 22);
                dye = blend(dye, accent, (rim - .435) * 18);
            } else if (board) {
                if (qMax(dx, dy) > .46)
                    dye = qMax(dx, dy) > .481 ? gold : QColor("#398287");
                else
                    dye = ((int((u - .04) * 8.7) + int((v - .04) * 8.7)) % 2) ? QColor("#f0e0c8")
                                                                              : QColor("#fff2dc");
            } else if (result) {
                if (v > .26 && v < .49 && dx < .36) {
                    int slot = u < .39 ? 1 : u < .61 ? 2 : 3;
                    const double sx = u * 288 - (slot == 1 ? 81 : slot == 2 ? 144 : 206);
                    const double sy = v * 384 - (slot == 2 ? 135 : 142);
                    bool metal = star.containsPoint({sx, sy}, Qt::OddEvenFill) ||
                                 (sy >= 15 && sy < 40 && std::abs(sx) < (sy < 25 ? 6 : 18));
                    if (metal)
                        dye = slot <= stars ? QColor("#ffbf21") : QColor("#c2c7ce");
                    else if (slot <= stars)
                        dye = blend(paper, QColor("#ffdc78"), 1 - std::hypot(sx, sy) / 38.);
                } else if (v < .255) {
                    dye = blend(paper, gold, qMax(dx - .23, std::abs(v - .16) - .045) * 25);
                    if (dx > .295 && v < .17)
                        dye = blend(gold, accent, (dx - .295) * 18);
                } else {
                    double edge = qMax(dx / .38, (v - .5) / .409);
                    dye = blend(paper, accent, (edge - .985) * 32);
                    dye = blend(dye, gold, (edge - 1.065) * 16);
                }
            } else if (coin) {
                dye = radius > .34 && radius < .45 ? gold : accent;
                if (unlocked && radius < .33)
                    dye = paper;
                if (lock && dx < .16 && dy < .17)
                    dye = QColor("#c99e65");
            } else if (banner) {
                double edge = qMax(dx / .285, std::abs(v - .625) / .21);
                dye = blend(paper, gold, (edge - .85) * 6);
                dye = blend(dye, accent, (dx - .305) * 20);
                if (v < .45)
                    dye = blend(gold, paper, (.43 - v) * 8);
            } else if (dialog) {
                if (dx > .435 || dy > .40)
                    dye = gold;
                else if (dx > .4 || dy > .355)
                    dye = accent;
            } else {
                double edge = qMax(dx * 1.08, dy);
                QColor face = blend(paper, accent, mode ? .28 : .08);
                dye = blend(face, accent, (edge - .29) * 9);
                dye = blend(dye, gold, (edge - .41) * 14);
            }
            double gleam = .19 * std::pow(qMax(0., 1. - std::abs(v - .24) * 4.), 2);
            auto tone = [&](int base, int line) {
                double value = base * (1. - .13 * v) + gleam * (255 - base);
                return qBound(0, qRound(line + (value - line) * light + 13 * std::pow(light, 6)), 255);
            };
            row[x] = qRgba(tone(dye.red(), ink.red()), tone(dye.green(), ink.green()),
                           tone(dye.blue(), ink.blue()), qAlpha(pixel));
        }
    }
    return image;
}
inline QPixmap pix(const QString &name) {
    QPixmap out;
    auto key = "GemFlow:" + name;
    if (!QPixmapCache::find(key, &out)) {
        out = QPixmap::fromImage(render(QImage(name), name));
        QPixmapCache::insert(key, out);
    }
    return out;
}
} // namespace Art
