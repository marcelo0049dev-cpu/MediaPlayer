#include "ControllsBar.h"

#include <QHBoxLayout>
#include <QStyle>
#include <QVBoxLayout>

#include "Icons.h"
#include "Theme.h"

namespace {
QPushButton *makeButton(QWidget *parent, Icons::Id id, const QString &tip, bool checkable = false, int box = 38,
                        int icon = 22) {
    auto *b = new QPushButton(parent);
    b->setIcon(Icons::make(id, Theme::text, checkable ? Theme::accent : QColor()));
    b->setIconSize(QSize(icon, icon));
    b->setFixedSize(box, box);
    b->setToolTip(tip);
    b->setCheckable(checkable);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}
} // namespace

ControllsBar::ControllsBar(QWidget *parent) : QWidget(parent) {
    setObjectName("bar");
    setAttribute(Qt::WA_StyledBackground);

    btnImport = makeButton(this, Icons::Id::Folder, tr("Importar ficheiros (Ctrl+O)"));
    btnPlaylistVisibility = makeButton(this, Icons::Id::Playlist, tr("Mostrar/esconder playlist (L)"), true);
    btnShuffle = makeButton(this, Icons::Id::Shuffle, tr("Aleatório (R)"), true);
    btnRepeat = makeButton(this, Icons::Id::Repeat, tr("Repetir (T)"));

    btnStop = makeButton(this, Icons::Id::Stop, tr("Parar (S)"));
    btnPreviousMedia = makeButton(this, Icons::Id::Previous, tr("Anterior (P)"));
    btnSeekPrevious = makeButton(this, Icons::Id::SeekBack, tr("Recuar (←)"));
    btnPlayPause = makeButton(this, Icons::Id::Play, tr("Reproduzir/Pausar (Espaço)"), false, 54, 26);
    btnPlayPause->setObjectName("play");
    btnSeekNext = makeButton(this, Icons::Id::SeekForward, tr("Avançar (→)"));
    btnNextMedia = makeButton(this, Icons::Id::Next, tr("Seguinte (N)"));
    btnMute = makeButton(this, Icons::Id::Volume, tr("Silenciar (M)"));
    btnMore = makeButton(this, Icons::Id::More, tr("Mais opções"));

    m_iconPlay = Icons::make(Icons::Id::Play, Qt::white);
    m_iconPause = Icons::make(Icons::Id::Pause, Qt::white);
    btnPlayPause->setIcon(m_iconPlay);

    lblCurrentPosition = new QLabel("0:00", this);
    lblCurrentPosition->setObjectName("time");
    lblCurrentPosition->setFixedWidth(54);
    lblCurrentPosition->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    lblDuration = new QLabel("0:00", this);
    lblDuration->setObjectName("time");
    lblDuration->setFixedWidth(54);
    lblDuration->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    sliderCurrentProgress = new ClickSlider(Qt::Horizontal, this);
    sliderCurrentProgress->setRange(0, 0);
    sliderCurrentProgress->setWheelEnabled(false);
    sliderCurrentProgress->setFixedHeight(18);

    sliderVolume = new ClickSlider(Qt::Horizontal, this);
    sliderVolume->setRange(0, 100);
    sliderVolume->setFixedWidth(110);
    sliderVolume->setFixedHeight(18);
    sliderVolume->setValue(m_volume);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);
    root->setSpacing(6);

    auto *line1 = new QHBoxLayout;
    line1->setSpacing(10);
    line1->addWidget(lblCurrentPosition);
    line1->addWidget(sliderCurrentProgress, 1);
    line1->addWidget(lblDuration);
    root->addLayout(line1);

    auto *left = new QHBoxLayout;
    left->setSpacing(4);
    left->addWidget(btnImport);
    left->addWidget(btnPlaylistVisibility);
    left->addWidget(btnShuffle);
    left->addWidget(btnRepeat);
    left->addStretch(1);

    auto *center = new QHBoxLayout;
    center->setSpacing(6);
    center->addWidget(btnStop);
    center->addWidget(btnPreviousMedia);
    center->addWidget(btnSeekPrevious);
    center->addWidget(btnPlayPause);
    center->addWidget(btnSeekNext);
    center->addWidget(btnNextMedia);

    auto *right = new QHBoxLayout;
    right->setSpacing(6);
    right->addStretch(1);
    right->addWidget(btnMore);
    right->addWidget(btnMute);
    right->addWidget(sliderVolume);

    auto *line2 = new QHBoxLayout;
    line2->setSpacing(12);
    line2->addLayout(left, 1);
    line2->addLayout(center);
    line2->addLayout(right, 1);
    root->addLayout(line2);

    connect(btnPlayPause, &QPushButton::clicked, this, &ControllsBar::playPauseClicked);
    connect(btnStop, &QPushButton::clicked, this, &ControllsBar::stopClicked);
    connect(btnNextMedia, &QPushButton::clicked, this, &ControllsBar::nextClicked);
    connect(btnPreviousMedia, &QPushButton::clicked, this, &ControllsBar::previousClicked);
    connect(btnSeekPrevious, &QPushButton::clicked, this, &ControllsBar::seekBackClicked);
    connect(btnSeekNext, &QPushButton::clicked, this, &ControllsBar::seekForwardClicked);
    connect(btnMute, &QPushButton::clicked, this, &ControllsBar::muteClicked);
    connect(btnImport, &QPushButton::clicked, this, &ControllsBar::importClicked);
    connect(btnRepeat, &QPushButton::clicked, this, &ControllsBar::repeatClicked);
    connect(btnMore, &QPushButton::clicked, this, &ControllsBar::moreClicked);
    sliderCurrentProgress->setHoverFormatter([](int v) { return formatTime(v); });
    connect(btnShuffle, &QPushButton::toggled, this, &ControllsBar::shuffleToggled);
    connect(btnPlaylistVisibility, &QPushButton::toggled, this, &ControllsBar::playlistToggled);
    connect(sliderCurrentProgress, &QSlider::sliderMoved, this,
            [this](int v) { emit seekRequested(v); });
    connect(sliderVolume, &QSlider::valueChanged, this, [this](int v) {
        m_volume = v;
        refreshVolumeIcon();
        emit volumeChanged(v);
    });
}

