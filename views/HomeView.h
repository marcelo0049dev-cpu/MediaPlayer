#ifndef MEDIAPLAYER_HOMEVIEW_H
#define MEDIAPLAYER_HOMEVIEW_H

#include <QString>
#include <QVariantAnimation>
#include <QWidget>

#include "Icons.h"

// Big clickable card used on the start screen.
class ChoiceCard : public QWidget {
    Q_OBJECT
public:
    ChoiceCard(Icons::Id icon, const QString &title, const QString &subtitle, const QString &hint,
               QWidget *parent = nullptr);
    QSize sizeHint() const override { return QSize(320, 360); }

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *e) override;
    void enterEvent(QEnterEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    void animateTo(qreal v);

    Icons::Id m_icon;
    QString m_title, m_subtitle, m_hint;
    qreal m_hover = 0;
    QVariantAnimation m_anim;
};

class HomeView : public QWidget {
    Q_OBJECT
public:
    explicit HomeView(QWidget *parent = nullptr);

signals:
    void videoRequested();
    void audioRequested();
    void preferencesRequested();
    void shortcutsRequested();
    void aboutRequested();
};

#endif // MEDIAPLAYER_HOMEVIEW_H
