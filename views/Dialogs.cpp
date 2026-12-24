#include "Dialogs.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Icons.h"
#include "Settings.h"

#ifndef APP_VERSION
#define APP_VERSION "1.0.0"
#endif

// ---------------------------------------------------------- PreferencesDialog

PreferencesDialog::PreferencesDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Preferências"));
    setModal(true);
    setMinimumWidth(460);

    m_seek = new QSpinBox(this);
    m_seek->setRange(1, 300);
    m_seek->setSuffix(tr(" s"));
    m_volume = new QSpinBox(this);
    m_volume->setRange(1, 50);
    m_volume->setSuffix(" %");

    m_remember = new QCheckBox(tr("Lembrar a playlist ao fechar e restaurá-la ao abrir"), this);
    m_resume = new QCheckBox(tr("Continuar de onde fiquei (vídeos e áudios longos)"), this);
    m_autoSubs = new QCheckBox(tr("Carregar automaticamente legendas .srt/.vtt ao lado do vídeo"), this);

    m_subScale = new QSlider(Qt::Horizontal, this);
    m_subScale->setRange(60, 200);
    m_subScale->setSingleStep(10);
    m_subScaleLabel = new QLabel(this);
    m_subScaleLabel->setMinimumWidth(48);
    auto *scaleRow = new QHBoxLayout;
    scaleRow->addWidget(m_subScale, 1);
    scaleRow->addWidget(m_subScaleLabel);
    connect(m_subScale, &QSlider::valueChanged, this, [this](int v) { m_subScaleLabel->setText(QString("%1 %").arg(v)); });

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(12);
    form->addRow(tr("Salto das setas e botões"), m_seek);
    form->addRow(tr("Passo do volume (↑ ↓)"), m_volume);
    form->addRow(tr("Tamanho das legendas"), scaleRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Guardar"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("Cancelar"));
    buttons->button(QDialogButtonBox::RestoreDefaults)->setText(tr("Repor"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 18);
    root->setSpacing(14);
    root->addLayout(form);
    root->addSpacing(4);
    root->addWidget(m_remember);
    root->addWidget(m_resume);
    root->addWidget(m_autoSubs);
    root->addSpacing(8);
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, [this] { save(); accept(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this] {
        AppSettings::resetDefaults();
        load();
    });
    load();
}

void PreferencesDialog::load() {
    m_seek->setValue(AppSettings::seekSeconds());
    m_volume->setValue(AppSettings::volumeStep());
    m_remember->setChecked(AppSettings::rememberPlaylist());
    m_resume->setChecked(AppSettings::resumePlayback());
    m_autoSubs->setChecked(AppSettings::autoSubtitles());
    m_subScale->setValue(AppSettings::subtitleScale());
    m_subScaleLabel->setText(QString("%1 %").arg(m_subScale->value()));
}

void PreferencesDialog::save() {
    AppSettings::setSeekSeconds(m_seek->value());
    AppSettings::setVolumeStep(m_volume->value());
    AppSettings::setRememberPlaylist(m_remember->isChecked());
    AppSettings::setResumePlayback(m_resume->isChecked());
    AppSettings::setAutoSubtitles(m_autoSubs->isChecked());
    AppSettings::setSubtitleScale(m_subScale->value());
}

// ---------------------------------------------------------- ShortcutsDialog

ShortcutsDialog::ShortcutsDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Atalhos de teclado"));
    setMinimumSize(520, 560);

    struct Row {
        const char *keys;
        const char *what;
    };
    const Row rows[] = {
        {"Espaço · K", QT_TR_NOOP("Reproduzir / pausar")},
        {"← →", QT_TR_NOOP("Recuar / avançar (salto nas preferências)")},
        {"Shift + ← →", QT_TR_NOOP("Recuar / avançar 6× o salto")},
        {"↑ ↓", QT_TR_NOOP("Volume")},
        {"M", QT_TR_NOOP("Silenciar")},
        {"N · Ctrl + →", QT_TR_NOOP("Seguinte")},
        {"P · Ctrl + ←", QT_TR_NOOP("Anterior (ou início da faixa)")},
        {"S", QT_TR_NOOP("Parar")},
        {"R", QT_TR_NOOP("Aleatório")},
        {"T", QT_TR_NOOP("Repetir: desligado / playlist / faixa")},
        {"[  ]  \\", QT_TR_NOOP("Velocidade mais lenta / mais rápida / normal")},
        {"Ctrl + O", QT_TR_NOOP("Importar ficheiros")},
        {"Ctrl + U", QT_TR_NOOP("Abrir endereço (URL)")},
        {"Backspace", QT_TR_NOOP("Voltar ao ecrã inicial")},
        {"V (início)", QT_TR_NOOP("Abrir Vídeo")},
        {"A (início)", QT_TR_NOOP("Abrir Áudio")},
        {"F · F11 · Esc", QT_TR_NOOP("Vídeo: ecrã inteiro / sair")},
        {"L", QT_TR_NOOP("Vídeo: mostrar/esconder playlist · Áudio: playlist ↔ visualizador")},
        {"C", QT_TR_NOOP("Vídeo: ligar/desligar legendas")},
        {"G · H", QT_TR_NOOP("Vídeo: legendas mais cedo / mais tarde (0,1 s)")},
        {"A", QT_TR_NOOP("Vídeo: próxima faixa de áudio")},
        {"Z", QT_TR_NOOP("Vídeo: ajustar / esticar / preencher")},
        {"Ctrl + T", QT_TR_NOOP("Manter sempre à frente")},
        {"Ctrl + M", QT_TR_NOOP("Modo mini")},
        {"Ctrl + ,", QT_TR_NOOP("Preferências")},
        {"F1", QT_TR_NOOP("Esta janela")},
        {"Teclas multimédia", QT_TR_NOOP("Play/pausa, seguinte, anterior, parar")},
    };

    auto *table = new QTableWidget(int(std::size(rows)), 2, this);
    table->setHorizontalHeaderLabels({tr("Tecla"), tr("Acção")});
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->horizontalHeader()->setHighlightSections(false);
    for (int i = 0; i < int(std::size(rows)); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::fromUtf8(rows[i].keys)));
        table->setItem(i, 1, new QTableWidgetItem(tr(rows[i].what)));
        table->setRowHeight(i, 30);
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(tr("Fechar"));
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 16);
    root->addWidget(table, 1);
    root->addWidget(buttons);
}

