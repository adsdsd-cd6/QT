#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(QObject *parent = nullptr);
    bool setSocketDescriptor(qintptr socketDescriptor);

signals:
    void disconnected();
    void logMessage(const QString &msg);

private slots:
    void onReadyRead();
    void onSocketDisconnected();

private:
    QJsonArray generateScheduleData();
    QString generateNoticeData();
    void sendResponse(const QString &type, const QVariant &data);

private:
    QTcpSocket *m_socket;
};

#endif // SERVERWORKER_H
