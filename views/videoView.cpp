#include "videoView.h"

#include <QActionGroup>
#include <QApplication>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVideoSink>

#include "Icons.h"
#include "PlayerUi.h"
#include "Settings.h"
#include "Theme.h"

namespace {
constexpr int kPanelWidth = 340;
}

VideoView::VideoView(QWidget *parent) : QWidget(parent) {
    setObjectName("view");
    setAttribute(Qt::WA_StyledBackground);
    setAcceptDrops(true);

    m_engine = new MediaEngine(MediaKind::Video, this);
    buildUi();
    wire();
    addShortcuts();
}

VideoView::~VideoView() = default;

void VideoView::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 18, 24, 18);
    root->setSpacing(14);

    // Header: back button, current title, fullscreen.
    m_header = new QWidget(this);
    auto *hl = new QHBoxLayout(m_header);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(12);
    m_btnBack = new QPushButton(tr("Início"), m_header);
    m_btnBack->setObjectName("pill");
    m_btnBack->setIcon(Icons::make(Icons::Id::Back, Theme::text));
    m_btnBack->setIconSize(QSize(18, 18));
    m_btnBack->setToolTip(tr("Voltar ao ecrã de escolha (Backspace)"));
    m_btnBack->setCursor(Qt::PointingHandCursor);
    m_btnBack->setFocusPolicy(Qt::NoFocus);
    m_lblTitle = new ElidedLabel(m_header);
    m_lblTitle->setObjectName("title");
    m_btnFullscreen = new QPushButton(m_header);
    m_btnFullscreen->setIcon(Icons::make(Icons::Id::Fullscreen, Theme::text));
    m_btnFullscreen->setIconSize(QSize(20, 20));
    m_btnFullscreen->setFixedSize(38, 38);
    m_btnFullscreen->setToolTip(tr("Ecrã inteiro (F)"));
    m_btnFullscreen->setCursor(Qt::PointingHandCursor);
    m_btnFullscreen->setFocusPolicy(Qt::NoFocus);
    hl->addWidget(m_btnBack);
    hl->addWidget(m_lblTitle, 1);
    hl->addWidget(m_btnFullscreen);
    root->addWidget(m_header);

    // Content: [video | empty state] + playlist panel.
    m_content = new QWidget(this);
    auto *cl = new QHBoxLayout(m_content);
    cl->setContentsMargins(0, 0, 0, 0);
    cl->setSpacing(14);

    m_stack = new QStackedWidget(m_content);

    auto *empty = new QWidget(m_stack);
    auto *el = new QVBoxLayout(empty);
    el->setContentsMargins(0, 0, 0, 0);
    auto *card = new QWidget(empty);
    card->setObjectName("emptyCard");
    card->setAttribute(Qt::WA_StyledBackground);
    auto *cardL = new QVBoxLayout(card);
    cardL->setAlignment(Qt::AlignCenter);
    cardL->setSpacing(10);
    auto *emptyIcon = new QLabel(card);
    emptyIcon->setPixmap(Icons::pixmap(Icons::Id::Video, Theme::accent, 72));
    emptyIcon->setAlignment(Qt::AlignCenter);
    auto *emptyTitle = new QLabel(tr("Nenhum vídeo carregado"), card);
    emptyTitle->setObjectName("bigTitle");
    emptyTitle->setAlignment(Qt::AlignCenter);
    auto *emptySub = new QLabel(tr("Arraste ficheiros ou pastas para aqui, ou importe-os."), card);
    emptySub->setObjectName("subtle");
    emptySub->setAlignment(Qt::AlignCenter);
    auto *emptyBtn = new QPushButton(tr("Importar vídeos"), card);
    emptyBtn->setObjectName("accent");
    emptyBtn->setCursor(Qt::PointingHandCursor);
    emptyBtn->setFocusPolicy(Qt::NoFocus);
    cardL->addWidget(emptyIcon);
    cardL->addWidget(emptyTitle);
    cardL->addWidget(emptySub);
    cardL->addSpacing(8);
    cardL->addWidget(emptyBtn, 0, Qt::AlignCenter);
    el->addWidget(card);
    m_stack->addWidget(empty);

    m_frame = new QFrame(m_stack);
    m_frame->setObjectName("videoFrame");
    auto *fl = new QVBoxLayout(m_frame);
    fl->setContentsMargins(1, 1, 1, 1);
    m_video = new ClickableVideoWidget(m_frame);
    fl->addWidget(m_video);
    m_sub = new SubtitleOverlay(m_frame); // child of the frame, drawn over the video
    m_sub->setScale(AppSettings::subtitleScale());
    m_frame->installEventFilter(this);
    m_stack->addWidget(m_frame);

    m_panel = new QFrame(m_content);
    m_panel->setObjectName("playlistPanel");
    m_panel->setFixedWidth(kPanelWidth);
    auto *pl = new QVBoxLayout(m_panel);
    pl->setContentsMargins(4, 4, 4, 4);
    m_playlist = new PlaylistWidget(m_panel);
    pl->addWidget(m_playlist);

    cl->addWidget(m_stack, 1);
    cl->addWidget(m_panel);
    root->addWidget(m_content, 1);

    m_bar = new ControllsBar(this);
    m_bar->setPlaylistChecked(true);
    root->addWidget(m_bar);

    m_toast = new Toast(this);

    m_panelAnim = new QVariantAnimation(this);
    m_panelAnim->setDuration(220);
    m_panelAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_panelAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        const int w = v.toInt();
        if (w > 0)
            m_panel->setFixedWidth(w);
        m_panel->setVisible(w > 0);
    });

    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(2500);
    connect(&m_hideTimer, &QTimer::timeout, this, &VideoView::hideControls);

    connect(emptyBtn, &QPushButton::clicked, this, &VideoView::importFiles);
}

