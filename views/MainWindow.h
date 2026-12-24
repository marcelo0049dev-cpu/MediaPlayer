#ifndef MEDIAPLAYER_MAINWINDOW_H
#define MEDIAPLAYER_MAINWINDOW_H

#include <QByteArray>
#include <QMainWindow>
#include <QSize>

class QAction;
class QStackedWidget;
class HomeView;
class VideoView;
class AudioView;
class Mpris;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    HomeView *home() const { return m_home; }
    VideoView *video() const { return m_video; }
    AudioView *audio() const { return m_audio; }
    QStackedWidget *stack() const { return m_stack; }

    // Opens files / folders / URLs coming from the command line or "Open with…".
    // Entries "--video" / "--audio" force the player; otherwise it is chosen by extension.
    void openPaths(const QStringList &args);
    bool isMini() const { return m_mini; }

public slots:
    void setMiniMode(bool on);
    void setAlwaysOnTop(bool on);

protected:
    void closeEvent(QCloseEvent *e) override;

private:
    void showHome();
    void showView(QWidget *view);
    void syncMpris();

    QStackedWidget *m_stack;
    HomeView *m_home;
    VideoView *m_video;
    AudioView *m_audio;
    QAction *m_actTop;
    QAction *m_actMini;
    Mpris *m_mpris = nullptr;

    QByteArray m_normalGeometry;
    QSize m_normalMin;
    bool m_mini = false;
    bool m_topBeforeMini = false;
};

#endif // MEDIAPLAYER_MAINWINDOW_H
