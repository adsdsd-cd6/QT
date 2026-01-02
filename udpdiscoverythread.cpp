#include "udpdiscoverythread.h"
#include <QHostInfo>
#include <QDateTime>

UdpDiscoveryThread::UdpDiscoveryThread(QObject *parent)
    : QThread(parent)
{
    m_udpSocket = new QUdpSocket(this);
    // 绑定UDP端口（45454），允许共享地址（多设备共存）
    m_udpSocket->bind(QHostAddress::Any, 45454, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    // 绑定接收信号
    connect(m_udpSocket, &QUdpSocket::readyRead, this, &UdpDiscoveryThread::onReadyRead);
}

UdpDiscoveryThread::~UdpDiscoveryThread()
{
    if (m_udpSocket->isOpen()) {
        m_udpSocket->close();
    }
}

void UdpDiscoveryThread::run()
{
    QString localIp = getLocalIp();
    QString localDeviceName = getLocalDeviceName();
    QByteArray broadcastData = QString("%1|%2").arg(localDeviceName).arg(localIp).toUtf8();

    // 线程循环：每3秒发送一次广播，直到线程被中断
    while (!isInterruptionRequested()) {
        // 发送UDP广播到局域网
        m_udpSocket->writeDatagram(broadcastData, QHostAddress::Broadcast, 45454);
        msleep(3000); // 3秒间隔，避免频繁广播
    }
}

void UdpDiscoveryThread::onReadyRead()
{
    // 读取所有待处理的UDP数据报
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());
        QHostAddress senderIp;
        quint16 senderPort;

        // 读取数据报
        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &senderIp, &senderPort);
        QString data = QString::fromUtf8(datagram);
        QStringList parts = data.split("|");

        // 验证数据格式（设备名|IP）
        if (parts.size() != 2) {
            continue;
        }
        QString deviceName = parts[0];
        QString deviceIp = parts[1];

        // 排除自身IP（避免扫描到自己）
        if (deviceIp == getLocalIp()) {
            continue;
        }

        // 发送发现设备信号
        emit deviceFound(deviceName, deviceIp);
    }
}

// 获取本地有效IP（IPv4，非回环，非虚拟机）
QString UdpDiscoveryThread::getLocalIp()
{
    QList<QHostAddress> addresses = QNetworkInterface::allAddresses();
    for (const QHostAddress &addr : addresses) {
        // 筛选条件：IPv4 + 非回环 + 非169.254（自动私有IP）
        if (addr.protocol() == QAbstractSocket::IPv4Protocol &&
            !addr.isLoopback() &&
            !addr.toString().startsWith("169.254.")) {
            return addr.toString();
        }
    }
    return "127.0.0.1";
}

// 获取本机设备名
QString UdpDiscoveryThread::getLocalDeviceName()
{
    return QHostInfo::localHostName();
}
//1
