// Offline tests for the NTC monitor core. No serial port is opened.
#include "AcquisitionController.h"
#include "AlarmMonitor.h"
#include "CsvExporter.h"
#include "DaqAlarmMonitor.h"
#include "DaqController.h"
#include "DaqCsvExporter.h"
#include "DaqHistory.h"
#include "DaqProtocol.h"
#include "DaqTypes.h"
#include "ExperimentExport.h"
#include "SampleHistory.h"
#include "ScpiBackend.h"
#include "TemperatureProtocol.h"
#include "UsgController.h"
#include "UsgProtocol.h"

#include <QElapsedTimer>
#include <QFile>
#include <QIODevice>
#include <QMutex>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QWaitCondition>
#include <QtTest>

#include <cstring>
#include <functional>
#include <limits>
#include <memory>

using namespace ntc;

namespace {

QByteArray hex(const char *text)
{
    return QByteArray::fromHex(QByteArray(text));
}

QByteArray makeResponse(quint8 address, const QVector<quint16> &registers)
{
    QByteArray frame;
    frame.append(static_cast<char>(address));
    frame.append(static_cast<char>(0x03));
    frame.append(static_cast<char>(registers.size() * 2));
    for (quint16 value : registers) {
        frame.append(static_cast<char>(value >> 8));
        frame.append(static_cast<char>(value & 0xFF));
    }
    protocol::appendCrc(frame);
    return frame;
}

// 25.0, -10.0, fault, 30.0 -- CRC computed independently (PowerShell).
const char kSampleFrameHex[] = "01030800FAFF9CEC78012CBF0F";

ChannelReading valid(qint16 tenths)
{
    return protocol::decodeRegister(static_cast<quint16>(tenths));
}

ChannelReading fault()
{
    return protocol::decodeRegister(protocol::kSensorFaultRaw);
}

Sample makeSample(qint64 ms, ChannelReading a, ChannelReading b, ChannelReading c, ChannelReading d,
                  int offset = 8 * 3600)
{
    Sample s;
    s.timestampMs = ms;
    s.utcOffsetSec = offset;
    s.channels = {{a, b, c, d}};
    return s;
}

Sample tempsSample(qint16 a, qint16 b, qint16 c, qint16 d)
{
    return makeSample(0, valid(a), valid(b), valid(c), valid(d));
}

// Minimal sequential device standing in for QSerialPort.
class FakeSerialDevice : public QIODevice
{
public:
    std::function<void(const QByteArray &)> onWrite;
    QVector<QByteArray> writes;
    bool failWrite = false;

    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return m_rx.size() + QIODevice::bytesAvailable(); }

    void inject(const QByteArray &bytes)
    {
        m_rx.append(bytes);
        emit readyRead();
    }
    void preload(const QByteArray &bytes) { m_rx.append(bytes); }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        const qint64 n = qMin<qint64>(maxSize, m_rx.size());
        if (n > 0) {
            std::memcpy(data, m_rx.constData(), static_cast<size_t>(n));
            m_rx.remove(0, static_cast<int>(n));
        }
        return n;
    }
    qint64 writeData(const char *data, qint64 size) override
    {
        if (failWrite) {
            setErrorString(QStringLiteral("simulated write failure"));
            return -1;
        }
        const QByteArray bytes(data, static_cast<int>(size));
        writes.append(bytes);
        if (onWrite)
            onWrite(bytes);
        return size;
    }

private:
    QByteArray m_rx;
};

QDateTime fixedClock()
{
    return QDateTime(QDate(2026, 11, 30), QTime(8, 24, 4, 123), Qt::OffsetFromUTC, -8 * 3600);
}

} // namespace

class TstCore : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { qRegisterMetaType<ntc::Sample>("ntc::Sample"); }

    // ---- protocol -------------------------------------------------------
    void crcKnownRequest();
    void requestOtherStation();
    void decodeRegister_data();
    void decodeRegister();
    void parserWholeFrame();
    void parserByteByByte();
    void parserBackToBackFrames();
    void parserLeadingGarbage();
    void parserCrcErrorThenValid();
    void parserWrongStation();
    void parserLegacyBroadcastAddress();
    void parserWrongByteCount();
    void parserExceptionFrame();
    void parserLargeNoiseFlood();

    // ---- acquisition ----------------------------------------------------
    void configValidation();
    void controllerProducesSample();
    void controllerFragmentedReply();
    void controllerTimeoutAndLateReply();
    void controllerNeverOverlapsRequests();
    void controllerDiscardsStaleInput();
    void controllerDeviceException();
    void controllerRequiresOpenDevice();
    void controllerWriteFailureAndReentrantStop();
    void controllerTimeoutLateReplyDoesNotSubstituteNextSample();
    void controllerTimeoutLateReplyAfterTimeoutWindow();

    // ---- alarm ----------------------------------------------------------
    void alarmDefaultThreshold();
    void alarmEqualDoesNotTrigger();
    void alarmOncePerExcursionAndRearm();
    void alarmIgnoresFaults();
    void alarmAllFaultKeepsLatch();
    void alarmThresholdChangeRearms();
    void alarmDisabled();
    void alarmNegativeThreshold();
    void overTempInterlockPerChannelFaultLatch();

    // ---- history / csv --------------------------------------------------
    void csvHeader();
    void csvTimestamp_data();
    void csvTimestamp();
    void csvRowNegativeAndFault();
    void csvWriteAndSnapshotIsolation();
    void csvWriteFailure();
    void historyClearBumpsSession();
    void historyMaxSamplesCap();

    // ---- usg3045m -------------------------------------------------------
    void usgFrequencyFormatAndParse();
    void usgLevelDbmFormatAndParse();
    void usgRfStateAndSystemErrorParse();
    void usgHandshakeReadbackOnly();
    void usgMaxLevelSafetyLimit();
    void usgEmergencyRfOffPreemptsQueue();
    void usgTransportFailureDisconnects();
    void usgEmergencyRfOffEdgeCases();
    void usgSyncStatusClearsStaleInvalidLevel();
    void usgSettlePendingRfOnBeforeClose();
    void usgDisconnectAndShutdownTurnOffFailure();
    void usgLiveLevelCheckBeforeRfOn();
    void usgRfUnknownPreservedAcrossReconnectFailure();
    void usgMaxLevelLoweredDuringRfOnRejected();
    void usgDisconnectKeepOnStatePreserved();
    void usgEmergencyOffCancelsInFlightRfOn();
    void usgVerifyRfOutputStatusAndUnknownOnFailure();
    void daqAndNtcInterlockThresholdChangeAlarmEvent();

    // ---- experiment export & session ------------------------------------
    void experimentExportConflictAndNumbering();
    void experimentSessionIsolation();

    // ---- daq-41c02 ------------------------------------------------------
    void daqRequestFramesAndCrc();
    void daqAll12RangesAndLinearScale();
    void daqParserStrictStationRejects0xFeAndResyncs();
    void daqControllerMetadataSyncAndPolling();
    void daqControllerTimeoutLateReplyWriteFailAndReset();
    void daqDuplicateRangeReplyNotRecordedAsSample();
    void daqTimeoutLateReplyDoesNotSubstituteNextSample();
    void daqTimeoutLateReplyAfterTimeoutWindow();
    void daqAutoSyncTransitionsBeforeSignal();
    void daqHistoryAndLongTableCsv();
    void daqHistoryChunkedStorageAndEviction();
    void daqAlarmDefaultThresholdAndTrigger();
    void daqOverLimitInterlockLatchAndClearRules();
};

// ---------------------------------------------------------------- protocol

void TstCore::crcKnownRequest()
{
    QCOMPARE(protocol::buildReadRequest(1), hex("0103000000044409"));
    QCOMPARE(protocol::crc16(hex("010300000004")), quint16(0x0944));
    QVERIFY(protocol::hasValidCrc(hex(kSampleFrameHex)));
}

void TstCore::requestOtherStation()
{
    const QByteArray req = protocol::buildReadRequest(17);
    QCOMPARE(req.size(), 8);
    QCOMPARE(req.left(6), hex("110300000004"));
    QVERIFY(protocol::hasValidCrc(req));
}

void TstCore::decodeRegister_data()
{
    QTest::addColumn<quint16>("raw");
    QTest::addColumn<bool>("isValid");
    QTest::addColumn<int>("tenths");

    QTest::newRow("25.0") << quint16(0x00FA) << true << 250;
    QTest::newRow("-10.0") << quint16(0xFF9C) << true << -100;
    QTest::newRow("0.0") << quint16(0x0000) << true << 0;
    QTest::newRow("-0.1") << quint16(0xFFFF) << true << -1;
    QTest::newRow("max") << quint16(0x7FFF) << true << 32767;
    QTest::newRow("min") << quint16(0x8000) << true << -32768;
    QTest::newRow("fault 0xEC78") << quint16(0xEC78) << false << 0;
}

void TstCore::decodeRegister()
{
    QFETCH(quint16, raw);
    QFETCH(bool, isValid);
    QFETCH(int, tenths);
    const ChannelReading r = protocol::decodeRegister(raw);
    QCOMPARE(r.isValid(), isValid);
    QCOMPARE(r.raw, raw);
    if (isValid) {
        QCOMPARE(int(r.tenths()), tenths);
        QCOMPARE(r.celsius(), tenths / 10.0);
    }
}

void TstCore::parserWholeFrame()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    const auto frames = parser.feed(hex(kSampleFrameHex));
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].kind, protocol::ParsedFrame::Kind::Registers);
    QCOMPARE(frames[0].registers, (QVector<quint16>{0x00FA, 0xFF9C, 0xEC78, 0x012C}));
    QCOMPARE(parser.bufferedBytes(), 0);
    QCOMPARE(parser.crcErrors(), quint64(0));
}

void TstCore::parserByteByByte()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    const QByteArray frame = hex(kSampleFrameHex);
    int count = 0;
    for (int i = 0; i < frame.size(); ++i) {
        const auto frames = parser.feed(frame.mid(i, 1));
        if (i < frame.size() - 1)
            QCOMPARE(frames.size(), 0);
        count += frames.size();
    }
    QCOMPARE(count, 1);
}

void TstCore::parserBackToBackFrames()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    const QByteArray second = makeResponse(1, {1, 2, 3, 4});
    const auto frames = parser.feed(hex(kSampleFrameHex) + second);
    QCOMPARE(frames.size(), 2);
    QCOMPARE(frames[1].registers, (QVector<quint16>{1, 2, 3, 4}));
}

void TstCore::parserLeadingGarbage()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    // includes a byte equal to the station followed by a bogus function code
    const auto frames = parser.feed(hex("FF0001550103") + hex(kSampleFrameHex));
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].registers.at(0), quint16(0x00FA));
    QVERIFY(parser.discardedBytes() >= 6);
}

void TstCore::parserCrcErrorThenValid()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    QByteArray bad = hex(kSampleFrameHex);
    bad[bad.size() - 1] = static_cast<char>(bad.at(bad.size() - 1) ^ 0x01);
    const auto frames = parser.feed(bad + hex(kSampleFrameHex));
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].raw, hex(kSampleFrameHex));
    QCOMPARE(parser.crcErrors(), quint64(1));
}

void TstCore::parserWrongStation()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    QCOMPARE(parser.feed(makeResponse(2, {1, 2, 3, 4})).size(), 0);
    QCOMPARE(parser.bufferedBytes(), 0);
}

void TstCore::parserLegacyBroadcastAddress()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4); // legacy compatible by default
    const auto frames = parser.feed(makeResponse(0xFE, {10, 20, 30, 40}));
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].address, quint8(0xFE));

    protocol::ResponseParser strict;
    strict.configure(1, 4, false);
    QCOMPARE(strict.feed(makeResponse(0xFE, {10, 20, 30, 40})).size(), 0);
}

void TstCore::parserWrongByteCount()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    QCOMPARE(parser.feed(makeResponse(1, {1, 2})).size(), 0); // 2 registers, count 4 expected
}

void TstCore::parserExceptionFrame()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);
    QByteArray ex = hex("018302");
    protocol::appendCrc(ex);
    const auto frames = parser.feed(ex);
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].kind, protocol::ParsedFrame::Kind::Exception);
    QCOMPARE(frames[0].exceptionCode, quint8(2));
}

// ------------------------------------------------------------- acquisition

void TstCore::configValidation()
{
    AcquisitionController::Config c;
    QString err;
    QVERIFY(AcquisitionController::validateConfig(c, &err));
    c.timeoutMs = c.periodMs;
    QVERIFY(!AcquisitionController::validateConfig(c, &err));
    QVERIFY(!err.isEmpty());
    c = AcquisitionController::Config();
    c.station = 0;
    QVERIFY(!AcquisitionController::validateConfig(c, &err));
}

void TstCore::controllerProducesSample()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    dev.onWrite = [&dev](const QByteArray &) {
        QTimer::singleShot(5, &dev, [&dev] { dev.inject(hex(kSampleFrameHex)); });
    };

    AcquisitionController ctl;
    ctl.setDevice(&dev);
    ctl.setClock(fixedClock);
    AcquisitionController::Config cfg;
    cfg.periodMs = 200;
    cfg.timeoutMs = 100;
    ctl.setConfig(cfg);

    QSignalSpy spy(&ctl, &AcquisitionController::sampleReady);
    QVERIFY(ctl.start());
    QVERIFY(spy.wait(1000));
    ctl.stop();

    QCOMPARE(dev.writes.first(), hex("0103000000044409"));
    const Sample s = spy.first().first().value<Sample>();
    QCOMPARE(s.timestampMs, fixedClock().toMSecsSinceEpoch());
    QCOMPARE(s.utcOffsetSec, -8 * 3600);
    QCOMPARE(int(s.channels[0].tenths()), 250);
    QCOMPARE(int(s.channels[1].tenths()), -100);
    QVERIFY(!s.channels[2].isValid());
    QCOMPARE(int(s.channels[3].tenths()), 300);
    QCOMPARE(ctl.stats().samples, quint64(1));
    QCOMPARE(ctl.stats().timeouts, quint64(0));
}

