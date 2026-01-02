#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QTableView>
#include <QPushButton>
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>

// 提前声明自定义类（避免循环引用）
class UdpDiscoveryThread;
class TcpServer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 按钮点击槽函数
    void onSelectFileClicked();       // 选择文件
    void onStartDiscoveryClicked();   // 开始设备扫描
    void onClearDeviceClicked();      // 清空设备列表
    void onShowHistoryClicked();      // 查看历史记录（可选）

    // 设备发现信号槽
    void onDeviceFound(const QString &deviceName, const QString &deviceIp);

    // 传输进度/完成槽函数
    void onTransferProgress(qint64 bytes, qint64 total);
    void onTransferFinished(const QString &fileName);
    void onSendProgress(qint64 bytes, qint64 total);
    void onSendFinished(bool success, const QString &msg);

private:
    // UI控件
    QStandardItemModel *m_deviceModel;    // 设备列表Model
    QTableView *m_deviceView;             // 设备列表View
    QStandardItemModel *m_taskModel;      // 任务列表Model
    QTableView *m_taskView;               // 任务列表View
    QPushButton *m_selectFileBtn;         // 选择文件按钮
    QPushButton *m_startDiscoveryBtn;     // 开始扫描按钮
    QPushButton *m_clearDeviceBtn;        // 清空设备按钮
    QPushButton *m_showHistoryBtn;        // 查看历史按钮
    QProgressBar *m_globalProgressBar;    // 全局进度条
    QLabel *m_statusLabel;                // 状态提示标签

    // 核心业务类
    UdpDiscoveryThread *m_discoveryThread;// UDP扫描线程
    TcpServer *m_tcpServer;               // TCP服务器（接收文件）
    int m_currentTaskRow;                 // 当前任务行索引（用于更新进度）
};

#endif // MAINWINDOW_H
