#include "mainwindow.h"
#include "udpdiscoverythread.h"
#include "tcpserver.h"
#include "tcpclient.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QThread>
#include <QDir>
#include <QStandardItem>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_currentTaskRow(-1)
{
    // ========== 1. 窗口基础设置 ==========
    this->setWindowTitle("局域网文件传输系统");
    this->setFixedSize(800, 600); // 固定窗口大小，避免布局错乱

    // ========== 2. 中心窗口与主布局 ==========
    QWidget *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== 3. 设备列表区（分组框） ==========
    QGroupBox *deviceGroup = new QGroupBox("局域网设备列表", this);
    QVBoxLayout *deviceLayout = new QVBoxLayout(deviceGroup);

    // 3.1 设备列表Model+View
    m_deviceModel = new QStandardItemModel(this);
    m_deviceModel->setHorizontalHeaderLabels({"设备名", "IP地址"});
    m_deviceView = new QTableView(this);
    m_deviceView->setModel(m_deviceModel);
    m_deviceView->setColumnWidth(0, 200);
    m_deviceView->setColumnWidth(1, 150);
    m_deviceView->setSelectionBehavior(QAbstractItemView::SelectRows); // 整行选择
    deviceLayout->addWidget(m_deviceView);

    // 3.2 设备操作按钮（水平布局）
    QHBoxLayout *deviceBtnLayout = new QHBoxLayout();
    m_startDiscoveryBtn = new QPushButton("开始扫描设备", this);
    m_clearDeviceBtn = new QPushButton("清空列表", this);
    deviceBtnLayout->addWidget(m_startDiscoveryBtn);
    deviceBtnLayout->addWidget(m_clearDeviceBtn);
    deviceBtnLayout->addStretch(); // 右侧拉伸，按钮靠左
    deviceLayout->addLayout(deviceBtnLayout);
    mainLayout->addWidget(deviceGroup);

    // ========== 4. 任务列表区（分组框） ==========
    QGroupBox *taskGroup = new QGroupBox("传输任务列表", this);
    QVBoxLayout *taskLayout = new QVBoxLayout(taskGroup);

    // 4.1 任务列表Model+View
    m_taskModel = new QStandardItemModel(this);
    m_taskModel->setHorizontalHeaderLabels({"文件名", "目标IP", "进度", "状态"});
    m_taskView = new QTableView(this);
    m_taskView->setModel(m_taskModel);
    m_taskView->setColumnWidth(0, 200);
    m_taskView->setColumnWidth(1, 150);
    m_taskView->setColumnWidth(2, 100);
    m_taskView->setColumnWidth(3, 150);
    taskLayout->addWidget(m_taskView);
    mainLayout->addWidget(taskGroup);

    // ========== 5. 操作区（水平布局） ==========
    QHBoxLayout *operateLayout = new QHBoxLayout();
    m_selectFileBtn = new QPushButton("选择文件并发送", this);
    m_showHistoryBtn = new QPushButton("查看传输历史", this);
    operateLayout->addWidget(m_selectFileBtn);
    operateLayout->addWidget(m_showHistoryBtn);
    operateLayout->addStretch();
    mainLayout->addLayout(operateLayout);

    // ========== 6. 进度与状态区 ==========
    QHBoxLayout *statusLayout = new QHBoxLayout();
    m_globalProgressBar = new QProgressBar(this);
    m_globalProgressBar->setRange(0, 100);
    m_globalProgressBar->setValue(0);
    m_statusLabel = new QLabel("就绪", this);
    statusLayout->addWidget(new QLabel("全局进度：", this));
    statusLayout->addWidget(m_globalProgressBar);
    statusLayout->addStretch();
    statusLayout->addWidget(m_statusLabel);
    mainLayout->addLayout(statusLayout);

    // ========== 7. 初始化业务类 ==========
    m_discoveryThread = new UdpDiscoveryThread(this);
    m_tcpServer = new TcpServer(this); // 启动TCP服务器，监听文件接收

    // ========== 8. 绑定信号槽 ==========
    // 设备操作按钮
    connect(m_startDiscoveryBtn, &QPushButton::clicked, this, &MainWindow::onStartDiscoveryClicked);
    connect(m_clearDeviceBtn, &QPushButton::clicked, this, &MainWindow::onClearDeviceClicked);

    // 设备发现信号
    connect(m_discoveryThread, &UdpDiscoveryThread::deviceFound, this, &MainWindow::onDeviceFound);

    // 文件选择与发送按钮
    connect(m_selectFileBtn, &QPushButton::clicked, this, &MainWindow::onSelectFileClicked);

    // 查看历史记录按钮
    connect(m_showHistoryBtn, &QPushButton::clicked, this, &MainWindow::onShowHistoryClicked);

    // TCP服务器接收进度/完成
    connect(m_tcpServer, &TcpServer::transferProgress, this, &MainWindow::onTransferProgress);
    connect(m_tcpServer, &TcpServer::transferFinished, this, &MainWindow::onTransferFinished);

    // 初始化接收文件夹（避免保存文件时路径不存在）
    QDir receiveDir("D:/LanFileReceive");
    if (!receiveDir.exists()) {
        receiveDir.mkpath(".");
    }
}

MainWindow::~MainWindow()
{
    // 停止UDP线程
    if (m_discoveryThread && m_discoveryThread->isRunning()) {
        m_discoveryThread->requestInterruption();
        m_discoveryThread->wait();
    }
}

