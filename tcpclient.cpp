#include "tcpclient.h"
#include <QFileInfo>
#include <QDateTime>

TcpClient::TcpClient(const QString &targetIp, const QString &filePath, QObject *parent)
    : QObject(parent)
    , m_targetIp(targetIp)
    , m_filePath(filePath)
{
    m_socket = new QTcpSocket(this);
}

void TcpClient::startSend()
{
    // ========== 1. 连接目标服务器 ==========
    m_socket->connectToHost(m_targetIp, 45455);
    if (!m_socket->waitForConnected(5000)) { // 5秒连接超时
        emit sendFinished(false, "连接超时：" + m_socket->errorString());
        return;
    }

    // ========== 2. 读取文件信息 ==========
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit sendFinished(false, "无法打开文件：" + file.errorString());
        m_socket->disconnectFromHost();
        return;
    }
    QFileInfo fileInfo(file);
    QString fileName = fileInfo.fileName();
    qint64 totalSize = fileInfo.size();

    // ========== 3. 构造协议头部 ==========
    QByteArray header;
    // 3.1 协议标识（4字节）
    header.append("LFT-");
    // 3.2 文件名（256字节，不足补空格）
    header.append(QString("%1").arg(fileName, 256, QChar(' ')).toUtf8());
    // 3.3 文件大小（8字节，小端序）
    header.append(reinterpret_cast<const char*>(&totalSize), 8);

    // ========== 4. 发送头部 ==========
    if (m_socket->write(header) != header.size()) {
        file.close();
        m_socket->disconnectFromHost();
        emit sendFinished(false, "发送头部失败");
        return;
    }
    m_socket->waitForBytesWritten(2000);

    // ========== 5. 分块发送文件数据 ==========
    const qint64 BLOCK_SIZE = 1024 * 1024; // 1MB/块
    qint64 sentSize = 0;
    QByteArray dataBlock;

    while (!file.atEnd()) {
        dataBlock = file.read(BLOCK_SIZE);
        qint64 writeSize = m_socket->write(dataBlock);
        if (writeSize != dataBlock.size()) {
            file.close();
            m_socket->disconnectFromHost();
            emit sendFinished(false, "发送数据块失败");
            return;
        }
        // 等待数据写入Socket缓冲区
        m_socket->waitForBytesWritten(1000);
        sentSize += writeSize;
        // 发送进度更新
        emit sendProgress(sentSize, totalSize);//dhdhhduhdd
    }

    // ========== 6. 发送完成 ==========
    file.close();
    m_socket->disconnectFromHost();
    m_socket->waitForDisconnected(2000);
    emit sendFinished(true, QString("文件 %1 发送成功，大小：%2 字节").arg(fileName).arg(totalSize));
}
