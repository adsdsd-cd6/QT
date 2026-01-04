#include "serverworker.h"
#include <QDataStream>
#include <QDateTime>

ServerWorker::ServerWorker(QObject *parent) : QObject(parent)
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ServerWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ServerWorker::onSocketDisconnected);
}

bool ServerWorker::setSocketDescriptor(qintptr socketDescriptor)
{
    return m_socket->setSocketDescriptor(socketDescriptor);
}

void ServerWorker::onReadyRead()
{
    QByteArray jsonData;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_6_5);

    stream.startTransaction();
    stream >> jsonData;
    if (!stream.commitTransaction()) return;

    QJsonObject req = QJsonDocument::fromJson(jsonData).object();
    QString type = req["type"].toString();

    if (type == "schedule") {
        sendResponse("schedule", generateScheduleData());
        emit logMessage("已响应课表请求");
    } else if (type == "notice") {
        sendResponse("notice", generateNoticeData());
        emit logMessage("已响应公告请求");
    }
}

void ServerWorker::onSocketDisconnected()
{
    emit disconnected();
}

QJsonArray ServerWorker::generateScheduleData()
{
    QJsonArray schedule;
    schedule.append(QJsonObject{
        {"time", "08:00-08:45"},
        {"course", "高等数学"},
        {"teacher", "张教授"},
        {"classroom", "101教室"}
    });
    schedule.append(QJsonObject{
        {"time", "08:55-09:40"},
        {"course", "大学物理"},
        {"teacher", "李老师"},
        {"classroom", "101教室"}
    });
    schedule.append(QJsonObject{
        {"time", "10:00-10:45"},
        {"course", "Qt编程"},
        {"teacher", "王老师"},
        {"classroom", "101教室"}
    });
    return schedule;
}

QString ServerWorker::generateNoticeData()
{
    return QString("【%1】今日下午3点教学楼会议 | 温馨提示：请保持教室卫生").arg(
        QDateTime::currentDateTime().toString("MM-dd")
        );
}

void ServerWorker::sendResponse(const QString &type, const QVariant &data)
{
    QJsonObject resp;
    resp["type"] = type;//hfjzhdfseouh
    if (type == "schedule") {
        resp["data"] = data.toJsonArray();
    } else {
        resp["data"] = data.toString();
    }

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_6_5);
    stream << QJsonDocument(resp).toJson(QJsonDocument::Compact);
}
