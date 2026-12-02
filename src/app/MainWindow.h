#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "AcquisitionController.h"
#include "AlarmMonitor.h"
#include "DaqAlarmMonitor.h"
#include "DaqController.h"
#include "DaqHistory.h"
#include "DaqTypes.h"
#include "ExperimentExport.h"
#include "NtcTypes.h"
#include "SampleHistory.h"
#include "UsgController.h"

#include "qcustomplot.h"

#include <QElapsedTimer>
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
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTabWidget;
class QTableWidget;
class QTableWidgetItem;
class QTimer;

struct ExportResult
{
    bool ok = false;
    QString path;
    QString error;
    int rows = 0;
    quint64 sessionId = 0;
    quint64 totalAppended = 0;
};

struct BatchExportResult
{
    bool ntcAttempted = false;
    bool ntcOk = true;
    QString ntcPath;
    QString ntcError;
    int ntcRows = 0;
    quint64 ntcSessionId = 0;
    quint64 ntcTotalAppended = 0;
    quint64 ntcSliceStartTotal = 0;

    bool daqAttempted = false;
    bool daqOk = true;
    QString daqPath;
    QString daqError;
    int daqSamples = 0;
    quint64 daqSessionId = 0;
    quint64 daqTotalAppended = 0;
    quint64 daqSliceStartTotal = 0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Offline smoke-test hooks: feed samples through the same path as controllers.
    void injectSampleForTest(const ntc::Sample &sample) { onSample(sample); }
    void stopAcquisitionForTest(const QString &reason = QStringLiteral("test")) { stopAcquisition(reason); }
    void resetDataForTest() { resetData(); }
    bool isOverTempInterlockActiveForTest() const { return isAnyInterlockActive(); }
    bool isNtcInterlockActiveForTest() const { return m_interlock.isActive(); }
    bool isDaqInterlockActiveForTest() const { return m_daqInterlock.isActive(); }
    const ntc::SampleHistory &history() const { return m_history; }
    QCustomPlot *plot(int channel) const { return m_plots[static_cast<size_t>(channel)]; }
    ntc::usg::UsgController *usgController() const { return m_usg; }

    void injectDaqSampleForTest(const ntc::daq::Sample &sample);
    void stopDaqAcquisitionForTest(const QString &reason = QStringLiteral("test")) { stopDaqAcquisition(reason); }
    void resetDaqDataForTest() { resetDaqData(); }
    void setDaqAlarmConfigForTest(bool enabled, double threshold);
    const ntc::daq::DaqHistory &daqHistory() const { return m_daqHistory; }
    QCustomPlot *daqPlot(int channel) const { return m_daqPlots[static_cast<size_t>(channel)]; }
    ntc::daq::DaqController *daqController() const { return m_daqController; }
    void setDaqChannelConfigForTest(int channel, const ntc::daq::ChannelConfig &config);
    void setInterlockVerifyIntervalMsForTest(int ms);
    void setInterlockOffRetryIntervalMsForTest(int ms);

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

    // DAQ slots
    void toggleDaqConnection();
    void syncDaqMetadata();
    void toggleDaqAcquisition();
    void clearDaqData();
    void exportDaqCsv();
    void onDaqExportFinished();
    void onDaqRangeModeChanged();
    void onDaqThresholdChanged();
    void onDaqTableItemChanged(QTableWidgetItem *item);
    void onDaqTableRangeComboChanged(int channel);

    void onDaqSample(const ntc::daq::Sample &sample);
    void onDaqRequestTimedOut(qint64 timestampMs, int utcOffsetSec);
    void onDaqDeviceException(quint8 functionCode, quint8 exceptionCode);
    void onDaqModuleInfoUpdated(const ntc::daq::ModuleInfo &info);
    void onDaqRangesUpdated(bool ok);
    void onDaqMetadataSyncFinished(bool rangesOk, const QString &summary);
    void onDaqAcquisitionFailure(const QString &message);
    void onDaqRunningChanged(bool running);
    void onDaqSerialError(QSerialPort::SerialPortError error);
    void onDaqBytesSent(const QByteArray &bytes);
    void onDaqBytesReceived(const QByteArray &bytes);
    void onDaqPlotXRangeChanged(const QCPRange &range);
    void onDaqUserPlotInteraction();
    void resetDaqView();
    void flushDaqReplot();
    void updateDaqStats();

