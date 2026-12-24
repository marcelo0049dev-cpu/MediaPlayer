#ifndef MEDIAPLAYER_WIDGETS_H
#define MEDIAPLAYER_WIDGETS_H

#include <QKeySequence>
#include <QLabel>
#include <QSlider>
#include <QTimer>
#include <QVideoWidget>
#include <functional>

class QMouseEvent;
class QWheelEvent;

// Slider that jumps to the clicked position and can be dragged from anywhere.
class ClickSlider : public QSlider {
    Q_OBJECT
public:
    explicit ClickSlider(Qt::Orientation o, QWidget *parent = nullptr);
    void setWheelEnabled(bool enabled) { m_wheel = enabled; }
    // When set, hovering shows a tooltip with the text for the value under the cursor.
    void setHoverFormatter(std::function<QString(int)> f) { m_hover = std::move(f); }

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    int valueAt(const QPoint &pos) const;
    bool m_dragging = false;
    bool m_wheel = true;
    std::function<QString(int)> m_hover;
};

// Label that elides its text with "…" instead of forcing the layout wider.
class ElidedLabel : public QLabel {
    Q_OBJECT
public:
    explicit ElidedLabel(QWidget *parent = nullptr);
    void setFullText(const QString &text);
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *e) override;
    void changeEvent(QEvent *e) override;

private:
    void updateElide();
    QString m_full;
};

// Small message pill shown at the top of a view.
class Toast : public QLabel {
    Q_OBJECT
public:
    explicit Toast(QWidget *parent);
    void showMessage(const QString &text, int ms = 2600);
    void reposition();

private:
    QTimer m_timer;
};

// Video surface that reports single and double clicks (the single click is
// delayed so that a double click does not also toggle playback).
class ClickableVideoWidget : public QVideoWidget {
    Q_OBJECT
public:
    explicit ClickableVideoWidget(QWidget *parent = nullptr);

signals:
    void clicked();
    void doubleClicked();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;

private:
    QTimer m_clickTimer;
};

// Registers a window-wide shortcut owned by `parent`; it only fires while
// `parent` is visible, so hidden views never react.
void addShortcut(QWidget *parent, const QKeySequence &keys, const std::function<void()> &fn);

QString formatTime(qint64 ms);

#endif // MEDIAPLAYER_WIDGETS_H
