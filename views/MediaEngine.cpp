#include "MediaEngine.h"

#include <QAudioBuffer>
#include <QAudioDevice>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QLocale>
#include <QMediaDevices>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QSettings>
#include <QTextStream>
#include <QTimer>
#include <QtMath>
#include <algorithm>

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QAudioBufferOutput>
#endif

#include "ControllsBar.h"
#include "Settings.h"
#include "Widgets.h"

// ------------------------------------------------------------------ MediaFiles

namespace MediaFiles {

QStringList extensions(MediaKind kind) {
    if (kind == MediaKind::Video)
        return {"mp4", "mkv", "avi", "mov", "webm", "ts", "m4v", "wmv", "flv", "mpg", "mpeg", "3gp"};
    return {"mp3", "wav", "flac", "ogg", "oga", "m4a", "aac", "opus", "wma", "aiff"};
}

QString dialogFilter(MediaKind kind) {
    QStringList globs;
    for (const QString &e : extensions(kind))
        globs << "*." + e;
    const QString label = kind == MediaKind::Video ? QObject::tr("Vídeos") : QObject::tr("Áudio");
    return QStringLiteral("%1 (%2);;%3 (*)").arg(label, globs.join(' '), QObject::tr("Todos os ficheiros"));
}

bool isSupported(const QString &path, MediaKind kind) {
    return extensions(kind).contains(QFileInfo(path).suffix().toLower());
}

bool isUrl(const QString &entry) {
    static const QRegularExpression re(R"(^[a-zA-Z][a-zA-Z0-9+.-]{1,15}://)");
    return re.match(entry).hasMatch() && !entry.startsWith("file://");
}

QUrl toUrl(const QString &entry) {
    return isUrl(entry) ? QUrl(entry) : QUrl::fromLocalFile(entry);
}

int naturalCompare(const QString &a, const QString &b) {
    int i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        const bool da = a[i].isDigit(), db = b[j].isDigit();
        if (da && db) {
            const int si = i, sj = j;
            while (i < a.size() && a[i].isDigit())
                ++i;
            while (j < b.size() && b[j].isDigit())
                ++j;
            QStringView na = QStringView(a).mid(si, i - si);
            QStringView nb = QStringView(b).mid(sj, j - sj);
            while (na.size() > 1 && na.front() == QLatin1Char('0'))
                na = na.mid(1);
            while (nb.size() > 1 && nb.front() == QLatin1Char('0'))
                nb = nb.mid(1);
            if (na.size() != nb.size())
                return na.size() < nb.size() ? -1 : 1;
            if (const int c = na.compare(nb))
                return c < 0 ? -1 : 1;
        } else {
            const int si = i, sj = j;
            while (i < a.size() && !a[i].isDigit())
                ++i;
            while (j < b.size() && !b[j].isDigit())
                ++j;
            if (const int c = QStringView(a).mid(si, i - si).compare(QStringView(b).mid(sj, j - sj), Qt::CaseInsensitive))
                return c < 0 ? -1 : 1;
        }
    }
    if (i < a.size())
        return 1;
    if (j < b.size())
        return -1;
    return 0;
}

static void sortNatural(QStringList &list) {
    std::stable_sort(list.begin(), list.end(), [](const QString &a, const QString &b) { return naturalCompare(a, b) < 0; });
}

QStringList collect(const QList<QUrl> &urls, MediaKind kind) {
    QStringList out;
    for (const QUrl &u : urls) {
        if (!u.isLocalFile()) {
            if (u.scheme() == "http" || u.scheme() == "https" || u.scheme() == "rtsp" || u.scheme() == "mms")
                out << u.toString();
            continue;
        }
        const QString path = u.toLocalFile();
        const QFileInfo fi(path);
        if (fi.isDir()) {
            QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
            QStringList inDir;
            while (it.hasNext()) {
                const QString f = it.next();
                if (isSupported(f, kind))
                    inDir << f;
            }
            sortNatural(inDir);
            out << inDir;
        } else if (isSupported(path, kind)) {
            out << path;
        }
    }
    out.removeDuplicates();
    return out;
}

