#include "PlaylistWidget.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QStackedLayout>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "Icons.h"
#include "MediaEngine.h"
#include "Theme.h"
#include "Widgets.h"

// --------------------------------------------------------------- PlaylistList

PlaylistList::PlaylistList(QWidget *parent) : QListWidget(parent) {
    setFocusPolicy(Qt::NoFocus);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setDragDropMode(QAbstractItemView::InternalMove);
    setDefaultDropAction(Qt::MoveAction);
    setDragEnabled(true);
    setAcceptDrops(true);
    setContextMenuPolicy(Qt::CustomContextMenu);
}

void PlaylistList::dragEnterEvent(QDragEnterEvent *e) {
    if (e->source() == this)
        QListWidget::dragEnterEvent(e);
    else if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void PlaylistList::dragMoveEvent(QDragMoveEvent *e) {
    if (e->source() == this)
        QListWidget::dragMoveEvent(e);
    else if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void PlaylistList::dropEvent(QDropEvent *e) {
    if (e->source() == this) {
        QListWidget::dropEvent(e);
    } else if (e->mimeData()->hasUrls()) {
        emit filesDropped(e->mimeData()->urls());
        e->acceptProposedAction();
    }
}

// ------------------------------------------------------------- PlaylistWidget

namespace {
QPushButton *headerButton(QWidget *parent, const QString &text) {
    auto *b = new QPushButton(text, parent);
    b->setObjectName("pill");
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}
} // namespace

PlaylistWidget::PlaylistWidget(QWidget *parent) : QWidget(parent) {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(8);

    auto *header = new QHBoxLayout;
    header->setContentsMargins(10, 4, 4, 0);
    header->setSpacing(6);
    auto *title = new QLabel(tr("Playlist"), this);
    title->setObjectName("title");
    m_count = new QLabel(this);
    m_count->setObjectName("subtle");
    m_clear = headerButton(this, tr("Limpar"));
    m_menu = new QPushButton(this);
    m_menu->setObjectName("pill");
    m_menu->setIcon(Icons::make(Icons::Id::More, Theme::text));
    m_menu->setIconSize(QSize(18, 18));
    m_menu->setFixedWidth(40);
    m_menu->setCursor(Qt::PointingHandCursor);
    m_menu->setFocusPolicy(Qt::NoFocus);
    m_menu->setToolTip(tr("Ordenar, guardar e abrir playlists"));
    header->addWidget(title);
    header->addWidget(m_count);
    header->addStretch(1);
    header->addWidget(m_clear);
    header->addWidget(m_menu);
    root->addLayout(header);

    auto *holder = new QWidget(this);
    m_pages = new QStackedLayout(holder);

    m_list = new PlaylistList(holder);
    m_pages->addWidget(m_list);

    auto *empty = new QWidget(holder);
    auto *el = new QVBoxLayout(empty);
    el->setAlignment(Qt::AlignCenter);
    el->setSpacing(10);
    auto *emptyText = new QLabel(tr("A playlist está vazia"), empty);
    emptyText->setObjectName("subtle");
    emptyText->setAlignment(Qt::AlignCenter);
    auto *emptyBtn = headerButton(empty, tr("Importar ficheiros"));
    auto *emptyLoad = headerButton(empty, tr("Abrir playlist (.m3u)"));
    el->addWidget(emptyText);
    el->addWidget(emptyBtn, 0, Qt::AlignCenter);
    el->addWidget(emptyLoad, 0, Qt::AlignCenter);
    m_pages->addWidget(empty);
    root->addWidget(holder, 1);

    connect(m_list, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *it) { emit playRequested(m_list->row(it)); });
    connect(m_list, &PlaylistList::filesDropped, this, &PlaylistWidget::filesDropped);
    connect(m_list, &QWidget::customContextMenuRequested, this, &PlaylistWidget::showContextMenu);
    connect(m_clear, &QPushButton::clicked, this, &PlaylistWidget::clearRequested);
    connect(emptyBtn, &QPushButton::clicked, this, &PlaylistWidget::importRequested);
    connect(emptyLoad, &QPushButton::clicked, this, &PlaylistWidget::loadRequested);

    // Drag and drop: the model reports the move; the engine then rebuilds the list.
    connect(m_list->model(), &QAbstractItemModel::rowsMoved, this,
            [this](const QModelIndex &, int start, int, const QModelIndex &, int row) {
                const int to = row > start ? row - 1 : row;
                QTimer::singleShot(0, this, [this, start, to] { emit moveRequested(start, to); });
            });

    connect(m_menu, &QPushButton::clicked, this, [this] {
        QMenu menu(this);
        menu.addAction(tr("Ordenar por nome"), this, &PlaylistWidget::sortRequested)->setEnabled(m_list->count() > 1);
        menu.addSeparator();
        menu.addAction(tr("Guardar playlist…"), this, &PlaylistWidget::saveRequested)->setEnabled(m_list->count() > 0);
        menu.addAction(tr("Abrir playlist…"), this, &PlaylistWidget::loadRequested);
        menu.exec(m_menu->mapToGlobal(QPoint(m_menu->width() - menu.sizeHint().width(), m_menu->height() + 4)));
    });

    setFiles({}, -1);
}

void PlaylistWidget::setFiles(const QStringList &files, int current, const QVector<qint64> &durations) {
    m_files = files;
    m_list->clear();
    m_current = current;

    for (int i = 0; i < files.size(); ++i) {
        auto *item = new QListWidgetItem(m_list);
        item->setSizeHint(QSize(0, 46));

        auto *row = new QWidget;
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(8, 4, 12, 4);
        h->setSpacing(8);

        auto *remove = new QPushButton(row);
        remove->setObjectName("rowRemove");
        remove->setIcon(Icons::make(Icons::Id::Close, Theme::dim));
        remove->setIconSize(QSize(16, 16));
        remove->setFixedSize(26, 26);
        remove->setToolTip(tr("Remover da playlist"));
        remove->setCursor(Qt::PointingHandCursor);
        remove->setFocusPolicy(Qt::NoFocus);
        // Deferred: the list is rebuilt when the engine reports the change.
        connect(remove, &QPushButton::clicked, this, [this, row] {
            QTimer::singleShot(0, this, [this, row] {
                for (int r = 0; r < m_list->count(); ++r)
                    if (m_list->itemWidget(m_list->item(r)) == row) {
                        emit removeRequested(r);
                        return;
                    }
            });
        });

        auto *idx = new QLabel(QString::number(i + 1), row);
        idx->setObjectName("rowIndex");
        idx->setFixedWidth(24);
        idx->setAlignment(Qt::AlignCenter);

        auto *name = new ElidedLabel(row);
        name->setObjectName("rowTitle");
        name->setFullText(MediaEngine::displayName(files[i]));

        auto *dur = new QLabel(row);
        dur->setObjectName("rowDuration");
        dur->setMinimumWidth(48);
        dur->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (i < durations.size() && durations[i] > 0)
            dur->setText(formatTime(durations[i]));

        h->addWidget(remove);
        h->addWidget(idx);
        h->addWidget(name, 1);
        h->addWidget(dur);
        m_list->setItemWidget(item, row);
    }

    m_count->setText(files.isEmpty() ? QString() : tr("· %1").arg(files.size()));
    m_clear->setVisible(!files.isEmpty());
    m_pages->setCurrentIndex(files.isEmpty() ? 1 : 0);
    setCurrent(current);
}

void PlaylistWidget::setDuration(int index, qint64 ms) {
    if (index < 0 || index >= m_list->count())
        return;
    if (QWidget *row = m_list->itemWidget(m_list->item(index)))
        if (auto *l = row->findChild<QLabel *>("rowDuration"))
            l->setText(formatTime(ms));
}

void PlaylistWidget::setCurrent(int index) {
    m_current = index;
    for (int i = 0; i < m_list->count(); ++i) {
        QWidget *row = m_list->itemWidget(m_list->item(i));
        if (!row)
            continue;
        const bool cur = i == index;
        auto *name = row->findChild<QLabel *>("rowTitle");
        auto *idx = row->findChild<QLabel *>("rowIndex");
        if (name) {
            name->setProperty("current", cur);
            name->style()->unpolish(name);
            name->style()->polish(name);
        }
        if (idx) {
            if (cur)
                idx->setPixmap(Icons::pixmap(Icons::Id::Play, Theme::accent, 14));
            else
                idx->setText(QString::number(i + 1));
        }
    }
    if (index >= 0 && index < m_list->count())
        m_list->scrollToItem(m_list->item(index), QAbstractItemView::EnsureVisible);
}

void PlaylistWidget::showContextMenu(const QPoint &pos) {
    QListWidgetItem *it = m_list->itemAt(pos);
    if (!it)
        return;
    const int row = m_list->row(it);
    if (row < 0 || row >= m_files.size())
        return;
    const QString entry = m_files[row];
    const bool local = !MediaFiles::isUrl(entry);

    QMenu menu(this);
    menu.addAction(tr("Reproduzir"), this, [this, row] { emit playRequested(row); });
    menu.addAction(tr("Remover da playlist"), this, [this, row] { emit removeRequested(row); });
    menu.addSeparator();
    if (local)
        menu.addAction(tr("Mostrar na pasta"), this,
                       [entry] { QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(entry).absolutePath())); });
    menu.addAction(local ? tr("Copiar caminho") : tr("Copiar endereço"), this,
                   [entry] { QApplication::clipboard()->setText(entry); });
    menu.exec(m_list->viewport()->mapToGlobal(pos));
}