void ControllsBar::setPlaying(bool playing) {
    btnPlayPause->setIcon(playing ? m_iconPause : m_iconPlay);
}

void ControllsBar::setDuration(qint64 ms) {
    sliderCurrentProgress->setRange(0, int(qMax<qint64>(0, ms)));
    lblDuration->setText(formatTime(ms));
}

void ControllsBar::setPosition(qint64 ms) {
    if (!sliderCurrentProgress->isSliderDown())
        sliderCurrentProgress->setValue(int(ms));
    if (ms / 1000 != m_lastSecond) {
        m_lastSecond = ms / 1000;
        lblCurrentPosition->setText(formatTime(ms));
    }
}

void ControllsBar::setVolume(int percent) {
    m_volume = percent;
    QSignalBlocker b(sliderVolume);
    sliderVolume->setValue(percent);
    refreshVolumeIcon();
}

void ControllsBar::setMuted(bool muted) {
    m_muted = muted;
    refreshVolumeIcon();
}

void ControllsBar::refreshVolumeIcon() {
    const bool silent = m_muted || m_volume == 0;
    btnMute->setIcon(Icons::make(silent ? Icons::Id::Mute : Icons::Id::Volume, silent ? Theme::dim : Theme::text));
    sliderVolume->setEnabled(true);
}

void ControllsBar::setShuffle(bool on) {
    QSignalBlocker b(btnShuffle);
    btnShuffle->setChecked(on);
}

void ControllsBar::setRepeat(int mode) {
    const bool active = mode != 0;
    btnRepeat->setIcon(Icons::make(mode == 2 ? Icons::Id::RepeatOne : Icons::Id::Repeat,
                                   active ? Theme::accent : Theme::text));
    btnRepeat->setProperty("active", active);
    btnRepeat->style()->unpolish(btnRepeat);
    btnRepeat->style()->polish(btnRepeat);
    btnRepeat->setToolTip(mode == 0   ? tr("Repetir: desligado (T)")
                          : mode == 1 ? tr("Repetir: playlist (T)")
                                      : tr("Repetir: faixa actual (T)"));
}

void ControllsBar::setPlaylistButtonVisible(bool visible) {
    btnPlaylistVisibility->setVisible(visible);
}

void ControllsBar::setPlaylistChecked(bool checked) {
    QSignalBlocker b(btnPlaylistVisibility);
    btnPlaylistVisibility->setChecked(checked);
}

void ControllsBar::resizeEvent(QResizeEvent *e) {
    QWidget::resizeEvent(e);
    // Em larguras estreitas (modo mini) esconde o que é secundário para nada se sobrepor.
    const bool narrow = width() < 560;
    btnStop->setVisible(!narrow);
    btnSeekPrevious->setVisible(!narrow);
    btnSeekNext->setVisible(!narrow);
    sliderVolume->setVisible(!narrow);
    btnShuffle->setVisible(!narrow || width() >= 440);
    btnRepeat->setVisible(!narrow || width() >= 440);
}