void VideoView::wire() {
    m_engine->player()->setVideoOutput(m_video);
    bindControls(m_bar, m_engine, [this] { importFiles(); });
    m_bar->setPlaylistButtonVisible(true);
    PlayerUi::connectToasts(m_engine, m_toast);

    connect(m_bar, &ControllsBar::playlistToggled, this, &VideoView::setPlaylistOpen);
    connect(m_bar, &ControllsBar::moreClicked, this, &VideoView::showMoreMenu);
    connect(m_btnBack, &QPushButton::clicked, this, &VideoView::backRequested);
    connect(m_btnFullscreen, &QPushButton::clicked, this, &VideoView::toggleFullscreen);
    connect(m_video, &ClickableVideoWidget::clicked, m_engine, &MediaEngine::togglePlay);
    connect(m_video, &ClickableVideoWidget::doubleClicked, this, &VideoView::toggleFullscreen);

    connect(m_playlist, &PlaylistWidget::playRequested, m_engine, &MediaEngine::playAt);
    connect(m_playlist, &PlaylistWidget::removeRequested, m_engine, &MediaEngine::removeAt);
    connect(m_playlist, &PlaylistWidget::moveRequested, m_engine, &MediaEngine::move);
    connect(m_playlist, &PlaylistWidget::clearRequested, m_engine, &MediaEngine::clear);
    connect(m_playlist, &PlaylistWidget::sortRequested, m_engine, &MediaEngine::sortByName);
    connect(m_playlist, &PlaylistWidget::importRequested, this, &VideoView::importFiles);
    connect(m_playlist, &PlaylistWidget::saveRequested, this, [this] { PlayerUi::exportPlaylistDialog(this, m_engine); });
    connect(m_playlist, &PlaylistWidget::loadRequested, this, [this] { PlayerUi::importPlaylistDialog(this, m_engine); });
    connect(m_playlist, &PlaylistWidget::filesDropped, this,
            [this](const QList<QUrl> &urls) { m_engine->addFiles(MediaFiles::collect(urls, MediaKind::Video)); });

    connect(m_engine, &MediaEngine::playlistChanged, this, &VideoView::refreshPlaylist);
    connect(m_engine, &MediaEngine::durationKnown, m_playlist, &PlaylistWidget::setDuration);
    connect(m_engine, &MediaEngine::currentChanged, this, [this](int i) {
        m_playlist->setCurrent(i);
        refreshTitle();
        loadAdjacentSubtitle();
    });
    connect(m_engine, &MediaEngine::metaChanged, this, &VideoView::refreshTitle);
    connect(m_engine, &MediaEngine::positionChanged, this, &VideoView::updateSubtitle);
    connect(m_engine, &MediaEngine::playingChanged, this, [this](bool playing) {
        if (playing) {
            wakeControls();
        } else {
            m_hideTimer.stop();
            m_bar->show();
        }
    });

    // Text of subtitle tracks embedded in the file.
    connect(m_video->videoSink(), &QVideoSink::subtitleTextChanged, this, [this](const QString &t) {
        m_embeddedText = t.trimmed().isEmpty() ? QString() : SubtitleTrack::cleanText(t);
        updateSubtitle(m_engine->position());
    });
    connect(AppSettings::notifier(), &SettingsNotifier::changed, this,
            [this] { m_sub->setScale(AppSettings::subtitleScale()); });

    refreshPlaylist();
    refreshTitle();
    loadAdjacentSubtitle();
}

