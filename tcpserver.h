#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QTcpServer>
#include <QTcpSocket>
#include <QFile>
#include <QMutex>
#include <QThread>

// 提前声明独立的ClientHandler类（避免循环引用）
class ClientHandler;

class TcpServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit TcpServer(QObject *parent = nullptr);

signals:
    // 传输进度更新
    void transferProgress(qint64 bytesReceived, qint64 totalBytes);
    // 传输完成
    void transferFinished(const QString &fileName);

protected:
    // 重写新连接处理函数
    void incomingConnection(qintptr socketDescriptor) override;
};

// ========== 将嵌套类改为独立类 ==========
class ClientHandler : public QObject
{
    Q_OBJECT
public:
    explicit ClientHandler(qintptr socketDescriptor, QObject *parent = nullptr);

signals:
    void progressUpdated(qint64 bytesReceived, qint64 totalBytes);
    void finished(const QString &fileName);
    void handlerFinished();//dhsjiahewfduahIWOhaOhdwWUAG

public slots:
    void startHandling(); // 开始处理客户端连接

private:
    qintptr m_socketDescriptor; // Socket描述符
    QMutex m_mutex; // 线程同步锁
};

#endif // TCPSERVER_H
