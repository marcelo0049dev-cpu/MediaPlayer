#ifndef MEDIAPLAYER_ICONS_H
#define MEDIAPLAYER_ICONS_H

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QRectF>

class QPainter;

// Vector icons drawn with QPainter, so the app needs no image resources.
namespace Icons {

enum class Id {
    Play, Pause, Stop, Next, Previous, SeekForward, SeekBack,
    Volume, Mute, Shuffle, Repeat, RepeatOne, Folder, Playlist,
    Back, Close, Visualizer, Video, Music, Fullscreen, More
};

void paint(QPainter &p, Id id, const QRectF &rect, const QColor &color);
QPixmap pixmap(Id id, const QColor &color, int size, qreal dpr = 2.0);

// `checked` (optional) is used for the "On" state of checkable buttons.
QIcon make(Id id, const QColor &normal, const QColor &checked = QColor());
QIcon appIcon();
QPixmap appPixmap(int size);

} // namespace Icons

#endif // MEDIAPLAYER_ICONS_H