QStringList openDialog(QWidget *parent, MediaKind kind) {
    QSettings s;
    const QString key = kind == MediaKind::Video ? "video/lastDir" : "audio/lastDir";
    const QString title = kind == MediaKind::Video ? QObject::tr("Importar vídeos") : QObject::tr("Importar áudio");
    QStringList files = QFileDialog::getOpenFileNames(parent, title, s.value(key).toString(), dialogFilter(kind));
    if (files.isEmpty())
        return files;
    s.setValue(key, QFileInfo(files.first()).absolutePath());
    sortNatural(files);
    return files;
}

} // namespace MediaFiles

// ------------------------------------------------------------------- helpers

namespace {

constexpr qint64 kResumeMinAudio = 10 * 60 * 1000; // audio is only resumed when long (podcasts, audiobooks)
constexpr int kMaxResumeEntries = 300;
constexpr int kMaxDurationEntries = 3000;

QString hashKey(const QString &entry) {
    return QString::fromLatin1(QCryptographicHash::hash(entry.toUtf8(), QCryptographicHash::Sha1).toHex());
}

QString trackLabel(const QMediaMetaData &md, int index, const QString &fallback) {
    QStringList parts;
    const QString title = md.stringValue(QMediaMetaData::Title).trimmed();
    if (!title.isEmpty())
        parts << title;
    const QVariant lang = md.value(QMediaMetaData::Language);
    if (lang.isValid()) {
        const auto l = lang.value<QLocale::Language>();
        if (l != QLocale::AnyLanguage)
            parts << QLocale::languageToString(l);
    }
    const QString head = QStringLiteral("%1 %2").arg(fallback).arg(index + 1);
    return parts.isEmpty() ? head : head + QStringLiteral(" — ") + parts.join(QStringLiteral(" · "));
}

} // namespace

// ----------------------------------------------------------------- MediaEngine

MediaEngine::MediaEngine(MediaKind kind, QObject *parent) : QObject(parent), m_kind(kind) {
    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_player->setAudioOutput(m_audio);
    m_lastSave.start();

    QSettings s;
    s.beginGroup(group());
    m_volume = qBound(0, s.value("volume", 70).toInt(), 100);
    m_shuffle = s.value("shuffle", false).toBool();
    m_repeat = Repeat(qBound(0, s.value("repeat", 0).toInt(), 2));
    s.endGroup();
    applyVolume();

    // Remembered durations (shown in the playlist without opening the files).
    const QStringList durList = s.value("durations/list").toStringList();
    for (const QString &line : durList) {
        const int tab = line.lastIndexOf('\t');
        if (tab > 0)
            m_durations.insert(line.left(tab), line.mid(tab + 1).toLongLong());
    }

    connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 p) {
        emit positionChanged(p);
        rememberPosition(false);
    });
    connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 d) {
        emit durationChanged(d);
        if (d > 0 && m_index >= 0 && m_index < m_files.size()) {
            const QString &e = m_files[m_index];
            if (m_durations.value(e) != d) {
                m_durations.insert(e, d);
                m_durationsDirty = true;
                emit durationKnown(m_index, d);
            }
        }
    });
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState st) {
        if (st != QMediaPlayer::PlayingState)
            rememberPosition(true);
        emit playingChanged(st == QMediaPlayer::PlayingState);
    });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &MediaEngine::onStatus);
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &MediaEngine::metaChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this, &MediaEngine::onError);
    connect(m_player, &QMediaPlayer::tracksChanged, this, &MediaEngine::tracksChanged);
    connect(m_player, &QMediaPlayer::activeTracksChanged, this, &MediaEngine::tracksChanged);
    connect(m_player, &QMediaPlayer::playbackRateChanged, this, &MediaEngine::rateChanged);

    // Headphones unplugged: pause instead of blasting the speakers.
    m_devices = new QMediaDevices(this);
    m_lastDevice = m_audio->device().id();
    connect(m_devices, &QMediaDevices::audioOutputsChanged, this, [this] {
        bool stillThere = false;
        for (const QAudioDevice &d : QMediaDevices::audioOutputs())
            stillThere = stillThere || d.id() == m_lastDevice;
        if (!stillThere && isPlaying()) {
            pause();
            emit message(tr("Dispositivo de áudio desligado — reprodução em pausa"));
        }
        m_lastDevice = m_audio->device().id();
    });

    m_sleepTimer.setSingleShot(true);
    connect(&m_sleepTimer, &QTimer::timeout, this, [this] {
        pause();
        m_sleepMinutes = 0;
        emit sleepChanged();
        emit message(tr("Temporizador: reprodução pausada"));
    });

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (m_kind == MediaKind::Audio) { // real audio level for the visualizer
        m_bufferOut = new QAudioBufferOutput(this);
        m_player->setAudioBufferOutput(m_bufferOut);
        connect(m_bufferOut, &QAudioBufferOutput::audioBufferReceived, this, &MediaEngine::onAudioBuffer);
    }
