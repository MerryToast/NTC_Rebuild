#include "MainWindow.h"

#include "CsvExporter.h"
#include "DaqCsvExporter.h"
#include "DaqProtocol.h"
#include "ScpiBackend.h"
#include "TemperatureProtocol.h"
#include "UsgProtocol.h"

#include <QApplication>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QMutex>
#include <QMutexLocker>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>
#include <QWaitCondition>

#include <memory>

namespace {

struct SmokeScpiState
{
    QMutex mutex;
    QWaitCondition levelQueryPausedCv;
    QWaitCondition levelQueryResumeCv;
    bool forceRfOnOnOpen = false;
    bool stickRfOn = false;
    bool pauseOnLevelQuery = false;
    bool pausedInLevelQuery = false;
    qint64 freqMilliHz = 100000000LL * 1000LL;
    qint32 levelCentiDbm = -2000;
    bool rfOn = false;
    QVector<QByteArray> commands;
};

class SmokeScpiBackend : public ntc::usg::IScpiBackend
{
public:
    explicit SmokeScpiBackend(std::shared_ptr<SmokeScpiState> shared)
        : m_shared(std::move(shared))
    {
    }

    bool listResources(QStringList *resources, QString *) override
    {
        if (resources)
            *resources = QStringList{QStringLiteral("USB0::0x5345::0x3045::SN001::INSTR")};
        return true;
    }

    bool open(const QString &resource, int, QString *) override
    {
        m_open = !resource.isEmpty();
        if (m_open && m_shared) {
            QMutexLocker lock(&m_shared->mutex);
            if (m_shared->forceRfOnOnOpen)
                m_shared->rfOn = true;
        }
        return m_open;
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
        const QByteArray cmd = command.trimmed();
        QMutexLocker lock(&m_shared->mutex);
        m_shared->commands.append(cmd);
        if (cmd.startsWith(":SOURce:FREQuency:CW ") && !cmd.endsWith('?')) {
            qint64 mhz = 0;
            if (ntc::usg::parseFrequencyResponse(cmd.mid(21), &mhz))
                m_shared->freqMilliHz = mhz;
        } else if (cmd.startsWith(":SOURce:POWer:LEVel:IMMediate:AMPLitude ") && !cmd.endsWith('?')) {
            qint32 cdbm = 0;
            if (ntc::usg::parseLevelDbmResponse(cmd.mid(40), &cdbm))
                m_shared->levelCentiDbm = cdbm;
        } else if (cmd == ":SOURce:OUTPut:STATe ON") {
            m_shared->rfOn = true;
        } else if (cmd == ":SOURce:OUTPut:STATe OFF") {
            if (!m_shared->stickRfOn)
                m_shared->rfOn = false;
        }
        return true;
    }

