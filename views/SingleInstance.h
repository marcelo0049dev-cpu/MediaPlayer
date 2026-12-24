#ifndef MEDIAPLAYER_SINGLEINSTANCE_H
#define MEDIAPLAYER_SINGLEINSTANCE_H

#include <QObject>
#include <QStringList>

class QLocalServer;

// Makes sure only one window runs; later launches hand their files to it.
class SingleInstance : public QObject {
    Q_OBJECT
public:
    explicit SingleInstance(const QString &id, QObject *parent = nullptr);

    bool isPrimary() const { return m_primary; }
    // Sends the arguments to the running instance. Returns true when delivered.
    bool sendToPrimary(const QStringList &args) const;

signals:
    void messageReceived(const QStringList &args);

private:
    QString m_name;
    QLocalServer *m_server = nullptr;
    bool m_primary = false;
};

#endif // MEDIAPLAYER_SINGLEINSTANCE_H