#endif

    restorePlaylist();
    connect(this, &MediaEngine::playlistChanged, this, [this] { persistPlaylist(); });
    connect(this, &MediaEngine::currentChanged, this, [this] { persistPlaylist(); });
}

MediaEngine::~MediaEngine() {
    rememberPosition(true);
    saveDurations();
}

QString MediaEngine::group() const {
    return m_kind == MediaKind::Video ? "video" : "audio";
}

void MediaEngine::saveSettings() const {
    QSettings s;
    s.beginGroup(group());
    s.setValue("volume", m_volume);
    s.setValue("shuffle", m_shuffle);
    s.setValue("repeat", int(m_repeat));
    s.endGroup();
}

// --- persistence -----------------------------------------------------------

void MediaEngine::persistPlaylist() const {
    QSettings s;
    s.beginGroup(group());
    if (!AppSettings::rememberPlaylist()) {
        s.remove("playlist");
        s.remove("index");
        return;
    }
    s.setValue("playlist", m_files);
    s.setValue("index", m_index);
}

void MediaEngine::restorePlaylist() {
    if (!AppSettings::rememberPlaylist())
        return;
    QSettings s;
    s.beginGroup(group());
    const QStringList saved = s.value("playlist").toStringList();
    const int savedIndex = s.value("index", -1).toInt();

    QStringList kept;
    int newIndex = -1;
    for (int i = 0; i < saved.size(); ++i) {
        if (MediaFiles::isUrl(saved[i]) || QFileInfo::exists(saved[i])) {
            if (i == savedIndex)
                newIndex = kept.size();
            kept << saved[i];
        }
    }
    if (kept.isEmpty())
        return;
    m_files = kept;
    m_index = newIndex >= 0 ? newIndex : 0;
    m_pendingSeek = savedPosition(m_files[m_index]);
    m_player->setSource(MediaFiles::toUrl(m_files[m_index]));
    m_player->pause(); // loads the file and shows the first frame without starting playback
}

qint64 MediaEngine::savedPosition(const QString &entry) const {
    if (!AppSettings::resumePlayback())
        return 0;
    QSettings s;
    const QVariantMap map = s.value("resume").toMap();
    const QString v = map.value(hashKey(entry)).toString(); // "position;timestamp"
    return v.section(';', 0, 0).toLongLong();
}

