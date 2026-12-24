#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileInfo>
#include <QSettings>
#include <QStackedWidget>

#include "AudioView.h"
#include "Dialogs.h"
#include "HomeView.h"
#include "MediaEngine.h"
#include "videoView.h"

#ifdef HAVE_MPRIS
#include "Mpris.h"
#endif

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("MediaPlayer");
    setMinimumSize(900, 580);
    m_normalMin = minimumSize();

    m_stack = new QStackedWidget(this);
    m_home = new HomeView(m_stack);
    m_video = new VideoView(m_stack);
    m_audio = new AudioView(m_stack);
    m_stack->addWidget(m_home);
    m_stack->addWidget(m_video);
    m_stack->addWidget(m_audio);
    setCentralWidget(m_stack);

    // Window-level actions, shared by the "more" menus.
    m_actTop = new QAction(tr("Manter sempre à frente"), this);
    m_actTop->setCheckable(true);
    m_actTop->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    m_actMini = new QAction(tr("Modo mini"), this);
    m_actMini->setCheckable(true);
    m_actMini->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_M));
    auto *actPrefs = new QAction(tr("Preferências…"), this);
    actPrefs->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma));
    auto *actKeys = new QAction(tr("Atalhos de teclado"), this);
    actKeys->setShortcut(QKeySequence(Qt::Key_F1));
    auto *actAbout = new QAction(tr("Sobre o MediaPlayer"), this);
    for (QAction *a : {m_actTop, m_actMini, actPrefs, actKeys})
        addAction(a); // keeps the shortcuts alive in every view

    connect(m_actTop, &QAction::toggled, this, &MainWindow::setAlwaysOnTop);
    connect(m_actMini, &QAction::toggled, this, &MainWindow::setMiniMode);
    connect(actPrefs, &QAction::triggered, this, [this] { PreferencesDialog(this).exec(); });
    connect(actKeys, &QAction::triggered, this, [this] { ShortcutsDialog(this).exec(); });
    connect(actAbout, &QAction::triggered, this, [this] { AboutDialog(this).exec(); });

    const QList<QAction *> shared{m_actTop, m_actMini, actPrefs, actKeys, actAbout};
    m_video->setWindowActions(shared);
    m_audio->setWindowActions(shared);

    connect(m_home, &HomeView::videoRequested, this, [this] { showView(m_video); });
    connect(m_home, &HomeView::audioRequested, this, [this] { showView(m_audio); });
    connect(m_home, &HomeView::preferencesRequested, actPrefs, &QAction::trigger);
    connect(m_home, &HomeView::shortcutsRequested, actKeys, &QAction::trigger);
    connect(m_home, &HomeView::aboutRequested, actAbout, &QAction::trigger);
    connect(m_video, &VideoView::backRequested, this, &MainWindow::showHome);
    connect(m_audio, &AudioView::backRequested, this, &MainWindow::showHome);

#ifdef HAVE_MPRIS
    m_mpris = new Mpris(this);
    m_mpris->setRaiseHandler([this] {
        showNormal();
        raise();
        activateWindow();
    });
    m_mpris->start();
    connect(m_stack, &QStackedWidget::currentChanged, this, [this] { syncMpris(); });
#endif

    QSettings s;
    if (!restoreGeometry(s.value("window/geometry").toByteArray()))
        resize(1180, 720);
}

MainWindow::~MainWindow() = default;

void MainWindow::syncMpris() {
#ifdef HAVE_MPRIS
    QWidget *cur = m_stack->currentWidget();
    m_mpris->setEngine(cur == m_video ? m_video->engine() : cur == m_audio ? m_audio->engine() : nullptr);
#endif
}

void MainWindow::showView(QWidget *view) {
    if (view != m_video)
        m_video->leave();
    if (view != m_audio)
        m_audio->leave();
    m_stack->setCurrentWidget(view);
}

void MainWindow::showHome() {
    if (m_mini)
        m_actMini->setChecked(false);
    showView(m_home);
}

void MainWindow::setAlwaysOnTop(bool on) {
    if (bool(windowFlags() & Qt::WindowStaysOnTopHint) == on)
        return;
    setWindowFlag(Qt::WindowStaysOnTopHint, on);
    show(); // changing window flags hides the window
}

void MainWindow::setMiniMode(bool on) {
    if (m_mini == on)
        return;
    QWidget *cur = m_stack->currentWidget();
    if (on && cur == m_home) { // nothing to shrink on the start screen
        m_actMini->setChecked(false);
        return;
    }
    m_mini = on;
    if (on) {
        m_normalGeometry = saveGeometry();
        m_normalMin = minimumSize();
        m_topBeforeMini = m_actTop->isChecked();
        m_actTop->setChecked(true);
        setMinimumSize(360, 300);
        if (cur == m_video) {
            m_video->setCompact(true);
            resize(640, 380);
        } else {
            m_audio->setCompact(true);
            resize(400, 580);
        }
    } else {
        m_video->setCompact(false);
        m_audio->setCompact(false);
        setMinimumSize(m_normalMin);
        restoreGeometry(m_normalGeometry);
        m_actTop->setChecked(m_topBeforeMini);
    }
}

void MainWindow::openPaths(const QStringList &args) {
    MediaKind forced = MediaKind::Video;
    bool hasForced = false;
    QStringList entries;
    for (const QString &a : args) {
        if (a == "--video" || a == "--audio") {
            forced = a == "--video" ? MediaKind::Video : MediaKind::Audio;
            hasForced = true;
        } else {
            entries << a;
        }
    }

    const MediaKind fallback = hasForced ? forced : (m_stack->currentWidget() == m_audio ? MediaKind::Audio : MediaKind::Video);
    QStringList videos, audios;
    for (const QString &e : entries) {
        if (MediaFiles::isUrl(e)) {
            (fallback == MediaKind::Audio ? audios : videos) << e;
            continue;
        }
        const QFileInfo fi(e);
        if (fi.isDir()) {
            videos << MediaFiles::collect({QUrl::fromLocalFile(e)}, MediaKind::Video);
            audios << MediaFiles::collect({QUrl::fromLocalFile(e)}, MediaKind::Audio);
        } else if (!fi.exists()) {
            continue;
        } else if (hasForced) {
            (forced == MediaKind::Audio ? audios : videos) << e;
        } else if (MediaFiles::isSupported(e, MediaKind::Audio)) {
            audios << e;
        } else {
            videos << e; // video extensions and anything unknown: let the backend try
        }
    }

    if (!videos.isEmpty())
        m_video->engine()->openFiles(videos);
    if (!audios.isEmpty())
        m_audio->engine()->openFiles(audios);
    if (!videos.isEmpty() || !audios.isEmpty())
        showView(!videos.isEmpty() ? static_cast<QWidget *>(m_video) : static_cast<QWidget *>(m_audio));

    // Bring the window to the front (also when only re-launched without files).
    if (isMinimized())
        showNormal();
    raise();
    activateWindow();
}

void MainWindow::closeEvent(QCloseEvent *e) {
    if (m_mini)
        m_actMini->setChecked(false);
    QSettings s;
    s.setValue("window/geometry", saveGeometry());
    QMainWindow::closeEvent(e);
}
