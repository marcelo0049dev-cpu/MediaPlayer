#ifndef MEDIAPLAYER_AUDIOVIEW_H
#define MEDIAPLAYER_AUDIOVIEW_H

#include <QList>
#include <QWidget>

#include "ControllsBar.h"
#include "MediaEngine.h"
#include "PlaylistWidget.h"
#include "WaveCircleWidget.h"
#include "Widgets.h"
#include <QPushButton>

class QAction;
class QStackedWidget;

class AudioView : public QWidget {
    Q_OBJECT
public:
    explicit AudioView(QWidget *parent = nullptr);

    MediaEngine *engine() const { return m_engine; }
    void leave();
    void showVisualizer(bool visual);
    void setWindowActions(const QList<QAction *> &actions) { m_windowActions = actions; }
    // Compact layout for the mini window: visualizer + controls only.
    void setCompact(bool on);

signals:
    void backRequested();

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    void buildUi();
    void wire();
    void addShortcuts();
    void importFiles();
    void refreshPlaylist();
    void refreshTrack();
    void showMoreMenu();

    MediaEngine *m_engine;
    ControllsBar *m_bar;
    PlaylistWidget *m_playlist;
    WaveCircleWidget *m_wave;
    Toast *m_toast;
    QStackedWidget *m_pages;
    QWidget *m_header;
    QPushButton *m_btnBack;
    QPushButton *m_btnToggle;
    ElidedLabel *m_lblTrack;
    ElidedLabel *m_lblArtist;
    QList<QAction *> m_windowActions;
    bool m_visual = true;
    bool m_compact = false;
};

#endif // MEDIAPLAYER_AUDIOVIEW_H