void MediaEngine::rememberPosition(bool force) {
    if (m_index < 0 || m_index >= m_files.size() || !AppSettings::resumePlayback())
        return;
    if (!force && m_lastSave.elapsed() < 5000)
        return;
    m_lastSave.restart();

    const qint64 pos = m_player->position();
    const qint64 dur = m_player->duration();
    if (dur <= 0)
        return;
    if (m_kind == MediaKind::Audio && dur < kResumeMinAudio)
        return;
    if (m_player->mediaStatus() == QMediaPlayer::EndOfMedia || pos >= dur - 15000) {
        forgetPosition(m_files[m_index]);
        return;
    }
    if (pos < 10000)
        return;

    QSettings s;
    QVariantMap map = s.value("resume").toMap();
    map.insert(hashKey(m_files[m_index]), QStringLiteral("%1;%2").arg(pos).arg(QDateTime::currentSecsSinceEpoch()));
    if (map.size() > kMaxResumeEntries) { // drop the oldest entries
        QList<QPair<qint64, QString>> byAge;
        for (auto it = map.begin(); it != map.end(); ++it)
            byAge.append({it.value().toString().section(';', 1, 1).toLongLong(), it.key()});
        std::sort(byAge.begin(), byAge.end());
        for (int i = 0; i < byAge.size() - kMaxResumeEntries; ++i)
            map.remove(byAge[i].second);
    }
    s.setValue("resume", map);
}

void MediaEngine::forgetPosition(const QString &entry) {
    QSettings s;
    QVariantMap map = s.value("resume").toMap();
    if (map.remove(hashKey(entry)))
        s.setValue("resume", map);
}

void MediaEngine::saveDurations() const {
    if (!m_durationsDirty)
        return;
    QStringList lines;
    for (auto it = m_durations.begin(); it != m_durations.end() && lines.size() < kMaxDurationEntries; ++it)
        lines << it.key() + QLatin1Char('\t') + QString::number(it.value());
    QSettings s;
    s.setValue("durations/list", lines);
}

// --- queries -----------------------------------------------------------------

