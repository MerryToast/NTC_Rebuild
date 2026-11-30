// Offline tests for the NTC monitor core. No serial port is opened.
#include "AcquisitionController.h"
#include "AlarmMonitor.h"
#include "CsvExporter.h"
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
#include <QtTest>

#include <cstring>
#include <functional>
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

    // ---- alarm ----------------------------------------------------------
    void alarmDefaultThreshold();
    void alarmEqualDoesNotTrigger();
    void alarmOncePerExcursionAndRearm();
    void alarmIgnoresFaults();
    void alarmAllFaultKeepsLatch();
    void alarmThresholdChangeRearms();
    void alarmDisabled();
    void alarmNegativeThreshold();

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
    QString idn = QStringLiteral("UNI-TREND,USG3045M,SN123456,V1.02");
    qint64 freqMilliHz = 100000000LL * 1000LL;
    qint32 levelCentiDbm = -1000;
    bool rfOn = false;
    bool failNextIo = false;
    bool returnBogusLevel = false;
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
            delay = m_shared->delayMs;
            m_shared->commands.append(command);

            const QByteArray cmd = command.trimmed();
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
            *response = m_shared->returnBogusLevel ? QByteArray("87.00")
                                                   : usg::formatCentiDbm(m_shared->levelCentiDbm).toLatin1();
        } else if (cmd == ":SOURce:OUTPut:STATe?") {
            *response = m_shared->rfOn ? "1" : "0";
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

QTEST_GUILESS_MAIN(TstCore)
#include "tst_core.moc"