void TstCore::controllerFragmentedReply()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    const QByteArray frame = hex(kSampleFrameHex);
    dev.onWrite = [&dev, frame](const QByteArray &) {
        QTimer::singleShot(5, &dev, [&dev, frame] { dev.inject(frame.left(4)); });
        QTimer::singleShot(20, &dev, [&dev, frame] { dev.inject(frame.mid(4, 5)); });
        QTimer::singleShot(35, &dev, [&dev, frame] { dev.inject(frame.mid(9)); });
    };
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 300;
    cfg.timeoutMs = 150;
    ctl.setConfig(cfg);
    QSignalSpy spy(&ctl, &AcquisitionController::sampleReady);
    QVERIFY(ctl.start());
    QVERIFY(spy.wait(1000));
    ctl.stop();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(ctl.stats().timeouts, quint64(0));
}

void TstCore::controllerTimeoutAndLateReply()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    // Reply arrives after the timeout but before the next request.
    dev.onWrite = [&dev](const QByteArray &) {
        QTimer::singleShot(120, &dev, [&dev] { dev.inject(hex(kSampleFrameHex)); });
    };
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 400;
    cfg.timeoutMs = 60;
    ctl.setConfig(cfg);

    QSignalSpy samples(&ctl, &AcquisitionController::sampleReady);
    QSignalSpy timeouts(&ctl, &AcquisitionController::requestTimedOut);
    QVERIFY(ctl.start());
    QVERIFY(timeouts.wait(1000));
    QTest::qWait(150); // let the late reply arrive
    ctl.stop();

    QCOMPARE(samples.count(), 0);
    QCOMPARE(ctl.stats().timeouts, quint64(1));
    QVERIFY(ctl.stats().unsolicitedBytes >= 13);
}

void TstCore::controllerNeverOverlapsRequests()
{
    FakeSerialDevice dev; // never answers
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 60;
    cfg.timeoutMs = 40;
    ctl.setConfig(cfg);
    QVERIFY(ctl.start());
    QTest::qWait(400);
    ctl.stop();
    const auto st = ctl.stats();
    QVERIFY(st.requests >= 3);
    // every request but possibly the last one must have timed out first
    QVERIFY(st.requests == st.timeouts || st.requests == st.timeouts + 1);
    QCOMPARE(quint64(dev.writes.size()), st.requests);
}

void TstCore::controllerDiscardsStaleInput()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    dev.preload(hex("0103080000")); // leftover partial frame from before
    dev.onWrite = [&dev](const QByteArray &) {
        QTimer::singleShot(5, &dev, [&dev] { dev.inject(hex(kSampleFrameHex)); });
    };
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 200;
    cfg.timeoutMs = 100;
    ctl.setConfig(cfg);
    QSignalSpy spy(&ctl, &AcquisitionController::sampleReady);
    QVERIFY(ctl.start());
    QVERIFY(spy.wait(1000));
    ctl.stop();
    const Sample s = spy.first().first().value<Sample>();
    QCOMPARE(int(s.channels[0].tenths()), 250);
    QVERIFY(ctl.stats().discardedBytes >= 5);
}

void TstCore::controllerDeviceException()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
    QByteArray ex = hex("018302");
    protocol::appendCrc(ex);
    dev.onWrite = [&dev, ex](const QByteArray &) {
        QTimer::singleShot(5, &dev, [&dev, ex] { dev.inject(ex); });
    };
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 200;
    cfg.timeoutMs = 100;
    ctl.setConfig(cfg);
    QSignalSpy spy(&ctl, &AcquisitionController::deviceException);
    QSignalSpy timeouts(&ctl, &AcquisitionController::requestTimedOut);
    QVERIFY(ctl.start());
    QVERIFY(spy.wait(1000));
    ctl.stop();
    QCOMPARE(spy.first().first().value<quint8>(), quint8(2));
    QCOMPARE(timeouts.count(), 0);
}

void TstCore::controllerRequiresOpenDevice()
{
    FakeSerialDevice dev; // not opened
    AcquisitionController ctl;
    ctl.setDevice(&dev);
    QString err;
    QVERIFY(!ctl.start(&err));
    QVERIFY(!err.isEmpty());
    QVERIFY(!ctl.isRunning());
}

// ------------------------------------------------------------------ alarm

void TstCore::alarmDefaultThreshold()
{
    AlarmMonitor alarm;
    QCOMPARE(alarm.thresholdTenths(), 900);
    QVERIFY(alarm.isEnabled());
}

void TstCore::alarmEqualDoesNotTrigger()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(900);
    QVERIFY(!alarm.evaluate(tempsSample(900, 100, 100, 100)));
    QVERIFY(!alarm.isLatched());
    AlarmEvent ev;
    QVERIFY(alarm.evaluate(tempsSample(901, 100, 100, 100), &ev));
    QCOMPARE(ev.maxTenths, 901);
}

void TstCore::alarmOncePerExcursionAndRearm()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(500);
    AlarmEvent ev;
    QVERIFY(alarm.evaluate(tempsSample(100, 520, 510, 100), &ev));
    QCOMPARE(ev.maxChannel, 1);
    QCOMPARE(ev.maxTenths, 520);
    QCOMPARE(ev.exceededChannels, (QVector<int>{1, 2}));
    QCOMPARE(ev.thresholdTenths, 500);
    // persistent excursion: no new alarm
    QVERIFY(!alarm.evaluate(tempsSample(100, 530, 100, 100)));
    QVERIFY(!alarm.evaluate(tempsSample(100, 100, 100, 600)));
    // recovery (equal counts as recovered), then re-trigger
    QVERIFY(!alarm.evaluate(tempsSample(500, 100, 100, 100)));
    QVERIFY(!alarm.isLatched());
    QVERIFY(alarm.evaluate(tempsSample(100, 100, 100, 501)));
}

void TstCore::alarmIgnoresFaults()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(-600); // fault raw 0xEC78 would be -500.0 degC if mis-decoded
    QVERIFY(!alarm.evaluate(makeSample(0, fault(), valid(-700), valid(-650), fault())));
    alarm.setThresholdTenths(500);
    AlarmEvent ev;
    QVERIFY(alarm.evaluate(makeSample(0, fault(), valid(510), fault(), valid(100)), &ev));
    QCOMPARE(ev.exceededChannels, QVector<int>{1});
}

void TstCore::alarmAllFaultKeepsLatch()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(500);
    QVERIFY(alarm.evaluate(tempsSample(600, 0, 0, 0)));
    QVERIFY(!alarm.evaluate(makeSample(0, fault(), fault(), fault(), fault())));
    QVERIFY(alarm.isLatched());
    QVERIFY(!alarm.evaluate(tempsSample(600, 0, 0, 0)));
}

void TstCore::alarmThresholdChangeRearms()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(500);
    QVERIFY(alarm.evaluate(tempsSample(600, 0, 0, 0)));
    alarm.setThresholdTenths(550);
    QVERIFY(!alarm.isLatched());
    QVERIFY(alarm.evaluate(tempsSample(600, 0, 0, 0)));
    alarm.setThresholdTenths(550); // unchanged: stays latched
    QVERIFY(!alarm.evaluate(tempsSample(600, 0, 0, 0)));
}

void TstCore::alarmDisabled()
{
    AlarmMonitor alarm;
    alarm.setEnabled(false);
    QVERIFY(!alarm.evaluate(tempsSample(2000, 0, 0, 0)));
    alarm.setEnabled(true);
    QVERIFY(alarm.evaluate(tempsSample(2000, 0, 0, 0)));
}

void TstCore::alarmNegativeThreshold()
{
    AlarmMonitor alarm;
    alarm.setThresholdTenths(-100);
    QVERIFY(!alarm.evaluate(tempsSample(-150, -120, -100, -101)));
    QVERIFY(alarm.evaluate(tempsSample(-150, -120, -99, -101)));
}

// ------------------------------------------------------------ history/csv

void TstCore::csvHeader()
{
    QCOMPARE(csv::header(), QStringLiteral("timestamp,ch1_c,ch2_c,ch3_c,ch4_c"));
}

void TstCore::csvTimestamp_data()
{
    QTest::addColumn<int>("offset");
    QTest::addColumn<QString>("expected");
    // 2026-11-30T16:24:04.123Z
    QTest::newRow("-08:00") << -8 * 3600 << "2026-11-30T08:24:04.123-08:00";
    QTest::newRow("+08:00") << 8 * 3600 << "2026-12-01T00:24:04.123+08:00";
    QTest::newRow("+05:30") << 5 * 3600 + 1800 << "2026-11-30T21:54:04.123+05:30";
    QTest::newRow("UTC") << 0 << "2026-11-30T16:24:04.123+00:00";
}

void TstCore::csvTimestamp()
{
    QFETCH(int, offset);
    QFETCH(QString, expected);
    const qint64 ms =
        QDateTime(QDate(2026, 11, 30), QTime(16, 24, 4, 123), Qt::UTC).toMSecsSinceEpoch();
    QCOMPARE(csv::formatTimestamp(ms, offset), expected);
}

void TstCore::csvRowNegativeAndFault()
{
    const qint64 ms = fixedClock().toMSecsSinceEpoch();
    const Sample s = makeSample(ms, valid(250), valid(-100), fault(), valid(-5), -8 * 3600);
    QCOMPARE(csv::formatRow(s), QStringLiteral("2026-11-30T08:24:04.123-08:00,25.0,-10.0,,-0.5"));
}

void TstCore::csvWriteAndSnapshotIsolation()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    SampleHistory history;
    const qint64 base = fixedClock().toMSecsSinceEpoch();
    history.append(makeSample(base, valid(250), valid(260), valid(270), valid(280), -8 * 3600));
    history.append(makeSample(base + 1000, valid(251), fault(), valid(-271), valid(281), -8 * 3600));

    const QVector<Sample> snapshot = history.snapshot();
    history.append(makeSample(base + 2000, valid(1), valid(2), valid(3), valid(4), -8 * 3600));
    QCOMPARE(snapshot.size(), 2);
    QCOMPARE(history.size(), 3);

    const QString path = dir.filePath(QStringLiteral("out.csv"));
    QString err;
    QVERIFY2(csv::write(path, snapshot, &err), qPrintable(err));

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray content = f.readAll();
    QCOMPARE(content,
             QByteArray("timestamp,ch1_c,ch2_c,ch3_c,ch4_c\r\n"
                        "2026-11-30T08:24:04.123-08:00,25.0,26.0,27.0,28.0\r\n"
                        "2026-11-30T08:24:05.123-08:00,25.1,,-27.1,28.1\r\n"));
}

void TstCore::csvWriteFailure()
{
    QTemporaryDir dir;
    QString err;
    const QString path = dir.filePath(QStringLiteral("missing_dir/out.csv"));
    QVERIFY(!csv::write(path, {tempsSample(1, 2, 3, 4)}, &err));
    QVERIFY(!err.isEmpty());
}

void TstCore::historyClearBumpsSession()
{
    SampleHistory history;
    const quint64 before = history.sessionId();
    history.append(tempsSample(1, 2, 3, 4));
    history.clear();
    QVERIFY(history.isEmpty());
    QVERIFY(history.sessionId() != before);
}

// ---------------------------------------------------------------- usg3045m

namespace {

struct FakeUsgDeviceState
{
    QMutex mutex;
    QWaitCondition levelQueryPausedCv;
    QWaitCondition levelQueryResumeCv;
    QString idn = QStringLiteral("UNI-TREND,USG3045M,SN123456,V1.02");
    qint64 freqMilliHz = 100000000LL * 1000LL;
    qint32 levelCentiDbm = -1000;
    bool rfOn = false;
    bool failNextIo = false;
    bool failRfOffWrite = false;
    bool stickRfOn = false;
    bool returnBogusLevel = false;
    bool returnBogusRfState = false;
    bool pauseOnLevelQuery = false;
    bool pausedInLevelQuery = false;
    int delayMs = 0;
    QVector<QByteArray> commands;
};

class FakeScpiBackend : public usg::IScpiBackend
{
public:
    explicit FakeScpiBackend(std::shared_ptr<FakeUsgDeviceState> shared)
        : m_shared(std::move(shared))
    {
    }

