#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "Subtitles.h"

class TstSubtitles : public QObject {
    Q_OBJECT
private slots:
    void parsesSrt() {
        const QByteArray srt =
            "1\r\n00:00:01,000 --> 00:00:03,500\r\nOlá, <i>mundo</i>!\r\n\r\n"
            "2\r\n00:00:04,000 --> 00:00:06,000\r\nLinha 1\r\nLinha 2\r\n\r\n";
        const SubtitleTrack t = SubtitleTrack::parse(srt);
        QCOMPARE(t.size(), 2);
        QCOMPARE(t.cues()[0].start, 1000);
        QCOMPARE(t.cues()[0].end, 3500);
        QCOMPARE(t.cues()[0].html, QString("Olá, <i>mundo</i>!"));
        QCOMPARE(t.cues()[1].html, QString("Linha 1<br>Linha 2"));
    }

    void parsesVttWithHeaderAndShortTimes() {
        const QByteArray vtt =
            "WEBVTT\n\nNOTE comentário\n\n"
            "00:01.500 --> 00:03.000 align:center\nPrimeira\n\n"
            "01:02:03.250 --> 01:02:04.000\nSegunda\n";
        const SubtitleTrack t = SubtitleTrack::parse(vtt);
        QCOMPARE(t.size(), 2);
        QCOMPARE(t.cues()[0].start, 1500);
        QCOMPARE(t.cues()[1].start, (1 * 3600 + 2 * 60 + 3) * 1000 + 250);
    }

    void stripsUnsafeMarkup() {
        QCOMPARE(SubtitleTrack::cleanText("{\\an8}<font color=\"red\">Olá</font> <b>x</b>"), QString("Olá <b>x</b>"));
        QCOMPARE(SubtitleTrack::cleanText("a < b & c"), QString("a &lt; b &amp; c"));
        QVERIFY(!SubtitleTrack::cleanText("<script>alert(1)</script>").contains("<script"));
    }

    void findsCueAtTimeWithOffset() {
        SubtitleTrack t = SubtitleTrack::parse("1\n00:00:01,000 --> 00:00:02,000\nA\n\n2\n00:00:03,000 --> 00:00:04,000\nB\n");
        QCOMPARE(t.htmlAt(500), QString());
        QCOMPARE(t.htmlAt(1000), QString("A"));
        QCOMPARE(t.htmlAt(1999), QString("A"));
        QCOMPARE(t.htmlAt(2000), QString()); // end is exclusive
        QCOMPARE(t.htmlAt(3500), QString("B"));
        t.setOffset(1000); // show 1 s later
        QCOMPARE(t.htmlAt(1500), QString());
        QCOMPARE(t.htmlAt(2500), QString("A"));
    }

    void handlesOverlappingCues() {
        const SubtitleTrack t = SubtitleTrack::parse("1\n00:00:01,000 --> 00:00:10,000\nLong\n\n2\n00:00:02,000 --> 00:00:03,000\nShort\n");
        QCOMPARE(t.htmlAt(2500), QString("Short"));
        QCOMPARE(t.htmlAt(5000), QString("Long"));
    }

    void decodesLatin1Fallback() {
        QByteArray srt = "1\n00:00:01,000 --> 00:00:02,000\nA";
        srt += char(0xE7); // 'ç' in Latin-1, invalid as UTF-8
        srt += "\xE3o\n";  // 'ã' + "o"
        const SubtitleTrack t = SubtitleTrack::parse(srt);
        QCOMPARE(t.size(), 1);
        QCOMPARE(t.cues()[0].html, QStringLiteral("A\u00e7\u00e3o"));
    }

    void ignoresGarbage() {
        QVERIFY(SubtitleTrack::parse("isto não é uma legenda").isEmpty());
        QVERIFY(SubtitleTrack::parse("").isEmpty());
    }

    void findsAdjacentFilePreferringPortuguese() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto touch = [&](const QString &n) {
            QFile f(dir.filePath(n));
            QVERIFY(f.open(QIODevice::WriteOnly));
        };
        touch("filme.mkv");
        touch("filme.en.srt");
        touch("filme.pt.srt");
        touch("outro.srt");
        QCOMPARE(QFileInfo(SubtitleTrack::findFor(dir.filePath("filme.mkv"))).fileName(), QString("filme.pt.srt"));
        touch("solo.mp4");
        QCOMPARE(SubtitleTrack::findFor(dir.filePath("solo.mp4")), QString());
    }
};

QTEST_MAIN(TstSubtitles)
#include "tst_subtitles.moc"