bool MediaEngine::isPlaying() const {
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

QString MediaEngine::currentPath() const {
    return (m_index >= 0 && m_index < m_files.size()) ? m_files[m_index] : QString();
}

QString MediaEngine::displayName(const QString &entry) {
    if (MediaFiles::isUrl(entry)) {
        const QUrl u(entry);
        const QString n = u.fileName();
        return n.isEmpty() ? u.host() : n;
    }
    return QFileInfo(entry).completeBaseName();
}

QString MediaEngine::currentTitle() const {
    if (m_index < 0 || m_index >= m_files.size())
        return {};
    const QString t = m_player->metaData().stringValue(QMediaMetaData::Title).trimmed();
    return t.isEmpty() ? displayName(m_files[m_index]) : t;
}

QString MediaEngine::currentArtist() const {
    if (m_index < 0)
        return {};
    const QMediaMetaData md = m_player->metaData();
    for (auto key : {QMediaMetaData::ContributingArtist, QMediaMetaData::AlbumArtist, QMediaMetaData::Author}) {
        const QString v = md.stringValue(key).trimmed();
        if (!v.isEmpty())
            return v;
    }
    return {};
}

QImage MediaEngine::cover() const {
    const QMediaMetaData md = m_player->metaData();
    QImage img = md.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (img.isNull())
        img = md.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    return img;
}

QList<MediaEngine::TrackInfo> MediaEngine::audioTracks() const {
    QList<TrackInfo> out;
    const auto tracks = m_player->audioTracks();
    for (int i = 0; i < tracks.size(); ++i)
        out.append({i, trackLabel(tracks[i], i, tr("Faixa"))});
    return out;
}

QList<MediaEngine::TrackInfo> MediaEngine::subtitleTracks() const {
    QList<TrackInfo> out;
    const auto tracks = m_player->subtitleTracks();
    for (int i = 0; i < tracks.size(); ++i)
        out.append({i, trackLabel(tracks[i], i, tr("Legenda"))});
    return out;
}

// --- playlist ----------------------------------------------------------------

int MediaEngine::addInternal(const QStringList &entries, int *firstNew) {
    QStringList added;
    for (const QString &p : entries) {
        if (!p.isEmpty() && !m_files.contains(p) && !added.contains(p))
            added << p;
    }
    *firstNew = m_files.size();
    if (added.isEmpty())
        return 0;
    m_files << added;
    emit playlistChanged();
    return int(added.size());
}

void MediaEngine::addFiles(const QStringList &entries) {
    int first = 0;
    const int n = addInternal(entries, &first);
    if (n == 0) {
        if (!entries.isEmpty())
            emit message(tr("Esses ficheiros já estão na playlist"));
        return;
    }
    emit message(n == 1 ? tr("1 ficheiro adicionado") : tr("%1 ficheiros adicionados").arg(n));
    if (m_index < 0)
        loadAndPlay(first, false);
}

void MediaEngine::openFiles(const QStringList &entries) {
    if (entries.isEmpty())
        return;
    int first = 0;
    addInternal(entries, &first);
    const int idx = int(m_files.indexOf(entries.first()));
    if (idx >= 0)
        playAt(idx);
}

void MediaEngine::removeAt(int index) {
    if (index < 0 || index >= m_files.size())
        return;
    const bool wasCurrent = index == m_index;
    const bool wasPlaying = isPlaying();
    m_files.removeAt(index);
    m_history.clear();

    if (m_files.isEmpty()) {
        m_index = -1;
        m_player->stop();
        m_player->setSource(QUrl());
        emit playlistChanged();
        emit currentChanged(-1);
        emit metaChanged();
        return;
    }

    if (index < m_index)
        --m_index;
    emit playlistChanged();

    if (wasCurrent) {
        const int ni = qMin(index, int(m_files.size()) - 1);
        if (wasPlaying) {
            m_index = -1;
            loadAndPlay(ni, false);
        } else {
            m_index = ni;
            m_player->setSource(MediaFiles::toUrl(m_files[ni]));
        }
        emit metaChanged();
    }
    emit currentChanged(m_index);
}

void MediaEngine::move(int from, int to) {
    const int n = int(m_files.size());
    if (from == to || from < 0 || to < 0 || from >= n || to >= n)
        return;
    m_files.move(from, to);
    if (m_index == from)
        m_index = to;
    else if (from < m_index && to >= m_index)
        --m_index;
    else if (from > m_index && to <= m_index)
        ++m_index;
    m_history.clear();
    emit playlistChanged();
    emit currentChanged(m_index);
}

void MediaEngine::sortByName() {
    const QString current = currentPath();
    std::stable_sort(m_files.begin(), m_files.end(), [](const QString &a, const QString &b) {
        return MediaFiles::naturalCompare(displayName(a), displayName(b)) < 0;
    });
    m_index = current.isEmpty() ? -1 : int(m_files.indexOf(current));
    m_history.clear();
    emit playlistChanged();
    emit currentChanged(m_index);
}

void MediaEngine::clear() {
    if (m_files.isEmpty())
        return;
    m_files.clear();
    m_history.clear();
    m_index = -1;
    m_player->stop();
    m_player->setSource(QUrl());
    emit playlistChanged();
    emit currentChanged(-1);
    emit metaChanged();
}

bool MediaEngine::savePlaylist(const QString &m3uPath) const {
    QFile f(m3uPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << "#EXTM3U\n";
    for (const QString &e : m_files) {
        const qint64 d = m_durations.value(e, 0);
        out << "#EXTINF:" << (d > 0 ? d / 1000 : -1) << ',' << displayName(e) << '\n';
        out << (MediaFiles::isUrl(e) ? e : QDir::fromNativeSeparators(e)) << '\n';
    }
    return true;
}

int MediaEngine::loadPlaylist(const QString &m3uPath) {
    QFile f(m3uPath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return -1;
    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);
    const QDir base = QFileInfo(m3uPath).dir();
    QStringList entries;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        if (MediaFiles::isUrl(line)) {
            entries << line;
        } else {
            const QString p = QDir::isAbsolutePath(line) ? line : base.filePath(line);
            if (QFileInfo::exists(p))
                entries << QDir::cleanPath(p);
        }
    }
    const int before = int(m_files.size());
    addFiles(entries);
    return int(m_files.size()) - before;
}

// --- playback ----------------------------------------------------------------

void MediaEngine::playAt(int index) {
    m_errors = 0;
    loadAndPlay(index, true);
}

void MediaEngine::loadAndPlay(int index, bool recordHistory) {
    if (index < 0 || index >= m_files.size())
        return;
    if (recordHistory && m_index >= 0 && m_index != index) {
        m_history.push_back(m_index);
        if (m_history.size() > 200)
            m_history.removeFirst();
    }
    rememberPosition(true); // keep the place in the file we are leaving
    const bool same = index == m_index;
    m_index = index;
    m_pendingSeek = 0;
    if (same) {
        m_player->setPosition(0);
    } else {
        m_pendingSeek = savedPosition(m_files[index]);
        m_player->setSource(MediaFiles::toUrl(m_files[index]));
    }
    m_player->play();
    emit currentChanged(m_index);
    emit metaChanged();
}

void MediaEngine::advance() {
    const int n = int(m_files.size());
    if (n == 0)
        return;
    int next;
    if (m_shuffle && n > 1) {
        do {
            next = int(QRandomGenerator::global()->bounded(n));
        } while (next == m_index);
    } else {
        next = (m_index + 1) % n;
    }
    loadAndPlay(next, true);
}

void MediaEngine::togglePlay() {
    if (m_files.isEmpty())
        return;
    if (isPlaying())
        m_player->pause();
    else if (m_index < 0)
        playAt(0);
    else
        m_player->play();
}

void MediaEngine::pause() {
    if (isPlaying())
        m_player->pause();
}

void MediaEngine::stop() {
    m_player->stop();
}

void MediaEngine::next() {
    m_errors = 0;
    advance();
}

void MediaEngine::previous() {
    if (m_files.isEmpty())
        return;
    m_errors = 0;
    if (m_player->position() > 3000) {
        m_player->setPosition(0);
        return;
    }
    if (m_shuffle && !m_history.isEmpty()) {
        loadAndPlay(m_history.takeLast(), false);
        return;
    }
    const int n = int(m_files.size());
    loadAndPlay((m_index - 1 + n) % n, false);
}

void MediaEngine::seekBy(qint64 ms) {
    if (m_index < 0)
        return;
    qint64 t = m_player->position() + ms;
    const qint64 d = m_player->duration();
    t = qMax<qint64>(0, d > 0 ? qMin(t, d) : t);
    m_player->setPosition(t);
}

void MediaEngine::seekTo(qint64 ms) {
    if (m_index < 0)
        return;
    m_player->setPosition(qMax<qint64>(0, ms));
}

void MediaEngine::applyVolume() {
    m_audio->setVolume(QAudio::convertVolume(m_volume / 100.0f, QAudio::LogarithmicVolumeScale,
                                             QAudio::LinearVolumeScale));
}

void MediaEngine::setVolume(int percent) {
    m_volume = qBound(0, percent, 100);
    if (m_volume > 0 && m_audio->isMuted()) {
        m_audio->setMuted(false);
        emit mutedChanged(false);
    }
    applyVolume();
    saveSettings();
    emit volumeChanged(m_volume);
}

void MediaEngine::toggleMute() {
    m_audio->setMuted(!m_audio->isMuted());
    emit mutedChanged(m_audio->isMuted());
}

void MediaEngine::setShuffle(bool on) {
    if (m_shuffle == on)
        return;
    m_shuffle = on;
    m_history.clear();
    saveSettings();
    emit shuffleChanged(on);
}

void MediaEngine::cycleRepeat() {
    m_repeat = Repeat((int(m_repeat) + 1) % 3);
    saveSettings();
    emit repeatChanged(m_repeat);
}

void MediaEngine::setRate(qreal rate) {
    m_player->setPlaybackRate(qBound<qreal>(0.25, rate, 4.0));
}

void MediaEngine::setActiveAudioTrack(int index) {
    m_player->setActiveAudioTrack(index);
}

void MediaEngine::setActiveSubtitleTrack(int index) {
    m_player->setActiveSubtitleTrack(index);
}

void MediaEngine::setSleepMinutes(int minutes) {
    m_sleepTimer.stop();
    m_sleepAtEnd = false;
    m_sleepMinutes = qMax(0, minutes);
    if (m_sleepMinutes > 0)
        m_sleepTimer.start(m_sleepMinutes * 60 * 1000);
    emit sleepChanged();
    emit message(m_sleepMinutes > 0 ? tr("Pausa automática em %1 min").arg(m_sleepMinutes)
                                    : tr("Temporizador desligado"));
}

void MediaEngine::setSleepAtEnd(bool on) {
    m_sleepTimer.stop();
    m_sleepMinutes = 0;
    m_sleepAtEnd = on;
    emit sleepChanged();
    emit message(on ? tr("Vai parar no fim desta faixa") : tr("Temporizador desligado"));
}

// --- status / errors -----------------------------------------------------------

void MediaEngine::onStatus(QMediaPlayer::MediaStatus status) {
    if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
        m_errors = 0;
        if (m_pendingSeek > 0) {
            const qint64 p = m_pendingSeek;
            m_pendingSeek = 0;
            m_player->setPosition(p);
            emit message(tr("Continuar de %1").arg(formatTime(p)));
        }
        return;
    }
    if (status != QMediaPlayer::EndOfMedia)
        return;

    if (m_index >= 0 && m_index < m_files.size())
        forgetPosition(m_files[m_index]);

    if (m_sleepAtEnd) {
        m_sleepAtEnd = false;
        m_player->stop();
        emit sleepChanged();
        emit message(tr("Temporizador: reprodução parada"));
    } else if (m_repeat == Repeat::One) {
        m_player->setPosition(0);
        m_player->play();
    } else if (!m_shuffle && m_repeat == Repeat::Off && m_index >= m_files.size() - 1) {
        m_player->stop(); // end of the list: rewind and wait
    } else {
        advance();
    }
}

