#ifndef SIGNSERVER_H
#define SIGNSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QVector>

class ServerWorker;

class SignServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit SignServer(QObject *parent = nullptr);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

signals:
    void logMessage(const QString &msg);

private:
    QVector<ServerWorker*> m_clients;
};

#endif // SIGNSERVER_H
