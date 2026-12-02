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
    $$PWD/ExperimentExport.h \
    $$PWD/DaqTypes.h \
    $$PWD/DaqProtocol.h \
    $$PWD/DaqController.h \
    $$PWD/DaqHistory.h \
    $$PWD/DaqCsvExporter.h \
    $$PWD/DaqAlarmMonitor.h \
    $$PWD/UsgProtocol.h \
    $$PWD/ScpiBackend.h \
    $$PWD/UsgController.h

SOURCES += \
    $$PWD/TemperatureProtocol.cpp \
    $$PWD/AcquisitionController.cpp \
    $$PWD/SampleHistory.cpp \
    $$PWD/AlarmMonitor.cpp \
    $$PWD/CsvExporter.cpp \
    $$PWD/ExperimentExport.cpp \
    $$PWD/DaqProtocol.cpp \
    $$PWD/DaqController.cpp \
    $$PWD/DaqHistory.cpp \
    $$PWD/DaqCsvExporter.cpp \
    $$PWD/DaqAlarmMonitor.cpp \
    $$PWD/UsgProtocol.cpp \
    $$PWD/ScpiBackend.cpp \
    $$PWD/UsgController.cpp