    // Experiment bar slots
    void startAllAcquisitions();
    void stopAllAcquisitions();
    void exportExperimentCsv();
    void onBatchExportFinished();

    // USG slots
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
    void onUsgEmergencyOffConfirmed();
    void onUsgEmergencyOffFailed(const QString &error, const ntc::usg::UsgController::State &state);
    void onUsgRfOutputVerifyFailed(const QString &error);
    void onUsgInterlockWatchTimeout();

private:
    enum class ChannelState {
        Idle,
        Normal,
        Alarm,
        Fault,
        Stale
    };

    QWidget *buildControlPanel();
    QWidget *buildDaqControlPanel();
    QWidget *buildUsgToolbar();
    QWidget *buildExperimentBar();
    QWidget *buildPlotArea();
    QWidget *buildDaqPage();
    QWidget *buildLogPanel();
    void setupPlot(int channel, QCustomPlot *plot);
    void setupDaqPlot(int channel, QCustomPlot *plot);

    void loadSettings();
    void restoreWindowGeometry();
    void saveSettings() const;
    void updateUiState();
    void updateDaqUiState();
    void updateExperimentUiState();
    void updateUsgUiState();
    void configureFreqSpinForUnit(int unitIndex);
    void syncFreqSpinFromMilliHz(qint64 milliHz);
    qint64 currentTargetFreqMilliHz() const;
    void updateHistoryLabel();
    void updateDaqHistoryLabel();
    void updateAlarmStateLabel();
    void updateThresholdLines();
    void updateMaxLabel(const ntc::Sample *sample);
    QString buildInterlockReason() const;
    bool isAnyInterlockActive() const;
    void enforceOverTempInterlock(bool newlyActive);
    void syncInterlockStateToUsg();
    void requestInterlockRfOff(bool immediate);
    void showOrUpdateInterlockFaultDialog(const QString &error, const ntc::usg::UsgController::State &state);
    void resetInterlockOffFaultState(bool closeDialog);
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

    // DAQ UI helpers
    void initDaqTable();
    void syncDaqTableFromConfig();
    void updateDaqRangeColumnDisplay();
    void updateDaqTableRowFromReading(const ntc::daq::ChannelReading &reading);
    void updateDaqTableStatusAll(const QString &text, const QColor &bg, const QColor &fg);
    void updateDaqPlotTitle(int channel, const QString &statusSuffix = QString(), bool alarm = false);
    void updateDaqAlarmStateLabel();
    void updateDaqThresholdLines();
    void updateDaqMaxLabel(const ntc::daq::Sample *sample);
    void raiseDaqAlarm(const ntc::daq::AlarmEvent &event, const ntc::daq::Sample &sample);
    void rebuildDaqPlotLayout();
    void scheduleDaqReplot(bool immediate = false);
    void appendDaqPlotGap(double key);
    void trimDaqChannelGraph(int channel);
    void recomputeDaqAllTimeRange(int channel);
    void clearDaqPlots();
    void updateDaqFollowRange();
    void replotDaqVisible();
    void stopDaqAcquisition(const QString &reason);
    void closeDaqPort();
    void resetDaqData();
    void updateStatusBarLabels();

    int unexportedRowCount() const;
    bool hasUnexportedData() const;
    int unexportedDaqRowCount() const;
    bool hasUnexportedDaqData() const;
    bool isAnyExportRunning() const;
    double windowSeconds() const;
    double daqWindowSeconds() const;
    ntc::AcquisitionController::Config currentConfig() const;
    ntc::daq::DaqController::Config currentDaqConfig() const;
    static QString formatLocalTime(qint64 timestampMs);
    static QString formatShortTime(qint64 timestampMs);
    static QString formatTenths(int tenths);

