#ifndef MEDIAPLAYER_CONTROLLSBAR_H
#define MEDIAPLAYER_CONTROLLSBAR_H

#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QWidget>

#include "Widgets.h"

// The "ControllsWidget": progress slider, transport buttons and volume.
class ControllsBar : public QWidget {
    Q_OBJECT
public:
    explicit ControllsBar(QWidget *parent = nullptr);

    QPushButton *btnPlayPause;
    QPushButton *btnPreviousMedia;
    QPushButton *btnNextMedia;
    QPushButton *btnSeekPrevious;
    QPushButton *btnSeekNext;
    QPushButton *btnStop;
    QPushButton *btnPlaylistVisibility;
    QPushButton *btnMute;
    QPushButton *btnImport;
    QPushButton *btnShuffle;
    QPushButton *btnRepeat;
    QPushButton *btnMore;

    QLabel *lblCurrentPosition;
    QLabel *lblDuration;

    ClickSlider *sliderCurrentProgress;
    ClickSlider *sliderVolume;

public slots:
    void setPlaying(bool playing);
    void setPosition(qint64 ms);
    void setDuration(qint64 ms);
    void setVolume(int percent);
    void setMuted(bool muted);
    void setShuffle(bool on);
    void setRepeat(int mode); // 0 = off, 1 = all, 2 = one
    void setPlaylistButtonVisible(bool visible);
    void setPlaylistChecked(bool checked);

signals:
    void playPauseClicked();
    void stopClicked();
    void nextClicked();
    void previousClicked();
    void seekBackClicked();
    void seekForwardClicked();
    void muteClicked();
    void importClicked();
    void repeatClicked();
    void moreClicked();
    void shuffleToggled(bool on);
    void playlistToggled(bool open);
    void seekRequested(qint64 ms);
    void volumeChanged(int percent);

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void refreshVolumeIcon();

    QIcon m_iconPlay, m_iconPause;
    int m_volume = 70;
    bool m_muted = false;
    qint64 m_lastSecond = -1;
};

#endif // MEDIAPLAYER_CONTROLLSBAR_H