    bool listResources(QStringList *resources, QString *) override
    {
        int delay = 0;
        {
            QMutexLocker lock(&m_shared->mutex);
            delay = m_shared->delayMs;
        }
        if (delay > 0)
            QThread::msleep(static_cast<unsigned long>(delay));
        if (resources)
            *resources = QStringList{QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")};
        return true;
    }

    bool open(const QString &resource, int, QString *error) override
    {
        if (resource.trimmed().isEmpty()) {
            if (error)
                *error = QStringLiteral("empty resource");
            return false;
        }
        m_open = true;
        return true;
    }

    void close() override { m_open = false; }
    bool isOpen() const override { return m_open; }

    bool write(const QByteArray &command, QString *error) override
    {
        if (!m_open) {
            if (error)
                *error = QStringLiteral("not open");
            return false;
        }
        int delay = 0;
        {
            QMutexLocker lock(&m_shared->mutex);
            if (m_shared->failNextIo) {
                m_shared->failNextIo = false;
                if (error)
                    *error = QStringLiteral("simulated transport error");
                return false;
            }
            const QByteArray cmd = command.trimmed();
            if (cmd == ":SOURce:OUTPut:STATe OFF" && m_shared->failRfOffWrite) {
                if (error)
                    *error = QStringLiteral("simulated RF OFF write failure");
                return false;
            }
            delay = m_shared->delayMs;
            m_shared->commands.append(command);

            if (cmd.startsWith(":SOURce:FREQuency:CW ") && !cmd.endsWith('?')) {
                qint64 mhz = 0;
                if (usg::parseFrequencyResponse(cmd.mid(21), &mhz))
                    m_shared->freqMilliHz = mhz;
            } else if (cmd.startsWith(":SOURce:POWer:LEVel:IMMediate:AMPLitude ") && !cmd.endsWith('?')) {
                qint32 cdbm = 0;
                if (usg::parseLevelDbmResponse(cmd.mid(40), &cdbm))
                    m_shared->levelCentiDbm = cdbm;
            } else if (cmd == ":SOURce:OUTPut:STATe ON") {
                m_shared->rfOn = true;
            } else if (cmd == ":SOURce:OUTPut:STATe OFF") {
                if (!m_shared->stickRfOn)
                    m_shared->rfOn = false;
            }
        }
        if (delay > 0)
            QThread::msleep(static_cast<unsigned long>(delay));
        return true;
    }

    bool query(const QByteArray &command, QByteArray *response, QString *error) override
    {
        if (!write(command, error))
            return false;
        QMutexLocker lock(&m_shared->mutex);
        const QByteArray cmd = command.trimmed();
        if (cmd == "*IDN?") {
            *response = m_shared->idn.toUtf8();
        } else if (cmd == ":SOURce:FREQuency:CW?") {
            *response = QByteArray::number(static_cast<double>(m_shared->freqMilliHz) / 1000.0, 'f', 3);
        } else if (cmd == ":SOURce:POWer:LEVel:IMMediate:AMPLitude?") {
            if (m_shared->pauseOnLevelQuery) {
                m_shared->pausedInLevelQuery = true;
                m_shared->levelQueryPausedCv.wakeAll();
                while (m_shared->pauseOnLevelQuery) {
                    if (!m_shared->levelQueryResumeCv.wait(&m_shared->mutex, 3000))
                        break;
                }
                m_shared->pausedInLevelQuery = false;
            }
            *response = m_shared->returnBogusLevel ? QByteArray("87.00")
                                                   : usg::formatCentiDbm(m_shared->levelCentiDbm).toLatin1();
        } else if (cmd == ":SOURce:OUTPut:STATe?") {
            *response = m_shared->returnBogusRfState ? QByteArray("UNKNOWN")
                                                     : (m_shared->rfOn ? QByteArray("1") : QByteArray("0"));
        } else if (cmd == ":SYSTem:ERRor?") {
            *response = "0,\"No error\"";
        } else {
            *response = "";
        }
        return true;
    }

private:
    std::shared_ptr<FakeUsgDeviceState> m_shared;
    bool m_open = false;
};

bool waitForUsgIdle(usg::UsgController &ctrl, int timeoutMs = 2000)
{
    return QTest::qWaitFor([&ctrl]() { return !ctrl.isBusy(); }, timeoutMs);
}

} // namespace

void TstCore::usgFrequencyFormatAndParse()
{
    QVERIFY(usg::isValidFrequencyMilliHz(9000LL * 1000LL));
    QVERIFY(usg::isValidFrequencyMilliHz(4500000000LL * 1000LL));
    QVERIFY(!usg::isValidFrequencyMilliHz(8999LL * 1000LL));
    QVERIFY(!usg::isValidFrequencyMilliHz(4500000001LL * 1000LL));

    QCOMPARE(usg::buildSetFrequencyCommand(9000LL * 1000LL), QByteArray(":SOURce:FREQuency:CW 9000Hz\n"));
    QCOMPARE(usg::buildSetFrequencyCommand(100000000125LL), QByteArray(":SOURce:FREQuency:CW 100000000.125Hz\n"));
    QCOMPARE(usg::buildSetFrequencyCommand(4500000000LL * 1000LL),
             QByteArray(":SOURce:FREQuency:CW 4500000000Hz\n"));

    qint64 mhz = 0;
    QVERIFY(usg::parseFrequencyResponse("1e+9\n", &mhz));
    QCOMPARE(mhz, 1000000000LL * 1000LL);
    QVERIFY(usg::parseFrequencyResponse("2.45 GHz", &mhz));
    QCOMPARE(mhz, 2450000000LL * 1000LL);
    QVERIFY(usg::parseFrequencyResponse("9 kHz", &mhz));
    QCOMPARE(mhz, 9000LL * 1000LL);
    QVERIFY(usg::parseFrequencyResponse("100000000.125 Hz", &mhz));
    QCOMPARE(mhz, 100000000125LL);
    QVERIFY(!usg::parseFrequencyResponse("0", &mhz));
    QVERIFY(!usg::parseFrequencyResponse("abc", &mhz));

    QCOMPARE(usg::formatFrequencySummary(2450000000LL * 1000LL), QStringLiteral("2.450 GHz"));
    QCOMPARE(usg::formatFrequencySummary(100000000LL * 1000LL), QStringLiteral("100.000 MHz"));
}

void TstCore::usgLevelDbmFormatAndParse()
{
    QVERIFY(usg::isValidHardwareLevelCentiDbm(-13500));
    QVERIFY(usg::isValidHardwareLevelCentiDbm(2500));
    QVERIFY(!usg::isValidHardwareLevelCentiDbm(-13501));
    QVERIFY(!usg::isValidHardwareLevelCentiDbm(2501));

    QCOMPARE(usg::formatCentiDbm(-13500), QStringLiteral("-135.00"));
    QCOMPARE(usg::formatCentiDbm(-400), QStringLiteral("-4.00"));
    QCOMPARE(usg::formatCentiDbm(-5), QStringLiteral("-0.05"));
    QCOMPARE(usg::formatCentiDbm(0), QStringLiteral("0.00"));
    QCOMPARE(usg::formatCentiDbm(2500), QStringLiteral("25.00"));

    QCOMPARE(usg::buildSetLevelDbmCommand(-5), QByteArray(":SOURce:POWer:LEVel:IMMediate:AMPLitude -0.05dBm\n"));
    QCOMPARE(usg::buildSetLevelDbmCommand(-400), QByteArray(":SOURce:POWer:LEVel:IMMediate:AMPLitude -4.00dBm\n"));
    QCOMPARE(usg::buildSetLevelDbmCommand(2500), QByteArray(":SOURce:POWer:LEVel:IMMediate:AMPLitude 25.00dBm\n"));

    qint32 centiDbm = 0;
    QVERIFY(usg::parseLevelDbmResponse("-4.00\n", &centiDbm));
    QCOMPARE(centiDbm, -400);
    QVERIFY(usg::parseLevelDbmResponse("-0.05 dBm", &centiDbm));
    QCOMPARE(centiDbm, -5);
    QVERIFY(usg::parseLevelDbmResponse("25.00dBm", &centiDbm));
    QCOMPARE(centiDbm, 2500);
    QVERIFY(!usg::parseLevelDbmResponse("100mV", &centiDbm));
    QVERIFY(!usg::parseLevelDbmResponse("10dBuV", &centiDbm));
}

void TstCore::usgRfStateAndSystemErrorParse()
{
    bool on = false;
    QVERIFY(usg::parseRfOutputResponse("1\n", &on));
    QVERIFY(on);
    QVERIFY(usg::parseRfOutputResponse("ON", &on));
    QVERIFY(on);
    QVERIFY(usg::parseRfOutputResponse("0\n", &on));
    QVERIFY(!on);
    QVERIFY(usg::parseRfOutputResponse("off", &on));
    QVERIFY(!on);
    QVERIFY(!usg::parseRfOutputResponse("maybe", &on));

    int code = -1;
    QString msg;
    QVERIFY(usg::parseSystemErrorResponse("0,\"No error\"\n", &code, &msg));
    QCOMPARE(code, 0);
    QCOMPARE(msg, QStringLiteral("No error"));
    QVERIFY(usg::parseSystemErrorResponse("-222,\"Data out of range\"", &code, &msg));
    QCOMPARE(code, -222);
    QCOMPARE(msg, QStringLiteral("Data out of range"));
}

void TstCore::usgHandshakeReadbackOnly()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = true; // connect must read back, never turn off/on by itself
    shared->freqMilliHz = 2400000000LL * 1000LL;
    shared->levelCentiDbm = -1250;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));

    QVERIFY(ctrl.isConnected());
    QCOMPARE(ctrl.state().idn.model, QStringLiteral("USG3045M"));
    QCOMPARE(ctrl.state().frequencyMilliHz, 2400000000LL * 1000LL);
    QCOMPARE(ctrl.state().levelCentiDbm, -1250);
    QVERIFY(ctrl.state().rfOutputOn);

    // Ensure no set commands were sent during handshake.
    {
        QMutexLocker lock(&shared->mutex);
        for (const QByteArray &cmd : shared->commands) {
            QVERIFY(!cmd.contains("STATe ON"));
            QVERIFY(!cmd.contains("STATe OFF"));
        }
    }

    ctrl.disconnectDevice(false);
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());

    // Non-USG *IDN? must be rejected.
    shared->idn = QStringLiteral("ACME,DMM100,SN000,1.0");
    QSignalSpy failSpy(&ctrl, &usg::UsgController::operationFailed);
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QCOMPARE(failSpy.count(), 1);
}

void TstCore::usgMaxLevelSafetyLimit()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = 0; // 0.00 dBm (above default -4.00 dBm limit)
    shared->rfOn = false;

    usg::UsgController ctrl;
    QCOMPARE(ctrl.maxLevelCentiDbm(), -400); // default -4.00 dBm
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());

    QSignalSpy rejectSpy(&ctrl, &usg::UsgController::operationRejected);

    // Setting -3.99 dBm is blocked by default -4.00 dBm limit.
    QVERIFY(!ctrl.setLevelCentiDbm(-399));
    QCOMPARE(rejectSpy.count(), 1);

    // Enabling RF Out while readback level (0.00 dBm) > limit (-4.00 dBm) is blocked.
    QVERIFY(!ctrl.setRfOutput(true));
    QCOMPARE(rejectSpy.count(), 2);

    // Setting -4.00 dBm succeeds, and then RF Out ON succeeds.
    QVERIFY(ctrl.setLevelCentiDbm(-400));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(ctrl.state().levelCentiDbm, -400);
    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().rfOutputOn);

    // Raising safety limit to 0.00 dBm allows setting 0.00 dBm.
    ctrl.setMaxLevelCentiDbm(0);
    QVERIFY(ctrl.setLevelCentiDbm(0));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(ctrl.state().levelCentiDbm, 0);
}

void TstCore::usgEmergencyRfOffPreemptsQueue()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = -1000;
    shared->rfOn = true;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));

    shared->delayMs = 20;
    QVERIFY(ctrl.setFrequencyMilliHz(500000000LL * 1000LL));
    QVERIFY(ctrl.setLevelCentiDbm(-500));
    QVERIFY(ctrl.setRfOutput(true));
    ctrl.emergencyRfOff(QStringLiteral("over-temp"));
    QVERIFY(waitForUsgIdle(ctrl));

    QVERIFY(!ctrl.state().rfOutputOn);
    // Pending setLevel (-500) and setRfOutput(true) must have been dropped by emergencyRfOff.
    QCOMPARE(ctrl.state().levelCentiDbm, -1000);
}

void TstCore::usgTransportFailureDisconnects()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());

    QSignalSpy lostSpy(&ctrl, &usg::UsgController::connectionLost);
    {
        QMutexLocker lock(&shared->mutex);
        shared->failNextIo = true;
    }
    QVERIFY(ctrl.syncStatus());
    QVERIFY(waitForUsgIdle(ctrl));

    QVERIFY(!ctrl.isConnected());
    QCOMPARE(lostSpy.count(), 1);
}

void TstCore::parserLargeNoiseFlood()
{
    protocol::ResponseParser parser;
    parser.configure(1, 4);

    QByteArray noise;
    noise.reserve(65536);
    const char pattern[] = {'\x01', '\x03', '\x08', '\xFE', '\x83', '\x00', '\xFF', '\x55'};
    for (int i = 0; i < 65536; ++i)
        noise.append(pattern[i % int(sizeof(pattern))]);

    QElapsedTimer timer;
    timer.start();
    const auto frames = parser.feed(noise + hex(kSampleFrameHex));
    QCOMPARE(frames.size(), 1);
    QCOMPARE(frames[0].registers, (QVector<quint16>{0x00FA, 0xFF9C, 0xEC78, 0x012C}));
    QCOMPARE(parser.bufferedBytes(), 0);
    QCOMPARE(parser.discardedBytes(), quint64(noise.size()));
    QVERIFY(timer.elapsed() < 1000);
}

void TstCore::controllerWriteFailureAndReentrantStop()
{
    {
        FakeSerialDevice dev;
        dev.failWrite = true;
        QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
        AcquisitionController ctl;
        ctl.setDevice(&dev);
        QSignalSpy failSpy(&ctl, &AcquisitionController::failure);
        QString err;
        QVERIFY(!ctl.start(&err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!ctl.isRunning());
        QVERIFY(!ctl.isWaitingForReply());
        QCOMPARE(ctl.stats().writeErrors, quint64(1));
        QCOMPARE(failSpy.count(), 1);
    }

    {
        FakeSerialDevice dev;
        QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));
        AcquisitionController ctl;
        ctl.setDevice(&dev);
        AcquisitionController::Config cfg;
        cfg.periodMs = 200;
        cfg.timeoutMs = 50;
        ctl.setConfig(cfg);
        dev.onWrite = [&ctl](const QByteArray &) {
            ctl.stop(); // simulates synchronous QSerialPort::errorOccurred -> stopAcquisition
        };
        QSignalSpy failSpy(&ctl, &AcquisitionController::failure);
        QSignalSpy timeoutSpy(&ctl, &AcquisitionController::requestTimedOut);
        QString err;
        QVERIFY(!ctl.start(&err));
        QVERIFY(!ctl.isRunning());
        QVERIFY(!ctl.isWaitingForReply());
        QCOMPARE(failSpy.count(), 0);
        QTest::qWait(100);
        QCOMPARE(timeoutSpy.count(), 0);
    }
}

void TstCore::historyMaxSamplesCap()
{
    SampleHistory history;
    history.setMaxSamples(32);
    for (qint64 i = 1; i <= 60; ++i)
        history.append(makeSample(i, valid(100), valid(200), valid(300), valid(400)));

    QVERIFY(history.size() <= 32);
    QCOMPARE(history.totalAppended(), quint64(60));
    QCOMPARE(history.droppedSamples(), quint64(60 - history.size()));
    QCOMPARE(history.last().timestampMs, qint64(60));

    history.setMaxSamples(10);
    QCOMPARE(history.size(), 10);
    QCOMPARE(history.droppedSamples(), quint64(50));

    history.clear();
    QVERIFY(history.isEmpty());
    QCOMPARE(history.totalAppended(), quint64(0));
    QCOMPARE(history.droppedSamples(), quint64(0));
}

