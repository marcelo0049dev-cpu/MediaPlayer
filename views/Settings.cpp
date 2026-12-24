#include "Settings.h"

#include <QSettings>
#include <QtGlobal>

namespace AppSettings {
namespace {
constexpr auto kGroup = "prefs";

QVariant get(const char *key, const QVariant &def) {
    QSettings s;
    s.beginGroup(kGroup);
    return s.value(key, def);
}

void set(const char *key, const QVariant &v) {
    QSettings s;
    s.beginGroup(kGroup);
    s.setValue(key, v);
    emit notifier()->changed();
}
} // namespace

SettingsNotifier *notifier() {
    static SettingsNotifier n;
    return &n;
}

int seekSeconds() { return qBound(1, get("seekSeconds", 10).toInt(), 300); }
int volumeStep() { return qBound(1, get("volumeStep", 5).toInt(), 50); }
bool rememberPlaylist() { return get("rememberPlaylist", true).toBool(); }
bool resumePlayback() { return get("resumePlayback", true).toBool(); }
bool autoSubtitles() { return get("autoSubtitles", true).toBool(); }
int subtitleScale() { return qBound(60, get("subtitleScale", 100).toInt(), 200); }

void setSeekSeconds(int v) { set("seekSeconds", qBound(1, v, 300)); }
void setVolumeStep(int v) { set("volumeStep", qBound(1, v, 50)); }
void setRememberPlaylist(bool v) { set("rememberPlaylist", v); }
void setResumePlayback(bool v) { set("resumePlayback", v); }
void setAutoSubtitles(bool v) { set("autoSubtitles", v); }
void setSubtitleScale(int v) { set("subtitleScale", qBound(60, v, 200)); }

void resetDefaults() {
    QSettings s;
    s.remove(kGroup);
    emit notifier()->changed();
}

} // namespace AppSettings
