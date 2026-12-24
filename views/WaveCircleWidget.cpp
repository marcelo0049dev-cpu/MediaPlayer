#include "WaveCircleWidget.h"

#include <QConicalGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

#include "Theme.h"

namespace {
QColor mix(const QColor &a, const QColor &b, qreal t) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}
} // namespace

WaveCircleWidget::WaveCircleWidget(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &WaveCircleWidget::tick);
}

void WaveCircleWidget::setCover(const QImage &img) {
    if (img.isNull()) {
        m_cover = QPixmap();
        return;
    }
    const int side = 360;
    m_cover = QPixmap::fromImage(img.scaled(side, side, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
}

void WaveCircleWidget::setLevel(qreal level) {
    m_extLevel = level;
    m_levelClock.start();
}

void WaveCircleWidget::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    m_clock.restart();
    m_timer.start();
}

void WaveCircleWidget::hideEvent(QHideEvent *e) {
    QWidget::hideEvent(e);
    m_timer.stop(); // no CPU use while the playlist page is shown
}

void WaveCircleWidget::tick() {
    const qreal dt = qMin(0.1, m_clock.restart() / 1000.0);
    m_time += dt;
    m_energy += (m_target - m_energy) * qMin(1.0, dt * 2.5);
    m_phase += dt * (0.35 + 1.1 * m_energy);
    // Pseudo-beat: a few incommensurate sines look organic enough.
    const qreal beat = 0.5 + 0.5 * qSin(m_time * 5.3) * qSin(m_time * 2.1 + 1.0);
    const qreal wobble = 0.5 + 0.5 * qSin(m_time * 1.3 + 0.4 * qSin(m_time * 7.1));
    if (m_levelClock.isValid() && m_levelClock.elapsed() < 250) {
        m_extSmoothed += (m_extLevel - m_extSmoothed) * (m_extLevel > m_extSmoothed ? 0.6 : 0.12);
        m_pulse = qMin(1.0, m_extSmoothed * 1.4);
    } else {
        m_extSmoothed *= 0.9;
        m_pulse = m_energy * (0.35 * beat + 0.65 * wobble);
    }
    update();
}

void WaveCircleWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QPointF c(width() / 2.0, height() / 2.0);
    const qreal side = qMin(width(), height());
    const qreal R = side * 0.24;

    // Soft background glow.
    QRadialGradient glow(c, side * 0.52);
    glow.setColorAt(0.0, QColor(139, 92, 246, int(50 + 70 * m_energy)));
    glow.setColorAt(0.55, QColor(88, 28, 135, int(18 + 22 * m_energy)));
    glow.setColorAt(1.0, QColor(88, 28, 135, 0));
    p.fillRect(rect(), glow);

    // Slowly rotating bright arc around everything.
    {
        QConicalGradient cg(c, -m_phase * 40.0);
        cg.setColorAt(0.0, QColor(217, 70, 239, 0));
        cg.setColorAt(0.35, QColor(167, 139, 250, 30));
        cg.setColorAt(0.5, QColor(217, 70, 239, int(150 + 80 * m_energy)));
        cg.setColorAt(0.52, QColor(217, 70, 239, 0));
        cg.setColorAt(1.0, QColor(217, 70, 239, 0));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QBrush(cg), 3.0, Qt::SolidLine, Qt::RoundCap));
        p.drawEllipse(c, R * 1.78, R * 1.78);
    }

    // Orbiting dots.
    {
        constexpr int dots = 56;
        p.setPen(Qt::NoPen);
        for (int i = 0; i < dots; ++i) {
            const qreal a = i * 2 * M_PI / dots + m_phase * 0.45;
            const qreal wave = 0.5 + 0.5 * qSin(i * 0.55 + m_time * 3.0);
            const qreal r = R * 1.6 + 6 * m_pulse * wave;
            const qreal size = 1.2 + 2.0 * wave * (0.4 + m_energy);
            QColor col = mix(Theme::accent, Theme::magenta, wave);
            col.setAlphaF(0.25 + 0.55 * wave * (0.4 + 0.6 * m_energy));
            p.setBrush(col);
            p.drawEllipse(c + QPointF(r * qCos(a), r * qSin(a)), size, size);
        }
    }

    // Album art, slowly spinning like a record.
    if (!m_cover.isNull()) {
        const qreal cr = R * (0.84 + 0.03 * m_pulse);
        p.save();
        QPainterPath clip;
        clip.addEllipse(c, cr, cr);
        p.setClipPath(clip);
        p.translate(c);
        p.rotate(m_phase * 6.0);
        p.drawPixmap(QRectF(-cr, -cr, 2 * cr, 2 * cr), m_cover, QRectF(m_cover.rect()));
        p.restore();
        QRadialGradient shade(c, cr);
        shade.setColorAt(0.0, QColor(10, 4, 24, 0));
        shade.setColorAt(1.0, QColor(10, 4, 24, 110));
        p.setPen(Qt::NoPen);
        p.setBrush(shade);
        p.drawEllipse(c, cr, cr);
    }

    // Wavy rings.
    constexpr int layers = 6;
    constexpr int steps = 180;
    for (int l = 0; l < layers; ++l) {
        const qreal t = l / qreal(layers - 1);
        const qreal baseR = R * (0.9 + 0.1 * l) + R * 0.06 * m_pulse * (l % 2 ? 1 : -1);
        const qreal amp = R * (0.04 + 0.2 * m_pulse + 0.03 * m_energy) * (0.6 + 0.4 * t);
        const qreal dir = (l % 2) ? 1.0 : -1.0;

        QPainterPath path;
        for (int i = 0; i <= steps; ++i) {
            const qreal a = i * 2 * M_PI / steps;
            const qreal w = 0.55 * qSin(3 * a + dir * m_phase * (1.2 + 0.25 * l) + l)
                          + 0.30 * qSin(5 * a - dir * m_phase * (0.9 + 0.2 * l) + l * 1.7)
                          + 0.15 * qSin(8 * a + dir * m_phase * 1.7 + l * 0.6);
            const qreal r = baseR + amp * w;
            const QPointF pt = c + QPointF(r * qCos(a), r * qSin(a));
            i == 0 ? path.moveTo(pt) : path.lineTo(pt);
        }

        QColor col = t < 0.5 ? mix(Theme::indigo, Theme::accent, t * 2) : mix(Theme::accent, Theme::magenta, (t - 0.5) * 2);

        if (l == 0 && m_cover.isNull()) { // translucent core
            QRadialGradient fill(c, baseR + amp);
            fill.setColorAt(0.0, QColor(124, 58, 237, int(70 + 60 * m_energy)));
            fill.setColorAt(1.0, QColor(76, 29, 149, 20));
            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawPath(path);
        }

        p.setBrush(Qt::NoBrush);
        col.setAlpha(int(40 + 20 * m_energy));
        p.setPen(QPen(col, 7.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path); // glow pass
        col.setAlpha(int(230 - 22 * l));
        p.setPen(QPen(col, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    }

    if (!m_cover.isNull())
        return;

    // Bright centre.
    QRadialGradient core(c, R * 0.5);
    core.setColorAt(0.0, QColor(243, 236, 255, int(170 + 70 * m_pulse)));
    core.setColorAt(0.4, QColor(167, 139, 250, 90));
    core.setColorAt(1.0, QColor(124, 58, 237, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(core);
    p.drawEllipse(c, R * (0.5 + 0.08 * m_pulse), R * (0.5 + 0.08 * m_pulse));
}