void TstCore::usgEmergencyRfOffEdgeCases()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = true;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));

    QSignalSpy lostSpy(&ctrl, &usg::UsgController::connectionLost);
    QSignalSpy failSpy(&ctrl, &usg::UsgController::operationFailed);

    // 1. Connect queued behind slow ListResources + emergencyRfOff: must not run SetRfOutput before Connect
    shared->delayMs = 30;
    ctrl.refreshResources();
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    ctrl.emergencyRfOff(QStringLiteral("queued connect interlock"));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());
    QVERIFY(!ctrl.state().rfOutputOn);
    QCOMPARE(lostSpy.count(), 0);
    QCOMPARE(failSpy.count(), 0);

    // 2. Failing Connect in-flight + emergencyRfOff: must emit operationFailed, never connectionLost
    ctrl.disconnectDevice(false);
    QVERIFY(waitForUsgIdle(ctrl));
    {
        QMutexLocker lock(&shared->mutex);
        shared->idn = QStringLiteral("ACME,DMM100,SN000,1.0");
        shared->delayMs = 30;
    }
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    ctrl.emergencyRfOff(QStringLiteral("failing connect interlock"));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QCOMPARE(failSpy.count(), 1);
    QCOMPARE(lostSpy.count(), 0);

    // 3. Repeated emergencyRfOff calls while SetRfOutput(false) is already executing: deduplicated
    {
        QMutexLocker lock(&shared->mutex);
        shared->idn = QStringLiteral("UNI-TREND,USG3045M,SN123456,V1.02");
        shared->delayMs = 0;
        shared->rfOn = false;
    }
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().rfOutputOn);

    {
        QMutexLocker lock(&shared->mutex);
        shared->commands.clear();
        shared->delayMs = 40;
    }
    QSignalSpy offSpy(&ctrl, &usg::UsgController::emergencyOffTriggered);
    ctrl.emergencyRfOff(QStringLiteral("hot 1"));
    ctrl.emergencyRfOff(QStringLiteral("hot 2"));
    ctrl.emergencyRfOff(QStringLiteral("hot 3"));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().rfOutputOn);
    QCOMPARE(offSpy.count(), 1);

    int offCmdCount = 0;
    {
        QMutexLocker lock(&shared->mutex);
        for (const QByteArray &cmd : shared->commands) {
            if (cmd == ":SOURce:OUTPut:STATe OFF\n")
                ++offCmdCount;
        }
    }
    QCOMPARE(offCmdCount, 1);
}

void TstCore::usgSyncStatusClearsStaleInvalidLevel()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = -1000;
    shared->rfOn = false;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().hasLevel);

    {
        QMutexLocker lock(&shared->mutex);
        shared->returnBogusLevel = true;
    }
    QVERIFY(ctrl.syncStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().hasLevel);

    QSignalSpy rejectSpy(&ctrl, &usg::UsgController::operationRejected);
    QVERIFY(!ctrl.setRfOutput(true));
    QCOMPARE(rejectSpy.count(), 1);
}

// ---------------------------------------------------------------- daq-41c02

namespace {

QByteArray makeDaqResponse(quint8 address, quint8 functionCode, const QVector<quint16> &registers)
{
    QByteArray frame;
    frame.append(static_cast<char>(address));
    frame.append(static_cast<char>(functionCode));
    frame.append(static_cast<char>(registers.size() * 2));
    for (quint16 value : registers) {
        frame.append(static_cast<char>(value >> 8));
        frame.append(static_cast<char>(value & 0xFF));
    }
    protocol::appendCrc(frame);
    return frame;
}

QByteArray makeDaqException(quint8 address, quint8 functionCode, quint8 excCode)
{
    QByteArray frame;
    frame.append(static_cast<char>(address));
    frame.append(static_cast<char>(functionCode | 0x80));
    frame.append(static_cast<char>(excCode));
    protocol::appendCrc(frame);
    return frame;
}

} // namespace

void TstCore::daqRequestFramesAndCrc()
{
    const QByteArray inputReq = daq::protocol::buildReadInputsRequest(1);
    QCOMPARE(inputReq.size(), 8);
    QCOMPARE(inputReq.left(6), hex("010400000008"));
    QVERIFY(protocol::hasValidCrc(inputReq));

    const QByteArray infoReq = daq::protocol::buildReadModuleInfoRequest(1);
    QCOMPARE(infoReq.size(), 8);
    QCOMPARE(infoReq.left(6), hex("010300000007"));
    QVERIFY(protocol::hasValidCrc(infoReq));

    const QByteArray rangeReq = daq::protocol::buildReadRangesRequest(3);
    QCOMPARE(rangeReq.size(), 8);
    QCOMPARE(rangeReq.left(6), hex("030300400008"));
    QVERIFY(protocol::hasValidCrc(rangeReq));
}

void TstCore::daqAll12RangesAndLinearScale()
{
    const QVector<daq::RangeSpec> ranges = daq::allKnownRanges();
    QCOMPARE(ranges.size(), 12);

    for (const daq::RangeSpec &spec : ranges) {
        daq::ChannelConfig cfg = daq::defaultChannelConfig(0);
        const daq::ChannelReading rMin = daq::protocol::decodeChannel(0, 0, spec.rawCode, cfg);
        QCOMPARE(rMin.status, daq::ChannelStatus::Valid);
        QVERIFY(qAbs(rMin.elecValue - spec.minValue) < 1e-6);
        QCOMPARE(rMin.elecUnit, spec.unit);
        QCOMPARE(rMin.unit, spec.unit);

        const daq::ChannelReading rMax = daq::protocol::decodeChannel(0, 65535, spec.rawCode, cfg);
        QCOMPARE(rMax.status, daq::ChannelStatus::Valid);
        QVERIFY(qAbs(rMax.elecValue - spec.maxValue) < 1e-6);

        const daq::ChannelReading rMid = daq::protocol::decodeChannel(0, 32768, spec.rawCode, cfg);
        const double expectedMid = spec.minValue + (32768.0 / 65535.0) * (spec.maxValue - spec.minValue);
        QVERIFY(qAbs(rMid.elecValue - expectedMid) < 1e-6);
    }

    // Linear scaling y = k*x + b and custom unit on 4-20mA -> 0-100 kPa
    daq::ChannelConfig pressureCfg = daq::defaultChannelConfig(2);
    pressureCfg.name = QStringLiteral("入口压力");
    pressureCfg.scaleK = 6.25;
    pressureCfg.offsetB = -25.0;
    pressureCfg.customUnit = QStringLiteral("kPa");
    const daq::ChannelReading p20mA = daq::protocol::decodeChannel(
        2, 65535, static_cast<quint16>(daq::RangeCode::Curr_4_20mA), pressureCfg);
    QCOMPARE(p20mA.status, daq::ChannelStatus::Valid);
    QVERIFY(qAbs(p20mA.elecValue - 20.0) < 1e-6);
    QCOMPARE(p20mA.elecUnit, QStringLiteral("mA"));
    QVERIFY(qAbs(p20mA.value - 100.0) < 1e-6);
    QCOMPARE(p20mA.unit, QStringLiteral("kPa"));
    QCOMPARE(p20mA.name, QStringLiteral("入口压力"));

    // Disabled channel
    daq::ChannelConfig disCfg = pressureCfg;
    disCfg.enabled = false;
    const daq::ChannelReading dis = daq::protocol::decodeChannel(2, 12345, 0x000C, disCfg);
    QCOMPARE(dis.status, daq::ChannelStatus::Disabled);
    QVERIFY(!dis.isValid());
    QVERIFY(dis.hasRaw);
    QCOMPARE(dis.raw, quint16(12345));

    // Unknown range code
    const daq::ChannelReading unk = daq::protocol::decodeChannel(3, 12345, 0x007F, daq::defaultChannelConfig(3));
    QCOMPARE(unk.status, daq::ChannelStatus::UnknownRange);
    QVERIFY(!unk.isValid());
    QCOMPARE(unk.rangeLabel, QStringLiteral("0x007F"));
}

void TstCore::daqParserStrictStationRejects0xFeAndResyncs()
{
    daq::protocol::ResponseParser parser;
    parser.configure(2, daq::protocol::kFunctionReadInput, 8);

    const QVector<quint16> regs = {0, 1000, 2000, 3000, 4000, 5000, 6000, 65535};
    // 0xFE wildcard (NTC legacy) must be rejected for DAQ
    const QByteArray feFrame = makeDaqResponse(0xFE, 0x04, regs);
    // Wrong function code (0x03 while expecting 0x04) must be rejected
    const QByteArray wrongFn = makeDaqResponse(2, 0x03, regs);
    // Corrupted CRC frame followed by valid frame
    QByteArray badCrc = makeDaqResponse(2, 0x04, regs);
    badCrc[badCrc.size() - 1] = static_cast<char>(badCrc.at(badCrc.size() - 1) ^ 0xFF);

    const QByteArray valid1 = makeDaqResponse(2, 0x04, regs);
    const QByteArray valid2 = makeDaqException(2, 0x04, 0x02);

    QByteArray stream = hex("AABB") + feFrame + wrongFn + badCrc + valid1 + valid2;
    // Feed in awkward fragments
    QVector<daq::protocol::ParsedFrame> parsed;
    parsed += parser.feed(stream.left(15));
    parsed += parser.feed(stream.mid(15, 37));
    parsed += parser.feed(stream.mid(52));

    QCOMPARE(parsed.size(), 2);
    QCOMPARE(parsed[0].kind, daq::protocol::ParsedFrame::Kind::Registers);
    QCOMPARE(parsed[0].address, quint8(2));
    QCOMPARE(parsed[0].registers, regs);
    QCOMPARE(parsed[1].kind, daq::protocol::ParsedFrame::Kind::Exception);
    QCOMPARE(parsed[1].exceptionCode, quint8(0x02));
    QVERIFY(parser.crcErrors() >= 1);
    QCOMPARE(parser.bufferedBytes(), 0);
}

void TstCore::daqControllerMetadataSyncAndPolling()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite));

    daq::DaqController ctrl;
    ctrl.setDevice(&dev);

    daq::DaqController::Config cfg;
    cfg.station = 1;
    cfg.periodMs = 60;
    cfg.timeoutMs = 30;
    cfg.useDeviceRanges = true;
    cfg.syncMetadataOnStart = true;
    ctrl.setConfig(cfg);

    daq::ChannelConfig ch0 = daq::defaultChannelConfig(0);
    ch0.name = QStringLiteral("RF功率");
    ch0.scaleK = 10.0;
    ch0.offsetB = 0.0;
    ch0.customUnit = QStringLiteral("W");
    ctrl.setChannelConfig(0, ch0);

    const QDateTime fixedTime(QDate(2026, 12, 1), QTime(14, 0, 0, 500), Qt::OffsetFromUTC, 8 * 3600);
    ctrl.setClock([fixedTime]() { return fixedTime; });

    dev.onWrite = [&dev](const QByteArray &req) {
        QTimer::singleShot(0, &dev, [&dev, req]() {
            const quint8 fn = static_cast<quint8>(req.at(1));
            const quint16 startReg = static_cast<quint16>((static_cast<quint8>(req.at(2)) << 8)
                                                          | static_cast<quint8>(req.at(3)));
            if (fn == 0x03 && startReg == 0x0000) {
                dev.inject(makeDaqResponse(1, 0x03, {0x1C02, 0x0004, 0x2A2F, 0x0100, 0x0001, 0x0003, 0x0000}));
            } else if (fn == 0x03 && startReg == 0x0040) {
                // CH0 = +/-10V (0x0009), CH1 = +/-150mV (0x0004), others = 4-20mA (0x000C)
                dev.inject(makeDaqResponse(1, 0x03, {0x0009, 0x0004, 0x000C, 0x000C, 0x000C, 0x000C, 0x000C, 0x000C}));
            } else if (fn == 0x04 && startReg == 0x0000) {
                // CH0 raw=65535 (+10V -> 100W), CH1 raw=0 (-150mV), CH2 raw=32768 (~12mA)
                dev.inject(makeDaqResponse(1, 0x04, {65535, 0, 32768, 0, 0, 0, 0, 65535}));
            }
        });
    };

    QSignalSpy sampleSpy(&ctrl, &daq::DaqController::sampleReady);
    QSignalSpy syncSpy(&ctrl, &daq::DaqController::metadataSyncFinished);
    QVERIFY(ctrl.start());

    QTRY_VERIFY_WITH_TIMEOUT(sampleSpy.count() >= 2, 1000);
    ctrl.stop();

    QCOMPARE(syncSpy.count(), 1);
    QCOMPARE(syncSpy.at(0).at(0).toBool(), true);
    QVERIFY(ctrl.moduleInfo().valid);
    QCOMPARE(ctrl.moduleInfo().moduleType, quint16(0x1C02));
    QVERIFY(ctrl.hasDeviceRanges());

    const daq::Sample s = sampleSpy.at(0).at(0).value<daq::Sample>();
    QCOMPARE(s.timestampMs, fixedTime.toMSecsSinceEpoch());
    QCOMPARE(s.channels[0].status, daq::ChannelStatus::Valid);
    QVERIFY(qAbs(s.channels[0].elecValue - 10.0) < 1e-6);
    QVERIFY(qAbs(s.channels[0].value - 100.0) < 1e-6);
    QCOMPARE(s.channels[0].unit, QStringLiteral("W"));
    QCOMPARE(s.channels[1].status, daq::ChannelStatus::Valid);
    QVERIFY(qAbs(s.channels[1].value - (-150.0)) < 1e-6);
    QCOMPARE(s.channels[1].unit, QStringLiteral("mV"));
    QCOMPARE(s.channels[7].unit, QStringLiteral("mA"));
    QVERIFY(qAbs(s.channels[7].value - 20.0) < 1e-6);
}