    bool query(const QByteArray &command, QByteArray *response, QString *error) override
    {
        if (!m_open) {
            if (error)
                *error = QStringLiteral("not open");
            return false;
        }
        const QByteArray cmd = command.trimmed();
        QMutexLocker lock(&m_shared->mutex);
        m_shared->commands.append(cmd);
        if (cmd == "*IDN?") {
            *response = "UNI-TREND,USG3045M,SN001,V1.00";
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
            *response = ntc::usg::formatCentiDbm(m_shared->levelCentiDbm).toLatin1();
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
    std::shared_ptr<SmokeScpiState> m_shared;
    bool m_open = false;
};

bool spinUntilUsgIdle(QApplication &app, ntc::usg::UsgController *usg, int timeoutMs = 3000)
{
    QElapsedTimer timer;
    timer.start();
    app.processEvents();
    while (usg->isBusy() && timer.elapsed() < timeoutMs) {
        QThread::msleep(5);
        app.processEvents();
    }
    return !usg->isBusy();
}

int runSmokeTest(QApplication &app)
{
    MainWindow w;
    w.show();
    app.processEvents();

    QTextStream err(stderr);
    ntc::usg::UsgController *usg = w.usgController();
    auto smokeUsg = std::make_shared<SmokeScpiState>();
    if (!usg
        || !usg->setBackend(std::unique_ptr<ntc::usg::IScpiBackend>(new SmokeScpiBackend(smokeUsg)))) {
        err << "Smoke test failed: unable to inject SmokeScpiBackend\n";
        return 7;
    }
    if (!usg->connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN001::INSTR"))
        || !spinUntilUsgIdle(app, usg) || !usg->isConnected()) {
        err << "Smoke test failed: USG connect failed\n";
        return 8;
    }
    if (!usg->setFrequencyMilliHz(915000000LL * 1000LL) || !spinUntilUsgIdle(app, usg)
        || usg->state().frequencyMilliHz != 915000000LL * 1000LL) {
        err << "Smoke test failed: USG frequency set failed\n";
        return 9;
    }
    if (!usg->setLevelCentiDbm(-1000) || !spinUntilUsgIdle(app, usg)
        || usg->state().levelCentiDbm != -1000) {
        err << "Smoke test failed: USG level set failed\n";
        return 10;
    }
    if (!usg->setRfOutput(true) || !spinUntilUsgIdle(app, usg) || !usg->state().rfOutputOn) {
        err << "Smoke test failed: USG RF Out ON failed\n";
        return 11;
    }

    const qint64 baseMs =
        QDateTime(QDate(2026, 11, 30), QTime(8, 30, 0, 0), Qt::OffsetFromUTC, 8 * 3600)
            .toMSecsSinceEpoch();

    auto makeSample = [](qint64 ms, quint16 r0, quint16 r1, quint16 r2, quint16 r3) {
        ntc::Sample s;
        s.timestampMs = ms;
        s.utcOffsetSec = 8 * 3600;
        s.channels = {{
            ntc::protocol::decodeRegister(r0),
            ntc::protocol::decodeRegister(r1),
            ntc::protocol::decodeRegister(r2),
            ntc::protocol::decodeRegister(r3)
        }};
        return s;
    };

    // Sample 1: normal + negative + fault + normal
    w.injectSampleForTest(makeSample(baseMs, 0x00FA, 0xFF9C, ntc::protocol::kSensorFaultRaw, 0x012C));
    // Sample 2: over-temperature (> 90.0 degC default threshold) -> non-modal alarm box + auto RF Out OFF
    w.injectSampleForTest(makeSample(baseMs + 1000, 0x0385, 0x0100, 0x0100, 0x0100));
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: expected USG RF Out OFF after over-temperature interlock\n";
        return 12;
    }
    app.processEvents();

    if (w.history().size() != 2) {
        err << "Smoke test failed: expected 2 history samples, got " << w.history().size() << "\n";
        return 1;
    }
    for (int ch = 0; ch < ntc::kChannelCount; ++ch) {
        QCustomPlot *p = w.plot(ch);
        if (!p || p->graph(0)->dataCount() != 2) {
            err << "Smoke test failed: plot " << ch << " unexpected point count\n";
            return 2;
        }
    }
    if (QApplication::activeModalWidget() != nullptr) {
        err << "Smoke test failed: modal widget is blocking\n";
        return 3;
    }
    const auto dialogs = w.findChildren<QDialog *>();
    int visibleAlarmBoxes = 0;
    QDialog *alarmDialog = nullptr;
    for (QDialog *dlg : dialogs) {
        if (dlg->isVisible() && dlg->windowTitle() == QStringLiteral("温度超限警告")) {
            ++visibleAlarmBoxes;
            alarmDialog = dlg;
        }
    }
    if (visibleAlarmBoxes != 1 || !alarmDialog) {
        err << "Smoke test failed: expected 1 visible non-modal alarm dialog, got " << visibleAlarmBoxes << "\n";
        return 3;
    }

    // Lower threshold from 90.0 to 85.0 while 90.1 degC is active: RF Out interlock must remain active.
    QDoubleSpinBox *thresholdSpin = nullptr;
    for (QDoubleSpinBox *spin : w.findChildren<QDoubleSpinBox *>()) {
        if (spin->suffix() == QStringLiteral(" ℃")) {
            thresholdSpin = spin;
            break;
        }
    }
    if (!thresholdSpin) {
        err << "Smoke test failed: threshold spinbox not found\n";
        return 13;
    }
    thresholdSpin->setValue(85.0);
    app.processEvents();

    QPushButton *rfButton = nullptr;
    for (QPushButton *btn : w.findChildren<QPushButton *>()) {
        if (btn->text().startsWith(QStringLiteral("RF Out:"))) {
            rfButton = btn;
            break;
        }
    }
    if (!rfButton) {
        err << "Smoke test failed: RF Out button not found\n";
        return 14;
    }
    rfButton->click();
    app.processEvents();
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: RF Out interlock did not stay active after threshold change\n";
        return 15;
    }
    if (QApplication::activeModalWidget() != nullptr) {
        err << "Smoke test failed: modal widget blocking after interlock warning\n";
        return 16;
    }