void VideoView::addShortcuts() {
    MediaEngine *eng = m_engine;
    PlayerUi::installShortcuts(this, eng, m_toast, [this] { wakeControls(); });

    addShortcut(this, QKeySequence(Qt::Key_L), [this] { setPlaylistOpen(!m_panelOpen); });
    addShortcut(this, QKeySequence(Qt::Key_F), [this] { toggleFullscreen(); });
    addShortcut(this, QKeySequence(Qt::Key_F11), [this] { toggleFullscreen(); });
    addShortcut(this, QKeySequence(Qt::Key_Escape), [this] {
        if (m_fullscreen)
            toggleFullscreen();
    });
    addShortcut(this, QKeySequence(Qt::Key_C), [this] { setSubtitlesEnabled(!m_subsOn); });
    addShortcut(this, QKeySequence(Qt::Key_G), [this] { shiftSubtitles(-100); });
    addShortcut(this, QKeySequence(Qt::Key_H), [this] { shiftSubtitles(100); });
    addShortcut(this, QKeySequence(Qt::Key_A), [this] { cycleAudioTrack(); });
    addShortcut(this, QKeySequence(Qt::Key_Z), [this] { cycleAspect(); });
    addShortcut(this, QKeySequence(Qt::CTRL | Qt::Key_O), [this] { importFiles(); });
    addShortcut(this, QKeySequence(Qt::CTRL | Qt::Key_U), [this] { PlayerUi::openUrlDialog(this, m_engine); });
    addShortcut(this, QKeySequence(Qt::Key_Backspace), [this] { emit backRequested(); });
}

// --- playlist / title --------------------------------------------------------

void VideoView::importFiles() {
    m_engine->addFiles(MediaFiles::openDialog(this, MediaKind::Video));
}

void VideoView::refreshPlaylist() {
    QVector<qint64> durations;
    for (const QString &f : m_engine->files())
        durations.append(m_engine->knownDuration(f));
    m_playlist->setFiles(m_engine->files(), m_engine->currentIndex(), durations);
    m_stack->setCurrentIndex(m_engine->files().isEmpty() ? 0 : 1);
    refreshTitle();
}

void VideoView::refreshTitle() {
    const QString t = m_engine->currentTitle();
    m_lblTitle->setFullText(t.isEmpty() ? tr("Vídeo") : t);
}

// --- layout modes -------------------------------------------------------------

