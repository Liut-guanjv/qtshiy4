QT += core gui widgets network

CONFIG += c++17
TARGET = ChatClient
TEMPLATE = app

INCLUDEPATH += ../common

SOURCES += main.cpp \
           ChatWindow.cpp \
           ChatClient.cpp

HEADERS += ChatWindow.h \
           ChatClient.h \
           ../common/chatprotocol.h

# 部署：打包时在 release 目录手动执行 windeployqt ChatClient.exe
