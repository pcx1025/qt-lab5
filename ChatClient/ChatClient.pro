QT       += core gui network widgets

CONFIG   += c++17

TARGET = ChatClient
TEMPLATE = app

SOURCES += main.cpp \
    mainwindow.cpp \
    chatclient.cpp

HEADERS += mainwindow.h \
    chatclient.h

FORMS += mainwindow.ui
