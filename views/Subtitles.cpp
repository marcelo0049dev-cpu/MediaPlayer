#include "Subtitles.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QTextDocument>
#include <algorithm>

namespace {

qint64 toMs(const QString &h, const QString &m, const QString &s, const QString &frac) {
    return (h.toLongLong() * 3600 + m.toLongLong() * 60 + s.toLongLong()) * 1000
           + frac.leftJustified(3, '0').left(3).toLongLong();
}

QString decode(const QByteArray &raw) {
    QByteArray data = raw;
    if (data.startsWith("\xEF\xBB\xBF"))
        data.remove(0, 3);
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString text = utf8(data);
    if (!utf8.hasError())
        return text;
    return QString::fromLatin1(data); // legacy single-byte files (typically Windows-1252)
}

} // namespace

QString SubtitleTrack::cleanText(const QString &raw) {
    QString t = raw.trimmed();
    t.remove(QRegularExpression(R"(\{\\[^}]*\})")); // ASS override codes such as {\an8}
    t = t.toHtmlEscaped();
    t.replace(QRegularExpression(R"(&lt;(/?)([ibu])&gt;)", QRegularExpression::CaseInsensitiveOption),
              QStringLiteral("<\\1\\2>"));
    t.remove(QRegularExpression(R"(&lt;/?.*?&gt;)")); // any other tag, e.g. <font>
    t = t.trimmed();
    t.replace(QRegularExpression(R"(\n\s*\n)"), QStringLiteral("\n")); // blank lines inside a cue
    t.replace('\n', QStringLiteral("<br>"));
    return t;
}

SubtitleTrack SubtitleTrack::parse(const QByteArray &data) {
    SubtitleTrack track;
    QString text = decode(data);
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace('\r', '\n');

    static const QRegularExpression timeRe(
        R"((?:(\d+):)?(\d{1,2}):(\d{2})[.,](\d{1,3})\s*-->\s*(?:(\d+):)?(\d{1,2}):(\d{2})[.,](\d{1,3}))");
    static const QRegularExpression blankRe(R"(\n{2,})");

    const QStringList blocks = text.split(blankRe, Qt::SkipEmptyParts);
    for (const QString &block : blocks) {
        const QStringList lines = block.split('\n');
        int timeLine = -1;
        QRegularExpressionMatch m;
        for (int i = 0; i < lines.size() && i < 3; ++i) { // the time line is first or second
            m = timeRe.match(lines[i]);
            if (m.hasMatch()) {
                timeLine = i;
                break;
            }
        }
        if (timeLine < 0)
            continue; // WEBVTT header, NOTE blocks, garbage

        SubtitleCue cue;
        cue.start = toMs(m.captured(1).isEmpty() ? "0" : m.captured(1), m.captured(2), m.captured(3), m.captured(4));
        cue.end = toMs(m.captured(5).isEmpty() ? "0" : m.captured(5), m.captured(6), m.captured(7), m.captured(8));
        cue.html = cleanText(QStringList(lines.mid(timeLine + 1)).join('\n'));
        if (!cue.html.isEmpty() && cue.end > cue.start)
            track.m_cues.push_back(cue);
    }
    std::stable_sort(track.m_cues.begin(), track.m_cues.end(),
                     [](const SubtitleCue &a, const SubtitleCue &b) { return a.start < b.start; });
    return track;
}

SubtitleTrack SubtitleTrack::load(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    SubtitleTrack t = parse(f.readAll());
    t.m_path = path;
    return t;
}

QString SubtitleTrack::findFor(const QString &mediaPath) {
    const QFileInfo fi(mediaPath);
    if (!fi.exists())
        return {};
    const QString base = fi.completeBaseName();
    const QStringList names = fi.dir().entryList({"*.srt", "*.vtt"}, QDir::Files, QDir::Name);
    QString best;
    for (const QString &n : names) {
        if (!n.startsWith(base + ".", Qt::CaseInsensitive))
            continue;
        if (n.contains(".pt", Qt::CaseInsensitive))
            return fi.dir().filePath(n); // Portuguese first
        if (best.isEmpty())
            best = n;
    }
    return best.isEmpty() ? QString() : fi.dir().filePath(best);
}

QString SubtitleTrack::htmlAt(qint64 ms) const {
    const qint64 t = ms - m_offset;
    auto it = std::upper_bound(m_cues.begin(), m_cues.end(), t,
                               [](qint64 v, const SubtitleCue &c) { return v < c.start; });
    // Cues can overlap, so look back a few entries.
    for (int i = 0; i < 4 && it != m_cues.begin(); ++i) {
        --it;
        if (t >= it->start && t < it->end)
            return it->html;
    }
    return {};
}

// ------------------------------------------------------------ SubtitleOverlay

SubtitleOverlay::SubtitleOverlay(QWidget *parent) : QLabel(parent) {
    setObjectName("subtitle");
    setTextFormat(Qt::RichText);
    setAlignment(Qt::AlignCenter);
    setWordWrap(true);
    setContentsMargins(14, 6, 14, 6);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setStyleSheet("QLabel#subtitle { background: rgba(0,0,0,165); color: #ffffff; border-radius: 8px; }");
    hide();
}

void SubtitleOverlay::setCue(const QString &html) {
    if (html == m_html)
        return;
    m_html = html;
    relayout();
}

void SubtitleOverlay::setScale(int percent) {
    m_scale = percent;
    relayout();
}

void SubtitleOverlay::layoutOver(const QSize &area) {
    m_area = area;
    relayout();
}

void SubtitleOverlay::relayout() {
    if (m_html.isEmpty() || m_area.isEmpty()) {
        hide();
        return;
    }
    QFont f = font();
    f.setPixelSize(qMax(14, int(m_area.height() * 0.04 * m_scale / 100.0)));
    f.setWeight(QFont::DemiBold);
    setFont(f);

    const int mx = contentsMargins().left() + contentsMargins().right();
    const int my = contentsMargins().top() + contentsMargins().bottom();
    const int maxTextW = qMax(80, int(m_area.width() * 0.8) - mx);

    QTextDocument doc;
    doc.setDefaultFont(f);
    doc.setHtml(m_html);
    doc.setTextWidth(maxTextW);
    const int w = qMin(maxTextW, int(doc.idealWidth()) + 4);
    doc.setTextWidth(w);
    const int h = int(doc.size().height());

    setText(m_html);
    setFixedSize(w + mx, h + my);
    move((m_area.width() - width()) / 2, m_area.height() - height() - int(m_area.height() * 0.07));
    show();
    raise();
}
