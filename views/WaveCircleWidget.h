#ifndef MEDIAPLAYER_WAVECIRCLEWIDGET_H
#define MEDIAPLAYER_WAVECIRCLEWIDGET_H

#include <QElapsedTimer>
#include <QImage>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

// Animated, rotating wavy-circle effect that replaces the video surface in
// the audio view. It calms down when paused and "breathes" while playing.
class WaveCircleWidget : public QWidget {
    Q_OBJECT
public:
    explicit WaveCircleWidget(QWidget *parent = nullptr);

    void setActive(bool playing) { m_target = playing ? 1.0 : 0.12; }
    // Album art shown inside the circle (null image = none).
    void setCover(const QImage &img);
    // Real audio level 0..1. While levels keep arriving they drive the pulse.
    void setLevel(qreal level);
    QSize minimumSizeHint() const override { return QSize(220, 220); }
    QSize sizeHint() const override { return QSize(460, 460); }

protected:
    void paintEvent(QPaintEvent *e) override;
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private:
    void tick();

    QTimer m_timer;
    QElapsedTimer m_clock;
    qreal m_time = 0;   // wall time, drives the pulse
    qreal m_phase = 0;  // rotation phase, runs faster with energy
    qreal m_energy = 0.12;
    qreal m_target = 0.12;
    qreal m_pulse = 0;
    qreal m_extLevel = 0;
    qreal m_extSmoothed = 0;
    QElapsedTimer m_levelClock;
    QPixmap m_cover;
};

#endif // MEDIAPLAYER_WAVECIRCLEWIDGET_H