    // top-level containers
    QStackedWidget *m_controlStack = nullptr;
    QTabWidget *m_mainTabs = nullptr;

    // NTC connection widgets
    QComboBox *m_portCombo = nullptr;
    QPushButton *m_refreshPortsButton = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QSpinBox *m_stationSpin = nullptr;
    QPushButton *m_connectButton = nullptr;

    // NTC acquisition widgets
    QSpinBox *m_periodSpin = nullptr;
    QSpinBox *m_timeoutSpin = nullptr;
    QPushButton *m_startButton = nullptr;
    QPushButton *m_clearButton = nullptr;

    // NTC alarm widgets
    QDoubleSpinBox *m_thresholdSpin = nullptr;
    QCheckBox *m_alarmEnabledCheck = nullptr;
    QLabel *m_alarmStateLabel = nullptr;
    QLabel *m_maxLabel = nullptr;

    // NTC export widgets
    QLabel *m_historyLabel = nullptr;
    QPushButton *m_exportButton = nullptr;

    // NTC view widgets
    QComboBox *m_windowCombo = nullptr;
    QCheckBox *m_followCheck = nullptr;
    QPushButton *m_resetViewButton = nullptr;

    // NTC plots
    std::array<QCustomPlot *, ntc::kChannelCount> m_plots{};
    std::array<QLabel *, ntc::kChannelCount> m_channelLabels{};
    std::array<QCPItemStraightLine *, ntc::kChannelCount> m_thresholdLines{};

    // DAQ connection widgets
    QComboBox *m_daqPortCombo = nullptr;
    QPushButton *m_daqRefreshPortsButton = nullptr;
    QComboBox *m_daqBaudCombo = nullptr;
    QComboBox *m_daqDataBitsCombo = nullptr;
    QComboBox *m_daqParityCombo = nullptr;
    QComboBox *m_daqStopBitsCombo = nullptr;
    QSpinBox *m_daqStationSpin = nullptr;
    QPushButton *m_daqConnectButton = nullptr;
    QPushButton *m_daqSyncButton = nullptr;
    QLabel *m_daqModuleInfoLabel = nullptr;

    // DAQ acquisition widgets
    QSpinBox *m_daqPeriodSpin = nullptr;
    QSpinBox *m_daqTimeoutSpin = nullptr;
    QComboBox *m_daqRangeModeCombo = nullptr;
    QPushButton *m_daqStartButton = nullptr;
    QPushButton *m_daqClearButton = nullptr;

    // DAQ alarm widgets
    QDoubleSpinBox *m_daqThresholdSpin = nullptr;
    QCheckBox *m_daqAlarmEnabledCheck = nullptr;
    QLabel *m_daqAlarmStateLabel = nullptr;
    QLabel *m_daqMaxLabel = nullptr;

    // DAQ export widgets
    QLabel *m_daqHistoryLabel = nullptr;
    QPushButton *m_daqExportButton = nullptr;

    // DAQ view widgets
    QComboBox *m_daqWindowCombo = nullptr;
    QCheckBox *m_daqFollowCheck = nullptr;
    QPushButton *m_daqResetViewButton = nullptr;

    // DAQ overview table & plot grid
    QTableWidget *m_daqTable = nullptr;
    std::array<QComboBox *, ntc::daq::kChannelCount> m_daqRangeCombos{};
    QWidget *m_daqPlotContainer = nullptr;
    QGridLayout *m_daqPlotGrid = nullptr;
    QLabel *m_daqEmptyPlotsLabel = nullptr;
    std::array<QFrame *, ntc::daq::kChannelCount> m_daqPlotCells{};
    std::array<QLabel *, ntc::daq::kChannelCount> m_daqPlotTitles{};
    std::array<QCustomPlot *, ntc::daq::kChannelCount> m_daqPlots{};
    std::array<QCPItemStraightLine *, ntc::daq::kChannelCount> m_daqThresholdLines{};