void MediaEngine::onError(QMediaPlayer::Error error, const QString &text) {
    Q_UNUSED(text);
    if (error == QMediaPlayer::NoError)
        return;
    const QString entry = currentPath();
    const QString name = displayName(entry);
    QString msg;
    if (!entry.isEmpty() && !MediaFiles::isUrl(entry) && !QFileInfo::exists(entry))
        msg = tr("Ficheiro não encontrado: \"%1\"").arg(name);
    else if (error == QMediaPlayer::FormatError)
        msg = tr("\"%1\": formato ou codec não suportado neste sistema").arg(name);
    else if (error == QMediaPlayer::NetworkError)
        msg = tr("Erro de rede ao abrir \"%1\"").arg(name);
    else if (error == QMediaPlayer::AccessDeniedError)
        msg = tr("Sem permissão para abrir \"%1\"").arg(name);
    else if (error == QMediaPlayer::ResourceError)
        msg = tr("Não foi possível abrir \"%1\" (ficheiro em falta ou danificado)").arg(name);
    else
        msg = tr("Não foi possível reproduzir \"%1\"").arg(name);
    emit message(msg);

    // Skip to the next item, but never loop forever if every file fails.
    if (m_files.size() > 1 && ++m_errors < m_files.size())
        QTimer::singleShot(0, this, [this] { advance(); });
}

