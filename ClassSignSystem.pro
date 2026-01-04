# 总项目类型：子目录项目
TEMPLATE = subdirs

# 声明子项目（服务器 + 客户端）
SUBDIRS += \
    ClassSignServer \
    ClassSignClient

# 设置默认启动项目（可选，优先启动服务器）
ClassSignServer.subdir = ClassSignServer
ClassSignClient.subdir = ClassSignClient

# 可选：指定编译顺序（先编译服务器，再编译客户端）
ClassSignClient.depends = ClassSignServer

# 编码配置（全局生效）
win32 {
    QMAKE_CXXFLAGS += -utf-8
}
