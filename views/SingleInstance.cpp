#include "SingleInstance.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>

SingleInstance::SingleInstance(const QString &id, QObject *parent) : QObject(parent), m_name(id) {
    {
        // Is someone already listening?
        QLocalSocket probe;
        probe.connectToServer(m_name);
        if (probe.waitForConnected(250)) {
            probe.disconnectFromServer();
            return; // secondary instance
        }
    }

    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(m_name); // stale socket from a crash
    m_primary = m_server->listen(m_name);

    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *s = m_server->nextPendingConnection()) {
            connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
            connect(s, &QLocalSocket::readyRead, this, [this, s] {
                while (s->canReadLine()) {
                    const QJsonDocument doc = QJsonDocument::fromJson(s->readLine());
                    if (!doc.isArray())
                        continue;
                    QStringList args;
                    for (const QJsonValue &v : doc.array())
                        args << v.toString();
                    emit messageReceived(args);
                }
            });
        }
    });
}

bool SingleInstance::sendToPrimary(const QStringList &args) const {
    QLocalSocket s;
    s.connectToServer(m_name);
    if (!s.waitForConnected(1000))
        return false;
    s.write(QJsonDocument(QJsonArray::fromStringList(args)).toJson(QJsonDocument::Compact) + '\n');
    const bool ok = s.waitForBytesWritten(1000);
    s.disconnectFromServer();
    return ok;
}