// ---------------------------------------------------------------- AboutDialog

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Sobre o MediaPlayer"));
    setFixedWidth(440);

    auto *icon = new QLabel(this);
    icon->setPixmap(Icons::appIcon().pixmap(88, 88));
    icon->setAlignment(Qt::AlignCenter);

    auto *name = new QLabel("MediaPlayer", this);
    name->setObjectName("bigTitle");
    name->setAlignment(Qt::AlignCenter);
    auto *ver = new QLabel(tr("Versão %1").arg(APP_VERSION), this);
    ver->setObjectName("subtle");
    ver->setAlignment(Qt::AlignCenter);

    auto *text = new QLabel(
        tr("Leitor de vídeo e áudio com playlist, legendas, retoma de posição e visualizador.\n\n"
           "Construído com Qt %1 (LGPL v3). Os formatos e codecs suportados dependem do sistema "
           "e da versão do Qt.").arg(qVersion()),
        this);
    text->setWordWrap(true);
    text->setAlignment(Qt::AlignCenter);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(tr("Fechar"));
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 26, 28, 18);
    root->setSpacing(8);
    root->addWidget(icon);
    root->addWidget(name);
    root->addWidget(ver);
    root->addSpacing(10);
    root->addWidget(text);
    root->addSpacing(10);
    root->addWidget(buttons);
}
