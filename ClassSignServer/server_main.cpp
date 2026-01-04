#include <QObject>
#include <QApplication>
#include <QMainWindow>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QHostAddress>
#include "signserver.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QMainWindow w;
    QWidget *central = new QWidget(&w);
    QVBoxLayout *layout = new QVBoxLayout(central);

    QTextEdit *logEdit = new QTextEdit;
    logEdit->setReadOnly(true);
    QPushButton *startBtn = new QPushButton("启动服务器");

    SignServer server;
    // 核心修改：添加QObject::前缀
    QObject::connect(&server, &SignServer::logMessage, logEdit, &QTextEdit::append);
    QObject::connect(startBtn, &QPushButton::clicked, [&]() {
        if (!server.isListening()) {
            if (server.listen(QHostAddress::Any, 8888)) {
                logEdit->append("服务器启动成功，监听端口：8888");
                startBtn->setText("停止服务器");
            } else {
                logEdit->append("服务器启动失败：" + server.errorString());
            }
        } else {
            server.close();
            logEdit->append("服务器已停止");
            startBtn->setText("启动服务器");
        }
    });

    layout->addWidget(logEdit);
    layout->addWidget(startBtn);
    w.setCentralWidget(central);
    w.resize(600, 400);
    w.setWindowTitle("教室班牌服务器");
    w.show();

    return a.exec();
}