void VideoView::setPlaylistOpen(bool open) {
    m_panelOpen = open;
    m_bar->setPlaylistChecked(open);
    if (m_fullscreen || m_compact)
        return; // the panel stays hidden; the state is applied when leaving that mode
    m_panelAnim->stop();
    m_panelAnim->setStartValue(m_panel->isVisible() ? m_panel->width() : 0);
    m_panelAnim->setEndValue(open ? kPanelWidth : 0);
    if (open)
        m_panel->setVisible(true);
    m_panelAnim->start();
}

void VideoView::applyLayoutMode() {
    const bool minimal = m_fullscreen || m_compact;
    m_header->setVisible(!minimal);
    m_panelAnim->stop();
    m_panel->setFixedWidth(kPanelWidth);
    m_panel->setVisible(!minimal && m_panelOpen);
    m_bar->setPlaylistButtonVisible(!m_compact);
    const int mx = m_fullscreen ? 0 : (m_compact ? 10 : 24);
    const int my = m_fullscreen ? 0 : (m_compact ? 10 : 18);
    layout()->setContentsMargins(mx, my, mx, my);
    if (m_fullscreen) {
        qApp->installEventFilter(this);
        wakeControls();
    } else {
        qApp->removeEventFilter(this);
        m_hideTimer.stop();
        m_bar->show();
        m_video->unsetCursor();
    }
}

void VideoView::setCompact(bool on) {
    m_compact = on;
    applyLayoutMode();
}

void VideoView::toggleFullscreen() {
    QWidget *w = window();
    if (!w)
        return;
    if (m_fullscreen) {
        w->showNormal();
        m_fullscreen = false;
    } else {
        if (m_engine->files().isEmpty())
            return;
        w->showFullScreen();
        m_fullscreen = true;
    }
    applyLayoutMode();
}

void VideoView::wakeControls() {
    if (!m_fullscreen)
        return;
    m_bar->show();
    m_video->unsetCursor();
    if (m_engine->isPlaying())
        m_hideTimer.start();
}

void VideoView::hideControls() {
    if (m_fullscreen && m_engine->isPlaying()) {
        m_bar->hide();
        m_video->setCursor(Qt::BlankCursor);
    }
}

bool VideoView::eventFilter(QObject *obj, QEvent *e) {
    if (obj == m_frame && e->type() == QEvent::Resize)
        m_sub->layoutOver(m_frame->size());
    if (m_fullscreen && (e->type() == QEvent::MouseMove || e->type() == QEvent::MouseButtonPress))
        wakeControls();
    return QWidget::eventFilter(obj, e);
}

void VideoView::leave() {
    if (m_fullscreen)
        toggleFullscreen();
    m_engine->pause();
}

// --- audio tracks / aspect -------------------------------------------------------

void VideoView::cycleAudioTrack() {
    const auto tracks = m_engine->audioTracks();
    if (tracks.size() < 2) {
        m_toast->showMessage(tr("Este vídeo só tem uma faixa de áudio"));
        return;
    }
    const int next = (m_engine->activeAudioTrack() + 1) % int(tracks.size());
    m_engine->setActiveAudioTrack(next);
    m_toast->showMessage(tr("Áudio: %1").arg(tracks[next].label));
}

void VideoView::cycleAspect() {
    static const Qt::AspectRatioMode modes[] = {Qt::KeepAspectRatio, Qt::IgnoreAspectRatio, Qt::KeepAspectRatioByExpanding};
    const QString names[] = {tr("Ajustar"), tr("Esticar"), tr("Preencher (cortar)")};
    m_aspect = (m_aspect + 1) % 3;
    m_video->setAspectRatioMode(modes[m_aspect]);
    m_toast->showMessage(tr("Proporção: %1").arg(names[m_aspect]), 1400);
}

// --- subtitles -------------------------------------------------------------------