void MediaEngine::onAudioBuffer(const QAudioBuffer &buffer) {
    // Only compiled in/used with Qt >= 6.8, where QAudioBufferOutput exists.
    if (!buffer.isValid() || buffer.sampleCount() <= 0)
        return;
    const int n = buffer.sampleCount();
    double sum = 0;
    switch (buffer.format().sampleFormat()) {
    case QAudioFormat::Int16: {
        const auto *d = buffer.constData<qint16>();
        for (int i = 0; i < n; ++i)
            sum += qPow(d[i] / 32768.0, 2);
        break;
    }
    case QAudioFormat::Float: {
        const auto *d = buffer.constData<float>();
        for (int i = 0; i < n; ++i)
            sum += qPow(double(d[i]), 2);
        break;
    }
    case QAudioFormat::Int32: {
        const auto *d = buffer.constData<qint32>();
        for (int i = 0; i < n; ++i)
            sum += qPow(d[i] / 2147483648.0, 2);
        break;
    }
    case QAudioFormat::UInt8: {
        const auto *d = buffer.constData<quint8>();
        for (int i = 0; i < n; ++i)
            sum += qPow((d[i] - 128) / 128.0, 2);
        break;
    }
    default:
        return;
    }
    emit levelChanged(qMin(1.0, qSqrt(sum / n) * 3.2));
}

