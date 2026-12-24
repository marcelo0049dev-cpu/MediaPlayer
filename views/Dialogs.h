#ifndef MEDIAPLAYER_DIALOGS_H
#define MEDIAPLAYER_DIALOGS_H

#include <QDialog>

class QCheckBox;
class QLabel;
class QSlider;
class QSpinBox;

class PreferencesDialog : public QDialog {
    Q_OBJECT
public:
    explicit PreferencesDialog(QWidget *parent = nullptr);

private:
    void load();
    void save();

    QSpinBox *m_seek;
    QSpinBox *m_volume;
    QCheckBox *m_remember;
    QCheckBox *m_resume;
    QCheckBox *m_autoSubs;
    QSlider *m_subScale;
    QLabel *m_subScaleLabel;
};

class ShortcutsDialog : public QDialog {
    Q_OBJECT
public:
    explicit ShortcutsDialog(QWidget *parent = nullptr);
};

class AboutDialog : public QDialog {
    Q_OBJECT
public:
    explicit AboutDialog(QWidget *parent = nullptr);
};

#endif // MEDIAPLAYER_DIALOGS_H
