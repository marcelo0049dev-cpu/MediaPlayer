#ifndef MEDIAPLAYER_SUBTITLES_H
#define MEDIAPLAYER_SUBTITLES_H

#include <QLabel>
#include <QString>
#include <QVector>

struct SubtitleCue {
    qint64 start = 0; // ms
    qint64 end = 0;   // ms
    QString html;     // sanitized rich text (only <i>, <b>, <u>, <br>)
};

// External subtitles in SubRip (.srt) or WebVTT (.vtt) format.
class SubtitleTrack {
public:
    // Reads UTF-8 (with or without BOM), falling back to Latin-1.
    static SubtitleTrack load(const QString &path);
    static SubtitleTrack parse(const QByteArray &data);
    // Subtitle file placed next to the media file (same base name, e.g. film.pt.srt).
    static QString findFor(const QString &mediaPath);
    static QString cleanText(const QString &raw);

    bool isEmpty() const { return m_cues.isEmpty(); }
    int size() const { return int(m_cues.size()); }
    const QVector<SubtitleCue> &cues() const { return m_cues; }
    QString path() const { return m_path; }

    // Positive offset shows subtitles later.
    void setOffset(qint64 ms) { m_offset = ms; }
    qint64 offset() const { return m_offset; }

    // Rich text of the cue visible at `ms`, or empty.
    QString htmlAt(qint64 ms) const;

private:
    QVector<SubtitleCue> m_cues;
    QString m_path;
    qint64 m_offset = 0;
};

// Label drawn over the video; sizes itself to the text.
class SubtitleOverlay : public QLabel {
    Q_OBJECT
public:
    explicit SubtitleOverlay(QWidget *parent);
    void setCue(const QString &html);
    void setScale(int percent);
    // Call whenever the video area changes size.
    void layoutOver(const QSize &area);

private:
    void relayout();
    QString m_html;
    QSize m_area;
    int m_scale = 100;
};

#endif // MEDIAPLAYER_SUBTITLES_H
