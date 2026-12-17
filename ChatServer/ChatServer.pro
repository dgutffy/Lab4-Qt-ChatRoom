QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ChatServer
TEMPLATE = app

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    chatserver.cpp \
    serverworker.cpp

HEADERS += \
    mainwindow.h \
    chatserver.h \
    serverworker.h

FORMS += \
    mainwindow.ui
