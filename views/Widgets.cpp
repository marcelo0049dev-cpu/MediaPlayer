#include "Widgets.h"

#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QShortcut>
#include <QStyle>
#include <QToolTip>
#include <QWheelEvent>

// ---------------------------------------------------------------- ClickSlider

ClickSlider::ClickSlider(Qt::Orientation o, QWidget *parent) : QSlider(o, parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
}

int ClickSlider::valueAt(const QPoint &pos) const {
    constexpr int handleHalf = 7;
    const int span = qMax(1, width() - 2 * handleHalf);
    return QStyle::sliderValueFromPosition(minimum(), maximum(), pos.x() - handleHalf, span);
}

void ClickSlider::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton || orientation() != Qt::Horizontal) {
        QSlider::mousePressEvent(e);
        return;
    }
    m_dragging = true;
    setSliderDown(true);
    const int v = valueAt(e->position().toPoint());
    setValue(v);
    emit sliderMoved(v);
    e->accept();
}

void ClickSlider::mouseMoveEvent(QMouseEvent *e) {
    if (!m_dragging) {
        if (m_hover && maximum() > minimum())
            QToolTip::showText(e->globalPosition().toPoint() + QPoint(0, -34), m_hover(valueAt(e->position().toPoint())), this);
        QSlider::mouseMoveEvent(e);
        return;
    }
    const int v = valueAt(e->position().toPoint());
    if (v != value()) {
        setValue(v);
        emit sliderMoved(v);
    }
    e->accept();
}

void ClickSlider::mouseReleaseEvent(QMouseEvent *e) {
    if (!m_dragging) {
        QSlider::mouseReleaseEvent(e);
        return;
    }
    m_dragging = false;
    setSliderDown(false);
    e->accept();
}

void ClickSlider::leaveEvent(QEvent *e) {
    QToolTip::hideText();
    QSlider::leaveEvent(e);
}

void ClickSlider::wheelEvent(QWheelEvent *e) {
    if (m_wheel)
        QSlider::wheelEvent(e);
    else
        e->ignore();
}

// ---------------------------------------------------------------- ElidedLabel

ElidedLabel::ElidedLabel(QWidget *parent) : QLabel(parent) {
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
}

void ElidedLabel::setFullText(const QString &text) {
    m_full = text;
    setToolTip(text);
    updateElide();
}

QSize ElidedLabel::minimumSizeHint() const {
    return QSize(0, QLabel::minimumSizeHint().height());
}

void ElidedLabel::resizeEvent(QResizeEvent *e) {
    QLabel::resizeEvent(e);
    updateElide();
}

void ElidedLabel::changeEvent(QEvent *e) {
    QLabel::changeEvent(e);
    if (e->type() == QEvent::FontChange || e->type() == QEvent::StyleChange)
        updateElide();
}

void ElidedLabel::updateElide() {
    const QString shown = fontMetrics().elidedText(m_full, Qt::ElideRight, qMax(0, width()));
    if (shown != text())
        QLabel::setText(shown);
}

// ---------------------------------------------------------------------- Toast

Toast::Toast(QWidget *parent) : QLabel(parent) {
    setObjectName("toast");
    setAlignment(Qt::AlignCenter);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &QWidget::hide);
    hide();
}

void Toast::showMessage(const QString &text, int ms) {
    setText(text);
    adjustSize();
    reposition();
    show();
    raise();
    m_timer.start(ms);
}

void Toast::reposition() {
    if (!parentWidget())
        return;
    const int maxW = qMax(120, parentWidget()->width() - 48);
    if (width() > maxW)
        resize(maxW, height());
    move((parentWidget()->width() - width()) / 2, 72);
}

// --------------------------------------------------------- ClickableVideoWidget

ClickableVideoWidget::ClickableVideoWidget(QWidget *parent) : QVideoWidget(parent) {
    setMouseTracking(true);
    m_clickTimer.setSingleShot(true);
    connect(&m_clickTimer, &QTimer::timeout, this, &ClickableVideoWidget::clicked);
}

void ClickableVideoWidget::mousePressEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton)
        m_clickTimer.start(QApplication::doubleClickInterval());
    QVideoWidget::mousePressEvent(e);
}

void ClickableVideoWidget::mouseDoubleClickEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton) {
        m_clickTimer.stop();
        emit doubleClicked();
    }
    QVideoWidget::mouseDoubleClickEvent(e);
}

// ------------------------------------------------------------------- helpers

void addShortcut(QWidget *parent, const QKeySequence &keys, const std::function<void()> &fn) {
    auto *sc = new QShortcut(keys, parent);
    sc->setContext(Qt::WindowShortcut);
    QObject::connect(sc, &QShortcut::activated, parent, fn);
}

QString formatTime(qint64 ms) {
    if (ms < 0)
        ms = 0;
    const qint64 total = ms / 1000;
    const int h = int(total / 3600);
    const int m = int((total / 60) % 60);
    const int s = int(total % 60);
    if (h > 0)
        return QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
    return QStringLiteral("%1:%2").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}
