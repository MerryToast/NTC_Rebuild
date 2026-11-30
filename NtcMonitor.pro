# NTC four-channel temperature monitor (Qt 5.14.1, MinGW 7.3 64-bit)
TEMPLATE = subdirs

SUBDIRS += app tests
app.file = src/app/NtcMonitor.pro
tests.file = tests/tests.pro