// -------------------------------------------------------------- bindControls

void bindControls(ControllsBar *bar, MediaEngine *engine, std::function<void()> importFn) {
    QObject::connect(bar, &ControllsBar::playPauseClicked, engine, [engine, importFn] {
        if (engine->files().isEmpty())
            importFn();
        else
            engine->togglePlay();
    });
    QObject::connect(bar, &ControllsBar::stopClicked, engine, &MediaEngine::stop);
    QObject::connect(bar, &ControllsBar::nextClicked, engine, &MediaEngine::next);
    QObject::connect(bar, &ControllsBar::previousClicked, engine, &MediaEngine::previous);
    QObject::connect(bar, &ControllsBar::seekBackClicked, engine,
                     [engine] { engine->seekBy(-1000LL * AppSettings::seekSeconds()); });
    QObject::connect(bar, &ControllsBar::seekForwardClicked, engine,
                     [engine] { engine->seekBy(1000LL * AppSettings::seekSeconds()); });
    QObject::connect(bar, &ControllsBar::seekRequested, engine, &MediaEngine::seekTo);
    QObject::connect(bar, &ControllsBar::volumeChanged, engine, &MediaEngine::setVolume);
    QObject::connect(bar, &ControllsBar::muteClicked, engine, &MediaEngine::toggleMute);
    QObject::connect(bar, &ControllsBar::shuffleToggled, engine, &MediaEngine::setShuffle);
    QObject::connect(bar, &ControllsBar::repeatClicked, engine, &MediaEngine::cycleRepeat);
    QObject::connect(bar, &ControllsBar::importClicked, bar, [importFn] { importFn(); });

    QObject::connect(engine, &MediaEngine::playingChanged, bar, &ControllsBar::setPlaying);
    QObject::connect(engine, &MediaEngine::positionChanged, bar, &ControllsBar::setPosition);
    QObject::connect(engine, &MediaEngine::durationChanged, bar, &ControllsBar::setDuration);
    QObject::connect(engine, &MediaEngine::volumeChanged, bar, &ControllsBar::setVolume);
    QObject::connect(engine, &MediaEngine::mutedChanged, bar, &ControllsBar::setMuted);
    QObject::connect(engine, &MediaEngine::shuffleChanged, bar, &ControllsBar::setShuffle);
    QObject::connect(engine, &MediaEngine::repeatChanged, bar,
                     [bar](MediaEngine::Repeat r) { bar->setRepeat(int(r)); });

    bar->setPlaying(engine->isPlaying());
    bar->setDuration(engine->duration());
    bar->setPosition(engine->position());
    bar->setVolume(engine->volume());
    bar->setMuted(engine->isMuted());
    bar->setShuffle(engine->shuffle());
    bar->setRepeat(int(engine->repeat()));
}