void TstCore::daqControllerTimeoutLateReplyWriteFailAndReset()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite));

    daq::DaqController ctrl;
    ctrl.setDevice(&dev);
    daq::DaqController::Config cfg;
    cfg.station = 1;
    cfg.periodMs = 70;
    cfg.timeoutMs = 25;
    cfg.useDeviceRanges = false;
    cfg.syncMetadataOnStart = false;
    ctrl.setConfig(cfg);

    QSignalSpy sampleSpy(&ctrl, &daq::DaqController::sampleReady);
    QSignalSpy timeoutSpy(&ctrl, &daq::DaqController::requestTimedOut);
    QSignalSpy failSpy(&ctrl, &daq::DaqController::failure);

    QVERIFY(ctrl.start());
    QTRY_COMPARE_WITH_TIMEOUT(timeoutSpy.count(), 1, 500);
    // Late reply arrives after timeout while idle -> must be counted unsolicited, not sampleReady
    const QByteArray late = makeDaqResponse(1, 0x04, {100, 100, 100, 100, 100, 100, 100, 100});
    dev.inject(late);
    QCOMPARE(sampleSpy.count(), 0);
    QVERIFY(ctrl.stats().unsolicitedBytes >= quint64(late.size()));
    ctrl.stop();

    // Write failure stops controller cleanly
    dev.failWrite = true;
    QVERIFY(!ctrl.start());
    QVERIFY(!ctrl.isRunning());
    QCOMPARE(failSpy.count(), 1);
    dev.failWrite = false;

    // Reset metadata clears cached device ranges on reconnect
    cfg.useDeviceRanges = true;
    cfg.syncMetadataOnStart = true;
    ctrl.setConfig(cfg);
    dev.onWrite = [&dev](const QByteArray &req) {
        const quint8 fn = static_cast<quint8>(req.at(1));
        const quint16 startReg = static_cast<quint16>((static_cast<quint8>(req.at(2)) << 8)
                                                      | static_cast<quint8>(req.at(3)));
        if (fn == 0x03 && startReg == 0x0000)
            dev.inject(makeDaqResponse(1, 0x03, {0x1C02, 4, 0x2A2F, 0x0100, 1, 3, 0}));
        else if (fn == 0x03 && startReg == 0x0040)
            dev.inject(makeDaqResponse(1, 0x03, {0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009}));
    };
    QVERIFY(ctrl.syncDeviceMetadata());
    QVERIFY(ctrl.hasDeviceRanges());
    ctrl.resetDeviceMetadata();
    QVERIFY(!ctrl.hasDeviceRanges());
    QVERIFY(!ctrl.moduleInfo().valid);
}

void TstCore::daqHistoryAndLongTableCsv()
{
    daq::DaqHistory history;
    daq::Sample sample;
    sample.timestampMs = QDateTime(QDate(2026, 12, 1), QTime(8, 30, 0, 123), Qt::OffsetFromUTC, 8 * 3600)
                             .toMSecsSinceEpoch();
    sample.utcOffsetSec = 8 * 3600;

    daq::ChannelConfig c0 = daq::defaultChannelConfig(0);
    c0.name = QStringLiteral("探头,\"A\"");
    c0.scaleK = 2.0;
    c0.offsetB = 0.0;
    c0.customUnit = QStringLiteral("W");
    sample.channels[0] = daq::protocol::decodeChannel(0, 65535, 0x0009, c0);

    daq::ChannelConfig c1 = daq::defaultChannelConfig(1);
    c1.enabled = false;
    sample.channels[1] = daq::protocol::decodeChannel(1, 1000, 0x000C, c1);

    daq::ChannelConfig c2 = daq::defaultChannelConfig(2);
    sample.channels[2] = daq::protocol::decodeChannel(2, 500, 0x00FE, c2); // unknown range

    for (int ch = 3; ch < daq::kChannelCount; ++ch) {
        daq::ChannelConfig cfg = daq::defaultChannelConfig(ch);
        cfg.enabled = false;
        sample.channels[static_cast<size_t>(ch)] = daq::protocol::decodeChannel(ch, 0, 0x000C, cfg);
    }

    history.append(sample);
    QCOMPARE(history.size(), 1);
    QCOMPARE(history.totalAppended(), quint64(1));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("daq.csv"));
    QString err;
    QVERIFY(daq::csv::write(path, history.snapshot(), &err, false));

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(f.readAll());
    const QStringList lines = content.split(QStringLiteral("\r\n"), QString::SkipEmptyParts);
    QCOMPARE(lines.size(), 3); // header + IN0 (valid) + IN2 (unknown_range); disabled skipped
    QCOMPARE(lines.at(0), QStringLiteral("timestamp,channel,name,range,raw,elec_value,elec_unit,value,unit,status"));
    QVERIFY(lines.at(1).contains(QStringLiteral("2026-12-01T08:30:00.123+08:00,IN0,\"探头,\"\"A\"\"")));
    QVERIFY(lines.at(1).contains(QStringLiteral(",65535,10,V,20,W,valid")));
    QVERIFY(lines.at(2).contains(QStringLiteral(",IN2,IN2,0x00FE,500,,,,,unknown_range")));

    history.clear();
    QVERIFY(history.isEmpty());
    QCOMPARE(history.sessionId(), quint64(2));
}

void TstCore::usgSettlePendingRfOnBeforeClose()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = false;
    shared->levelCentiDbm = -1000;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().rfOutputOn);

    // 1. In-flight RF ON must be reflected after settlePendingDeviceJobs() even before returning to event loop.
    {
        QMutexLocker lock(&shared->mutex);
        shared->delayMs = 50;
    }
    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(!ctrl.state().rfOutputOn); // cached state is still OFF while worker is executing ON
    ctrl.settlePendingDeviceJobs();
    QVERIFY(!ctrl.isBusy());
    QVERIFY(ctrl.isConnected());
    QVERIFY(ctrl.state().rfOutputOn);

    // Turn off synchronously via turnOffRfBlocking()
    const usg::RfOffResult offRes = ctrl.turnOffRfBlocking();
    QVERIFY(offRes.confirmedOff);
    QVERIFY(!offRes.transportFailed);
    QVERIFY(!ctrl.state().rfOutputOn);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
    }

    // 2. Queued RF ON behind an in-flight frequency set must be cancelled before execution.
    QVERIFY(ctrl.setFrequencyMilliHz(500000000LL * 1000LL));
    QVERIFY(ctrl.setRfOutput(true));
    ctrl.settlePendingDeviceJobs();
    QVERIFY(!ctrl.isBusy());
    QVERIFY(!ctrl.state().rfOutputOn);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
    }
}

void TstCore::usgDisconnectAndShutdownTurnOffFailure()
{
    // A. Transport failure during "关闭 RF 并断开": must NOT report clean disconnect; rfStateUnknown becomes true.
    {
        auto shared = std::make_shared<FakeUsgDeviceState>();
        shared->rfOn = true;

        usg::UsgController ctrl;
        QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
        QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
        QVERIFY(waitForUsgIdle(ctrl));
        QVERIFY(ctrl.state().rfOutputOn);

        QSignalSpy lostSpy(&ctrl, &usg::UsgController::connectionLost);
        QSignalSpy failSpy(&ctrl, &usg::UsgController::operationFailed);
        {
            QMutexLocker lock(&shared->mutex);
            shared->failRfOffWrite = true;
        }
        ctrl.disconnectDevice(true);
        QVERIFY(waitForUsgIdle(ctrl));

        QCOMPARE(lostSpy.count(), 1);
        QCOMPARE(failSpy.count(), 0);
        QVERIFY(!ctrl.isConnected());
        QVERIFY(ctrl.state().rfStateUnknown);
        {
            QMutexLocker lock(&shared->mutex);
            QVERIFY(shared->rfOn);
        }
    }

    // B. Readback remains ON while transport stays alive: must emit operationFailed and keep connected.
    {
        auto shared = std::make_shared<FakeUsgDeviceState>();
        shared->rfOn = true;
        shared->stickRfOn = true;

        usg::UsgController ctrl;
        QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
        QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
        QVERIFY(waitForUsgIdle(ctrl));

        QSignalSpy lostSpy(&ctrl, &usg::UsgController::connectionLost);
        QSignalSpy failSpy(&ctrl, &usg::UsgController::operationFailed);
        ctrl.disconnectDevice(true);
        QVERIFY(waitForUsgIdle(ctrl));

        QCOMPARE(lostSpy.count(), 0);
        QCOMPARE(failSpy.count(), 1);
        QVERIFY(ctrl.isConnected());
        QVERIFY(ctrl.state().rfOutputOn);
        QVERIFY(!ctrl.state().rfStateUnknown);

        // turnOffRfBlocking also reports confirmedOff == false while instrument stays ON.
        const usg::RfOffResult blk = ctrl.turnOffRfBlocking();
        QVERIFY(!blk.confirmedOff);
        QVERIFY(!blk.transportFailed);
        QVERIFY(blk.hasRfOutput && blk.rfOutputOn);
    }

    // C. shutdown(true) returns RfOffResult indicating failure on transport error, and success otherwise.
    {
        auto shared = std::make_shared<FakeUsgDeviceState>();
        shared->rfOn = true;

        usg::UsgController ctrl;
        QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
        QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
        QVERIFY(waitForUsgIdle(ctrl));
        {
            QMutexLocker lock(&shared->mutex);
            shared->failRfOffWrite = true;
        }
        const usg::RfOffResult res = ctrl.shutdown(true);
        QVERIFY(!res.confirmedOff);
        QVERIFY(res.transportFailed);
        {
            QMutexLocker lock(&shared->mutex);
            QVERIFY(shared->rfOn);
        }
    }
    {
        auto shared = std::make_shared<FakeUsgDeviceState>();
        shared->rfOn = true;

        usg::UsgController ctrl;
        QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
        QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
        QVERIFY(waitForUsgIdle(ctrl));
        const usg::RfOffResult res = ctrl.shutdown(true);
        QVERIFY(res.confirmedOff);
        QVERIFY(!res.transportFailed);
        {
            QMutexLocker lock(&shared->mutex);
            QVERIFY(!shared->rfOn);
        }
    }
}

