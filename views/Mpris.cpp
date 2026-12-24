#include "Mpris.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>

#include "MediaEngine.h"

namespace {
constexpr auto kPath = "/org/mpris/MediaPlayer2";
constexpr auto kPlayerIface = "org.mpris.MediaPlayer2.Player";
} // namespace

Mpris::Mpris(QObject *parent) : QObject(parent) {
    m_flush.setSingleShot(true);
    m_flush.setInterval(60);
    connect(&m_flush, &QTimer::timeout, this, &Mpris::flush);
}

bool Mpris::start() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return false;
    new MprisRoot(this);
    new MprisPlayer(this);
    // A second instance (e.g. started with a different data dir) gets a suffixed name.
    QString name = QStringLiteral("org.mpris.MediaPlayer2.mediaplayer");
    if (!bus.registerService(name))
        name += QStringLiteral(".instance%1").arg(QCoreApplication::applicationPid());
    m_started = bus.registerService(name) && bus.registerObject(kPath, this, QDBusConnection::ExportAdaptors);
    return m_started;
}

void Mpris::setEngine(MediaEngine *engine) {
    for (const auto &c : std::as_const(m_links))
        disconnect(c);
    m_links.clear();
    m_engine = engine;
    if (m_engine) {
        auto poke = [this] { scheduleChanged(); };
        m_links << connect(m_engine, &MediaEngine::playingChanged, this, poke)
                << connect(m_engine, &MediaEngine::currentChanged, this, poke)
                << connect(m_engine, &MediaEngine::metaChanged, this, poke)
                << connect(m_engine, &MediaEngine::volumeChanged, this, poke)
                << connect(m_engine, &MediaEngine::shuffleChanged, this, poke)
                << connect(m_engine, &MediaEngine::repeatChanged, this, poke)
                << connect(m_engine, &MediaEngine::rateChanged, this, poke)
                << connect(m_engine, &MediaEngine::playlistChanged, this, poke)
                << connect(m_engine, &MediaEngine::durationChanged, this, poke);
    }
    scheduleChanged();
}

QString Mpris::playbackStatus() const {
    if (!m_engine || m_engine->currentIndex() < 0)
        return QStringLiteral("Stopped");
    if (m_engine->isPlaying())
        return QStringLiteral("Playing");
    return m_engine->player()->playbackState() == QMediaPlayer::StoppedState ? QStringLiteral("Stopped")
                                                                             : QStringLiteral("Paused");
}

QVariantMap Mpris::metadata() const {
    QVariantMap m;
    if (!m_engine || m_engine->currentIndex() < 0) {
        m.insert("mpris:trackid", QVariant::fromValue(QDBusObjectPath("/org/mpris/MediaPlayer2/TrackList/NoTrack")));
        return m;
    }
    m.insert("mpris:trackid", QVariant::fromValue(QDBusObjectPath(
                                   QStringLiteral("/org/mpris/MediaPlayer2/Track/%1").arg(m_engine->currentIndex()))));
    if (m_engine->duration() > 0)
        m.insert("mpris:length", qlonglong(m_engine->duration()) * 1000);
    m.insert("xesam:title", m_engine->currentTitle());
    const QString artist = m_engine->currentArtist();
    if (!artist.isEmpty())
        m.insert("xesam:artist", QStringList{artist});
    m.insert("xesam:url", MediaFiles::toUrl(m_engine->currentPath()).toString());
    return m;
}

qlonglong Mpris::positionUs() const {
    return m_engine ? qlonglong(m_engine->position()) * 1000 : 0;
}

void Mpris::scheduleChanged() {
    if (m_started)
        m_flush.start();
}

