#include "syncworker.h"
#include "dbmanager.h"
#include <QDataStream>
#include <QJsonObject>
#include <QJsonArray>  // 补充JSON数组头文件

SyncWorker::SyncWorker(QObject *parent) : QObject(parent)
{
    m_serverIp = "127.0.0.1";
    m_serverPort = 8888;

    m_socket = new QTcpSocket(this);//djhfhujzhf
    connect(m_socket, &QTcpSocket::connected, this, &SyncWorker::onSocketConnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &SyncWorker::onSocketError);

    m_syncTimer = new QTimer(this);
    m_syncTimer->setInterval(100000); // 100秒同步一次
    connect(m_syncTimer, &QTimer::timeout, this, [=]() {
        syncSchedule();
        syncNotice();
    });
}

void SyncWorker::startSync()
{
    m_socket->connectToHost(m_serverIp, m_serverPort);
    m_syncTimer->start();
}

void SyncWorker::stopSync()
{
    m_syncTimer->stop();
    m_socket->disconnectFromHost();
}

void SyncWorker::syncSchedule()
{
    if (m_socket->state() != QTcpSocket::ConnectedState) {
        m_socket->connectToHost(m_serverIp, m_serverPort);
        return;
    }
    sendRequest("schedule");

    // 先保存readyRead的连接，再在回调中断开
    QMetaObject::Connection conn = connect(m_socket, &QTcpSocket::readyRead, this, [=]() {
        QByteArray jsonData;
        QDataStream stream(m_socket);
        stream.setVersion(QDataStream::Qt_6_5);
        stream >> jsonData;

        QJsonObject resp = QJsonDocument::fromJson(jsonData).object();
        if (resp["type"] == "schedule") {
            // 错误1修复：toJsonArray → toArray（Qt JSON正确函数名）
            DbManager::getInstance()->cacheSchedule(resp["data"].toArray());
            emit scheduleUpdated();
        }
        // 错误2修复：disconnect格式（断开当前连接，而非指定this）
        disconnect(conn);
    });
}

void SyncWorker::syncNotice()
{
    if (m_socket->state() != QTcpSocket::ConnectedState) return;
    sendRequest("notice");

    // 先保存readyRead的连接，再在回调中断开
    QMetaObject::Connection conn = connect(m_socket, &QTcpSocket::readyRead, this, [=]() {
        QByteArray jsonData;
        QDataStream stream(m_socket);
        stream.setVersion(QDataStream::Qt_6_5);
        stream >> jsonData;

        QJsonObject resp = QJsonDocument::fromJson(jsonData).object();
        if (resp["type"] == "notice") {
            QString notice = resp["data"].toString();
            DbManager::getInstance()->cacheNotice(notice);
            emit noticeUpdated(notice);
        }
        // 错误2修复：disconnect格式（断开当前连接）
        disconnect(conn);
    });
}

void SyncWorker::onSocketConnected()
{
    syncSchedule();
    syncNotice();
}

void SyncWorker::onSocketError(QAbstractSocket::SocketError err)
{
    qWarning() << "服务器连接错误：" << m_socket->errorString();
}

void SyncWorker::sendRequest(const QString &type)
{
    QJsonObject req;
    req["type"] = type;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_6_5);
    stream << QJsonDocument(req).toJson();
}
