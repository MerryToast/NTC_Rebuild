#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "AcquisitionController.h"
#include "AlarmMonitor.h"
#include "NtcTypes.h"
#include "SampleHistory.h"
#include "UsgController.h"

#include "qcustomplot.h"

#include <QFutureWatcher>
#include <QMainWindow>
#include <QMessageBox>
#include <QPointer>
#include <QSerialPort>

#include <array>

class QCheckBox;
class QComboBox;
class QDialog;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

struct ExportResult
{
    bool ok = false;
    QString path;
    QString error;
    int rows = 0;
    quint64 sessionId = 0;
    quint64 totalAppended = 0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Offline smoke-test hook: feeds a sample through the same path as the
    // acquisition controller (history, plots, readings, alarm).
    void injectSampleForTest(const ntc::Sample &sample) { onSample(sample); }
    const ntc::SampleHistory &history() const { return m_history; }
    QCustomPlot *plot(int channel) const { return m_plots[static_cast<size_t>(channel)]; }
    ntc::usg::UsgController *usgController() const { return m_usg; }

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void refreshPorts();
    void toggleConnection();
    void toggleAcquisition();
    void clearData();
    void exportCsv();
    void onExportFinished();

    void onSample(const ntc::Sample &sample);
    void onRequestTimedOut(qint64 timestampMs, int utcOffsetSec);
    void onDeviceException(quint8 code);
    void onAcquisitionFailure(const QString &message);
    void onRunningChanged(bool running);
    void onSerialError(QSerialPort::SerialPortError error);
    void onBytesSent(const QByteArray &bytes);
    void onBytesReceived(const QByteArray &bytes);

    void onThresholdChanged();
    void onPlotXRangeChanged(const QCPRange &range);
    void onUserPlotInteraction();
    void resetView();
    void updateStats();

    void refreshUsgResources();
    void toggleUsgConnection();
    void syncUsgStatus();
    void applyUsgFrequency();
    void applyUsgLevel();
    void toggleUsgRfOutput();
    void onUsgFreqUnitChanged(int newIndex);
    void onUsgFreqSpinEdited(double value);
    void onUsgMaxLevelChanged(double value);
    void onUsgAutoOffToggled(bool checked);
    void onUsgResourcesListed(const QStringList &resources, const QString &error);
    void onUsgStateChanged(const ntc::usg::UsgController::State &state);
    void onUsgTargetReadbackSynced(bool syncFrequency, bool syncLevel);
    void onUsgBusyChanged(bool busy);
    void onUsgCommandSent(const QString &command);
    void onUsgResponseReceived(const QString &response);
    void onUsgOperationRejected(const QString &reason);
    void onUsgOperationFailed(const QString &error);
    void onUsgConnectionLost(const QString &error);
    void onUsgEmergencyOffTriggered(const QString &reason);

private:
    enum class ChannelState {
        Idle,
        Normal,
        Alarm,
        Fault,
        Stale
    };

    QWidget *buildControlPanel();
    QWidget *buildUsgToolbar();
    QWidget *buildPlotArea();
    QWidget *buildLogPanel();
    void setupPlot(int channel, QCustomPlot *plot);

    void loadSettings();
    void restoreWindowGeometry();
    void saveSettings() const;
    void updateUiState();
    void updateUsgUiState();
    void configureFreqSpinForUnit(int unitIndex);
    void syncFreqSpinFromMilliHz(qint64 milliHz);
    qint64 currentTargetFreqMilliHz() const;
    void updateHistoryLabel();
    void updateAlarmStateLabel();
    void updateThresholdLines();
    void updateMaxLabel(const ntc::Sample *sample);
    void evaluateOverTempInterlock(int maxTenths, int maxChannel);
    void setChannelDisplay(int channel, const QString &value, ChannelState state);
    void appendPlotGap(double key);
    void trimChannelGraph(int channel);
    void recomputeAllTimeRange(int channel);
    void clearPlots();
    void updateFollowRange();
    void replotAll();
    void raiseAlarm(const ntc::AlarmEvent &event, const ntc::Sample &sample);
    void showNonModalMessage(QMessageBox::Icon icon, const QString &title, const QString &text);
    void appendLog(const QString &text, const QColor &color = QColor());
    void stopAcquisition(const QString &reason);
    void closePort();
    void resetData();

