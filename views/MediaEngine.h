#ifndef MEDIAPLAYER_MEDIAENGINE_H
#define MEDIAPLAYER_MEDIAENGINE_H

#include <QAudioOutput>
#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QList>
#include <QMediaPlayer>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVector>
#include <functional>

class QWidget;
class ControllsBar;
class QMediaDevices;
class QAudioBuffer;
class QAudioBufferOutput;

enum class MediaKind { Video, Audio };

namespace MediaFiles {
QStringList extensions(MediaKind kind);
QString dialogFilter(MediaKind kind);
bool isSupported(const QString &path, MediaKind kind);
bool isUrl(const QString &entry);
// "Faixa 2" < "Faixa 10"; case-insensitive; independent of ICU/locale support.
int naturalCompare(const QString &a, const QString &b);
QUrl toUrl(const QString &entry);
// Accepts files, folders (recursive) and URLs; returns supported entries in natural order.
QStringList collect(const QList<QUrl> &urls, MediaKind kind);
QStringList openDialog(QWidget *parent, MediaKind kind);
} // namespace MediaFiles

// Playlist + player logic shared by the video and audio views.
class MediaEngine : public QObject {
    Q_OBJECT
public:
    enum class Repeat { Off, All, One };
    struct TrackInfo {
        int index = -1;
        QString label;
    };

    explicit MediaEngine(MediaKind kind, QObject *parent = nullptr);
    ~MediaEngine() override;

    MediaKind kind() const { return m_kind; }
    QMediaPlayer *player() const { return m_player; }
    const QStringList &files() const { return m_files; }
    int currentIndex() const { return m_index; }
    QString currentPath() const;
    bool isPlaying() const;
    bool isMuted() const { return m_audio->isMuted(); }
    int volume() const { return m_volume; }
    bool shuffle() const { return m_shuffle; }
    Repeat repeat() const { return m_repeat; }
    qreal rate() const { return m_player->playbackRate(); }
    qint64 position() const { return m_player->position(); }
    qint64 duration() const { return m_player->duration(); }
    QString currentTitle() const;
    QString currentArtist() const;
    QImage cover() const;
    qint64 knownDuration(const QString &entry) const { return m_durations.value(entry, 0); }

    QList<TrackInfo> audioTracks() const;
    QList<TrackInfo> subtitleTracks() const;
    int activeAudioTrack() const { return m_player->activeAudioTrack(); }
    int activeSubtitleTrack() const { return m_player->activeSubtitleTrack(); }

    int sleepMinutes() const { return m_sleepMinutes; }
    bool sleepAtEnd() const { return m_sleepAtEnd; }

    static QString displayName(const QString &entry);

public slots:
    // Adds entries; starts the first one when nothing was loaded yet.
    void addFiles(const QStringList &entries);
    // "Open with": adds (if needed) and plays the first entry immediately.
    void openFiles(const QStringList &entries);
    void removeAt(int index);
    void move(int from, int to);
    void sortByName();
    void clear();
    bool savePlaylist(const QString &m3uPath) const;
    int loadPlaylist(const QString &m3uPath);

    void playAt(int index);
    void togglePlay();
    void pause();
    void stop();
    void next();
    void previous();
    void seekBy(qint64 ms);
    void seekTo(qint64 ms);
    void setVolume(int percent);
    void toggleMute();
    void setShuffle(bool on);
    void cycleRepeat();
    void setRate(qreal rate);
    void setActiveAudioTrack(int index);
    void setActiveSubtitleTrack(int index);
    void setSleepMinutes(int minutes); // 0 = off
    void setSleepAtEnd(bool on);

signals:
    void playlistChanged();
    void currentChanged(int index);
    void playingChanged(bool playing);
    void positionChanged(qint64 ms);
    void durationChanged(qint64 ms);
    void durationKnown(int index, qint64 ms);
    void volumeChanged(int percent);
    void mutedChanged(bool muted);
    void shuffleChanged(bool on);
    void repeatChanged(MediaEngine::Repeat mode);
    void rateChanged(qreal rate);
    void tracksChanged();
    void sleepChanged();
    void metaChanged();
    void levelChanged(qreal level); // 0..1, real audio level (Qt >= 6.8 only)
    void message(const QString &text);

private:
    void loadAndPlay(int index, bool recordHistory);
    int addInternal(const QStringList &entries, int *firstNew);
    void advance();
    void applyVolume();
    void onStatus(QMediaPlayer::MediaStatus status);
    void onError(QMediaPlayer::Error error, const QString &text);
    void onAudioBuffer(const QAudioBuffer &buffer);
    void saveSettings() const;
    void persistPlaylist() const;
    void restorePlaylist();
    void rememberPosition(bool force);
    void forgetPosition(const QString &entry);
    qint64 savedPosition(const QString &entry) const;
    void saveDurations() const;
    QString group() const;

    MediaKind m_kind;
    QMediaPlayer *m_player;
    QAudioOutput *m_audio;
    QMediaDevices *m_devices = nullptr;
    QAudioBufferOutput *m_bufferOut = nullptr;
    QStringList m_files;
    QVector<int> m_history;
    QHash<QString, qint64> m_durations;
    QTimer m_sleepTimer;
    QElapsedTimer m_lastSave;
    QByteArray m_lastDevice;
    qint64 m_pendingSeek = 0;
    int m_index = -1;
    int m_volume = 70;
    int m_errors = 0;
    int m_sleepMinutes = 0;
    bool m_sleepAtEnd = false;
    bool m_shuffle = false;
    bool m_durationsDirty = false;
    Repeat m_repeat = Repeat::Off;
};

// Connects every control of the bar to the engine and keeps the bar in sync.
void bindControls(ControllsBar *bar, MediaEngine *engine, std::function<void()> importFn);

#endif // MEDIAPLAYER_MEDIAENGINE_H