void TstCore::experimentExportConflictAndNumbering()
{
    QCOMPARE(sanitizeExperimentPrefix(QStringLiteral(" exp:a/b*c?d. ")), QStringLiteral("exp_a_b_c_d"));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    auto touch = [&dir](const QString &name) {
        QFile f(dir.filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("test");
    };
    touch(QStringLiteral("run1_ntc.csv"));
    touch(QStringLiteral("run1_daq.csv"));
    touch(QStringLiteral("run1_2_daq.csv")); // partial collision should still skip _2 when DAQ included

    const ExperimentExportPlan bothConflict = planExperimentExport(dir.path(), QStringLiteral("run1"), true, true);
    QCOMPARE(bothConflict.targetFiles.size(), 2);
    QCOMPARE(bothConflict.conflictingFiles.size(), 2);
    QCOMPARE(findNextAvailableExperimentPrefix(dir.path(), QStringLiteral("run1"), true, true),
             QStringLiteral("run1_3"));

    // NTC-only export only checks _ntc.csv, so run1_2 is free.
    QCOMPARE(findNextAvailableExperimentPrefix(dir.path(), QStringLiteral("run1"), true, false),
             QStringLiteral("run1_2"));

    const ExperimentExportPlan cleanPlan = planExperimentExport(dir.path(), QStringLiteral("run1_3"), true, true);
    QVERIFY(cleanPlan.conflictingFiles.isEmpty());
}

void TstCore::experimentSessionIsolation()
{
    ExperimentSessionTracker tracker;

    // Experiment A: NTC + DAQ together -> session 1
    tracker.onAcquisitionStarted(true, true, false, false, false, false, false, 0, 0);
    tracker.onNtcSampleRecorded();
    tracker.onDaqSampleRecorded();
    QVERIFY(tracker.shouldBatchExportNtc(5, 5));
    QVERIFY(tracker.shouldBatchExportDaq(4, 4));

    // Experiment B: DAQ stopped/closed with old data retained; NTC starts new experiment -> session 2
    tracker.onNtcCleared();
    tracker.onAcquisitionStarted(true, false, false, false, true, false, true, 0, 4);
    tracker.onNtcSampleRecorded();
    QVERIFY(tracker.shouldBatchExportNtc(2, 2));
    QVERIFY(!tracker.shouldBatchExportDaq(4, 4));
    QVERIFY(tracker.hasStaleDaqData(4, 4));
    QVERIFY(!tracker.hasStaleNtcData(2, 2));

    // Mid-experiment DAQ "继续追加" (keep 4 Exp-A samples, join Exp B at total=4):
    tracker.onAcquisitionStarted(false, true, true, false, false, true, true, 2, 4);
    QCOMPARE(tracker.ntcSessionId(), tracker.currentSessionId());
    QCOMPARE(tracker.daqSessionId(), tracker.currentSessionId());
    QCOMPARE(tracker.daqSessionStartTotal(), quint64(4));
    // Before any Exp-B DAQ samples arrive, only stale Exp-A data exists -> excluded from batch export.
    QVERIFY(!tracker.shouldBatchExportDaq(4, 4));
    // After 3 Exp-B DAQ samples arrive (size=7, total=7), batch export includes ONLY the 3 new samples [4..6].
    QVERIFY(tracker.shouldBatchExportDaq(7, 7));
    QCOMPARE(tracker.daqBatchExportStartIndex(7, 7), 4);
    QCOMPARE(tracker.daqBatchExportCount(7, 7), 3);
    QVERIFY(tracker.hasStaleDaqData(7, 7));

    // Verify DaqHistory::Snapshot::sliceFrom(4) exports only the 3 new samples while keeping full history intact.
    daq::DaqHistory daqHist;
    const daq::ChannelConfig chCfg = daq::defaultChannelConfig(0);
    for (int i = 0; i < 7; ++i) {
        daq::Sample s;
        s.timestampMs = 10000 + i * 1000;
        s.utcOffsetSec = 0;
        s.channels[0] = daq::protocol::decodeChannel(0, static_cast<quint16>(1000 + i), 0x000C, chCfg);
        for (int ch = 1; ch < daq::kChannelCount; ++ch) {
            daq::ChannelConfig dis = daq::defaultChannelConfig(ch);
            dis.enabled = false;
            s.channels[static_cast<size_t>(ch)] = daq::protocol::decodeChannel(ch, 0, 0x000C, dis);
        }
        daqHist.append(s);
    }
    const daq::DaqHistory::Snapshot sliced =
        daqHist.snapshot().sliceFrom(tracker.daqBatchExportStartIndex(daqHist.size(), daqHist.totalAppended()));
    QCOMPARE(sliced.size(), 3);
    QCOMPARE(sliced.at(0).channels[0].raw, quint16(1004));
    QCOMPARE(sliced.at(2).channels[0].raw, quint16(1006));
    QCOMPARE(daqHist.size(), 7);

    // Starting NTC-only after clearing NTC while idle & stale DAQ remains also isolates into session 3.
    tracker.onNtcCleared();
    tracker.onAcquisitionStarted(true, false, false, false, false, false, true, 0, 7);
    QVERIFY(!tracker.shouldBatchExportNtc(0, 0));
    tracker.onNtcSampleRecorded();
    QVERIFY(tracker.shouldBatchExportNtc(1, 1));
    QVERIFY(!tracker.shouldBatchExportDaq(7, 7));
}

void TstCore::daqDuplicateRangeReplyNotRecordedAsSample()
{
    // 1. Two concatenated 0x03 range replies must not satisfy the subsequent 0x04 polling request.
    {
        FakeSerialDevice dev;
        QVERIFY(dev.open(QIODevice::ReadWrite));

        daq::DaqController ctrl;
        ctrl.setDevice(&dev);
        daq::DaqController::Config cfg;
        cfg.station = 1;
        cfg.periodMs = 200;
        cfg.timeoutMs = 100;
        cfg.useDeviceRanges = true;
        cfg.syncMetadataOnStart = true;
        ctrl.setConfig(cfg);

        const QByteArray infoReply = makeDaqResponse(1, 0x03, {0x1C02, 0x0004, 0x2A2F, 0x0100, 0x0001, 0x0003, 0x0000});
        const QByteArray rangeReply = makeDaqResponse(1, 0x03, {0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009});
        const QByteArray inputReply = makeDaqResponse(1, 0x04, {32768, 32768, 32768, 32768, 32768, 32768, 32768, 32768});

        int inputWrites = 0;
        dev.onWrite = [&dev, &infoReply, &rangeReply, &inputReply, &inputWrites](const QByteArray &req) {
            const quint8 fn = static_cast<quint8>(req.at(1));
            const quint16 startReg = static_cast<quint16>((static_cast<quint8>(req.at(2)) << 8)
                                                          | static_cast<quint8>(req.at(3)));
            if (fn == 0x03 && startReg == 0x0000) {
                QTimer::singleShot(0, &dev, [&dev, infoReply] { dev.inject(infoReply); });
            } else if (fn == 0x03 && startReg == 0x0040) {
                // Inject duplicate 0x03 range reply back-to-back in a single chunk
                QTimer::singleShot(0, &dev, [&dev, rangeReply] { dev.inject(rangeReply + rangeReply); });
            } else if (fn == 0x04 && startReg == 0x0000 && inputWrites == 0) {
                ++inputWrites;
                QTimer::singleShot(5, &dev, [&dev, inputReply] { dev.inject(inputReply); });
            }
        };

        QSignalSpy sampleSpy(&ctrl, &daq::DaqController::sampleReady);
        QVERIFY(ctrl.start());
        QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 1000);
        ctrl.stop();

        const daq::Sample s = sampleSpy.at(0).at(0).value<daq::Sample>();
        QCOMPARE(s.channels[0].raw, quint16(32768));
        QVERIFY(ctrl.stats().unsolicitedBytes >= quint64(rangeReply.size()));
    }

    // 2. Two concatenated 0x03 module info replies must not corrupt SyncRanges.
    {
        FakeSerialDevice dev;
        QVERIFY(dev.open(QIODevice::ReadWrite));

        daq::DaqController ctrl;
        ctrl.setDevice(&dev);
        daq::DaqController::Config cfg;
        cfg.station = 1;
        cfg.periodMs = 200;
        cfg.timeoutMs = 100;
        ctrl.setConfig(cfg);

        const QByteArray infoReply = makeDaqResponse(1, 0x03, {0x1C02, 0x0004, 0x2A2F, 0x0100, 0x0001, 0x0003, 0x0000});
        const QByteArray rangeReply = makeDaqResponse(1, 0x03, {0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009});

        dev.onWrite = [&dev, &infoReply, &rangeReply](const QByteArray &req) {
            const quint8 fn = static_cast<quint8>(req.at(1));
            const quint16 startReg = static_cast<quint16>((static_cast<quint8>(req.at(2)) << 8)
                                                          | static_cast<quint8>(req.at(3)));
            if (fn == 0x03 && startReg == 0x0000) {
                QTimer::singleShot(0, &dev, [&dev, infoReply] { dev.inject(infoReply + infoReply); });
            } else if (fn == 0x03 && startReg == 0x0040) {
                QTimer::singleShot(5, &dev, [&dev, rangeReply] { dev.inject(rangeReply); });
            }
        };

        QSignalSpy syncSpy(&ctrl, &daq::DaqController::metadataSyncFinished);
        QVERIFY(ctrl.syncDeviceMetadata());
        QTRY_COMPARE_WITH_TIMEOUT(syncSpy.count(), 1, 1000);
        QVERIFY(syncSpy.at(0).at(0).toBool());
        QVERIFY(ctrl.hasDeviceRanges());
        QCOMPARE(ctrl.deviceRanges()[0], quint16(0x0009));
    }
}

void TstCore::daqHistoryChunkedStorageAndEviction()
{
    QCOMPARE(daq::DaqHistory::kChunkSize, 4096);
    QCOMPARE(daq::DaqHistory::kDefaultMaxSamples, 500000);

    daq::DaqHistory history;
    const daq::ChannelConfig cfg = daq::defaultChannelConfig(0);
    auto makeDaqSample = [&cfg](qint64 ts, quint16 raw) {
        daq::Sample s;
        s.timestampMs = ts;
        s.utcOffsetSec = 0;
        for (int ch = 0; ch < daq::kChannelCount; ++ch) {
            if (ch == 0) {
                s.channels[0] = daq::protocol::decodeChannel(0, raw, static_cast<quint16>(daq::RangeCode::Curr_4_20mA), cfg);
            } else {
                daq::ChannelConfig dis = daq::defaultChannelConfig(ch);
                dis.enabled = false;
                s.channels[static_cast<size_t>(ch)] = daq::protocol::decodeChannel(ch, 0, 0x000C, dis);
            }
        }
        return s;
    };

    const int initialCount = daq::DaqHistory::kChunkSize * 2 + 123; // 8315 across 3 chunks
    for (int i = 0; i < initialCount; ++i)
        history.append(makeDaqSample(1000 + i, static_cast<quint16>(i % 65536)));

    QCOMPARE(history.size(), initialCount);
    QCOMPARE(history.at(0).timestampMs, qint64(1000));
    QCOMPARE(history.at(4095).timestampMs, qint64(1000 + 4095));
    QCOMPARE(history.at(4096).timestampMs, qint64(1000 + 4096));
    QCOMPARE(history.at(initialCount - 1).timestampMs, qint64(1000 + initialCount - 1));
    QCOMPARE(history.last().timestampMs, qint64(1000 + initialCount - 1));

    const daq::DaqHistory::Snapshot snap = history.snapshot();
    for (int i = initialCount; i < initialCount + 5000; ++i)
        history.append(makeDaqSample(1000 + i, static_cast<quint16>(i % 65536)));

    QCOMPARE(snap.size(), initialCount);
    QCOMPARE(snap.at(4096).timestampMs, qint64(1000 + 4096));
    QCOMPARE(history.size(), initialCount + 5000);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("chunked_daq.csv"));
    QString err;
    QVERIFY2(daq::csv::write(path, snap, &err, false), qPrintable(err));
    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QList<QByteArray> lines = f.readAll().split('\n');
    // header + initialCount rows + trailing empty after last \n
    QCOMPARE(lines.size(), initialCount + 2);

    // Shrink cap and verify front eviction across chunk boundaries
    history.setMaxSamples(5000);
    QCOMPARE(history.size(), 5000);
    QCOMPARE(history.droppedSamples(), quint64(initialCount + 5000 - 5000));
    QCOMPARE(history.at(0).timestampMs, qint64(1000 + initialCount));

    // Rolling eviction when appending past maxSamples
    for (int i = 0; i < 6000; ++i)
        history.append(makeDaqSample(20000 + i, 1234));
    QVERIFY(history.size() <= 5000);
    QCOMPARE(history.last().timestampMs, qint64(25999));
}

void TstCore::usgLiveLevelCheckBeforeRfOn()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = -1000; // -10.00 dBm
    shared->rfOn = false;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(ctrl.maxLevelCentiDbm(), -400);
    QCOMPARE(ctrl.state().levelCentiDbm, -1000);

    // 1. Instrument level drifts/changes externally to 0.00 dBm (> -4.00 dBm) behind cached state.
    {
        QMutexLocker lock(&shared->mutex);
        shared->levelCentiDbm = 0;
        shared->commands.clear();
    }
    QSignalSpy rejectSpy(&ctrl, &usg::UsgController::operationRejected);
    QVERIFY(ctrl.setRfOutput(true)); // queued because cached level was -10 dBm
    QVERIFY(waitForUsgIdle(ctrl));

    QCOMPARE(rejectSpy.count(), 1);
    QVERIFY(!ctrl.state().rfOutputOn);
    QCOMPARE(ctrl.state().levelCentiDbm, 0);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
        for (const QByteArray &cmd : shared->commands)
            QVERIFY(!cmd.contains("STATe ON"));
    }

    // 2. Instrument returns bogus/non-dBm level when turning RF ON -> must reject and keep RF OFF.
    {
        QMutexLocker lock(&shared->mutex);
        shared->levelCentiDbm = -1000;
        shared->returnBogusLevel = true;
    }
    QVERIFY(ctrl.syncStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().hasLevel);

    // Force-set a valid cached level via mock, then return bogus on live check during setRfOutput(true)
    {
        QMutexLocker lock(&shared->mutex);
        shared->returnBogusLevel = false;
    }
    QVERIFY(ctrl.syncStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().hasLevel);
    {
        QMutexLocker lock(&shared->mutex);
        shared->returnBogusLevel = true;
    }
    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(rejectSpy.count(), 2);
    QVERIFY(!ctrl.state().hasLevel);
    QVERIFY(!ctrl.state().rfOutputOn);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
    }
}

void TstCore::usgRfUnknownPreservedAcrossReconnectFailure()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = true;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().rfOutputOn);

    // First disconnect-with-OFF fails -> rfStateUnknown must become true while instrument stays ON.
    {
        QMutexLocker lock(&shared->mutex);
        shared->failRfOffWrite = true;
    }
    ctrl.disconnectDevice(true);
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().rfStateUnknown);

    // Reconnect attempt fails -> rfStateUnknown MUST stay true, never revert to false (OFF).
    {
        QMutexLocker lock(&shared->mutex);
        shared->failRfOffWrite = false;
        shared->idn = QStringLiteral("ACME,DMM100,000,1.0");
    }
    QSignalSpy failSpy(&ctrl, &usg::UsgController::operationFailed);
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(failSpy.count(), 1);
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().rfStateUnknown);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(shared->rfOn);
    }

    // Subsequent successful reconnect restores trusted readback (rfStateUnknown=false, rfOutputOn=true).
    {
        QMutexLocker lock(&shared->mutex);
        shared->idn = QStringLiteral("UNI-TREND,USG3045M,SN123456,V1.02");
    }
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());
    QVERIFY(!ctrl.state().rfStateUnknown);
    QVERIFY(ctrl.state().rfOutputOn);
}

void TstCore::controllerTimeoutLateReplyDoesNotSubstituteNextSample()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));

    const QByteArray normal25C = makeResponse(1, {250, 250, 250, 250}); // 25.0 degC
    const QByteArray hot95C = makeResponse(1, {950, 250, 250, 250});    // 95.0 degC

    int round = 0;
    dev.onWrite = [&dev, &round, normal25C, hot95C](const QByteArray &) {
        ++round;
        if (round == 1) {
            // Round 1 times out (no reply in window)
        } else if (round == 2) {
            // Round 2 sees stale 25.0 C from Round 1 at +5ms, then real 95.0 C at +15ms
            QTimer::singleShot(5, &dev, [&dev, normal25C] { dev.inject(normal25C); });
            QTimer::singleShot(15, &dev, [&dev, hot95C] { dev.inject(hot95C); });
        } else if (round == 3) {
            // Round 3 clean single reply 95.0 C
            QTimer::singleShot(5, &dev, [&dev, hot95C] { dev.inject(hot95C); });
        }
    };

    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 130;
    cfg.timeoutMs = 40;
    ctl.setConfig(cfg);

    QSignalSpy sampleSpy(&ctl, &AcquisitionController::sampleReady);
    QSignalSpy timeoutSpy(&ctl, &AcquisitionController::requestTimedOut);
    QVERIFY(ctl.start());

    QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 1500);
    ctl.stop();

    // Must never record the stale 25.0 C reply as sample; the recovered sample must be 95.0 C.
    QCOMPARE(sampleSpy.count(), 1);
    const Sample s = sampleSpy.at(0).at(0).value<Sample>();
    QCOMPARE(int(s.channels[0].tenths()), 950);
    QVERIFY(timeoutSpy.count() >= 2);
}

