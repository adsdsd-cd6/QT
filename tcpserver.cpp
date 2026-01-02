#include "tcpserver.h"
#include <QDir>
#include <QDateTime>

TcpServer::TcpServer(QObject *parent)
    : QTcpServer(parent)
{
    // 监听TCP端口45455（所有地址）
    if (!this->listen(QHostAddress::Any, 45455)) {
        qWarning() << "TCP服务器启动失败：" << this->errorString();
    } else {
        qInfo() << "TCP服务器已启动，监听端口45455";
    }
}

void TcpServer::incomingConnection(qintptr socketDescriptor)
{
    // 创建客户端处理线程（每个连接独立线程）
    QThread *thread = new QThread(this);
    ClientHandler *handler = new ClientHandler(socketDescriptor);

    // 线程绑定
    handler->moveToThread(thread);
    connect(thread, &QThread::started, handler, &ClientHandler::startHandling);
    connect(handler, &ClientHandler::handlerFinished, thread, &QThread::quit);
    connect(thread, &QThread::finished, handler, &ClientHandler::deleteLater);
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);

    // 转发进度和完成信号
    connect(handler, &ClientHandler::progressUpdated, this, &TcpServer::transferProgress);
    connect(handler, &ClientHandler::finished, this, &TcpServer::transferFinished);

    // 启动线程
    thread->start();
}

// ========== ClientHandler独立类实现 ==========
ClientHandler::ClientHandler(qintptr socketDescriptor, QObject *parent)
    : QObject(parent)
    , m_socketDescriptor(socketDescriptor)
{
}

void ClientHandler::startHandling()
{
    QTcpSocket socket;
    // 绑定Socket描述符
    if (!socket.setSocketDescriptor(m_socketDescriptor)) {
        emit handlerFinished();
        return;
    }

    // ========== 1. 接收协议头部 ==========
    const int HEADER_SIZE = 4 + 256 + 8; // 协议标识(4) + 文件名(256) + 文件大小(8)
    QByteArray header;
    socket.waitForReadyRead(5000); // 5秒超时
    header = socket.read(HEADER_SIZE);

    if (header.size() != HEADER_SIZE) {
        socket.disconnectFromHost();
        emit handlerFinished();
        return;
    }

    // ========== 2. 解析头部 ==========
    QString magic = header.mid(0, 4); // 协议标识："LFT-"
    if (magic != "LFT-") {
        socket.disconnectFromHost();
        emit handlerFinished();
        return;
    }
    QString fileName = header.mid(4, 256).trimmed(); // 文件名（去除补的空格）
    qint64 totalSize = *reinterpret_cast<const qint64*>(header.mid(260, 8).data()); // 文件大小

    // ========== 3. 准备接收文件 ==========
    QString savePath = QString("D:/LanFileReceive/%1").arg(fileName);
    QFile file(savePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "无法打开文件：" << savePath;
        socket.disconnectFromHost();
        emit handlerFinished();
        return;
    }

    // ========== 4. 接收文件数据 ==========
    qint64 receivedSize = 0;
    QByteArray dataBuffer;
    while (receivedSize < totalSize) {
        if (socket.waitForReadyRead(3000)) { // 3秒超时
            dataBuffer = socket.readAll();
            QMutexLocker locker(&m_mutex); // 线程同步
            file.write(dataBuffer);
            receivedSize += dataBuffer.size();
            // 发送进度更新
            emit progressUpdated(receivedSize, totalSize);
        } else {
            qWarning() << "接收数据超时，断开连接";
            file.close();
            socket.disconnectFromHost();
            emit handlerFinished();
            return;
        }
    }

    // ========== 5. 完成接收 ==========
    file.close();
    socket.disconnectFromHost();//fhasewuFHeahw
    emit finished(fileName);
    emit handlerFinished();
}
