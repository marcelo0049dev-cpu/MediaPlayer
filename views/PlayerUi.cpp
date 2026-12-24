#include "PlayerUi.h"

#include <QActionGroup>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QKeySequence>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>

#include "MediaEngine.h"
#include "Settings.h"
#include "Widgets.h"

namespace PlayerUi {
namespace {

const qreal kRates[] = {0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0};

QString rateText(qreal r) {
    return QStringLiteral("%1×").arg(QLocale().toString(r, 'g', 3));
}

// Next slower / faster preset relative to the current rate.
qreal stepRate(qreal cur, int dir) {
    if (dir > 0) {
        for (qreal r : kRates)
            if (r > cur + 0.001)
                return r;
        return kRates[std::size(kRates) - 1];
    }
    for (int i = int(std::size(kRates)) - 1; i >= 0; --i)
        if (kRates[i] < cur - 0.001)
            return kRates[i];
    return kRates[0];
}

} // namespace

void installShortcuts(QWidget *view, MediaEngine *eng, Toast *toast, std::function<void()> onAction) {
    auto act = [onAction](std::function<void()> f) {
        return [f, onAction] {
            f();
            if (onAction)
                onAction();
        };
    };
    auto seek = [eng](int dir, int mult) {
        eng->seekBy(qint64(dir) * mult * 1000LL * AppSettings::seekSeconds());
    };
    auto volume = [eng, toast](int dir) {
        eng->setVolume(eng->volume() + dir * AppSettings::volumeStep());
        toast->showMessage(QObject::tr("Volume: %1%").arg(eng->volume()), 1200);
    };

    addShortcut(view, QKeySequence(Qt::Key_Space), act([eng] { eng->togglePlay(); }));
    addShortcut(view, QKeySequence(Qt::Key_K), act([eng] { eng->togglePlay(); }));
    addShortcut(view, QKeySequence(Qt::Key_Right), act([seek] { seek(1, 1); }));
    addShortcut(view, QKeySequence(Qt::Key_Left), act([seek] { seek(-1, 1); }));
    addShortcut(view, QKeySequence(Qt::SHIFT | Qt::Key_Right), act([seek] { seek(1, 6); }));
    addShortcut(view, QKeySequence(Qt::SHIFT | Qt::Key_Left), act([seek] { seek(-1, 6); }));
    addShortcut(view, QKeySequence(Qt::Key_Up), act([volume] { volume(1); }));
    addShortcut(view, QKeySequence(Qt::Key_Down), act([volume] { volume(-1); }));
    addShortcut(view, QKeySequence(Qt::Key_M), act([eng] { eng->toggleMute(); }));
    addShortcut(view, QKeySequence(Qt::Key_N), act([eng] { eng->next(); }));
    addShortcut(view, QKeySequence(Qt::CTRL | Qt::Key_Right), act([eng] { eng->next(); }));
    addShortcut(view, QKeySequence(Qt::Key_P), act([eng] { eng->previous(); }));
    addShortcut(view, QKeySequence(Qt::CTRL | Qt::Key_Left), act([eng] { eng->previous(); }));
    addShortcut(view, QKeySequence(Qt::Key_S), act([eng] { eng->stop(); }));
    addShortcut(view, QKeySequence(Qt::Key_R), act([eng] { eng->setShuffle(!eng->shuffle()); }));
    addShortcut(view, QKeySequence(Qt::Key_T), act([eng] { eng->cycleRepeat(); }));
    addShortcut(view, QKeySequence(Qt::Key_BracketRight), act([eng] { eng->setRate(stepRate(eng->rate(), 1)); }));
    addShortcut(view, QKeySequence(Qt::Key_BracketLeft), act([eng] { eng->setRate(stepRate(eng->rate(), -1)); }));
    addShortcut(view, QKeySequence(Qt::Key_Backslash), act([eng] { eng->setRate(1.0); }));

    // Keyboard media keys (delivered to the focused window on every platform).
    addShortcut(view, QKeySequence(Qt::Key_MediaTogglePlayPause), act([eng] { eng->togglePlay(); }));
    addShortcut(view, QKeySequence(Qt::Key_MediaPlay), act([eng] { eng->togglePlay(); }));
    addShortcut(view, QKeySequence(Qt::Key_MediaPause), act([eng] { eng->pause(); }));
    addShortcut(view, QKeySequence(Qt::Key_MediaStop), act([eng] { eng->stop(); }));
    addShortcut(view, QKeySequence(Qt::Key_MediaNext), act([eng] { eng->next(); }));
    addShortcut(view, QKeySequence(Qt::Key_MediaPrevious), act([eng] { eng->previous(); }));
}

void connectToasts(MediaEngine *engine, Toast *toast) {
    QObject::connect(engine, &MediaEngine::message, toast, [toast](const QString &t) { toast->showMessage(t); });
    QObject::connect(engine, &MediaEngine::shuffleChanged, toast, [toast](bool on) {
        toast->showMessage(on ? QObject::tr("Aleatório: ligado") : QObject::tr("Aleatório: desligado"));
    });
    QObject::connect(engine, &MediaEngine::repeatChanged, toast, [toast](MediaEngine::Repeat r) {
        toast->showMessage(r == MediaEngine::Repeat::Off   ? QObject::tr("Repetir: desligado")
                           : r == MediaEngine::Repeat::All ? QObject::tr("Repetir: playlist")
                                                           : QObject::tr("Repetir: faixa actual"));
    });
    QObject::connect(engine, &MediaEngine::mutedChanged, toast, [toast](bool m) {
        toast->showMessage(m ? QObject::tr("Silenciado") : QObject::tr("Som ligado"), 1200);
    });
    QObject::connect(engine, &MediaEngine::rateChanged, toast, [toast](qreal r) {
        toast->showMessage(QObject::tr("Velocidade: %1").arg(rateText(r)), 1400);
    });
}

void addSpeedMenu(QMenu *parent, MediaEngine *engine) {
    QMenu *m = parent->addMenu(QObject::tr("Velocidade ([ ] e \\)"));
    auto *group = new QActionGroup(m);
    for (qreal r : kRates) {
        QAction *a = m->addAction(r == 1.0 ? QObject::tr("Normal") : rateText(r));
        a->setCheckable(true);
        a->setChecked(qAbs(engine->rate() - r) < 0.001);
        group->addAction(a);
        QObject::connect(a, &QAction::triggered, engine, [engine, r] { engine->setRate(r); });
    }
}

void addSleepMenu(QMenu *parent, MediaEngine *engine) {
    QMenu *m = parent->addMenu(QObject::tr("Temporizador"));
    auto *group = new QActionGroup(m);
    auto add = [&](const QString &text, bool checked, std::function<void()> fn) {
        QAction *a = m->addAction(text);
        a->setCheckable(true);
        a->setChecked(checked);
        group->addAction(a);
        QObject::connect(a, &QAction::triggered, engine, fn);
    };
    const bool off = engine->sleepMinutes() == 0 && !engine->sleepAtEnd();
    add(QObject::tr("Desligado"), off, [engine] { engine->setSleepMinutes(0); });
    for (int min : {15, 30, 45, 60, 90})
        add(QObject::tr("%1 minutos").arg(min), engine->sleepMinutes() == min, [engine, min] { engine->setSleepMinutes(min); });
    add(QObject::tr("No fim da faixa"), engine->sleepAtEnd(), [engine] { engine->setSleepAtEnd(true); });
}

void importPlaylistDialog(QWidget *parent, MediaEngine *engine) {
    QSettings s;
    const QString path = QFileDialog::getOpenFileName(parent, QObject::tr("Abrir playlist"),
                                                      s.value("playlistDir").toString(),
                                                      QObject::tr("Playlists (*.m3u *.m3u8)"));
    if (path.isEmpty())
        return;
    s.setValue("playlistDir", QFileInfo(path).absolutePath());
    const int n = engine->loadPlaylist(path);
    if (n < 0)
        QMessageBox::warning(parent, QObject::tr("Abrir playlist"), QObject::tr("Não foi possível ler o ficheiro."));
    else if (n == 0)
        QMessageBox::information(parent, QObject::tr("Abrir playlist"),
                                 QObject::tr("Não foi adicionado nenhum ficheiro (já existem ou deixaram de existir)."));
}

void exportPlaylistDialog(QWidget *parent, MediaEngine *engine) {
    QSettings s;
    QString path = QFileDialog::getSaveFileName(parent, QObject::tr("Guardar playlist"),
                                                s.value("playlistDir").toString() + "/playlist.m3u8",
                                                QObject::tr("Playlist M3U (*.m3u8 *.m3u)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += ".m3u8";
    s.setValue("playlistDir", QFileInfo(path).absolutePath());
    if (!engine->savePlaylist(path))
        QMessageBox::warning(parent, QObject::tr("Guardar playlist"),
                             QObject::tr("Não foi possível escrever em \"%1\".").arg(path));
}

void openUrlDialog(QWidget *parent, MediaEngine *engine) {
    bool ok = false;
    const QString text = QInputDialog::getText(parent, QObject::tr("Abrir endereço"),
                                               QObject::tr("Endereço do ficheiro ou stream (http, https, rtsp…):"),
                                               QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || text.isEmpty())
        return;
    if (MediaFiles::isUrl(text) || QFileInfo::exists(text))
        engine->openFiles({text});
    else
        QMessageBox::warning(parent, QObject::tr("Abrir endereço"),
                             QObject::tr("\"%1\" não parece ser um endereço válido nem um ficheiro existente.").arg(text));
}

void showMenuAbove(QMenu &menu, QWidget *anchor) {
    const QSize s = menu.sizeHint();
    menu.exec(anchor->mapToGlobal(QPoint(anchor->width() - s.width(), -s.height() - 6)));
}

} // namespace PlayerUi