    // Close the non-modal alarm box and inject a new excursion (> 85.0 degC) -> must re-open alarm box.
    alarmDialog->accept();
    app.processEvents();
    w.injectSampleForTest(makeSample(baseMs + 2000, 0x035C, 0x0100, 0x0100, 0x0100));
    app.processEvents();
    int reOpenedAlarmBoxes = 0;
    for (QDialog *dlg : w.findChildren<QDialog *>()) {
        if (dlg->isVisible() && dlg->windowTitle() == QStringLiteral("温度超限警告"))
            ++reOpenedAlarmBoxes;
    }
    if (reOpenedAlarmBoxes != 1) {
        err << "Smoke test failed: expected non-modal alarm dialog to re-open, got " << reOpenedAlarmBoxes << "\n";
        return 17;
    }
    if (w.history().size() != 3) {
        err << "Smoke test failed: expected 3 history samples after re-alarm, got " << w.history().size() << "\n";
        return 18;
    }

    QTemporaryDir dir;
    if (!dir.isValid()) {
        err << "Smoke test failed: temporary dir invalid\n";
        return 4;
    }
    const QString csvPath = dir.filePath(QStringLiteral("smoke.csv"));
    QString writeErr;
    if (!ntc::csv::write(csvPath, w.history().snapshot(), &writeErr)) {
        err << "Smoke test failed: CSV write error: " << writeErr << "\n";
        return 5;
    }
    QFile f(csvPath);
    if (!f.open(QIODevice::ReadOnly) || !f.readAll().contains("25.0,-10.0,,30.0")) {
        err << "Smoke test failed: CSV content mismatch\n";
        return 6;
    }

    // DAQ-41C02 smoke test: mixed ranges + linear scaling, independent from NTC alarm / USG interlock
    ntc::daq::ChannelConfig daqCfg0 = ntc::daq::defaultChannelConfig(0);
    daqCfg0.enabled = true;
    daqCfg0.showPlot = true;
    daqCfg0.name = QStringLiteral("RF功率");
    daqCfg0.manualRangeCode = static_cast<quint16>(ntc::daq::RangeCode::Volt_PM10V);
    daqCfg0.scaleK = 2.0;
    daqCfg0.offsetB = 1.0;
    daqCfg0.customUnit = QStringLiteral("kW");
    w.setDaqChannelConfigForTest(0, daqCfg0);

    ntc::daq::ChannelConfig daqCfg1 = ntc::daq::defaultChannelConfig(1);
    daqCfg1.enabled = true;
    daqCfg1.showPlot = true;
    daqCfg1.manualRangeCode = static_cast<quint16>(ntc::daq::RangeCode::Curr_4_20mA);
    w.setDaqChannelConfigForTest(1, daqCfg1);

    ntc::daq::ChannelConfig daqCfg2 = ntc::daq::defaultChannelConfig(2);
    daqCfg2.enabled = false;
    daqCfg2.showPlot = false;
    w.setDaqChannelConfigForTest(2, daqCfg2);

    ntc::daq::Sample daqSample;
    daqSample.timestampMs = baseMs;
    daqSample.utcOffsetSec = 8 * 3600;
    daqSample.channels[0] = ntc::daq::protocol::decodeChannel(0, 0, daqCfg0.manualRangeCode, daqCfg0); // -10V -> -19 kW
    daqSample.channels[1] = ntc::daq::protocol::decodeChannel(1, 65535, daqCfg1.manualRangeCode, daqCfg1); // 20 mA
    daqSample.channels[2] = ntc::daq::protocol::decodeChannel(2, 1000, daqCfg2.manualRangeCode, daqCfg2); // disabled
    for (int ch = 3; ch < ntc::daq::kChannelCount; ++ch) {
        const auto cfg = ntc::daq::defaultChannelConfig(ch);
        daqSample.channels[static_cast<size_t>(ch)] =
            ntc::daq::protocol::decodeChannel(ch, 32768, cfg.manualRangeCode, cfg);
    }
    w.injectDaqSampleForTest(daqSample);
    app.processEvents();

    if (w.daqHistory().size() != 1) {
        err << "Smoke test failed: expected 1 DAQ history sample, got " << w.daqHistory().size() << "\n";
        return 19;
    }
    if (!w.daqPlot(0) || w.daqPlot(0)->graph(0)->dataCount() != 1
        || !w.daqPlot(1) || w.daqPlot(1)->graph(0)->dataCount() != 1) {
        err << "Smoke test failed: DAQ plot point count mismatch\n";
        return 20;
    }
    if (w.history().size() != 3 || usg->state().rfOutputOn) {
        err << "Smoke test failed: DAQ sample interfered with NTC history or USG state\n";
        return 21;
    }