void TstCore::daqTimeoutLateReplyDoesNotSubstituteNextSample()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));

    const QByteArray stale1000 = makeDaqResponse(1, 0x04, {1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000});
    const QByteArray real60000 = makeDaqResponse(1, 0x04, {60000, 60000, 60000, 60000, 60000, 60000, 60000, 60000});

    int round = 0;
    dev.onWrite = [&dev, &round, stale1000, real60000](const QByteArray &) {
        ++round;
        if (round == 1) {
            // Round 1 times out
        } else if (round == 2) {
            QTimer::singleShot(5, &dev, [&dev, stale1000] { dev.inject(stale1000); });
            QTimer::singleShot(15, &dev, [&dev, real60000] { dev.inject(real60000); });
        } else if (round == 3) {
            QTimer::singleShot(5, &dev, [&dev, real60000] { dev.inject(real60000); });
        }
    };

    daq::DaqController ctl;
    ctl.setDevice(&dev);
    daq::DaqController::Config cfg;
    cfg.station = 1;
    cfg.periodMs = 130;
    cfg.timeoutMs = 40;
    cfg.useDeviceRanges = false;
    cfg.syncMetadataOnStart = false;
    ctl.setConfig(cfg);

    QSignalSpy sampleSpy(&ctl, &daq::DaqController::sampleReady);
    QSignalSpy timeoutSpy(&ctl, &daq::DaqController::requestTimedOut);
    QVERIFY(ctl.start());

    QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 1500);
    ctl.stop();

    QCOMPARE(sampleSpy.count(), 1);
    const daq::Sample s = sampleSpy.at(0).at(0).value<daq::Sample>();
    QCOMPARE(s.channels[0].raw, quint16(60000));
    QVERIFY(timeoutSpy.count() >= 2);
}

void TstCore::overTempInterlockPerChannelFaultLatch()
{
    OverTempInterlock interlock;
    QVERIFY(!interlock.isActive());

    // CH1 = 95.0 C (> 90.0), CH2/CH3 = 25.0 C, CH4 = sensor fault -> CH1 latches, CH4 does not.
    QVERIFY(interlock.evaluateSample(makeSample(1, valid(950), valid(250), valid(250), fault())));
    QVERIFY(interlock.isActive());
    QCOMPARE(interlock.latchedChannels(), QVector<int>{0});

    // CH1 transitions to SensorFault while others stay 25.0 C: interlock MUST remain active.
    QVERIFY(interlock.evaluateSample(makeSample(2, fault(), valid(250), valid(250), fault())));
    QVERIFY(interlock.isActive());
    QCOMPARE(interlock.latchedChannels(), QVector<int>{0});

    // CH1 recovers valid <= threshold (80.0 C), CH4 stays unused fault -> interlock unlocks.
    QVERIFY(!interlock.evaluateSample(makeSample(3, valid(800), valid(250), valid(250), fault())));
    QVERIFY(!interlock.isActive());
    QVERIFY(interlock.latchedChannels().isEmpty());

    // Lowering threshold to 75.0 C re-latches CH1 based on its last valid 80.0 C reading.
    QVERIFY(interlock.setThresholdTenths(750));
    QVERIFY(interlock.isActive());
    QCOMPARE(interlock.latchedChannels(), QVector<int>{0});

    // Raising threshold to 85.0 C clears CH1 latch.
    QVERIFY(!interlock.setThresholdTenths(850));
    QVERIFY(!interlock.isActive());
}

void TstCore::controllerTimeoutLateReplyAfterTimeoutWindow()
{
    // Wire-time validation at 1200 bps must reject too-short timeoutMs.
    {
        AcquisitionController::Config bad;
        bad.baudRate = 1200;
        bad.bitsPerByte = 10;
        bad.periodMs = 1000;
        bad.timeoutMs = 50;
        QString err;
        QVERIFY(!AcquisitionController::validateConfig(bad, &err));
        QVERIFY(!err.isEmpty());
        bad.timeoutMs = 300;
        QVERIFY(AcquisitionController::validateConfig(bad, &err));
    }

    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));

    const QByteArray normal25C = makeResponse(1, {250, 250, 250, 250});
    const QByteArray hot95C = makeResponse(1, {950, 250, 250, 250});

    int round = 0;
    dev.onWrite = [&dev, &round, normal25C, hot95C](const QByteArray &) {
        ++round;
        if (round == 1) {
            // Round 1 times out
        } else if (round == 2) {
            // Stale 25.0 C arrives at +8 ms, real 95.0 C arrives at +95 ms (after timeoutMs = 60 ms)
            QTimer::singleShot(8, &dev, [&dev, normal25C] { dev.inject(normal25C); });
            QTimer::singleShot(95, &dev, [&dev, hot95C] { dev.inject(hot95C); });
        } else if (round == 3) {
            QTimer::singleShot(8, &dev, [&dev, hot95C] { dev.inject(hot95C); });
        }
    };

    AcquisitionController ctl;
    ctl.setDevice(&dev);
    AcquisitionController::Config cfg;
    cfg.periodMs = 200;
    cfg.timeoutMs = 60;
    ctl.setConfig(cfg);

    QSignalSpy sampleSpy(&ctl, &AcquisitionController::sampleReady);
    QSignalSpy timeoutSpy(&ctl, &AcquisitionController::requestTimedOut);
    QVERIFY(ctl.start());

    QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 2000);
    ctl.stop();

    QCOMPARE(sampleSpy.count(), 1);
    const Sample s = sampleSpy.at(0).at(0).value<Sample>();
    QCOMPARE(int(s.channels[0].tenths()), 950);
    QVERIFY(timeoutSpy.count() >= 2);
}

void TstCore::daqTimeoutLateReplyAfterTimeoutWindow()
{
    {
        daq::DaqController::Config bad;
        bad.baudRate = 1200;
        bad.bitsPerByte = 10;
        bad.periodMs = 1000;
        bad.timeoutMs = 50;
        QString err;
        QVERIFY(!daq::DaqController::validateConfig(bad, &err));
        QVERIFY(!err.isEmpty());
        bad.timeoutMs = 350;
        QVERIFY(daq::DaqController::validateConfig(bad, &err));
    }

    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite | QIODevice::Unbuffered));

    const QByteArray stale1000 = makeDaqResponse(1, 0x04, {1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000});
    const QByteArray real60000 = makeDaqResponse(1, 0x04, {60000, 60000, 60000, 60000, 60000, 60000, 60000, 60000});

    int round = 0;
    dev.onWrite = [&dev, &round, stale1000, real60000](const QByteArray &) {
        ++round;
        if (round == 1) {
            // Round 1 times out
        } else if (round == 2) {
            QTimer::singleShot(8, &dev, [&dev, stale1000] { dev.inject(stale1000); });
            QTimer::singleShot(95, &dev, [&dev, real60000] { dev.inject(real60000); });
        } else if (round == 3) {
            QTimer::singleShot(8, &dev, [&dev, real60000] { dev.inject(real60000); });
        }
    };

    daq::DaqController ctl;
    ctl.setDevice(&dev);
    daq::DaqController::Config cfg;
    cfg.station = 1;
    cfg.periodMs = 200;
    cfg.timeoutMs = 60;
    cfg.useDeviceRanges = false;
    cfg.syncMetadataOnStart = false;
    ctl.setConfig(cfg);

    QSignalSpy sampleSpy(&ctl, &daq::DaqController::sampleReady);
    QSignalSpy timeoutSpy(&ctl, &daq::DaqController::requestTimedOut);
    QVERIFY(ctl.start());

    QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 2000);
    ctl.stop();

    QCOMPARE(sampleSpy.count(), 1);
    const daq::Sample s = sampleSpy.at(0).at(0).value<daq::Sample>();
    QCOMPARE(s.channels[0].raw, quint16(60000));
    QVERIFY(timeoutSpy.count() >= 2);
}

void TstCore::usgMaxLevelLoweredDuringRfOnRejected()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = -2000; // -20.00 dBm
    shared->rfOn = false;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QCOMPARE(ctrl.maxLevelCentiDbm(), -400);

    {
        QMutexLocker lock(&shared->mutex);
        shared->delayMs = 45; // slow enough that worker is mid-query when limit changes
    }

    QSignalSpy rejectSpy(&ctrl, &usg::UsgController::operationRejected);
    QVERIFY(ctrl.setRfOutput(true));
    QTest::qWait(15);
    ctrl.setMaxLevelCentiDbm(-2500); // lower safety ceiling from -4.00 dBm to -25.00 dBm mid-flight
    QVERIFY(waitForUsgIdle(ctrl));

    QCOMPARE(rejectSpy.count(), 1);
    QVERIFY(!ctrl.state().rfOutputOn);
    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
    }
}

void TstCore::usgDisconnectKeepOnStatePreserved()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = true;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().rfOutputOn);

    // Disconnect keeping RF ON -> disconnectedWithRfOn must be true, disconnectedConfirmedOff false.
    ctrl.disconnectDevice(false);
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().disconnectedWithRfOn);
    QVERIFY(!ctrl.state().disconnectedConfirmedOff);
    QVERIFY(!ctrl.state().rfStateUnknown);

    // Failed reconnect must preserve disconnectedWithRfOn.
    {
        QMutexLocker lock(&shared->mutex);
        shared->idn = QStringLiteral("ACME,DMM100,000,1.0");
    }
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().disconnectedWithRfOn);

    // Successful reconnect + disconnect with RF OFF confirms OFF.
    {
        QMutexLocker lock(&shared->mutex);
        shared->idn = QStringLiteral("UNI-TREND,USG3045M,SN123456,V1.02");
    }
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    ctrl.disconnectDevice(true);
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().disconnectedConfirmedOff);
    QVERIFY(!ctrl.state().disconnectedWithRfOn);
}

void TstCore::daqAutoSyncTransitionsBeforeSignal()
{
    FakeSerialDevice dev;
    QVERIFY(dev.open(QIODevice::ReadWrite));

    daq::DaqController ctl;
    ctl.setDevice(&dev);
    daq::DaqController::Config cfg;
    cfg.station = 1;
    cfg.periodMs = 100;
    cfg.timeoutMs = 50;
    cfg.useDeviceRanges = true;
    cfg.syncMetadataOnStart = true;
    ctl.setConfig(cfg);

    dev.onWrite = [&dev](const QByteArray &req) {
        QTimer::singleShot(0, &dev, [&dev, req]() {
            const quint8 fn = static_cast<quint8>(req.at(1));
            const quint16 startReg = static_cast<quint16>((static_cast<quint8>(req.at(2)) << 8)
                                                          | static_cast<quint8>(req.at(3)));
            if (fn == 0x03 && startReg == 0x0000) {
                dev.inject(makeDaqResponse(1, 0x03, {0x1C02, 0x0004, 0x2A2F, 0x0100, 0x0001, 0x0003, 0x0000}));
            } else if (fn == 0x03 && startReg == 0x0040) {
                dev.inject(makeDaqResponse(1, 0x03, {0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009, 0x0009}));
            } else if (fn == 0x04 && startReg == 0x0000) {
                dev.inject(makeDaqResponse(1, 0x04, {32768, 32768, 32768, 32768, 32768, 32768, 32768, 32768}));
            }
        });
    };

    bool sawSyncClearedInSignal = false;
    bool sawRunningInSignal = false;
    QObject::connect(&ctl, &daq::DaqController::metadataSyncFinished, &ctl,
                     [&ctl, &sawSyncClearedInSignal, &sawRunningInSignal](bool, const QString &) {
                         sawSyncClearedInSignal = !ctl.isSyncingMetadata();
                         sawRunningInSignal = ctl.isRunning();
                     });

    QSignalSpy sampleSpy(&ctl, &daq::DaqController::sampleReady);
    QVERIFY(ctl.start());
    QTRY_COMPARE_WITH_TIMEOUT(sampleSpy.count(), 1, 1000);

    QVERIFY(sawSyncClearedInSignal);
    QVERIFY(sawRunningInSignal);
    QVERIFY(!ctl.isSyncingMetadata());
    QVERIFY(ctl.isRunning());

    ctl.stop();
    QVERIFY(!ctl.isRunning());
}

void TstCore::daqAlarmDefaultThresholdAndTrigger()
{
    daq::DaqAlarmMonitor mon;
    QCOMPARE(mon.threshold(), 200.0);
    QVERIFY(mon.isEnabled());
    QVERIFY(!mon.isLatched());

    auto makeDaqSample = [](qint64 ms, double v0, double v1,
                            daq::ChannelStatus s0 = daq::ChannelStatus::Valid,
                            daq::ChannelStatus s1 = daq::ChannelStatus::Valid) {
        daq::Sample s;
        s.timestampMs = ms;
        s.utcOffsetSec = 8 * 3600;
        for (int ch = 0; ch < daq::kChannelCount; ++ch) {
            auto &r = s.channels[static_cast<size_t>(ch)];
            r.channel = ch;
            r.name = QStringLiteral("IN%1").arg(ch);
            r.status = daq::ChannelStatus::Disabled;
        }
        s.channels[0].status = s0;
        s.channels[0].name = QStringLiteral("试样温度");
        s.channels[0].unit = QStringLiteral("℃");
        s.channels[0].value = v0;
        s.channels[1].status = s1;
        s.channels[1].unit = QStringLiteral("℃");
        s.channels[1].value = v1;
        return s;
    };

    daq::AlarmEvent ev;
    // Equal to threshold must NOT trigger (strictly greater).
    QVERIFY(!mon.evaluate(makeDaqSample(1000, 200.0, 110.0), &ev));
    QVERIFY(!mon.isLatched());

    // Disabled / UnknownRange / NaN must be ignored even if numeric value > threshold.
    QVERIFY(!mon.evaluate(makeDaqSample(1500, 250.0, 300.0, daq::ChannelStatus::Disabled, daq::ChannelStatus::UnknownRange), &ev));
    QVERIFY(!mon.evaluate(makeDaqSample(1600, std::numeric_limits<double>::quiet_NaN(), 180.0), &ev));
    QVERIFY(!mon.isLatched());

    // Strictly greater triggers once and latches.
    QVERIFY(mon.evaluate(makeDaqSample(2000, 200.1, 205.5), &ev));
    QVERIFY(mon.isLatched());
    QCOMPARE(ev.maxChannel, 1);
    QCOMPARE(ev.maxValue, 205.5);
    QCOMPARE(ev.exceededChannels, QVector<int>({0, 1}));

    // While still above threshold, stays latched and does not re-fire.
    QVERIFY(!mon.evaluate(makeDaqSample(3000, 210.0, 150.0), &ev));
    QVERIFY(mon.isLatched());

    // All-invalid sample preserves latch.
    QVERIFY(!mon.evaluate(makeDaqSample(3500, 10.0, 10.0, daq::ChannelStatus::UnknownRange, daq::ChannelStatus::Disabled), &ev));
    QVERIFY(mon.isLatched());

    // Cooled <= threshold re-arms; next excursion fires again.
    QVERIFY(!mon.evaluate(makeDaqSample(4000, 200.0, 199.9), &ev));
    QVERIFY(!mon.isLatched());
    QVERIFY(mon.evaluate(makeDaqSample(5000, 201.0, 100.0), &ev));
    QVERIFY(mon.isLatched());

    // Threshold change and enable toggle re-arm.
    mon.setThreshold(210.0);
    QVERIFY(!mon.isLatched());
    QVERIFY(mon.evaluate(makeDaqSample(6000, 215.0, 100.0), &ev));
    QVERIFY(mon.isLatched());
    mon.setEnabled(false);
    QVERIFY(!mon.isLatched());
    QVERIFY(!mon.evaluate(makeDaqSample(7000, 250.0, 100.0), &ev));
    mon.setEnabled(true);
    QVERIFY(mon.evaluate(makeDaqSample(8000, 250.0, 100.0), &ev));
}

