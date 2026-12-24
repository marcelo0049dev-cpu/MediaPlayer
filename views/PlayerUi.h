#ifndef MEDIAPLAYER_PLAYERUI_H
#define MEDIAPLAYER_PLAYERUI_H

#include <functional>

class QMenu;
class QWidget;
class MediaEngine;
class Toast;

// Pieces shared by the video and audio views.
namespace PlayerUi {

// Keyboard shortcuts common to both views (transport, volume, speed, media keys).
// `onAction` runs after each one (the video view uses it to wake the controls).
void installShortcuts(QWidget *view, MediaEngine *engine, Toast *toast, std::function<void()> onAction = {});

// Shows toasts for engine events (shuffle, repeat, mute, speed, sleep timer, messages).
void connectToasts(MediaEngine *engine, Toast *toast);

void addSpeedMenu(QMenu *parent, MediaEngine *engine);
void addSleepMenu(QMenu *parent, MediaEngine *engine);

void importPlaylistDialog(QWidget *parent, MediaEngine *engine);
void exportPlaylistDialog(QWidget *parent, MediaEngine *engine);
void openUrlDialog(QWidget *parent, MediaEngine *engine);

// Pops the menu up above `anchor`, right-aligned (the controls are at the bottom).
void showMenuAbove(QMenu &menu, QWidget *anchor);

} // namespace PlayerUi

#endif // MEDIAPLAYER_PLAYERUI_H