    const QString daqCsvPath = dir.filePath(QStringLiteral("daq_smoke.csv"));
    if (!ntc::daq::csv::write(daqCsvPath, w.daqHistory().snapshot(), &writeErr, false)) {
        err << "Smoke test failed: DAQ CSV write error: " << writeErr << "\n";
        return 22;
    }
    QFile daqFile(daqCsvPath);
    const QByteArray daqCsvBytes = daqFile.open(QIODevice::ReadOnly) ? daqFile.readAll() : QByteArray();
    if (!daqCsvBytes.contains("timestamp,channel,name,range,raw,elec_value,elec_unit,value,unit,status")
        || !daqCsvBytes.contains(QStringLiteral(",IN0,RF功率,±10 V,0,-10,V,-19,kW,valid").toUtf8())
        || daqCsvBytes.contains(",IN2,")) {
        err << "Smoke test failed: DAQ CSV content mismatch\n";
        return 23;
    }

    // Over-temp interlock must persist across stopAcquisition + resetData, and auto-off an RF-ON USG on connect.
    w.stopAcquisitionForTest();
    w.resetDataForTest();
    app.processEvents();
    if (!w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: over-temp interlock cleared by stop/reset\n";
        return 24;
    }
    rfButton->click();
    app.processEvents();
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: RF Out allowed after stop/reset while still over-temp\n";
        return 25;
    }