void TstCore::daqOverLimitInterlockLatchAndClearRules()
{
    daq::DaqOverLimitInterlock interlock;
    QCOMPARE(interlock.threshold(), 200.0);
    QVERIFY(interlock.isEnabled());
    QVERIFY(!interlock.isActive());

    auto makeDaqSample = [](double v0, double v1,
                            daq::ChannelStatus s0 = daq::ChannelStatus::Valid,
                            daq::ChannelStatus s1 = daq::ChannelStatus::Valid) {
        daq::Sample s;
        for (int ch = 0; ch < daq::kChannelCount; ++ch) {
            auto &r = s.channels[static_cast<size_t>(ch)];
            r.channel = ch;
            r.name = QStringLiteral("IN%1").arg(ch);
            r.status = daq::ChannelStatus::Disabled;
        }
        s.channels[0].status = s0;
        s.channels[0].name = QStringLiteral("试样A");
        s.channels[0].unit = QStringLiteral("℃");
        s.channels[0].value = v0;
        s.channels[1].status = s1;
        s.channels[1].name = QStringLiteral("试样B");
        s.channels[1].unit = QStringLiteral("℃");
        s.channels[1].value = v1;
        return s;
    };

    // Latch CH0 only.
    QVERIFY(interlock.evaluateSample(makeDaqSample(205.0, 110.0)));
    QVERIFY(interlock.isActive());
    QCOMPARE(interlock.latchedChannels(), QVector<int>({0}));

    // UnknownRange / CommTimeout / DeviceException preserve latch.
    QVERIFY(interlock.evaluateSample(makeDaqSample(0.0, 100.0, daq::ChannelStatus::UnknownRange, daq::ChannelStatus::Valid)));
    QVERIFY(interlock.evaluateSample(makeDaqSample(0.0, 100.0, daq::ChannelStatus::CommTimeout, daq::ChannelStatus::Valid)));
    QVERIFY(interlock.evaluateSample(makeDaqSample(0.0, 100.0, daq::ChannelStatus::DeviceException, daq::ChannelStatus::Valid)));
    QVERIFY(interlock.isActive());

    double maxVal = 0.0;
    int maxCh = -1;
    QString maxName;
    QString maxUnit;
    QVERIFY(interlock.maxLatchedInfo(&maxVal, &maxCh, &maxName, &maxUnit));
    QCOMPARE(maxVal, 205.0);
    QCOMPARE(maxCh, 0);
    QCOMPARE(maxName, QStringLiteral("试样A"));
    QCOMPARE(maxUnit, QStringLiteral("℃"));

    // Raising threshold above last valid clears; lowering re-latches.
    QVERIFY(!interlock.setThreshold(210.0));
    QVERIFY(!interlock.isActive());
    QVERIFY(interlock.setThreshold(200.0));
    QVERIFY(interlock.isActive());

    // Disabling channel clears only that channel.
    QVERIFY(interlock.evaluateSample(makeDaqSample(205.0, 220.0)));
    QCOMPARE(interlock.latchedChannels(), QVector<int>({0, 1}));
    QVERIFY(interlock.setChannelEnabled(0, false));
    QCOMPARE(interlock.latchedChannels(), QVector<int>({1}));

    // ChannelStatus::Disabled clears CH1.
    QVERIFY(!interlock.evaluateSample(makeDaqSample(0.0, 0.0, daq::ChannelStatus::Disabled, daq::ChannelStatus::Disabled)));
    QVERIFY(!interlock.isActive());

    // setEnabled(false) clears latches and cached values so re-enabling does not re-latch on stale data.
    QVERIFY(interlock.evaluateSample(makeDaqSample(230.0, 100.0)));
    QVERIFY(interlock.isActive());
    QVERIFY(!interlock.setEnabled(false));
    QVERIFY(!interlock.isActive());
    QVERIFY(!interlock.setEnabled(true));
    QVERIFY(!interlock.isActive());
}

void TstCore::usgEmergencyOffCancelsInFlightRfOn()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->levelCentiDbm = -1000;
    shared->rfOn = false;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().rfOutputOn);

    struct PauseGuard
    {
        std::shared_ptr<FakeUsgDeviceState> state;
        ~PauseGuard()
        {
            QMutexLocker lock(&state->mutex);
            state->pauseOnLevelQuery = false;
            state->levelQueryResumeCv.wakeAll();
        }
    } guard{shared};

    {
        QMutexLocker lock(&shared->mutex);
        shared->commands.clear();
        shared->pauseOnLevelQuery = true;
    }

    QSignalSpy rejectSpy(&ctrl, &usg::UsgController::operationRejected);
    QSignalSpy confirmedSpy(&ctrl, &usg::UsgController::emergencyOffConfirmed);

    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(ctrl.hasPendingRfOn());

    {
        QMutexLocker lock(&shared->mutex);
        while (!shared->pausedInLevelQuery)
            QVERIFY(shared->levelQueryPausedCv.wait(&shared->mutex, 2000));
    }

    // Trigger interlock block + emergency off while worker is paused in pre-ON level readback.
    ctrl.setRfOnBlocked(true);
    ctrl.emergencyRfOff(QStringLiteral("DAQ > 200 W"));

    {
        QMutexLocker lock(&shared->mutex);
        shared->pauseOnLevelQuery = false;
        shared->levelQueryResumeCv.wakeAll();
    }

    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.hasPendingRfOn());
    QVERIFY(!ctrl.state().rfOutputOn);
    QCOMPARE(rejectSpy.count(), 1);
    QCOMPARE(confirmedSpy.count(), 1);

    {
        QMutexLocker lock(&shared->mutex);
        QVERIFY(!shared->rfOn);
        for (const QByteArray &cmd : qAsConst(shared->commands))
            QVERIFY2(!cmd.contains("STATe ON"), qPrintable(QString::fromLatin1(cmd)));
    }

    // While rfOnBlocked is true, new RF ON attempts are rejected immediately without touching backend.
    QVERIFY(!ctrl.setRfOutput(true));
    QCOMPARE(rejectSpy.count(), 2);

    // Clearing block allows RF ON again.
    ctrl.setRfOnBlocked(false);
    QVERIFY(ctrl.setRfOutput(true));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.state().rfOutputOn);
}

void TstCore::usgVerifyRfOutputStatusAndUnknownOnFailure()
{
    auto shared = std::make_shared<FakeUsgDeviceState>();
    shared->rfOn = false;

    usg::UsgController ctrl;
    QVERIFY(ctrl.setBackend(std::unique_ptr<usg::IScpiBackend>(new FakeScpiBackend(shared))));
    QVERIFY(ctrl.connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN123456::INSTR")));
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().rfOutputOn);
    QVERIFY(!ctrl.state().rfStateUnknown);

    // 1. Simulate front-panel RF ON while software cached OFF -> verifyRfOutputStatus detects ON.
    {
        QMutexLocker lock(&shared->mutex);
        shared->commands.clear();
        shared->rfOn = true;
    }
    QVERIFY(ctrl.verifyRfOutputStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());
    QVERIFY(ctrl.state().hasRfOutput);
    QVERIFY(ctrl.state().rfOutputOn);
    QVERIFY(!ctrl.state().rfStateUnknown);
    {
        QMutexLocker lock(&shared->mutex);
        QCOMPARE(shared->commands.size(), 1);
        QCOMPARE(shared->commands.at(0).trimmed(), QByteArray(":SOURce:OUTPut:STATe?"));
    }

    // 2. Unparseable OUTP? response marks RF state unknown and emits rfOutputVerifyFailed.
    QSignalSpy verifyFailSpy(&ctrl, &usg::UsgController::rfOutputVerifyFailed);
    QSignalSpy opFailSpy(&ctrl, &usg::UsgController::operationFailed);
    {
        QMutexLocker lock(&shared->mutex);
        shared->returnBogusRfState = true;
    }
    QVERIFY(ctrl.verifyRfOutputStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(ctrl.isConnected());
    QVERIFY(!ctrl.state().hasRfOutput);
    QVERIFY(ctrl.state().rfStateUnknown);
    QCOMPARE(verifyFailSpy.count(), 1);
    QCOMPARE(opFailSpy.count(), 0);

    // 3. Transport failure during VerifyRfOutput even when cached rfOutputOn was false marks rfStateUnknown.
    {
        QMutexLocker lock(&shared->mutex);
        shared->returnBogusRfState = false;
        shared->rfOn = false;
    }
    QVERIFY(ctrl.verifyRfOutputStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.state().rfOutputOn);
    QVERIFY(!ctrl.state().rfStateUnknown);

    QSignalSpy lostSpy(&ctrl, &usg::UsgController::connectionLost);
    {
        QMutexLocker lock(&shared->mutex);
        shared->failNextIo = true;
    }
    QVERIFY(ctrl.verifyRfOutputStatus());
    QVERIFY(waitForUsgIdle(ctrl));
    QVERIFY(!ctrl.isConnected());
    QVERIFY(ctrl.state().rfStateUnknown);
    QCOMPARE(lostSpy.count(), 1);
}

void TstCore::daqAndNtcInterlockThresholdChangeAlarmEvent()
{
    // DAQ: 190 W sampled at tOrig, followed by CommTimeout, then threshold lowered to 180 W.
    daq::DaqOverLimitInterlock daqInterlock;
    const qint64 daqTs = 1764576000123LL;
    daq::Sample daqS1;
    daqS1.timestampMs = daqTs;
    daqS1.utcOffsetSec = 8 * 3600;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        auto &r = daqS1.channels[static_cast<size_t>(ch)];
        r.channel = ch;
        r.name = QStringLiteral("IN%1").arg(ch);
        r.status = daq::ChannelStatus::Disabled;
    }
    daqS1.channels[0].status = daq::ChannelStatus::Valid;
    daqS1.channels[0].name = QStringLiteral("功率");
    daqS1.channels[0].unit = QStringLiteral("W");
    daqS1.channels[0].value = 190.0;

    QVERIFY(!daqInterlock.evaluateSample(daqS1));
    daq::Sample daqTimeoutSample = daqS1;
    daqTimeoutSample.timestampMs = daqTs + 5000;
    daqTimeoutSample.channels[0].status = daq::ChannelStatus::CommTimeout;
    QVERIFY(!daqInterlock.evaluateSample(daqTimeoutSample));

    QVERIFY(daqInterlock.setThreshold(180.0));
    daq::AlarmEvent daqEv;
    daq::Sample daqSnap;
    QVERIFY(daqInterlock.buildAlarmEvent(&daqEv, &daqSnap, true));
    QVERIFY(daqEv.triggeredByThresholdChange);
    QCOMPARE(daqEv.timestampMs, daqTs);
    QCOMPARE(daqEv.utcOffsetSec, 8 * 3600);
    QCOMPARE(daqEv.maxChannel, 0);
    QCOMPARE(daqEv.maxValue, 190.0);
    QCOMPARE(daqEv.threshold, 180.0);
    QCOMPARE(daqSnap.timestampMs, daqTs);
    QCOMPARE(daqSnap.channels[0].value, 190.0);

    // NTC: 80.0 C sampled at ntcTs, followed by SensorFault, then threshold lowered to 75.0 C.
    OverTempInterlock ntcInterlock;
    const qint64 ntcTs = 1764576012345LL;
    Sample ntcS1 = makeSample(ntcTs, valid(800), valid(250), fault(), valid(300));
    ntcS1.utcOffsetSec = 8 * 3600;
    QVERIFY(!ntcInterlock.evaluateSample(ntcS1));
    QVERIFY(!ntcInterlock.evaluateSample(makeSample(ntcTs + 3000, fault(), fault(), fault(), fault())));

    QVERIFY(ntcInterlock.setThresholdTenths(750));
    AlarmEvent ntcEv;
    Sample ntcSnap;
    QVERIFY(ntcInterlock.buildAlarmEvent(&ntcEv, &ntcSnap, true));
    QVERIFY(ntcEv.triggeredByThresholdChange);
    QCOMPARE(ntcEv.timestampMs, ntcTs);
    QCOMPARE(ntcEv.maxChannel, 0);
    QCOMPARE(ntcEv.maxTenths, 800);
    QCOMPARE(ntcEv.thresholdTenths, 750);
    QCOMPARE(int(ntcSnap.channels[0].tenths()), 800);
}

QTEST_GUILESS_MAIN(TstCore)
#include "tst_core.moc"
