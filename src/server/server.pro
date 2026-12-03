QT += core gui widgets network

CONFIG += c++17
TARGET = ChatServer
TEMPLATE = app

INCLUDEPATH += ../common

SOURCES += main.cpp \
           ServerWindow.cpp \
           ServerCore.cpp \
           SessionPool.cpp \
           ClientSession.cpp

HEADERS += ServerWindow.h \
           ServerCore.h \
           SessionPool.h \
           ClientSession.h \
           ../common/chatprotocol.h

# 部署：打包时在 release 目录手动执行 windeployqt ChatServer.exe
