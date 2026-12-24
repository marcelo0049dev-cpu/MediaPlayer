#include "AudioView.h"

#include <QAction>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "Icons.h"
#include "PlayerUi.h"
#include "Theme.h"

AudioView::AudioView(QWidget *parent) : QWidget(parent) {
    setObjectName("view");
    setAttribute(Qt::WA_StyledBackground);
    setAcceptDrops(true);

    m_engine = new MediaEngine(MediaKind::Audio, this);
    buildUi();
    wire();
    addShortcuts();
}

void AudioView::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 18, 24, 14);
    root->setSpacing(14);

    m_header = new QWidget(this);
    auto *header = new QHBoxLayout(m_header);
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(12);
    m_btnBack = new QPushButton(tr("Início"), m_header);
    m_btnBack->setObjectName("pill");
    m_btnBack->setIcon(Icons::make(Icons::Id::Back, Theme::text));
    m_btnBack->setIconSize(QSize(18, 18));
    m_btnBack->setToolTip(tr("Voltar ao ecrã de escolha (Backspace)"));
    m_btnBack->setCursor(Qt::PointingHandCursor);
    m_btnBack->setFocusPolicy(Qt::NoFocus);
    auto *title = new QLabel(tr("Áudio"), m_header);
    title->setObjectName("title");
    header->addWidget(m_btnBack);
    header->addWidget(title, 1);
    root->addWidget(m_header);

    // The area above the controls switches between the visualizer and the playlist.
    m_pages = new QStackedWidget(this);

    auto *visual = new QWidget(m_pages);
    auto *vl = new QVBoxLayout(visual);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(4);
    m_wave = new WaveCircleWidget(visual);
    m_wave->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_lblTrack = new ElidedLabel(visual);
    m_lblTrack->setObjectName("bigTitle");
    m_lblTrack->setAlignment(Qt::AlignCenter);
    m_lblArtist = new ElidedLabel(visual);
    m_lblArtist->setObjectName("subtle");
    m_lblArtist->setAlignment(Qt::AlignCenter);
    vl->addWidget(m_wave, 1);
    vl->addWidget(m_lblTrack);
    vl->addWidget(m_lblArtist);
    m_pages->addWidget(visual);

    auto *panel = new QFrame(m_pages);
    panel->setObjectName("playlistPanel");
    auto *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(4, 4, 4, 4);
    m_playlist = new PlaylistWidget(panel);
    pl->addWidget(m_playlist);
    m_pages->addWidget(panel);

    root->addWidget(m_pages, 1);

    m_bar = new ControllsBar(this);
    m_bar->setPlaylistButtonVisible(false); // the toggle lives below the bar in this view
    root->addWidget(m_bar);

    m_btnToggle = new QPushButton(this);
    m_btnToggle->setObjectName("pill");
    m_btnToggle->setCursor(Qt::PointingHandCursor);
    m_btnToggle->setFocusPolicy(Qt::NoFocus);
    m_btnToggle->setIconSize(QSize(18, 18));
    root->addWidget(m_btnToggle, 0, Qt::AlignHCenter);

    m_toast = new Toast(this);
}