    int unexportedRowCount() const;
    bool hasUnexportedData() const;
    double windowSeconds() const;
    ntc::AcquisitionController::Config currentConfig() const;
    static QString formatLocalTime(qint64 timestampMs);
    static QString formatTenths(int tenths);

    // connection widgets
    QComboBox *m_portCombo = nullptr;
    QPushButton *m_refreshPortsButton = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QSpinBox *m_stationSpin = nullptr;
    QPushButton *m_connectButton = nullptr;

    // acquisition widgets
    QSpinBox *m_periodSpin = nullptr;
    QSpinBox *m_timeoutSpin = nullptr;
    QPushButton *m_startButton = nullptr;
    QPushButton *m_clearButton = nullptr;

    // alarm widgets
    QDoubleSpinBox *m_thresholdSpin = nullptr;
    QCheckBox *m_alarmEnabledCheck = nullptr;
    QLabel *m_alarmStateLabel = nullptr;
    QLabel *m_maxLabel = nullptr;

    // export widgets
    QLabel *m_historyLabel = nullptr;
    QPushButton *m_exportButton = nullptr;

    // view widgets
    QComboBox *m_windowCombo = nullptr;
    QCheckBox *m_followCheck = nullptr;
    QPushButton *m_resetViewButton = nullptr;

    // plots
    std::array<QCustomPlot *, ntc::kChannelCount> m_plots{};
    std::array<QLabel *, ntc::kChannelCount> m_channelLabels{};
    std::array<QCPItemStraightLine *, ntc::kChannelCount> m_thresholdLines{};

    // log
    QCheckBox *m_logEnabledCheck = nullptr;
    QPlainTextEdit *m_logView = nullptr;

    // USG3045M RF generator toolbar widgets
    QComboBox *m_usgResourceCombo = nullptr;
    QPushButton *m_usgRefreshButton = nullptr;
    QPushButton *m_usgConnectButton = nullptr;
    QPushButton *m_usgSyncButton = nullptr;
    QLabel *m_usgStatusLabel = nullptr;
    QDoubleSpinBox *m_usgFreqSpin = nullptr;
    QComboBox *m_usgFreqUnitCombo = nullptr;
    QPushButton *m_usgApplyFreqButton = nullptr;
    QLabel *m_usgFreqActualLabel = nullptr;
    QDoubleSpinBox *m_usgLevelSpin = nullptr;
    QPushButton *m_usgApplyLevelButton = nullptr;
    QLabel *m_usgLevelActualLabel = nullptr;
    QDoubleSpinBox *m_usgMaxLevelSpin = nullptr;
    QCheckBox *m_usgAutoOffCheck = nullptr;
    QPushButton *m_usgRfButton = nullptr;

    // status bar
    QLabel *m_connectionLabel = nullptr;
    QLabel *m_statsLabel = nullptr;

    QSerialPort *m_serial = nullptr;
    ntc::AcquisitionController *m_controller = nullptr;
    ntc::usg::UsgController *m_usg = nullptr;
    ntc::SampleHistory m_history;
    ntc::AlarmMonitor m_alarm;
    QPointer<QDialog> m_alarmBox;
    QPointer<QLabel> m_alarmDialogLabel;

    QFutureWatcher<ExportResult> m_exportWatcher;
    quint64 m_exportedTotalAppended = 0;
    QString m_lastExportDir;

    int m_usgFreqUnitIndex = 2; // MHz
    qint64 m_usgTargetFreqMilliHz = ntc::usg::kDefaultFreqMilliHz;
    bool m_overTempActive = false;
    bool m_hasLatestValidMax = false;
    int m_latestMaxTenths = 0;
    int m_latestMaxChannel = -1;
    bool m_settingsLoaded = false;
    bool m_acqErrorHandledInStart = false;
    bool m_closePromptOpen = false;

    double m_lastKey = 0.0;
    bool m_hasPlotData = false;
    bool m_syncingRange = false;
    std::array<double, ntc::kChannelCount> m_allTimeMin{};
    std::array<double, ntc::kChannelCount> m_allTimeMax{};
    std::array<bool, ntc::kChannelCount> m_hasAllTimeRange{};
    std::array<bool, ntc::kChannelCount> m_allTimeRangeDirty{};
};

#endif // MAIN_WINDOW_H
