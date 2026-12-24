#ifndef MEDIAPLAYER_PLAYLISTWIDGET_H
#define MEDIAPLAYER_PLAYLISTWIDGET_H

#include <QListWidget>
#include <QStringList>
#include <QUrl>
#include <QVector>
#include <QWidget>

class QLabel;
class QPushButton;
class QStackedLayout;

// List that reorders by drag and drop and forwards dropped files.
class PlaylistList : public QListWidget {
    Q_OBJECT
public:
    explicit PlaylistList(QWidget *parent = nullptr);

signals:
    void filesDropped(const QList<QUrl> &urls);

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dragMoveEvent(QDragMoveEvent *e) override;
    void dropEvent(QDropEvent *e) override;
};

// Track list; each row has a remove button on the left and the duration on the right.
class PlaylistWidget : public QWidget {
    Q_OBJECT
public:
    explicit PlaylistWidget(QWidget *parent = nullptr);

    // `durations` may be empty or shorter than `files` (0 = unknown).
    void setFiles(const QStringList &files, int current, const QVector<qint64> &durations = {});
    void setCurrent(int index);
    void setDuration(int index, qint64 ms);

signals:
    void playRequested(int index);
    void removeRequested(int index);
    void moveRequested(int from, int to);
    void clearRequested();
    void importRequested();
    void sortRequested();
    void saveRequested();
    void loadRequested();
    void filesDropped(const QList<QUrl> &urls);

private:
    void showContextMenu(const QPoint &pos);

    PlaylistList *m_list;
    QLabel *m_count;
    QPushButton *m_clear;
    QPushButton *m_menu;
    QStackedLayout *m_pages;
    QStringList m_files;
    int m_current = -1;
};

#endif // MEDIAPLAYER_PLAYLISTWIDGET_H
