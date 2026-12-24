#ifndef MEDIAPLAYER_MPRIS_H
#define MEDIAPLAYER_MPRIS_H

// MPRIS2: lets the desktop (media keys, GNOME/KDE panels, playerctl, waybar…)
// see and control the player on Linux/BSD.

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QMetaObject>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <functional>

class MediaEngine;

class Mpris : public QObject {
    Q_OBJECT
public:
    explicit Mpris(QObject *parent = nullptr);
    bool start();
    // Engine of the visible player (nullptr on the start screen).
    void setEngine(MediaEngine *engine);
    void setRaiseHandler(std::function<void()> fn) { m_raise = std::move(fn); }

    MediaEngine *engine() const { return m_engine; }
    void raiseWindow() const {
        if (m_raise)
            m_raise();
    }
    QString playbackStatus() const;
    QVariantMap metadata() const;
    qlonglong positionUs() const;
    // Emits org.freedesktop.DBus.Properties.PropertiesChanged (coalesced).
    void scheduleChanged();
    void emitSeeked();

private:
    void flush();

    MediaEngine *m_engine = nullptr;
    std::function<void()> m_raise;
    QList<QMetaObject::Connection> m_links;
    QTimer m_flush;
    bool m_started = false;
};

class MprisRoot : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ canQuit)
    Q_PROPERTY(bool CanRaise READ canRaise)
    Q_PROPERTY(bool HasTrackList READ hasTrackList)
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes)
    Q_PROPERTY(QStringList SupportedMimeTypes READ mimeTypes)
public:
    explicit MprisRoot(Mpris *m) : QDBusAbstractAdaptor(m), m_m(m) {}
    bool canQuit() const { return true; }
    bool canRaise() const { return true; }
    bool hasTrackList() const { return false; }
    QString identity() const { return QStringLiteral("MediaPlayer"); }
    QString desktopEntry() const { return QStringLiteral("MediaPlayer"); }
    QStringList schemes() const { return {"file", "http", "https"}; }
    QStringList mimeTypes() const { return {"audio/mpeg", "audio/flac", "audio/ogg", "video/mp4", "video/x-matroska"}; }
public slots:
    void Raise() { m_m->raiseWindow(); }
    void Quit();

private:
    Mpris *m_m;
};

class MprisPlayer : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QString LoopStatus READ loopStatus WRITE setLoopStatus)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(bool Shuffle READ shuffle WRITE setShuffle)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double MinimumRate READ minimumRate)
    Q_PROPERTY(double MaximumRate READ maximumRate)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanPlay READ canPlay)
    Q_PROPERTY(bool CanPause READ canPause)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl)
public:
    explicit MprisPlayer(Mpris *m) : QDBusAbstractAdaptor(m), m_m(m) {}

    QString playbackStatus() const { return m_m->playbackStatus(); }
    QString loopStatus() const;
    void setLoopStatus(const QString &s);
    double rate() const;
    void setRate(double r);
    bool shuffle() const;
    void setShuffle(bool on);
    QVariantMap metadata() const { return m_m->metadata(); }
    double volume() const;
    void setVolume(double v);
    qlonglong position() const { return m_m->positionUs(); }
    double minimumRate() const { return 0.25; }
    double maximumRate() const { return 4.0; }
    bool canGoNext() const { return m_m->engine() != nullptr; }
    bool canGoPrevious() const { return m_m->engine() != nullptr; }
    bool canPlay() const { return m_m->engine() != nullptr; }
    bool canPause() const { return m_m->engine() != nullptr; }
    bool canSeek() const { return m_m->engine() != nullptr; }
    bool canControl() const { return true; }

public slots:
    void Next();
    void Previous();
    void Pause();
    void PlayPause();
    void Stop();
    void Play();
    void Seek(qlonglong offsetUs);
    void SetPosition(const QDBusObjectPath &trackId, qlonglong positionUs);
    void OpenUri(const QString &uri);

signals:
    void Seeked(qlonglong positionUs);

private:
    Mpris *m_m;
};

#endif // MEDIAPLAYER_MPRIS_H
