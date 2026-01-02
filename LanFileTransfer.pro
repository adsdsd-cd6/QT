QT       += core gui network widgets sql

# 编码配置（避免中文乱码）
DEFINES += QT_DEPRECATED_WARNINGS
CONFIG   += c++17
CODECFORSRC = UTF-8

# 生成目标文件
TARGET = LanFileTransfer
TEMPLATE = app

# 源文件和头文件（后续手动添加）
SOURCES += main.cpp \
           mainwindow.cpp \
           tcpclient.cpp \
           tcpserver.cpp \
           transferhistory.cpp \
           udpdiscoverythread.cpp \

HEADERS += mainwindow.h \
           tcpclient.h \
           tcpserver.h \
           transferhistory.h \
           udpdiscoverythread.h \