void VideoView::loadAdjacentSubtitle() {
    m_ext = SubtitleTrack();
    m_embeddedText.clear();
    m_sub->setCue({});
    if (!AppSettings::autoSubtitles())
        return;
    const QString media = m_engine->currentPath();
    if (media.isEmpty() || MediaFiles::isUrl(media))
        return;
    const QString path = SubtitleTrack::findFor(media);
    if (path.isEmpty())
        return;
    SubtitleTrack t = SubtitleTrack::load(path);
    if (t.isEmpty())
        return;
    m_ext = t;
    m_engine->setActiveSubtitleTrack(-1);
    m_toast->showMessage(tr("Legenda: %1").arg(QFileInfo(path).fileName()));
}

void VideoView::loadSubtitleFile() {
    QSettings s;
    const QString start = m_engine->currentPath().isEmpty() ? s.value("video/lastDir").toString()
                                                            : QFileInfo(m_engine->currentPath()).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Carregar legendas"), start,
                                                      tr("Legendas (*.srt *.vtt);;Todos os ficheiros (*)"));
    if (path.isEmpty())
        return;
    SubtitleTrack t = SubtitleTrack::load(path);
    if (t.isEmpty()) {
        m_toast->showMessage(tr("Não foi possível ler legendas em \"%1\"").arg(QFileInfo(path).fileName()));
        return;
    }
    m_ext = t;
    m_subsOn = true;
    m_engine->setActiveSubtitleTrack(-1);
    updateSubtitle(m_engine->position());
    m_toast->showMessage(tr("Legenda: %1").arg(QFileInfo(path).fileName()));
}

void VideoView::clearExternalSubtitle() {
    m_ext = SubtitleTrack();
    updateSubtitle(m_engine->position());
}

void VideoView::setSubtitlesEnabled(bool on) {
    m_subsOn = on;
    updateSubtitle(m_engine->position());
    m_toast->showMessage(on ? tr("Legendas: ligadas") : tr("Legendas: desligadas"), 1200);
}

void VideoView::shiftSubtitles(qint64 deltaMs) {
    if (m_ext.isEmpty()) {
        m_toast->showMessage(tr("O atraso aplica-se a legendas externas (.srt/.vtt)"));
        return;
    }
    m_ext.setOffset(m_ext.offset() + deltaMs);
    updateSubtitle(m_engine->position());
    m_toast->showMessage(tr("Atraso das legendas: %1 s").arg(QLocale().toString(m_ext.offset() / 1000.0, 'f', 1)), 1400);
}

void VideoView::updateSubtitle(qint64 positionMs) {
    if (!m_subsOn) {
        m_sub->setCue({});
        return;
    }
    m_sub->setCue(m_ext.isEmpty() ? m_embeddedText : m_ext.htmlAt(positionMs));
}

// --- menu ------------------------------------------------------------------------

