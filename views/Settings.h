#ifndef MEDIAPLAYER_SETTINGS_H
#define MEDIAPLAYER_SETTINGS_H

#include <QObject>

// Emits `changed()` whenever any preference is written.
class SettingsNotifier : public QObject {
    Q_OBJECT
signals:
    void changed();
};

// Typed access to the user preferences (stored with QSettings).
namespace AppSettings {

SettingsNotifier *notifier();

int seekSeconds();        // step for the arrow keys / seek buttons
int volumeStep();         // step for Up / Down
bool rememberPlaylist();  // restore playlists on start
bool resumePlayback();    // continue where the file was left
bool autoSubtitles();     // load subtitles found next to the video
int subtitleScale();      // percent, 60..200

void setSeekSeconds(int v);
void setVolumeStep(int v);
void setRememberPlaylist(bool v);
void setResumePlayback(bool v);
void setAutoSubtitles(bool v);
void setSubtitleScale(int v);
void resetDefaults();

} // namespace AppSettings

#endif // MEDIAPLAYER_SETTINGS_H
