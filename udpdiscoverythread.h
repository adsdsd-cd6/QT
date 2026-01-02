#ifndef UDPDISCOVERYTHREAD_H
#define UDPDISCOVERYTHREAD_H

#include <QThread>
#include <QUdpSocket>
#include <QHostAddress>
#include <QNetworkInterface>

class UdpDiscoveryThread : public QThread
{
    Q_OBJECT
public:
    explicit UdpDiscoveryThread(QObject *parent = nullptr);
    ~UdpDiscoveryThread() override;

signals:
    // 发现新设备信号（设备名，IP地址）
    void deviceFound(const QString &deviceName, const QString &deviceIp);

protected:
    void run() override; // 线程主函数

private slots:
    // 处理UDP回复
    void onReadyRead();

private:
    QUdpSocket *m_udpSocket; // UDP套接字
    // 获取本地IP（排除回环/虚拟机IP）
    QString getLocalIp();
    // 获取本机设备名
    QString getLocalDeviceName();
};

#endif // UDPDISCOVERYTHREAD_H
