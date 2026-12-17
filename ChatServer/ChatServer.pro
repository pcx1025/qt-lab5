QT       += core gui network widgets

CONFIG   += c++17

TARGET = ChatServer
TEMPLATE = app

SOURCES += main.cpp \
    mainwindow.cpp \
    chatserver.cpp \
    serverworker.cpp

HEADERS += mainwindow.h \
    chatserver.h \
    serverworker.h

FORMS += mainwindow.ui
