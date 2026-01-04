#ifndef SYNCWORKER_H
#define SYNCWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>  // 补充头文件
#include <QJsonArray>   // 补充头文件

class SyncWorker : public QObject
{
    Q_OBJECT
public:
    explicit SyncWorker(QObject *parent = nullptr);

signals:
    void scheduleUpdated();
    void noticeUpdated(const QString &notice);

public slots:
    void startSync();
    void stopSync();

private slots:
    void syncSchedule();
    void syncNotice();
    void onSocketConnected();
    void onSocketError(QAbstractSocket::SocketError err);

private:
    void sendRequest(const QString &type);

private:
    QTcpSocket *m_socket;
    QTimer *m_syncTimer;
    QString m_serverIp;
    quint16 m_serverPort;
};

#endif // SYNCWORKER_H
