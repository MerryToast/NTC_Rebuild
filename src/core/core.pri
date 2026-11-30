# Shared, UI-independent core of the NTC monitor.
QT += core serialport
CONFIG += c++14

INCLUDEPATH += $$PWD

HEADERS += \
    $$PWD/NtcTypes.h \
    $$PWD/TemperatureProtocol.h \
    $$PWD/AcquisitionController.h \
    $$PWD/SampleHistory.h \
    $$PWD/AlarmMonitor.h \
    $$PWD/CsvExporter.h \
    $$PWD/UsgProtocol.h \
    $$PWD/ScpiBackend.h \
    $$PWD/UsgController.h

SOURCES += \
    $$PWD/TemperatureProtocol.cpp \
    $$PWD/AcquisitionController.cpp \
    $$PWD/SampleHistory.cpp \
    $$PWD/AlarmMonitor.cpp \
    $$PWD/CsvExporter.cpp \
    $$PWD/UsgProtocol.cpp \
    $$PWD/ScpiBackend.cpp \
    $$PWD/UsgController.cpp
