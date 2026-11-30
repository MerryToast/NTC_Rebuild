QT += core testlib serialport
QT -= gui

TEMPLATE = app
TARGET = tst_core
CONFIG += console c++14 testcase
CONFIG -= app_bundle

include(../src/core/core.pri)

SOURCES += tst_core.cpp