// ========== 核心槽函数实现 ==========
// 选择文件并发送
void MainWindow::onSelectFileClicked()
{
    // 1. 选择文件
    QString filePath = QFileDialog::getOpenFileName(this, "选择待发送文件", QDir::homePath());
    if (filePath.isEmpty()) {
        return;
    }
    QFileInfo fileInfo(filePath);
    QString fileName = fileInfo.fileName();
    qint64 fileSize = fileInfo.size();

    // 2. 检查是否选中目标设备
    QModelIndex selectedIndex = m_deviceView->currentIndex();
    if (!selectedIndex.isValid()) {
        QMessageBox::warning(this, "警告", "请先从设备列表选择目标设备！");
        return;
    }
    QString targetIp = m_deviceModel->item(selectedIndex.row(), 1)->text();

    // 3. 添加任务到任务列表
    m_currentTaskRow = m_taskModel->rowCount();
    m_taskModel->appendRow({
        new QStandardItem(fileName),
        new QStandardItem(targetIp),
        new QStandardItem("0%"),
        new QStandardItem("等待发送")
    });

    // 4. 创建TCP客户端线程（避免阻塞UI）
    QThread *sendThread = new QThread(this);
    TcpClient *tcpClient = new TcpClient(targetIp, filePath);

    // 线程绑定：避免内存泄漏
    tcpClient->moveToThread(sendThread);
    connect(sendThread, &QThread::started, tcpClient, &TcpClient::startSend);
    connect(tcpClient, &TcpClient::sendFinished, sendThread, &QThread::quit);
    connect(sendThread, &QThread::finished, tcpClient, &TcpClient::deleteLater);
    connect(sendThread, &QThread::finished, sendThread, &QThread::deleteLater);

    // 绑定进度更新
    connect(tcpClient, &TcpClient::sendProgress, this, &MainWindow::onSendProgress);
    connect(tcpClient, &TcpClient::sendFinished, this, &MainWindow::onSendFinished);

    // 启动线程
    sendThread->start();
    m_statusLabel->setText(QString("开始发送文件：%1 到 %2").arg(fileName).arg(targetIp));
}

// 开始设备扫描
void MainWindow::onStartDiscoveryClicked()
{
    if (m_discoveryThread && !m_discoveryThread->isRunning()) {
        m_discoveryThread->start();
        m_statusLabel->setText("正在扫描局域网设备...");
    } else if (m_discoveryThread && m_discoveryThread->isRunning()) {
        m_statusLabel->setText("设备扫描已在运行中！");
    }
    // 手动添加你的WiFi IP（测试用）
    m_deviceModel->appendRow({
        new QStandardItem("本机WiFi"),
        new QStandardItem("192.168.43.201")
    });
    // 可选：添加回环地址
    m_deviceModel->appendRow({
        new QStandardItem("本机回环"),
        new QStandardItem("127.0.0.1")
    });
}

// 清空设备列表
void MainWindow::onClearDeviceClicked()
{
    m_deviceModel->removeRows(0, m_deviceModel->rowCount());
    m_statusLabel->setText("设备列表已清空");
}

// 查看历史记录（可选）
void MainWindow::onShowHistoryClicked()
{
    QMessageBox::information(this, "提示", "历史记录功能待实现（可基于SQLite扩展）");
}

// 设备发现：添加设备到列表
void MainWindow::onDeviceFound(const QString &deviceName, const QString &deviceIp)
{
    // 检查重复（按IP去重）
    for (int i = 0; i < m_deviceModel->rowCount(); ++i) {
        if (m_deviceModel->item(i, 1)->text() == deviceIp) {
            return;
        }
    }
    // 添加新设备到Model
    m_deviceModel->appendRow({
        new QStandardItem(deviceName),
        new QStandardItem(deviceIp)
    });
    m_statusLabel->setText(QString("发现新设备：%1（%2）").arg(deviceName).arg(deviceIp));
}

// 接收文件进度更新
void MainWindow::onTransferProgress(qint64 bytes, qint64 total)
{
    int progress = static_cast<int>((bytes * 100.0) / total);
    m_globalProgressBar->setValue(progress);
    m_statusLabel->setText(QString("正在接收文件：%1/%2 字节").arg(bytes).arg(total));
}

// 接收文件完成
void MainWindow::onTransferFinished(const QString &fileName)
{
    m_globalProgressBar->setValue(100);
    m_statusLabel->setText(QString("文件接收完成：%1 已保存到 D:/LanFileReceive").arg(fileName));
    // 可选：添加到任务列表
    m_taskModel->appendRow({
        new QStandardItem(fileName),
        new QStandardItem("本地接收"),
        new QStandardItem("100%"),
        new QStandardItem("接收成功")
    });
}

// 发送文件进度更新
void MainWindow::onSendProgress(qint64 bytes, qint64 total)
{
    if (m_currentTaskRow < 0) return;
    int progress = static_cast<int>((bytes * 100.0) / total);
    // 更新任务列表进度
    m_taskModel->item(m_currentTaskRow, 2)->setText(QString("%1%").arg(progress));
    m_taskModel->item(m_currentTaskRow, 3)->setText("传输中");
    // 更新全局进度
    m_globalProgressBar->setValue(progress);//dhjdhdhadhwejo
}

// 发送文件完成
void MainWindow::onSendFinished(bool success, const QString &msg)
{
    if (m_currentTaskRow < 0) return;
    if (success) {
        m_taskModel->item(m_currentTaskRow, 3)->setText("发送成功");
        m_globalProgressBar->setValue(100);
        m_statusLabel->setText(msg);
    } else {
        m_taskModel->item(m_currentTaskRow, 3)->setText(QString("发送失败：%1").arg(msg));
        m_globalProgressBar->setValue(0);
        m_statusLabel->setText("发送失败：" + msg);
    }
}
