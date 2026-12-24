#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "MediaEngine.h"
#include "Settings.h"

// Playlist logic only: the files are empty placeholders and no playback is awaited.
class TstEngine : public QObject {
    Q_OBJECT
    QTemporaryDir m_settingsDir;
    QTemporaryDir m_dir;

    QStringList makeFiles(const QStringList &names) {
        QStringList out;
        for (const QString &n : names) {
            QFile f(m_dir.filePath(n));
            f.open(QIODevice::WriteOnly);
            out << f.fileName();
        }
        return out;
    }

private slots:
    void initTestCase() {
        QVERIFY(m_settingsDir.isValid() && m_dir.isValid());
        QCoreApplication::setOrganizationName("MediaPlayerTests");
        QCoreApplication::setApplicationName("tst_engine");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDir.path());
    }

    void init() {
        QSettings s;
        s.clear();
    }

    void urlsAreRecognised() {
        QVERIFY(MediaFiles::isUrl("https://example.com/a.mp3"));
        QVERIFY(MediaFiles::isUrl("rtsp://host/stream"));
        QVERIFY(!MediaFiles::isUrl("/home/user/a.mp3"));
        QVERIFY(!MediaFiles::isUrl("C:/Users/a.mp3"));
        QVERIFY(!MediaFiles::isUrl("file:///tmp/a.mp3"));
        QVERIFY(MediaFiles::toUrl("/tmp/a.mp3").isLocalFile());
    }

    void collectSortsNaturallyAndFiltersByKind() {
        const QStringList f = makeFiles({"Faixa 10.mp3", "Faixa 2.mp3", "Faixa 1.mp3", "capa.jpg", "filme.mp4"});
        Q_UNUSED(f);
        const QStringList audio = MediaFiles::collect({QUrl::fromLocalFile(m_dir.path())}, MediaKind::Audio);
        QCOMPARE(audio.size(), 3);
        QVERIFY(audio[0].endsWith("Faixa 1.mp3"));
        QVERIFY(audio[1].endsWith("Faixa 2.mp3"));
        QVERIFY(audio[2].endsWith("Faixa 10.mp3"));
        const QStringList video = MediaFiles::collect({QUrl::fromLocalFile(m_dir.path())}, MediaKind::Video);
        QCOMPARE(video.size(), 1);
    }

    void naturalCompareOrdersNumbersAndIgnoresCase() {
        using MediaFiles::naturalCompare;
        QVERIFY(naturalCompare("Faixa 2", "Faixa 10") < 0);
        QVERIFY(naturalCompare("Faixa 10", "Faixa 2") > 0);
        QVERIFY(naturalCompare("faixa 02", "FAIXA 2") == 0);
        QVERIFY(naturalCompare("a1b", "a1c") < 0);
        QVERIFY(naturalCompare("abc", "abcd") < 0);
        QVERIFY(naturalCompare("S01E09", "S01E10") < 0);
        QVERIFY(naturalCompare("", "x") < 0);
    }

    void addFilesIgnoresDuplicates() {
        MediaEngine e(MediaKind::Audio);
        const QStringList f = makeFiles({"a.mp3", "b.mp3"});
        e.addFiles(f);
        e.addFiles(f);
        QCOMPARE(e.files().size(), 2);
        QCOMPARE(e.currentIndex(), 0); // the first file is loaded when the list was empty
    }

    void moveKeepsTheCurrentTrack() {
        MediaEngine e(MediaKind::Audio);
        const QStringList f = makeFiles({"a.mp3", "b.mp3", "c.mp3", "d.mp3"});
        e.addFiles(f);
        e.playAt(1); // b
        e.move(0, 3); // a goes to the end: b, c, d, a
        QCOMPARE(e.currentPath(), f[1]);
        QCOMPARE(e.currentIndex(), 0);
        e.move(0, 2); // b moves: c, d, b, a
        QCOMPARE(e.currentPath(), f[1]);
        QCOMPARE(e.currentIndex(), 2);
        e.move(3, 0); // a to the front: a, c, d, b
        QCOMPARE(e.currentPath(), f[1]);
        QCOMPARE(e.currentIndex(), 3);
    }

    void removeAdjustsTheCurrentIndex() {
        MediaEngine e(MediaKind::Audio);
        const QStringList f = makeFiles({"a.mp3", "b.mp3", "c.mp3"});
        e.addFiles(f);
        e.playAt(2);
        e.removeAt(0);
        QCOMPARE(e.currentIndex(), 1);
        QCOMPARE(e.currentPath(), f[2]);
        e.removeAt(1); // removes the current one
        QCOMPARE(e.files().size(), 1);
        QCOMPARE(e.currentIndex(), 0);
        e.removeAt(0);
        QCOMPARE(e.currentIndex(), -1);
        QVERIFY(e.files().isEmpty());
    }

    void sortKeepsTheCurrentTrack() {
        MediaEngine e(MediaKind::Audio);
        const QStringList f = makeFiles({"Faixa 10.mp3", "Faixa 2.mp3", "Faixa 1.mp3"});
        e.addFiles(f);
        e.playAt(0); // Faixa 10
        e.sortByName();
        QCOMPARE(e.currentPath(), f[0]);
        QCOMPARE(e.currentIndex(), 2);
        QVERIFY(e.files()[0].endsWith("Faixa 1.mp3"));
    }

    void m3uRoundTripWithRelativeAndMissingEntries() {
        MediaEngine a(MediaKind::Audio);
        const QStringList f = makeFiles({"um.mp3", "dois.mp3"});
        a.addFiles(f);
        const QString m3u = m_dir.filePath("lista.m3u8");
        QVERIFY(a.savePlaylist(m3u));

        // append a relative entry and a missing one by hand
        QFile file(m3u);
        QVERIFY(file.open(QIODevice::Append | QIODevice::Text));
        file.write("tres.mp3\nnao-existe.mp3\nhttps://exemplo.org/radio.mp3\n");
        file.close();
        makeFiles({"tres.mp3"});

        QSettings().clear(); // start "b" without the playlist that "a" persisted
        MediaEngine b(MediaKind::Audio);
        QCOMPARE(b.loadPlaylist(m3u), 4); // 2 files + relative + url, minus the missing one
        QVERIFY(b.files().contains(m_dir.filePath("tres.mp3")));
        QVERIFY(b.files().contains("https://exemplo.org/radio.mp3"));
        QVERIFY(!b.files().join('|').contains("nao-existe"));
    }

    void playlistSurvivesARestart() {
        const QStringList f = makeFiles({"a.mp3", "b.mp3"});
        {
            MediaEngine e(MediaKind::Audio);
            e.addFiles(f);
            e.playAt(1);
        }
        MediaEngine again(MediaKind::Audio);
        QCOMPARE(again.files(), f);
        QCOMPARE(again.currentIndex(), 1);
    }

    void restoreSkipsFilesThatNoLongerExist() {
        const QStringList f = makeFiles({"x.mp3", "y.mp3", "z.mp3"});
        {
            MediaEngine e(MediaKind::Audio);
            e.addFiles(f);
            e.playAt(2);
        }
        QVERIFY(QFile::remove(f[0]));
        MediaEngine again(MediaKind::Audio);
        QCOMPARE(again.files().size(), 2);
        QCOMPARE(again.currentPath(), f[2]);
    }

    void rememberPlaylistCanBeDisabled() {
        AppSettings::setRememberPlaylist(false);
        const QStringList f = makeFiles({"p.mp3"});
        {
            MediaEngine e(MediaKind::Audio);
            e.addFiles(f);
        }
        MediaEngine again(MediaKind::Audio);
        QVERIFY(again.files().isEmpty());
        AppSettings::setRememberPlaylist(true);
    }

    void volumeShuffleRepeatArePersistedPerKind() {
        {
            MediaEngine v(MediaKind::Video);
            v.setVolume(33);
            v.setShuffle(true);
            v.cycleRepeat(); // Off -> All
        }
        MediaEngine v2(MediaKind::Video);
        QCOMPARE(v2.volume(), 33);
        QVERIFY(v2.shuffle());
        QCOMPARE(int(v2.repeat()), int(MediaEngine::Repeat::All));
        MediaEngine a(MediaKind::Audio);
        QCOMPARE(a.volume(), 70); // audio keeps its own defaults
    }

    void volumeAndRateAreClamped() {
        MediaEngine e(MediaKind::Audio);
        e.setVolume(500);
        QCOMPARE(e.volume(), 100);
        e.setVolume(-3);
        QCOMPARE(e.volume(), 0);
        e.setRate(100);
        QCOMPARE(e.rate(), 4.0);
        e.setRate(0.01);
        QCOMPARE(e.rate(), 0.25);
    }

    void sleepTimerStateIsExclusive() {
        MediaEngine e(MediaKind::Audio);
        e.setSleepMinutes(15);
        QCOMPARE(e.sleepMinutes(), 15);
        e.setSleepAtEnd(true);
        QCOMPARE(e.sleepMinutes(), 0);
        QVERIFY(e.sleepAtEnd());
        e.setSleepMinutes(0);
        QVERIFY(!e.sleepAtEnd());
    }

    void openFilesPlaysTheRequestedEntry() {
        MediaEngine e(MediaKind::Audio);
        const QStringList f = makeFiles({"a.mp3", "b.mp3", "c.mp3"});
        e.addFiles({f[0], f[1]});
        e.openFiles({f[2]});
        QCOMPARE(e.currentPath(), f[2]);
        e.openFiles({f[0]}); // already in the list: just plays it
        QCOMPARE(e.currentPath(), f[0]);
        QCOMPARE(e.files().size(), 3);
    }
};

QTEST_MAIN(TstEngine)
#include "tst_engine.moc"