    usg->disconnectDevice(false);
    if (!spinUntilUsgIdle(app, usg) || usg->isConnected()) {
        err << "Smoke test failed: USG disconnect failed\n";
        return 26;
    }
    {
        QMutexLocker lock(&smokeUsg->mutex);
        smokeUsg->forceRfOnOnOpen = true;
    }
    if (!usg->connectDevice(QStringLiteral("USB0::0x5345::0x3045::SN001::INSTR"))
        || !spinUntilUsgIdle(app, usg) || !usg->isConnected()) {
        err << "Smoke test failed: USG reconnect failed\n";
        return 27;
    }
    app.processEvents();
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: connecting RF-ON USG during over-temp did not auto-off RF\n";
        return 28;
    }

    // All-fault NTC sample must keep interlock active; cooled sample clears it.
    w.injectSampleForTest(makeSample(baseMs + 3000, ntc::protocol::kSensorFaultRaw, ntc::protocol::kSensorFaultRaw,
                                     ntc::protocol::kSensorFaultRaw, ntc::protocol::kSensorFaultRaw));
    app.processEvents();
    if (!w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: all-fault sample cleared over-temp interlock\n";
        return 29;
    }
    w.injectSampleForTest(makeSample(baseMs + 4000, 0x00FA, 0x00FA, 0x00FA, 0x00FA));
    app.processEvents();
    if (w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: valid cooled sample did not clear over-temp interlock\n";
        return 30;
    }

    // Per-channel latch: CH1=95C + others 25C latches CH1; CH1 faulting stays latched until CH1 cools.
    w.injectSampleForTest(makeSample(baseMs + 5000, 0x03B6, 0x00FA, 0x00FA, 0x00FA));
    app.processEvents();
    if (!w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: CH1=95C did not activate interlock\n";
        return 31;
    }
    w.injectSampleForTest(makeSample(baseMs + 6000, ntc::protocol::kSensorFaultRaw, 0x00FA, 0x00FA, 0x00FA));
    app.processEvents();
    if (!w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: CH1 fault cleared its over-temp interlock\n";
        return 32;
    }
    w.injectSampleForTest(makeSample(baseMs + 7000, 0x00FA, 0x00FA, 0x00FA, 0x00FA));
    app.processEvents();
    if (w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: CH1 cooled sample did not clear interlock\n";
        return 33;
    }

    // DAQ over-limit alarm + NTC OR DAQ interlock for USG RF Out
    if (!usg->setRfOutput(true) || !spinUntilUsgIdle(app, usg) || !usg->state().rfOutputOn) {
        err << "Smoke test failed: USG RF ON failed before DAQ interlock test\n";
        return 37;
    }
    daqCfg0.enabled = true;
    daqCfg0.showPlot = true;
    daqCfg0.name = QStringLiteral("试样温度");
    daqCfg0.manualRangeCode = static_cast<quint16>(ntc::daq::RangeCode::Volt_0_10V);
    daqCfg0.scaleK = 20.5;
    daqCfg0.offsetB = 0.0;
    daqCfg0.customUnit = QStringLiteral("℃");
    w.setDaqChannelConfigForTest(0, daqCfg0);

    auto makeDaqTempSample = [&](qint64 ms, quint16 raw0, quint16 range0) {
        ntc::daq::Sample s;
        s.timestampMs = ms;
        s.utcOffsetSec = 8 * 3600;
        s.channels[0] = ntc::daq::protocol::decodeChannel(0, raw0, range0, daqCfg0);
        for (int ch = 1; ch < ntc::daq::kChannelCount; ++ch) {
            ntc::daq::ChannelConfig disabledCfg = ntc::daq::defaultChannelConfig(ch);
            disabledCfg.enabled = false;
            s.channels[static_cast<size_t>(ch)] =
                ntc::daq::protocol::decodeChannel(ch, 0, disabledCfg.manualRangeCode, disabledCfg);
        }
        return s;
    };

    // Inject DAQ 205.0 degC (> 200.0 default) -> triggers DAQ non-modal dialog + auto RF Out OFF
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 8000, 65535, daqCfg0.manualRangeCode));
    app.processEvents();
    if (!w.isDaqInterlockActiveForTest() || !w.isOverTempInterlockActiveForTest()
        || w.isNtcInterlockActiveForTest()) {
        err << "Smoke test failed: expected DAQ-only interlock active after 205.0 degC sample\n";
        return 38;
    }
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: expected USG RF Out OFF after DAQ over-limit interlock\n";
        return 39;
    }
    if (QApplication::activeModalWidget() != nullptr) {
        err << "Smoke test failed: modal widget blocking after DAQ alarm\n";
        return 40;
    }
    QDialog *daqAlarmDialog = nullptr;
    int visibleDaqDialogs = 0;
    for (QDialog *dlg : w.findChildren<QDialog *>()) {
        if (dlg->isVisible() && dlg->windowTitle() == QStringLiteral("DAQ 超限警告")) {
            ++visibleDaqDialogs;
            daqAlarmDialog = dlg;
        }
    }
    if (visibleDaqDialogs != 1 || !daqAlarmDialog) {
        err << "Smoke test failed: expected 1 visible non-modal DAQ alarm dialog, got " << visibleDaqDialogs << "\n";
        return 41;
    }
    rfButton->click();
    app.processEvents();
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
        err << "Smoke test failed: RF Out allowed while DAQ interlock active\n";
        return 42;
    }

    // Stop + reset DAQ data + UnknownRange must preserve DAQ interlock
    w.stopDaqAcquisitionForTest();
    w.resetDaqDataForTest();
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 9000, 0, static_cast<quint16>(ntc::daq::RangeCode::Unknown)));
    app.processEvents();
    if (!w.isDaqInterlockActiveForTest() || !w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: DAQ stop/reset/UnknownRange cleared DAQ interlock\n";
        return 43;
    }

    // OR interlock with NTC: both active -> DAQ cools -> combined stays active via NTC -> NTC cools -> cleared
    w.injectSampleForTest(makeSample(baseMs + 9500, 0x03B6, 0x00FA, 0x00FA, 0x00FA)); // NTC CH1 = 95C
    app.processEvents();
    if (!w.isNtcInterlockActiveForTest() || !w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: expected both NTC and DAQ interlocks active\n";
        return 44;
    }
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 10000, 32768, daqCfg0.manualRangeCode)); // ~102.5 <= 200
    app.processEvents();
    if (w.isDaqInterlockActiveForTest() || !w.isNtcInterlockActiveForTest() || !w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: OR interlock did not stay active via NTC after DAQ cooled\n";
        return 45;
    }
    w.injectSampleForTest(makeSample(baseMs + 10500, 0x00FA, 0x00FA, 0x00FA, 0x00FA));
    app.processEvents();
    if (w.isOverTempInterlockActiveForTest()) {
        err << "Smoke test failed: combined OR interlock did not clear after both cooled\n";
        return 46;
    }

    // Threshold raise / disable switch / disable channel clear paths
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 11000, 65535, daqCfg0.manualRangeCode)); // 205.0
    app.processEvents();
    if (!w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: DAQ re-latch failed\n";
        return 47;
    }
    w.setDaqAlarmConfigForTest(true, 210.0);
    app.processEvents();
    if (w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: raising DAQ threshold to 210 did not clear interlock\n";
        return 48;
    }
    w.setDaqAlarmConfigForTest(true, 200.0);
    app.processEvents();
    if (!w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: lowering DAQ threshold to 200 did not re-latch from cached value\n";
        return 49;
    }
    w.setDaqAlarmConfigForTest(false, 200.0);
    app.processEvents();
    if (w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: disabling DAQ alarm did not clear interlock\n";
        return 50;
    }
    w.setDaqAlarmConfigForTest(true, 200.0);
    app.processEvents();
    if (w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: re-enabling DAQ alarm falsely re-latched from stale cached value\n";
        return 51;
    }

    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 12000, 65535, daqCfg0.manualRangeCode)); // 205.0
    app.processEvents();
    if (!w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: DAQ latch before channel-disable test failed\n";
        return 52;
    }
    daqCfg0.enabled = false;
    w.setDaqChannelConfigForTest(0, daqCfg0);
    app.processEvents();
    if (w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: disabling latched DAQ channel did not clear interlock\n";
        return 53;
    }
    if (daqAlarmDialog)
        daqAlarmDialog->accept();
    app.processEvents();

    // ---- Interlock review regression smoke checks (Issues 1-4) ----
    daqCfg0.enabled = true;
    daqCfg0.showPlot = true;
    daqCfg0.name = QStringLiteral("RF功率");
    daqCfg0.manualRangeCode = static_cast<quint16>(ntc::daq::RangeCode::Volt_0_10V);
    daqCfg0.scaleK = 20.5;
    daqCfg0.offsetB = 0.0;
    daqCfg0.customUnit = QStringLiteral("W");
    w.setDaqChannelConfigForTest(0, daqCfg0);
    w.setDaqAlarmConfigForTest(true, 200.0);

    auto acceptDialogsByTitle = [&w, &app](const QString &title) {
        for (QDialog *dlg : w.findChildren<QDialog *>()) {
            if (dlg->isVisible() && dlg->windowTitle() == title)
                dlg->accept();
        }
        app.processEvents();
    };
    auto countVisibleDialogsByTitle = [&w](const QString &title, QDialog **firstOut = nullptr) {
        int count = 0;
        if (firstOut)
            *firstOut = nullptr;
        for (QDialog *dlg : w.findChildren<QDialog *>()) {
            if (dlg->isVisible() && dlg->windowTitle() == title) {
                if (firstOut && !*firstOut)
                    *firstOut = dlg;
                ++count;
            }
        }
        return count;
    };

    // Issue 1: DAQ over-limit during in-flight RF ON pre-check must cancel ON before STATe ON is sent.
    {
        struct SmokePauseGuard
        {
            std::shared_ptr<SmokeScpiState> state;
            ~SmokePauseGuard()
            {
                QMutexLocker lock(&state->mutex);
                state->pauseOnLevelQuery = false;
                state->levelQueryResumeCv.wakeAll();
            }
        } pauseGuard{smokeUsg};

        {
            QMutexLocker lock(&smokeUsg->mutex);
            smokeUsg->commands.clear();
            smokeUsg->pauseOnLevelQuery = true;
        }
        rfButton->click();
        app.processEvents();

        QElapsedTimer waitPause;
        waitPause.start();
        bool paused = false;
        while (waitPause.elapsed() < 2000) {
            {
                QMutexLocker lock(&smokeUsg->mutex);
                paused = smokeUsg->pausedInLevelQuery;
            }
            if (paused)
                break;
            QThread::msleep(5);
        }
        if (!paused) {
            err << "Smoke test failed: worker did not pause on pre-ON level query\n";
            return 54;
        }

        w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 13000, 65535, daqCfg0.manualRangeCode)); // 205 W
        {
            QMutexLocker lock(&smokeUsg->mutex);
            smokeUsg->pauseOnLevelQuery = false;
            smokeUsg->levelQueryResumeCv.wakeAll();
        }
        if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
            err << "Smoke test failed: RF ON completed despite DAQ interlock\n";
            return 55;
        }
        app.processEvents();
        {
            QMutexLocker lock(&smokeUsg->mutex);
            if (smokeUsg->rfOn) {
                err << "Smoke test failed: simulated instrument RF turned ON during DAQ interlock\n";
                return 56;
            }
            for (const QByteArray &cmd : qAsConst(smokeUsg->commands)) {
                if (cmd.contains("STATe ON")) {
                    err << "Smoke test failed: STATe ON was sent after DAQ interlock triggered\n";
                    return 57;
                }
            }
        }
        acceptDialogsByTitle(QStringLiteral("射频控制受限"));
        acceptDialogsByTitle(QStringLiteral("DAQ 超限警告"));
    }

    // Issue 2: Front-panel RF ON during sustained DAQ interlock must be detected and turned back OFF.
    w.setInterlockVerifyIntervalMsForTest(40);
    {
        QMutexLocker lock(&smokeUsg->mutex);
        smokeUsg->rfOn = true;
    }
    {
        QElapsedTimer watchTimer;
        watchTimer.start();
        bool cleared = false;
        while (watchTimer.elapsed() < 2000) {
            app.processEvents();
            QThread::msleep(15);
            QMutexLocker lock(&smokeUsg->mutex);
            if (!smokeUsg->rfOn) {
                cleared = true;
                break;
            }
        }
        if (!cleared || !spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn) {
            err << "Smoke test failed: periodic interlock verify did not turn off front-panel RF ON\n";
            return 58;
        }
    }

    // Issue 3: Sticky RF ON during sustained over-limit must rate-limit OFF retries & reuse 1 fault dialog.
    w.setInterlockOffRetryIntervalMsForTest(350);
    {
        QMutexLocker lock(&smokeUsg->mutex);
        smokeUsg->stickRfOn = true;
        smokeUsg->rfOn = true;
        smokeUsg->commands.clear();
    }
    {
        QElapsedTimer firstFailTimer;
        firstFailTimer.start();
        while (firstFailTimer.elapsed() < 2000 && countVisibleDialogsByTitle(QStringLiteral("紧急关断 RF 失败")) == 0) {
            app.processEvents();
            QThread::msleep(10);
        }
        if (!spinUntilUsgIdle(app, usg)) {
            err << "Smoke test failed: USG did not settle after first sticky OFF failure\n";
            return 59;
        }
        // Burst 6 over-limit DAQ frames within retry cooldown (< 350 ms).
        for (int i = 1; i <= 6; ++i) {
            w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 13000 + i * 10, 65535, daqCfg0.manualRangeCode));
            app.processEvents();
        }
        if (!spinUntilUsgIdle(app, usg)) {
            err << "Smoke test failed: USG busy after burst\n";
            return 60;
        }
        const int faultDlgCount = countVisibleDialogsByTitle(QStringLiteral("紧急关断 RF 失败"));
        const int genericErrCount = countVisibleDialogsByTitle(QStringLiteral("USG3045M 错误"));
        int offCmdCount = 0;
        {
            QMutexLocker lock(&smokeUsg->mutex);
            for (const QByteArray &cmd : qAsConst(smokeUsg->commands)) {
                if (cmd == ":SOURce:OUTPut:STATe OFF")
                    ++offCmdCount;
            }
        }
        if (faultDlgCount != 1 || genericErrCount != 0) {
            err << "Smoke test failed: expected 1 reused fault dialog and 0 generic error dialogs, got "
                << faultDlgCount << " / " << genericErrCount << "\n";
            return 61;
        }
        if (offCmdCount >= 6) {
            err << "Smoke test failed: expected rate-limited OFF retries (< 6), got " << offCmdCount << "\n";
            return 62;
        }

        // Wait past retry interval -> retry increments without stacking another dialog.
        QElapsedTimer retryTimer;
        retryTimer.start();
        int offAfterRetry = offCmdCount;
        while (retryTimer.elapsed() < 2000) {
            app.processEvents();
            QThread::msleep(20);
            QMutexLocker lock(&smokeUsg->mutex);
            offAfterRetry = 0;
            for (const QByteArray &cmd : qAsConst(smokeUsg->commands)) {
                if (cmd == ":SOURce:OUTPut:STATe OFF")
                    ++offAfterRetry;
            }
            if (offAfterRetry > offCmdCount)
                break;
        }
        if (!spinUntilUsgIdle(app, usg) || offAfterRetry <= offCmdCount
            || countVisibleDialogsByTitle(QStringLiteral("紧急关断 RF 失败")) != 1) {
            err << "Smoke test failed: expected retry to run while keeping 1 fault dialog\n";
            return 63;
        }

        // Recover instrument and verify fault dialog auto-closes once OFF succeeds.
        {
            QMutexLocker lock(&smokeUsg->mutex);
            smokeUsg->stickRfOn = false;
        }
        QElapsedTimer recoverTimer;
        recoverTimer.start();
        bool recovered = false;
        while (recoverTimer.elapsed() < 2000) {
            app.processEvents();
            QThread::msleep(20);
            if (!usg->isBusy() && !usg->state().rfOutputOn
                && countVisibleDialogsByTitle(QStringLiteral("紧急关断 RF 失败")) == 0) {
                recovered = true;
                break;
            }
        }
        if (!recovered) {
            err << "Smoke test failed: fault dialog did not auto-close after RF OFF recovery\n";
            return 64;
        }
    }

    // Issue 4: Lowering DAQ threshold across 190 W (from 200 W to 180 W) must both turn OFF RF and open DAQ alarm dialog.
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 14000, 32768, daqCfg0.manualRangeCode)); // ~102.5 W -> clears interlock
    app.processEvents();
    if (w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: DAQ interlock did not clear before threshold-drop test\n";
        return 65;
    }
    if (!usg->setRfOutput(true) || !spinUntilUsgIdle(app, usg) || !usg->state().rfOutputOn) {
        err << "Smoke test failed: USG RF ON failed before Issue 4 test\n";
        return 66;
    }
    const qint64 origSampleTs = baseMs + 15000;
    // Scale 190.0 W exactly with 65535 -> 205 W? Wait: raw = round(190/205 * 65535) = 60740 -> ~190.00 W
    w.injectDaqSampleForTest(makeDaqTempSample(origSampleTs, 60740, daqCfg0.manualRangeCode));
    app.processEvents();
    if (w.isDaqInterlockActiveForTest() || countVisibleDialogsByTitle(QStringLiteral("DAQ 超限警告")) != 0) {
        err << "Smoke test failed: 190 W unexpectedly tripped 200 W threshold\n";
        return 67;
    }
    w.setDaqAlarmConfigForTest(true, 180.0);
    app.processEvents();
    if (!spinUntilUsgIdle(app, usg) || usg->state().rfOutputOn || !w.isDaqInterlockActiveForTest()) {
        err << "Smoke test failed: lowering DAQ threshold to 180 W did not trip interlock & turn RF OFF\n";
        return 68;
    }
    QDialog *thresholdDaqDlg = nullptr;
    if (countVisibleDialogsByTitle(QStringLiteral("DAQ 超限警告"), &thresholdDaqDlg) != 1 || !thresholdDaqDlg) {
        err << "Smoke test failed: lowering DAQ threshold to 180 W did not open DAQ alarm dialog\n";
        return 69;
    }
    QString thresholdDlgText;
    for (QLabel *lbl : thresholdDaqDlg->findChildren<QLabel *>()) {
        if (!lbl->text().isEmpty())
            thresholdDlgText += lbl->text();
    }
    const QString expectedOrigTime =
        QDateTime::fromMSecsSinceEpoch(origSampleTs).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    if (!thresholdDlgText.contains(QStringLiteral("阈值变更触发"))
        || !thresholdDlgText.contains(expectedOrigTime)) {
        err << "Smoke test failed: DAQ threshold-change alarm missing trigger note or original timestamp: "
            << thresholdDlgText << "\n";
        return 70;
    }
    thresholdDaqDlg->accept();
    w.injectDaqSampleForTest(makeDaqTempSample(baseMs + 16000, 32768, daqCfg0.manualRangeCode)); // clear interlock again
    app.processEvents();

    // Keep-RF-ON disconnect must display "RF Out: 上次 ON", never "RF Out: OFF".
    if (!usg->setRfOutput(true) || !spinUntilUsgIdle(app, usg) || !usg->state().rfOutputOn) {
        err << "Smoke test failed: USG RF ON failed after interlock cleared\n";
        return 34;
    }
    usg->disconnectDevice(false);
    if (!spinUntilUsgIdle(app, usg) || usg->isConnected()) {
        err << "Smoke test failed: USG keep-ON disconnect failed\n";
        return 35;
    }
    app.processEvents();
    if (rfButton->text() != QStringLiteral("RF Out: 上次 ON")) {
        err << "Smoke test failed: expected 'RF Out: 上次 ON', got '" << rfButton->text() << "'\n";
        return 36;
    }

    QTextStream(stdout)
        << "GUI smoke test OK: 4 NTC plots + DAQ 8-ch adaptive plots, non-modal alarm, USG interlock & CSVs verified.\n";
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("ZYNLAB"));
    QApplication::setApplicationName(QStringLiteral("NtcMonitor"));
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));

    qRegisterMetaType<ntc::Sample>("ntc::Sample");
    qRegisterMetaType<ntc::daq::Sample>("ntc::daq::Sample");
    qRegisterMetaType<ntc::daq::ModuleInfo>("ntc::daq::ModuleInfo");

    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        QStandardPaths::setTestModeEnabled(true);
        return runSmokeTest(app);
    }

    MainWindow window;
    window.show();
    return app.exec();
}
