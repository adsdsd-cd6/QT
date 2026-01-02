#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QFile>

class TcpClient : public QObject
{
    Q_OBJECT
public:
    explicit TcpClient(const QString &targetIp, const QString &filePath, QObject *parent = nullptr);

signals:
    // 发送进度更新
    void sendProgress(qint64 bytesSent, qint64 totalBytes);
    // 发送完成（是否成功，消息）
    void sendFinished(bool success, const QString &message);

public slots:
    void startSend(); // 开始发送文件

private:
    QString m_targetIp;    // 目标设备IP
    QString m_filePath;    // 待发送文件路径
    QTcpSocket *m_socket;  // TCP套接字
};

#endif // TCPCLIENT_H