    // Experiment shortcut bar
    QLineEdit *m_expPrefixEdit = nullptr;
    QPushButton *m_expStartAllButton = nullptr;
    QPushButton *m_expStopAllButton = nullptr;
    QPushButton *m_expExportAllButton = nullptr;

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
    QLabel *m_daqConnectionLabel = nullptr;
    QLabel *m_statsLabel = nullptr;

    QSerialPort *m_serial = nullptr;
    ntc::AcquisitionController *m_controller = nullptr;
    QSerialPort *m_daqSerial = nullptr;
    ntc::daq::DaqController *m_daqController = nullptr;
    ntc::usg::UsgController *m_usg = nullptr;

    ntc::SampleHistory m_history;
    ntc::daq::DaqHistory m_daqHistory;
    ntc::ExperimentSessionTracker m_expSession;
    ntc::AlarmMonitor m_alarm;
    QPointer<QDialog> m_alarmBox;
    QPointer<QLabel> m_alarmDialogLabel;
    ntc::daq::DaqAlarmMonitor m_daqAlarm;
    ntc::daq::DaqOverLimitInterlock m_daqInterlock;
    QPointer<QDialog> m_daqAlarmBox;
    QPointer<QLabel> m_daqAlarmDialogLabel;

    QFutureWatcher<ExportResult> m_exportWatcher;
    QFutureWatcher<ExportResult> m_daqExportWatcher;
    QFutureWatcher<BatchExportResult> m_batchExportWatcher;
    quint64 m_exportedTotalAppended = 0;
    quint64 m_daqExportedTotalAppended = 0;
    QString m_lastExportDir;

    int m_usgFreqUnitIndex = 2; // MHz
    qint64 m_usgTargetFreqMilliHz = ntc::usg::kDefaultFreqMilliHz;
    ntc::OverTempInterlock m_interlock;
    bool m_usgWasConnectedForInterlock = false;
    bool m_usgWasRfOnForInterlock = false;
    bool m_usgWasRfUnknownForInterlock = false;
    QTimer *m_usgInterlockWatchTimer = nullptr;
    int m_interlockVerifyIntervalMs = 2000;
    int m_interlockOffRetryIntervalMs = 3000;
    QElapsedTimer m_interlockOffRetryTimer;
    bool m_interlockOffFailureActive = false;
    int m_interlockOffFailureCount = 0;
    QPointer<QDialog> m_usgInterlockFaultBox;
    QPointer<QLabel> m_usgInterlockFaultLabel;
    bool m_settingsLoaded = false;
    bool m_acqErrorHandledInStart = false;
    bool m_daqErrorHandledInStart = false;
    bool m_closePromptOpen = false;
    qint64 m_lastNtcSampleMs = -1;
    qint64 m_lastDaqSampleMs = -1;

    double m_lastKey = 0.0;
    bool m_hasPlotData = false;
    bool m_syncingRange = false;
    std::array<double, ntc::kChannelCount> m_allTimeMin{};
    std::array<double, ntc::kChannelCount> m_allTimeMax{};
    std::array<bool, ntc::kChannelCount> m_hasAllTimeRange{};
    std::array<bool, ntc::kChannelCount> m_allTimeRangeDirty{};

    ntc::daq::ChannelConfigArray m_daqChannelConfigs;
    bool m_updatingDaqTable = false;
    QTimer *m_daqReplotTimer = nullptr;
    bool m_daqReplotPending = false;
    double m_daqLastKey = 0.0;
    bool m_daqHasPlotData = false;
    bool m_daqSyncingRange = false;
    std::array<double, ntc::daq::kChannelCount> m_daqAllTimeMin{};
    std::array<double, ntc::daq::kChannelCount> m_daqAllTimeMax{};
    std::array<bool, ntc::daq::kChannelCount> m_daqHasAllTimeRange{};
    std::array<bool, ntc::daq::kChannelCount> m_daqAllTimeRangeDirty{};
};

#endif // MAIN_WINDOW_H