void VideoView::showMoreMenu() {
    QMenu menu(this);

    // Audio track
    const auto audio = m_engine->audioTracks();
    QMenu *am = menu.addMenu(tr("Faixa de áudio (A)"));
    am->setEnabled(audio.size() > 1);
    auto *ag = new QActionGroup(am);
    for (const auto &t : audio) {
        QAction *a = am->addAction(t.label);
        a->setCheckable(true);
        a->setChecked(t.index == m_engine->activeAudioTrack());
        ag->addAction(a);
        connect(a, &QAction::triggered, m_engine, [this, i = t.index] { m_engine->setActiveAudioTrack(i); });
    }

    // Subtitles
    QMenu *sm = menu.addMenu(tr("Legendas"));
    QAction *on = sm->addAction(tr("Mostrar legendas (C)"));
    on->setCheckable(true);
    on->setChecked(m_subsOn);
    connect(on, &QAction::triggered, this, [this](bool v) { setSubtitlesEnabled(v); });
    sm->addSeparator();
    const auto embedded = m_engine->subtitleTracks();
    auto *sg = new QActionGroup(sm);
    if (!m_ext.isEmpty()) {
        QAction *a = sm->addAction(tr("Ficheiro: %1").arg(QFileInfo(m_ext.path()).fileName()));
        a->setCheckable(true);
        a->setChecked(true);
        sg->addAction(a);
    }
    for (const auto &t : embedded) {
        QAction *a = sm->addAction(t.label);
        a->setCheckable(true);
        a->setChecked(m_ext.isEmpty() && t.index == m_engine->activeSubtitleTrack());
        sg->addAction(a);
        connect(a, &QAction::triggered, m_engine, [this, i = t.index] {
            clearExternalSubtitle();
            m_engine->setActiveSubtitleTrack(i);
            m_subsOn = true;
        });
    }
    sm->addSeparator();
    sm->addAction(tr("Carregar ficheiro…"), this, &VideoView::loadSubtitleFile);
    sm->addAction(tr("Remover legenda externa"), this, &VideoView::clearExternalSubtitle)->setEnabled(!m_ext.isEmpty());
    sm->addSeparator();
    sm->addAction(tr("Mostrar mais cedo (G)"), this, [this] { shiftSubtitles(-100); })->setEnabled(!m_ext.isEmpty());
    sm->addAction(tr("Mostrar mais tarde (H)"), this, [this] { shiftSubtitles(100); })->setEnabled(!m_ext.isEmpty());
    sm->addAction(tr("Repor atraso"), this, [this] { shiftSubtitles(-m_ext.offset()); })->setEnabled(!m_ext.isEmpty());

    // Aspect
    QMenu *pm = menu.addMenu(tr("Proporção (Z)"));
    static const Qt::AspectRatioMode modes[] = {Qt::KeepAspectRatio, Qt::IgnoreAspectRatio, Qt::KeepAspectRatioByExpanding};
    const QString names[] = {tr("Ajustar"), tr("Esticar"), tr("Preencher (cortar)")};
    auto *pg = new QActionGroup(pm);
    for (int i = 0; i < 3; ++i) {
        QAction *a = pm->addAction(names[i]);
        a->setCheckable(true);
        a->setChecked(m_aspect == i);
        pg->addAction(a);
        connect(a, &QAction::triggered, this, [this, i] {
            m_aspect = i;
            m_video->setAspectRatioMode(modes[i]);
        });
    }

    PlayerUi::addSpeedMenu(&menu, m_engine);
    PlayerUi::addSleepMenu(&menu, m_engine);
    menu.addSeparator();
    menu.addAction(tr("Abrir endereço (URL)…"), QKeySequence(Qt::CTRL | Qt::Key_U), this,
                   [this] { PlayerUi::openUrlDialog(this, m_engine); });
    if (!m_windowActions.isEmpty()) {
        menu.addSeparator();
        for (QAction *a : m_windowActions)
            menu.addAction(a);
    }
    PlayerUi::showMenuAbove(menu, m_bar->btnMore);
}

// --- drag and drop -----------------------------------------------------------------

void VideoView::dragEnterEvent(QDragEnterEvent *e) {
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void VideoView::dropEvent(QDropEvent *e) {
    const QList<QUrl> urls = e->mimeData()->urls();
    // A dropped subtitle file goes to the current video instead of the playlist.
    if (urls.size() == 1 && urls.first().isLocalFile()) {
        const QString suffix = QFileInfo(urls.first().toLocalFile()).suffix().toLower();
        if (suffix == "srt" || suffix == "vtt") {
            SubtitleTrack t = SubtitleTrack::load(urls.first().toLocalFile());
            if (!t.isEmpty()) {
                m_ext = t;
                m_subsOn = true;
                m_engine->setActiveSubtitleTrack(-1);
                updateSubtitle(m_engine->position());
                m_toast->showMessage(tr("Legenda: %1").arg(QFileInfo(t.path()).fileName()));
                e->acceptProposedAction();
                return;
            }
        }
    }
    m_engine->addFiles(MediaFiles::collect(urls, MediaKind::Video));
    e->acceptProposedAction();
}

void VideoView::resizeEvent(QResizeEvent *e) {
    QWidget::resizeEvent(e);
    m_toast->reposition();
}