void Mpris::flush() {
    QDBusMessage sig = QDBusMessage::createSignal(kPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    QVariantMap changed;
    changed.insert("PlaybackStatus", playbackStatus());
    changed.insert("Metadata", metadata());
    changed.insert("CanGoNext", m_engine != nullptr);
    changed.insert("CanGoPrevious", m_engine != nullptr);
    changed.insert("CanPlay", m_engine != nullptr);
    changed.insert("CanPause", m_engine != nullptr);
    changed.insert("CanSeek", m_engine != nullptr);
    if (m_engine) {
        changed.insert("Volume", m_engine->isMuted() ? 0.0 : m_engine->volume() / 100.0);
        changed.insert("Shuffle", m_engine->shuffle());
        changed.insert("Rate", double(m_engine->rate()));
        changed.insert("LoopStatus", m_engine->repeat() == MediaEngine::Repeat::Off   ? "None"
                                     : m_engine->repeat() == MediaEngine::Repeat::All ? "Playlist"
                                                                                       : "Track");
    }
    sig << QString::fromLatin1(kPlayerIface) << changed << QStringList();
    QDBusConnection::sessionBus().send(sig);
}

void Mpris::emitSeeked() {
    QDBusMessage sig = QDBusMessage::createSignal(kPath, kPlayerIface, "Seeked");
    sig << positionUs();
    QDBusConnection::sessionBus().send(sig);
}

// ------------------------------------------------------------------- adaptors

void MprisRoot::Quit() {
    QCoreApplication::quit();
}

QString MprisPlayer::loopStatus() const {
    auto *e = m_m->engine();
    if (!e || e->repeat() == MediaEngine::Repeat::Off)
        return QStringLiteral("None");
    return e->repeat() == MediaEngine::Repeat::All ? QStringLiteral("Playlist") : QStringLiteral("Track");
}

void MprisPlayer::setLoopStatus(const QString &s) {
    auto *e = m_m->engine();
    if (!e)
        return;
    const auto target = s == "Playlist" ? MediaEngine::Repeat::All : s == "Track" ? MediaEngine::Repeat::One : MediaEngine::Repeat::Off;
    for (int i = 0; i < 3 && e->repeat() != target; ++i)
        e->cycleRepeat();
}

double MprisPlayer::rate() const {
    return m_m->engine() ? double(m_m->engine()->rate()) : 1.0;
}
void MprisPlayer::setRate(double r) {
    if (m_m->engine())
        m_m->engine()->setRate(r);
}
bool MprisPlayer::shuffle() const {
    return m_m->engine() && m_m->engine()->shuffle();
}
void MprisPlayer::setShuffle(bool on) {
    if (m_m->engine())
        m_m->engine()->setShuffle(on);
}
double MprisPlayer::volume() const {
    auto *e = m_m->engine();
    return e ? (e->isMuted() ? 0.0 : e->volume() / 100.0) : 1.0;
}
void MprisPlayer::setVolume(double v) {
    if (m_m->engine())
        m_m->engine()->setVolume(qRound(v * 100));
}

void MprisPlayer::Next() { if (m_m->engine()) m_m->engine()->next(); }
void MprisPlayer::Previous() { if (m_m->engine()) m_m->engine()->previous(); }
void MprisPlayer::Pause() { if (m_m->engine()) m_m->engine()->pause(); }
void MprisPlayer::PlayPause() { if (m_m->engine()) m_m->engine()->togglePlay(); }
void MprisPlayer::Stop() { if (m_m->engine()) m_m->engine()->stop(); }
void MprisPlayer::Play() {
    if (m_m->engine() && !m_m->engine()->isPlaying())
        m_m->engine()->togglePlay();
}
void MprisPlayer::Seek(qlonglong offsetUs) {
    if (m_m->engine()) {
        m_m->engine()->seekBy(offsetUs / 1000);
        m_m->emitSeeked();
    }
}
void MprisPlayer::SetPosition(const QDBusObjectPath &, qlonglong positionUs) {
    if (m_m->engine()) {
        m_m->engine()->seekTo(positionUs / 1000);
        m_m->emitSeeked();
    }
}
void MprisPlayer::OpenUri(const QString &uri) {
    if (m_m->engine())
        m_m->engine()->openFiles({QUrl(uri).isLocalFile() ? QUrl(uri).toLocalFile() : uri});
}
