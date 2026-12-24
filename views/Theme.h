#ifndef MEDIAPLAYER_THEME_H
#define MEDIAPLAYER_THEME_H

#include <QColor>
#include <QString>

class QApplication;

// Dark purple / violet palette shared by every view.
namespace Theme {

inline const QColor text{0xec, 0xe6, 0xff};
inline const QColor dim{0x9a, 0x8c, 0xc2};
inline const QColor accent{0xa7, 0x8b, 0xfa};
inline const QColor violet{0x8b, 0x5c, 0xf6};
inline const QColor magenta{0xd9, 0x46, 0xef};
inline const QColor indigo{0x63, 0x66, 0xf1};
inline const QColor surface{0x1b, 0x12, 0x30};
inline const QColor border{0x3a, 0x2a, 0x63};

QString styleSheet();
void apply(QApplication &app);

} // namespace Theme

#endif // MEDIAPLAYER_THEME_H
