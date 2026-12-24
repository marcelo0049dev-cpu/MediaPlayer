#include "Icons.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace Icons {
namespace {

QPen strokePen(const QColor &c, qreal w = 2.0) {
    return QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

void fillMode(QPainter &p, const QColor &c) {
    p.setPen(strokePen(c, 1.6)); // thin round-joined outline softens filled corners
    p.setBrush(c);
}

void lineMode(QPainter &p, const QColor &c, qreal w = 2.0) {
    p.setPen(strokePen(c, w));
    p.setBrush(Qt::NoBrush);
}

void triangle(QPainter &p, QPointF a, QPointF b, QPointF c) {
    QPainterPath path;
    path.moveTo(a);
    path.lineTo(b);
    path.lineTo(c);
    path.closeSubpath();
    p.drawPath(path);
}

void chevron(QPainter &p, QPointF a, QPointF b, QPointF c) {
    QPainterPath path;
    path.moveTo(a);
    path.lineTo(b);
    path.lineTo(c);
    p.drawPath(path);
}

void speaker(QPainter &p, const QColor &c) {
    fillMode(p, c);
    QPainterPath path;
    path.moveTo(4, 9.5);
    path.lineTo(8, 9.5);
    path.lineTo(12.5, 5.5);
    path.lineTo(12.5, 18.5);
    path.lineTo(8, 14.5);
    path.lineTo(4, 14.5);
    path.closeSubpath();
    p.drawPath(path);
}

void drawNext(QPainter &p, const QColor &c) {
    fillMode(p, c);
    triangle(p, {5.5, 6}, {15.5, 12}, {5.5, 18});
    p.drawRoundedRect(QRectF(16.5, 6, 2.5, 12), 1, 1);
}

void drawSeekForward(QPainter &p, const QColor &c) {
    fillMode(p, c);
    triangle(p, {3, 6.5}, {11.5, 12}, {3, 17.5});
    triangle(p, {12, 6.5}, {20.5, 12}, {12, 17.5});
}

void drawRepeat(QPainter &p, const QColor &c) {
    lineMode(p, c);
    QPainterPath a;
    a.moveTo(4, 12);
    a.lineTo(4, 10);
    a.quadTo(4, 7, 7, 7);
    a.lineTo(19, 7);
    p.drawPath(a);
    chevron(p, {16.5, 4.5}, {19.5, 7}, {16.5, 9.5});
    QPainterPath b;
    b.moveTo(20, 12);
    b.lineTo(20, 14);
    b.quadTo(20, 17, 17, 17);
    b.lineTo(5, 17);
    p.drawPath(b);
    chevron(p, {7.5, 14.5}, {4.5, 17}, {7.5, 19.5});
}

void draw(QPainter &p, Id id, const QColor &c) {
    p.setPen(Qt::NoPen);
    p.setBrush(c);

    switch (id) {
    case Id::Play:
        fillMode(p, c);
        triangle(p, {8, 5.5}, {19, 12}, {8, 18.5});
        break;
    case Id::Pause:
        fillMode(p, c);
        p.drawRoundedRect(QRectF(6.5, 5, 3.8, 14), 1.2, 1.2);
        p.drawRoundedRect(QRectF(13.7, 5, 3.8, 14), 1.2, 1.2);
        break;
    case Id::Stop:
        fillMode(p, c);
        p.drawRoundedRect(QRectF(6, 6, 12, 12), 2.5, 2.5);
        break;
    case Id::Next:
        drawNext(p, c);
        break;
    case Id::Previous:
        p.translate(24, 0);
        p.scale(-1, 1);
        drawNext(p, c);
        break;
    case Id::SeekForward:
        drawSeekForward(p, c);
        break;
    case Id::SeekBack:
        p.translate(24, 0);
        p.scale(-1, 1);
        drawSeekForward(p, c);
        break;
    case Id::Volume:
        speaker(p, c);
        lineMode(p, c);
        p.drawArc(QRectF(9, 8, 8, 8), -45 * 16, 90 * 16);
        p.drawArc(QRectF(6, 5, 14, 14), -45 * 16, 90 * 16);
        break;
    case Id::Mute:
        speaker(p, c);
        lineMode(p, c);
        p.drawLine(QPointF(16, 9.5), QPointF(21, 14.5));
        p.drawLine(QPointF(21, 9.5), QPointF(16, 14.5));
        break;
    case Id::Shuffle: {
        lineMode(p, c);
        QPainterPath a;
        a.moveTo(3, 7);
        a.lineTo(7, 7);
        a.cubicTo(11, 7, 12, 17, 16, 17);
        a.lineTo(20, 17);
        p.drawPath(a);
        chevron(p, {17.5, 14.5}, {20, 17}, {17.5, 19.5});
        QPainterPath b;
        b.moveTo(3, 17);
        b.lineTo(7, 17);
        b.cubicTo(11, 17, 12, 7, 16, 7);
        b.lineTo(20, 7);
        p.drawPath(b);
        chevron(p, {17.5, 4.5}, {20, 7}, {17.5, 9.5});
        break;
    }
    case Id::Repeat:
        drawRepeat(p, c);
        break;
    case Id::RepeatOne:
        drawRepeat(p, c);
        lineMode(p, c, 1.6);
        chevron(p, {10.8, 10.9}, {12.2, 9.8}, {12.2, 14.4});
        break;
    case Id::Folder: {
        lineMode(p, c);
        QPainterPath path;
        path.moveTo(3.5, 6.5);
        path.lineTo(9, 6.5);
        path.lineTo(11, 8.5);
        path.lineTo(20.5, 8.5);
        path.lineTo(20.5, 18.5);
        path.lineTo(3.5, 18.5);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Id::Playlist:
        lineMode(p, c);
        p.drawLine(QPointF(4, 6.5), QPointF(20, 6.5));
        p.drawLine(QPointF(4, 11.5), QPointF(20, 11.5));
        p.drawLine(QPointF(4, 17.5), QPointF(10.5, 17.5));
        fillMode(p, c);
        triangle(p, {14, 14.5}, {20, 17.5}, {14, 20.5});
        break;
    case Id::Back:
        lineMode(p, c, 2.4);
        chevron(p, {14.5, 5.5}, {8, 12}, {14.5, 18.5});
        break;
    case Id::Close:
        lineMode(p, c, 2.2);
        p.drawLine(QPointF(7, 7), QPointF(17, 17));
        p.drawLine(QPointF(17, 7), QPointF(7, 17));
        break;
    case Id::Visualizer: {
        fillMode(p, c);
        p.drawEllipse(QPointF(12, 12), 2.6, 2.6);
        lineMode(p, c, 1.8);
        QPainterPath ring;
        for (int i = 0; i <= 72; ++i) {
            const qreal a = i * 2 * M_PI / 72;
            const qreal r = 7.2 + 1.3 * qSin(5 * a);
            const QPointF pt(12 + r * qCos(a), 12 + r * qSin(a));
            i == 0 ? ring.moveTo(pt) : ring.lineTo(pt);
        }
        p.drawPath(ring);
        break;
    }
    case Id::Video:
        lineMode(p, c);
        p.drawRoundedRect(QRectF(3, 5.5, 18, 13), 3, 3);
        fillMode(p, c);
        triangle(p, {10, 9}, {15, 12}, {10, 15});
        break;
    case Id::Music:
        fillMode(p, c);
        p.drawEllipse(QPointF(7.5, 17.5), 3, 2.4);
        p.drawEllipse(QPointF(16.5, 15.5), 3, 2.4);
        lineMode(p, c, 1.9);
        p.drawLine(QPointF(10.4, 17), QPointF(10.4, 6.5));
        p.drawLine(QPointF(19.4, 15), QPointF(19.4, 4.5));
        fillMode(p, c);
        triangle(p, {10.4, 6.5}, {19.4, 4.5}, {19.4, 7.5});
        triangle(p, {10.4, 6.5}, {10.4, 9.2}, {19.4, 7.5});
        break;
    case Id::More:
        fillMode(p, c);
        p.drawEllipse(QPointF(5, 12), 1.9, 1.9);
        p.drawEllipse(QPointF(12, 12), 1.9, 1.9);
        p.drawEllipse(QPointF(19, 12), 1.9, 1.9);
        break;
    case Id::Fullscreen:
        lineMode(p, c, 2.0);
        chevron(p, {4, 9}, {4, 4}, {9, 4});
        chevron(p, {15, 4}, {20, 4}, {20, 9});
        chevron(p, {20, 15}, {20, 20}, {15, 20});
        chevron(p, {9, 20}, {4, 20}, {4, 15});
        break;
    }
}

} // namespace

void paint(QPainter &p, Id id, const QRectF &rect, const QColor &color) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.translate(rect.topLeft());
    p.scale(rect.width() / 24.0, rect.height() / 24.0);
    draw(p, id, color);
    p.restore();
}

QPixmap pixmap(Id id, const QColor &color, int size, qreal dpr) {
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    paint(p, id, QRectF(0, 0, size, size), color);
    return pm;
}

QIcon make(Id id, const QColor &normal, const QColor &checked) {
    constexpr int px = 96;
    auto render = [&](const QColor &c) {
        QPixmap pm(px, px);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        paint(p, id, QRectF(0, 0, px, px), c);
        return pm;
    };

    QIcon icon;
    icon.addPixmap(render(normal), QIcon::Normal, QIcon::Off);
    icon.addPixmap(render(normal.lighter(125)), QIcon::Active, QIcon::Off);
    QColor disabled = normal;
    disabled.setAlphaF(0.35);
    icon.addPixmap(render(disabled), QIcon::Disabled, QIcon::Off);
    if (checked.isValid()) {
        icon.addPixmap(render(checked), QIcon::Normal, QIcon::On);
        icon.addPixmap(render(checked.lighter(120)), QIcon::Active, QIcon::On);
    }
    return icon;
}

QPixmap appPixmap(int size) {
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, QColor(0x7c, 0x3a, 0xed));
    g.setColorAt(1, QColor(0x2e, 0x10, 0x65));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
    paint(p, Id::Visualizer, QRectF(size * 0.14, size * 0.14, size * 0.72, size * 0.72), QColor(0xf3, 0xec, 0xff));
    return pm;
}

QIcon appIcon() {
    QIcon icon;
    for (int size : {16, 32, 48, 64, 128, 256, 512})
        icon.addPixmap(appPixmap(size));
    return icon;
}

} // namespace Icons