void AudioView::wire() {
    bindControls(m_bar, m_engine, [this] { importFiles(); });
    PlayerUi::connectToasts(m_engine, m_toast);

    connect(m_bar, &ControllsBar::moreClicked, this, &AudioView::showMoreMenu);
    connect(m_btnBack, &QPushButton::clicked, this, &AudioView::backRequested);
    connect(m_btnToggle, &QPushButton::clicked, this, [this] { showVisualizer(!m_visual); });

    connect(m_playlist, &PlaylistWidget::playRequested, m_engine, &MediaEngine::playAt);
    connect(m_playlist, &PlaylistWidget::removeRequested, m_engine, &MediaEngine::removeAt);
    connect(m_playlist, &PlaylistWidget::moveRequested, m_engine, &MediaEngine::move);
    connect(m_playlist, &PlaylistWidget::clearRequested, m_engine, &MediaEngine::clear);
    connect(m_playlist, &PlaylistWidget::sortRequested, m_engine, &MediaEngine::sortByName);
    connect(m_playlist, &PlaylistWidget::importRequested, this, &AudioView::importFiles);
    connect(m_playlist, &PlaylistWidget::saveRequested, this, [this] { PlayerUi::exportPlaylistDialog(this, m_engine); });
    connect(m_playlist, &PlaylistWidget::loadRequested, this, [this] { PlayerUi::importPlaylistDialog(this, m_engine); });
    connect(m_playlist, &PlaylistWidget::filesDropped, this,
            [this](const QList<QUrl> &urls) { m_engine->addFiles(MediaFiles::collect(urls, MediaKind::Audio)); });

    connect(m_engine, &MediaEngine::playlistChanged, this, &AudioView::refreshPlaylist);
    connect(m_engine, &MediaEngine::durationKnown, m_playlist, &PlaylistWidget::setDuration);
    connect(m_engine, &MediaEngine::currentChanged, this, [this](int i) {
        m_playlist->setCurrent(i);
        refreshTrack();
    });
    connect(m_engine, &MediaEngine::metaChanged, this, &AudioView::refreshTrack);
    connect(m_engine, &MediaEngine::playingChanged, m_wave, &WaveCircleWidget::setActive);
    connect(m_engine, &MediaEngine::levelChanged, m_wave, &WaveCircleWidget::setLevel);

    m_wave->setActive(m_engine->isPlaying());
    refreshPlaylist();
    showVisualizer(true);
}

void AudioView::addShortcuts() {
    PlayerUi::installShortcuts(this, m_engine, m_toast);
    addShortcut(this, QKeySequence(Qt::Key_L), [this] { showVisualizer(!m_visual); });
    addShortcut(this, QKeySequence(Qt::Key_V), [this] { showVisualizer(!m_visual); });
    addShortcut(this, QKeySequence(Qt::CTRL | Qt::Key_O), [this] { importFiles(); });
    addShortcut(this, QKeySequence(Qt::CTRL | Qt::Key_U), [this] { PlayerUi::openUrlDialog(this, m_engine); });
    addShortcut(this, QKeySequence(Qt::Key_Backspace), [this] { emit backRequested(); });
}

void AudioView::refreshPlaylist() {
    QVector<qint64> durations;
    for (const QString &f : m_engine->files())
        durations.append(m_engine->knownDuration(f));
    m_playlist->setFiles(m_engine->files(), m_engine->currentIndex(), durations);
    refreshTrack();
}

void AudioView::showVisualizer(bool visual) {
    m_visual = visual || m_compact;
    m_pages->setCurrentIndex(m_visual ? 0 : 1);
    m_btnToggle->setText(m_visual ? tr("Ver playlist") : tr("Ver visualizador"));
    m_btnToggle->setIcon(Icons::make(m_visual ? Icons::Id::Playlist : Icons::Id::Visualizer, Theme::text));
    m_btnToggle->setToolTip(tr("Alternar playlist / visualizador (L)"));
}

void AudioView::setCompact(bool on) {
    m_compact = on;
    m_header->setVisible(!on);
    m_btnToggle->setVisible(!on);
    layout()->setContentsMargins(on ? 12 : 24, on ? 12 : 18, on ? 12 : 24, on ? 12 : 14);
    if (on)
        showVisualizer(true);
}

void AudioView::refreshTrack() {
    const QString t = m_engine->currentTitle();
    if (t.isEmpty()) {
        m_lblTrack->setFullText(tr("Nenhuma faixa"));
        m_lblArtist->setFullText(tr("Importe ou arraste música para começar"));
    } else {
        m_lblTrack->setFullText(t);
        const QString a = m_engine->currentArtist();
        m_lblArtist->setFullText(a.isEmpty() ? tr("Artista desconhecido") : a);
    }
    m_wave->setCover(m_engine->cover());
}

void AudioView::showMoreMenu() {
    QMenu menu(this);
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

void AudioView::importFiles() {
    m_engine->addFiles(MediaFiles::openDialog(this, MediaKind::Audio));
}

void AudioView::leave() {
    m_engine->pause();
}

void AudioView::dragEnterEvent(QDragEnterEvent *e) {
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void AudioView::dropEvent(QDropEvent *e) {
    m_engine->addFiles(MediaFiles::collect(e->mimeData()->urls(), MediaKind::Audio));
    e->acceptProposedAction();
}

void AudioView::resizeEvent(QResizeEvent *e) {
    QWidget::resizeEvent(e);
    m_toast->reposition();
}
