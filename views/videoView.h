#ifndef MEDIAPLAYER_VIDEOVIEW_H
#define MEDIAPLAYER_VIDEOVIEW_H

#include <QList>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

#include "ControllsBar.h"
#include "MediaEngine.h"
#include "PlaylistWidget.h"
#include "Subtitles.h"
#include "Widgets.h"

class QAction;
class QFrame;
class QStackedWidget;

class VideoView : public QWidget {
    Q_OBJECT
public:
    explicit VideoView(QWidget *parent = nullptr);
    ~VideoView() override;

    MediaEngine *engine() const { return m_engine; }
    // Called when the user navigates away: pauses and leaves fullscreen.
    void leave();
    // Window-level actions (always on top, mini mode, preferences…) appended to the "more" menu.
    void setWindowActions(const QList<QAction *> &actions) { m_windowActions = actions; }
    // Compact layout for the mini window: no header, no playlist.
    void setCompact(bool on);
    bool isFullscreen() const { return m_fullscreen; }

signals:
    void backRequested();

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;
    bool eventFilter(QObject *obj, QEvent *e) override;

private:
    void buildUi();
    void wire();
    void addShortcuts();
    void importFiles();
    void refreshPlaylist();
    void refreshTitle();
    void setPlaylistOpen(bool open);
    void applyLayoutMode();
    void toggleFullscreen();
    void wakeControls();
    void hideControls();
    void showMoreMenu();

    // subtitles
    void loadAdjacentSubtitle();
    void loadSubtitleFile();
    void clearExternalSubtitle();
    void setSubtitlesEnabled(bool on);
    void shiftSubtitles(qint64 deltaMs);
    void updateSubtitle(qint64 positionMs);
    void cycleAudioTrack();
    void cycleAspect();

    MediaEngine *m_engine;
    ControllsBar *m_bar;
    PlaylistWidget *m_playlist;
    ClickableVideoWidget *m_video;
    SubtitleOverlay *m_sub;
    Toast *m_toast;

    QWidget *m_header;
    QPushButton *m_btnBack;
    QPushButton *m_btnFullscreen;
    ElidedLabel *m_lblTitle;
    QWidget *m_content;
    QStackedWidget *m_stack;
    QFrame *m_frame;
    QFrame *m_panel;

    QVariantAnimation *m_panelAnim;
    QTimer m_hideTimer;
    QList<QAction *> m_windowActions;

    SubtitleTrack m_ext;       // external .srt/.vtt currently in use
    QString m_embeddedText;    // text of the embedded track (from the video sink)
    bool m_subsOn = true;
    int m_aspect = 0;
    bool m_panelOpen = true;
    bool m_fullscreen = false;
    bool m_compact = false;
};

#endif // MEDIAPLAYER_VIDEOVIEW_H
