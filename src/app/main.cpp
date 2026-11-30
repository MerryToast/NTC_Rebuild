#include "MainWindow.h"

#include "CsvExporter.h"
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
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>

#include <memory>

namespace {

class SmokeScpiBackend : public ntc::usg::IScpiBackend
{
public:
    bool listResources(QStringList *resources, QString *) override
    {
        if (resources)
            *resources = QStringList{QStringLiteral("USB0::0x5345::0x3045::SN001::INSTR")};
        return true;
    }

    bool open(const QString &resource, int, QString *) override
    {
        m_open = !resource.isEmpty();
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
        if (cmd.startsWith(":SOURce:FREQuency:CW ") && !cmd.endsWith('?')) {
            qint64 mhz = 0;
            if (ntc::usg::parseFrequencyResponse(cmd.mid(21), &mhz))
                m_freqMilliHz = mhz;
        } else if (cmd.startsWith(":SOURce:POWer:LEVel:IMMediate:AMPLitude ") && !cmd.endsWith('?')) {
            qint32 cdbm = 0;
            if (ntc::usg::parseLevelDbmResponse(cmd.mid(40), &cdbm))
                m_levelCentiDbm = cdbm;
        } else if (cmd == ":SOURce:OUTPut:STATe ON") {
            m_rfOn = true;
        } else if (cmd == ":SOURce:OUTPut:STATe OFF") {
            m_rfOn = false;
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
        if (cmd == "*IDN?") {
            *response = "UNI-TREND,USG3045M,SN001,V1.00";
        } else if (cmd == ":SOURce:FREQuency:CW?") {
            *response = QByteArray::number(static_cast<double>(m_freqMilliHz) / 1000.0, 'f', 3);
        } else if (cmd == ":SOURce:POWer:LEVel:IMMediate:AMPLitude?") {
            *response = ntc::usg::formatCentiDbm(m_levelCentiDbm).toLatin1();
        } else if (cmd == ":SOURce:OUTPut:STATe?") {
            *response = m_rfOn ? "1" : "0";
        } else if (cmd == ":SYSTem:ERRor?") {
            *response = "0,\"No error\"";
        } else {
            *response = "";
        }
        return true;
    }

private:
    bool m_open = false;
    qint64 m_freqMilliHz = 100000000LL * 1000LL;
    qint32 m_levelCentiDbm = -2000;
    bool m_rfOn = false;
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
    if (!usg || !usg->setBackend(std::unique_ptr<ntc::usg::IScpiBackend>(new SmokeScpiBackend))) {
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

    QTextStream(stdout)
        << "GUI smoke test OK: 4 QCustomPlot plots populated, non-modal alarm & USG auto-RF-off checked, CSV verified.\n";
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

    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        QStandardPaths::setTestModeEnabled(true);
        return runSmokeTest(app);
    }

    MainWindow window;
    window.show();
    return app.exec();
}
