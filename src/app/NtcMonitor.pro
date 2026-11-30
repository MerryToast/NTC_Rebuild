QT += core gui widgets serialport printsupport concurrent

TEMPLATE = app
TARGET = NtcMonitor
CONFIG += c++14
CONFIG -= app_bundle

DEFINES += APP_VERSION=\\\"0.1.0\\\"

include(../core/core.pri)

INCLUDEPATH += $$PWD/../../third_party/qcustomplot
HEADERS += $$PWD/../../third_party/qcustomplot/qcustomplot.h
SOURCES += $$PWD/../../third_party/qcustomplot/qcustomplot.cpp

HEADERS += MainWindow.h
SOURCES += \
    main.cpp \
    MainWindow.cpp

win32:RC_ICONS = ../../analysis/legacy_v1_7/app.ico
