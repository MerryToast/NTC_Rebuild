#include "MainWindow.h"

#include "CsvExporter.h"
#include "DaqCsvExporter.h"
#include "DaqProtocol.h"
#include "TemperatureProtocol.h"
#include "UsgProtocol.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSerialPortInfo>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpacerItem>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent>

#include <cmath>
#include <limits>

using namespace ntc;

namespace {

constexpr int kMaxPlotPointsPerChannel = 200000;

const QColor kChannelColors[kChannelCount] = {
    QColor(0x1f, 0x77, 0xb4),
    QColor(0xd6, 0x27, 0x28),
    QColor(0x2c, 0xa0, 0x2c),
    QColor(0x94, 0x67, 0xbd),
};

const QColor kDaqChannelColors[daq::kChannelCount] = {
    QColor(0x1f, 0x77, 0xb4),
    QColor(0xd6, 0x27, 0x28),
    QColor(0x2c, 0xa0, 0x2c),
    QColor(0x94, 0x67, 0xbd),
    QColor(0xff, 0x7f, 0x0e),
    QColor(0x8c, 0x56, 0x4b),
    QColor(0xe3, 0x77, 0xc2),
    QColor(0x17, 0xbe, 0xcf),
};

const QString kSettingsOrg = QStringLiteral("ZYNLAB");
const QString kSettingsApp = QStringLiteral("NtcMonitor");

enum DaqTableColumn {
    ColEnabled = 0,
    ColPlot,
    ColChannel,
    ColName,
    ColValue,
    ColElec,
    ColRange,
    ColScaleK,
    ColOffsetB,
    ColUnit,
    ColStatus,
    ColCount
};

void selectComboData(QComboBox *combo, const QVariant &value)
{
    const int index = combo->findData(value);
    if (index >= 0)
        combo->setCurrentIndex(index);
}

void populateSerialParameterCombos(QComboBox *baudCombo,
                                 QComboBox *dataBitsCombo,
                                 QComboBox *parityCombo,
                                 QComboBox *stopBitsCombo)
{
    for (int baud : {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200})
        baudCombo->addItem(QString::number(baud), baud);
    selectComboData(baudCombo, 9600);

    dataBitsCombo->addItem(QStringLiteral("8"), int(QSerialPort::Data8));
    dataBitsCombo->addItem(QStringLiteral("7"), int(QSerialPort::Data7));

    parityCombo->addItem(QStringLiteral("无 (None)"), int(QSerialPort::NoParity));
    parityCombo->addItem(QStringLiteral("偶 (Even)"), int(QSerialPort::EvenParity));
    parityCombo->addItem(QStringLiteral("奇 (Odd)"), int(QSerialPort::OddParity));

    stopBitsCombo->addItem(QStringLiteral("1"), int(QSerialPort::OneStop));
    stopBitsCombo->addItem(QStringLiteral("2"), int(QSerialPort::TwoStop));
}

int computeBitsPerByte(QSerialPort::DataBits dataBits,
                       QSerialPort::Parity parity,
                       QSerialPort::StopBits stopBits)
{
    const int data = (dataBits == QSerialPort::Data7) ? 7 : 8;
    const int par = (parity == QSerialPort::NoParity) ? 0 : 1;
    const int stop = (stopBits == QSerialPort::OneStop) ? 1 : 2;
    return 1 + data + par + stop;
}

void populateWindowCombo(QComboBox *combo)
{
    combo->addItem(QStringLiteral("最近 1 分钟"), 60);
    combo->addItem(QStringLiteral("最近 5 分钟"), 300);
    combo->addItem(QStringLiteral("最近 10 分钟"), 600);
    combo->addItem(QStringLiteral("最近 30 分钟"), 1800);
    combo->addItem(QStringLiteral("最近 1 小时"), 3600);
    combo->addItem(QStringLiteral("全部"), 0);
    combo->setCurrentIndex(1);
}

void configurePlotBase(QCustomPlot *plot,
                       const QColor &color,
                       const QString &name,
                       const QString &yLabel,
                       double defaultYMin,
                       double defaultYMax,
                       double windowSec)
{
    plot->addGraph();
    QPen pen(color);
    pen.setWidthF(1.6);
    plot->graph(0)->setPen(pen);
    plot->graph(0)->setName(name);
    plot->graph(0)->setLineStyle(QCPGraph::lsLine);

    QSharedPointer<QCPAxisTickerDateTime> ticker(new QCPAxisTickerDateTime);
    ticker->setDateTimeFormat(QStringLiteral("HH:mm:ss"));
    ticker->setDateTimeSpec(Qt::LocalTime);
    plot->xAxis->setTicker(ticker);
    plot->xAxis->setLabel(QStringLiteral("时间"));
    plot->yAxis->setLabel(yLabel);
    plot->xAxis->grid()->setSubGridVisible(true);
    plot->yAxis->grid()->setSubGridVisible(true);
    plot->xAxis->grid()->setSubGridPen(QPen(QColor(230, 230, 230), 1, Qt::DotLine));
    plot->yAxis->grid()->setSubGridPen(QPen(QColor(230, 230, 230), 1, Qt::DotLine));

    plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    plot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    plot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);
    plot->setNoAntialiasingOnDrag(true);

    const double now = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    plot->xAxis->setRange(now - (windowSec > 0.0 ? windowSec : 300.0), now);
    plot->yAxis->setRange(defaultYMin, defaultYMax);
}

qint64 freqUnitScaleMilliHz(int unitIndex)
{
    switch (unitIndex) {
    case 0:
        return 1000LL; // Hz
    case 1:
        return 1000000LL; // kHz
    case 2:
        return 1000000000LL; // MHz
    case 3:
        return 1000000000000LL; // GHz
    default:
        return 1000000000LL;
    }
}

QFrame *makeVerticalDivider()
{
    auto *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);
    return line;
}

} // namespace

// ============================================================ construction

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_daqChannelConfigs(daq::defaultChannelConfigs())
{
    setWindowTitle(QStringLiteral("NTC & DAQ-41C02 多通道监测上位机 v%1").arg(QStringLiteral(APP_VERSION)));

    m_serial = new QSerialPort(this);
    m_controller = new AcquisitionController(this);
    m_controller->setDevice(m_serial);

    m_daqSerial = new QSerialPort(this);
    m_daqController = new daq::DaqController(this);
    m_daqController->setDevice(m_daqSerial);
    m_daqController->setChannelConfigs(m_daqChannelConfigs);

    m_usg = new usg::UsgController(this);

    m_usgInterlockWatchTimer = new QTimer(this);
    m_usgInterlockWatchTimer->setInterval(m_interlockVerifyIntervalMs);
    connect(m_usgInterlockWatchTimer, &QTimer::timeout, this, &MainWindow::onUsgInterlockWatchTimeout);

    m_daqReplotTimer = new QTimer(this);
    m_daqReplotTimer->setSingleShot(true);
    connect(m_daqReplotTimer, &QTimer::timeout, this, &MainWindow::flushDaqReplot);

    m_mainTabs = new QTabWidget;
    m_mainTabs->addTab(buildPlotArea(), QStringLiteral("温度监测 (NTC)"));
    m_mainTabs->addTab(buildDaqPage(), QStringLiteral("模拟量 (DAQ-41C02)"));

    auto *rightSplitter = new QSplitter(Qt::Vertical);
    rightSplitter->addWidget(m_mainTabs);
    rightSplitter->addWidget(buildLogPanel());
    rightSplitter->setStretchFactor(0, 5);
    rightSplitter->setStretchFactor(1, 1);
    rightSplitter->setChildrenCollapsible(false);

    auto *rightContainer = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);
    rightLayout->addWidget(buildUsgToolbar(), 0);
    rightLayout->addWidget(buildExperimentBar(), 0);
    rightLayout->addWidget(rightSplitter, 1);

    m_controlStack = new QStackedWidget;
    m_controlStack->addWidget(buildControlPanel());
    m_controlStack->addWidget(buildDaqControlPanel());
    connect(m_mainTabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (m_controlStack)
            m_controlStack->setCurrentIndex(index);
        updateStatusBarLabels();
    });

    auto *scroll = new QScrollArea;
    scroll->setWidget(m_controlStack);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(300);
    scroll->setMaximumWidth(340);

    auto *central = new QWidget;
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(scroll);
    layout->addWidget(rightContainer, 1);
    setCentralWidget(central);

    m_connectionLabel = new QLabel;
    m_daqConnectionLabel = new QLabel;
    m_statsLabel = new QLabel;
    statusBar()->addPermanentWidget(m_statsLabel);
    statusBar()->addWidget(m_connectionLabel);
    statusBar()->addWidget(makeVerticalDivider());
    statusBar()->addWidget(m_daqConnectionLabel);

    connect(m_serial, &QSerialPort::errorOccurred, this, &MainWindow::onSerialError);
    connect(m_controller, &AcquisitionController::sampleReady, this, &MainWindow::onSample);
    connect(m_controller, &AcquisitionController::requestTimedOut, this, &MainWindow::onRequestTimedOut);
    connect(m_controller, &AcquisitionController::deviceException, this, &MainWindow::onDeviceException);
    connect(m_controller, &AcquisitionController::failure, this, &MainWindow::onAcquisitionFailure);
    connect(m_controller, &AcquisitionController::runningChanged, this, &MainWindow::onRunningChanged);
    connect(m_controller, &AcquisitionController::statsChanged, this, &MainWindow::updateStats);
    connect(m_controller, &AcquisitionController::bytesSent, this, &MainWindow::onBytesSent);
    connect(m_controller, &AcquisitionController::bytesReceived, this, &MainWindow::onBytesReceived);
    connect(&m_exportWatcher, &QFutureWatcher<ExportResult>::finished, this, &MainWindow::onExportFinished);

    connect(m_daqSerial, &QSerialPort::errorOccurred, this, &MainWindow::onDaqSerialError);
    connect(m_daqController, &daq::DaqController::sampleReady, this, &MainWindow::onDaqSample);
    connect(m_daqController, &daq::DaqController::requestTimedOut, this, &MainWindow::onDaqRequestTimedOut);
    connect(m_daqController, &daq::DaqController::deviceException, this, &MainWindow::onDaqDeviceException);
    connect(m_daqController, &daq::DaqController::moduleInfoUpdated, this, &MainWindow::onDaqModuleInfoUpdated);
    connect(m_daqController, &daq::DaqController::rangesUpdated, this, &MainWindow::onDaqRangesUpdated);
    connect(m_daqController, &daq::DaqController::metadataSyncFinished,
            this, &MainWindow::onDaqMetadataSyncFinished);
    connect(m_daqController, &daq::DaqController::failure, this, &MainWindow::onDaqAcquisitionFailure);
    connect(m_daqController, &daq::DaqController::runningChanged, this, &MainWindow::onDaqRunningChanged);
    connect(m_daqController, &daq::DaqController::statsChanged, this, &MainWindow::updateDaqStats);
    connect(m_daqController, &daq::DaqController::bytesSent, this, &MainWindow::onDaqBytesSent);
    connect(m_daqController, &daq::DaqController::bytesReceived, this, &MainWindow::onDaqBytesReceived);
    connect(&m_daqExportWatcher, &QFutureWatcher<ExportResult>::finished,
            this, &MainWindow::onDaqExportFinished);
    connect(&m_batchExportWatcher, &QFutureWatcher<BatchExportResult>::finished,
            this, &MainWindow::onBatchExportFinished);

    connect(m_usg, &usg::UsgController::resourcesListed, this, &MainWindow::onUsgResourcesListed);
    connect(m_usg, &usg::UsgController::stateChanged, this, &MainWindow::onUsgStateChanged);
    connect(m_usg, &usg::UsgController::targetReadbackSynced, this, &MainWindow::onUsgTargetReadbackSynced);
    connect(m_usg, &usg::UsgController::busyChanged, this, &MainWindow::onUsgBusyChanged);
    connect(m_usg, &usg::UsgController::commandSent, this, &MainWindow::onUsgCommandSent);
    connect(m_usg, &usg::UsgController::responseReceived, this, &MainWindow::onUsgResponseReceived);
    connect(m_usg, &usg::UsgController::operationRejected, this, &MainWindow::onUsgOperationRejected);
    connect(m_usg, &usg::UsgController::operationFailed, this, &MainWindow::onUsgOperationFailed);
    connect(m_usg, &usg::UsgController::connectionLost, this, &MainWindow::onUsgConnectionLost);
    connect(m_usg, &usg::UsgController::emergencyOffTriggered, this, &MainWindow::onUsgEmergencyOffTriggered);
    connect(m_usg, &usg::UsgController::emergencyOffConfirmed, this, &MainWindow::onUsgEmergencyOffConfirmed);
    connect(m_usg, &usg::UsgController::emergencyOffFailed, this, &MainWindow::onUsgEmergencyOffFailed);
    connect(m_usg, &usg::UsgController::rfOutputVerifyFailed, this, &MainWindow::onUsgRfOutputVerifyFailed);

    loadSettings();
    m_daqController->setChannelConfigs(m_daqChannelConfigs);
    syncDaqTableFromConfig();
    rebuildDaqPlotLayout();
    refreshPorts();
    onThresholdChanged();
    onDaqThresholdChanged();
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("--"), ChannelState::Idle);
    updateMaxLabel(nullptr);
    updateDaqMaxLabel(nullptr);
    updateHistoryLabel();
    updateDaqHistoryLabel();
    updateStats();
    updateDaqStats();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
    updateUsgUiState();
    resize(1420, 900);
    restoreWindowGeometry();

    if (!QStandardPaths::isTestModeEnabled())
        QTimer::singleShot(0, this, &MainWindow::refreshUsgResources);
}

MainWindow::~MainWindow()
{
    m_controller->stop();
    if (m_serial->isOpen())
        m_serial->close();
    m_daqController->stop();
    if (m_daqSerial->isOpen())
        m_daqSerial->close();
    if (m_usg)
        m_usg->shutdown(false);
    m_exportWatcher.waitForFinished();
    m_daqExportWatcher.waitForFinished();
    m_batchExportWatcher.waitForFinished();
}

QWidget *MainWindow::buildControlPanel()
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 4, 0);

    // ---- serial connection
    auto *serialBox = new QGroupBox(QStringLiteral("串口连接"));
    auto *serialForm = new QFormLayout(serialBox);
    m_portCombo = new QComboBox;
    m_portCombo->setMinimumContentsLength(10);
    m_portCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_refreshPortsButton = new QPushButton(QStringLiteral("刷新"));
    m_refreshPortsButton->setMaximumWidth(56);
    auto *portRow = new QHBoxLayout;
    portRow->addWidget(m_portCombo, 1);
    portRow->addWidget(m_refreshPortsButton);
    serialForm->addRow(QStringLiteral("端口"), portRow);

    m_baudCombo = new QComboBox;
    m_dataBitsCombo = new QComboBox;
    m_parityCombo = new QComboBox;
    m_stopBitsCombo = new QComboBox;
    populateSerialParameterCombos(m_baudCombo, m_dataBitsCombo, m_parityCombo, m_stopBitsCombo);
    serialForm->addRow(QStringLiteral("波特率"), m_baudCombo);
    serialForm->addRow(QStringLiteral("数据位"), m_dataBitsCombo);
    serialForm->addRow(QStringLiteral("校验位"), m_parityCombo);
    serialForm->addRow(QStringLiteral("停止位"), m_stopBitsCombo);

    m_stationSpin = new QSpinBox;
    m_stationSpin->setRange(1, 247);
    m_stationSpin->setValue(1);
    m_stationSpin->setToolTip(QStringLiteral("Modbus 站号。与旧程序一致，也接受地址为 0xFE 的应答。"));
    serialForm->addRow(QStringLiteral("站号"), m_stationSpin);

    m_connectButton = new QPushButton(QStringLiteral("打开串口"));
    serialForm->addRow(m_connectButton);
    layout->addWidget(serialBox);

    // ---- acquisition
    auto *acqBox = new QGroupBox(QStringLiteral("采集"));
    auto *acqForm = new QFormLayout(acqBox);
    m_periodSpin = new QSpinBox;
    m_periodSpin->setRange(100, 60000);
    m_periodSpin->setSingleStep(100);
    m_periodSpin->setValue(1000);
    m_periodSpin->setSuffix(QStringLiteral(" ms"));
    acqForm->addRow(QStringLiteral("采集周期"), m_periodSpin);
    m_timeoutSpin = new QSpinBox;
    m_timeoutSpin->setRange(20, 10000);
    m_timeoutSpin->setSingleStep(50);
    m_timeoutSpin->setValue(500);
    m_timeoutSpin->setSuffix(QStringLiteral(" ms"));
    m_timeoutSpin->setToolTip(
        QStringLiteral("等待一次应答的最长时间（建议大于设备最坏响应延迟且必须小于采集周期）。"));
    acqForm->addRow(QStringLiteral("响应超时"), m_timeoutSpin);
    m_startButton = new QPushButton(QStringLiteral("开始采集"));
    m_clearButton = new QPushButton(QStringLiteral("清空数据"));
    auto *acqButtons = new QHBoxLayout;
    acqButtons->addWidget(m_startButton);
    acqButtons->addWidget(m_clearButton);
    acqForm->addRow(acqButtons);
    layout->addWidget(acqBox);

    // ---- alarm
    auto *alarmBox = new QGroupBox(QStringLiteral("温度阈值告警"));
    auto *alarmForm = new QFormLayout(alarmBox);
    m_thresholdSpin = new QDoubleSpinBox;
    m_thresholdSpin->setObjectName(QStringLiteral("ntcThresholdSpin"));
    m_thresholdSpin->setRange(-200.0, 1000.0);
    m_thresholdSpin->setDecimals(1);
    m_thresholdSpin->setSingleStep(1.0);
    m_thresholdSpin->setValue(AlarmMonitor::kDefaultThresholdTenths / 10.0);
    m_thresholdSpin->setSuffix(QStringLiteral(" ℃"));
    m_thresholdSpin->setKeyboardTracking(false);
    m_thresholdSpin->setToolTip(QStringLiteral("四路有效温度的最大值严格大于阈值时弹出警告。"));
    alarmForm->addRow(QStringLiteral("阈值"), m_thresholdSpin);
    m_alarmEnabledCheck = new QCheckBox(QStringLiteral("启用超温弹窗"));
    m_alarmEnabledCheck->setChecked(true);
    alarmForm->addRow(m_alarmEnabledCheck);
    m_alarmStateLabel = new QLabel;
    alarmForm->addRow(QStringLiteral("状态"), m_alarmStateLabel);
    m_maxLabel = new QLabel;
    alarmForm->addRow(QStringLiteral("当前最大"), m_maxLabel);
    layout->addWidget(alarmBox);

    // ---- export
    auto *exportBox = new QGroupBox(QStringLiteral("数据导出"));
    auto *exportLayout = new QVBoxLayout(exportBox);
    m_historyLabel = new QLabel;
    m_historyLabel->setWordWrap(true);
    m_exportButton = new QPushButton(QStringLiteral("导出 CSV"));
    m_exportButton->setToolTip(QStringLiteral("导出当前全部历史（采集中导出不会中断采集）"));
    exportLayout->addWidget(m_historyLabel);
    exportLayout->addWidget(m_exportButton);
    layout->addWidget(exportBox);

    // ---- view
    auto *viewBox = new QGroupBox(QStringLiteral("曲线显示"));
    auto *viewForm = new QFormLayout(viewBox);
    m_windowCombo = new QComboBox;
    populateWindowCombo(m_windowCombo);
    viewForm->addRow(QStringLiteral("时间窗口"), m_windowCombo);
    m_followCheck = new QCheckBox(QStringLiteral("跟随最新数据"));
    m_followCheck->setChecked(true);
    m_followCheck->setToolTip(QStringLiteral("拖动/缩放曲线会自动关闭跟随；双击曲线或点“重置视图”恢复。"));
    viewForm->addRow(m_followCheck);
    m_resetViewButton = new QPushButton(QStringLiteral("重置视图"));
    viewForm->addRow(m_resetViewButton);
    layout->addWidget(viewBox);

    layout->addStretch(1);

    connect(m_refreshPortsButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::toggleAcquisition);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::clearData);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(m_thresholdSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onThresholdChanged);
    connect(m_alarmEnabledCheck, &QCheckBox::toggled, this, &MainWindow::onThresholdChanged);
    connect(m_windowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::resetView);
    connect(m_followCheck, &QCheckBox::toggled, this, [this](bool on) {
        if (on) {
            updateFollowRange();
            replotAll();
        }
    });
    connect(m_resetViewButton, &QPushButton::clicked, this, &MainWindow::resetView);
    return panel;
}

QWidget *MainWindow::buildUsgToolbar()
{
    auto *box = new QGroupBox(QStringLiteral("射频信号源控制 — UNI-T USG3045M (USB-TMC)"));
    auto *root = new QVBoxLayout(box);
    root->setContentsMargins(8, 6, 8, 6);
    root->setSpacing(6);

    // Row 1: USB-TMC connection, readback status, safety interlock & RF Out main switch
    auto *row1 = new QHBoxLayout;
    row1->setSpacing(6);
    row1->addWidget(new QLabel(QStringLiteral("USB 设备")));

    m_usgResourceCombo = new QComboBox;
    m_usgResourceCombo->setEditable(true);
    m_usgResourceCombo->setInsertPolicy(QComboBox::NoInsert);
    m_usgResourceCombo->setMinimumWidth(220);
    m_usgResourceCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    if (m_usgResourceCombo->lineEdit()) {
        m_usgResourceCombo->lineEdit()->setPlaceholderText(
            QStringLiteral("例如 USB0::0x5345::...::INSTR"));
    }
    row1->addWidget(m_usgResourceCombo, 1);

    m_usgRefreshButton = new QPushButton(QStringLiteral("刷新"));
    m_usgRefreshButton->setMaximumWidth(54);
    m_usgConnectButton = new QPushButton(QStringLiteral("连接"));
    m_usgConnectButton->setMinimumWidth(64);
    m_usgSyncButton = new QPushButton(QStringLiteral("回读"));
    m_usgSyncButton->setMaximumWidth(54);
    row1->addWidget(m_usgRefreshButton);
    row1->addWidget(m_usgConnectButton);
    row1->addWidget(m_usgSyncButton);

    row1->addWidget(makeVerticalDivider());

    m_usgStatusLabel = new QLabel(QStringLiteral("● 未连接"));
    m_usgStatusLabel->setMinimumWidth(160);
    row1->addWidget(m_usgStatusLabel);

    row1->addWidget(makeVerticalDivider());

    m_usgAutoOffCheck = new QCheckBox(QStringLiteral("超限自动关断 RF"));
    m_usgAutoOffCheck->setChecked(true);
    m_usgAutoOffCheck->setToolTip(
        QStringLiteral("NTC 温度通道或已启用告警的 DAQ 通道任一超过阈值时，立即自动关闭信号源 RF Out 并禁止重新开启。"));
    row1->addWidget(m_usgAutoOffCheck);

    m_usgRfButton = new QPushButton(QStringLiteral("RF Out: --"));
    m_usgRfButton->setMinimumWidth(116);
    QFont rfFont = m_usgRfButton->font();
    rfFont.setBold(true);
    m_usgRfButton->setFont(rfFont);
    row1->addWidget(m_usgRfButton);

    // Row 2: Sine CW frequency & dBm level (with adjustable safety ceiling)
    auto *row2 = new QHBoxLayout;
    row2->setSpacing(6);
    row2->addWidget(new QLabel(QStringLiteral("正弦波频率")));

    m_usgFreqSpin = new QDoubleSpinBox;
    m_usgFreqSpin->setKeyboardTracking(false);
    m_usgFreqSpin->setAlignment(Qt::AlignRight);
    m_usgFreqSpin->setMinimumWidth(120);
    m_usgFreqSpin->setToolTip(
        QStringLiteral("USG3045M CW 正弦波频率范围：9 kHz – 4.5 GHz（Hz/kHz 档支持 0.001 Hz 分辨率，MHz 档 1 Hz，GHz 档 1 kHz）"));

    m_usgFreqUnitCombo = new QComboBox;
    m_usgFreqUnitCombo->addItem(QStringLiteral("Hz"), 0);
    m_usgFreqUnitCombo->addItem(QStringLiteral("kHz"), 1);
    m_usgFreqUnitCombo->addItem(QStringLiteral("MHz"), 2);
    m_usgFreqUnitCombo->addItem(QStringLiteral("GHz"), 3);
    m_usgFreqUnitCombo->setCurrentIndex(2);
    m_usgFreqUnitIndex = 2;
    configureFreqSpinForUnit(2);
    m_usgTargetFreqMilliHz = usg::kDefaultFreqMilliHz;
    syncFreqSpinFromMilliHz(m_usgTargetFreqMilliHz);

    m_usgApplyFreqButton = new QPushButton(QStringLiteral("设置频率"));
    m_usgFreqActualLabel = new QLabel(QStringLiteral("回读: --"));
    m_usgFreqActualLabel->setMinimumWidth(92);

    row2->addWidget(m_usgFreqSpin);
    row2->addWidget(m_usgFreqUnitCombo);
    row2->addWidget(m_usgApplyFreqButton);
    row2->addWidget(m_usgFreqActualLabel);

    row2->addWidget(makeVerticalDivider());

    row2->addWidget(new QLabel(QStringLiteral("Level")));
    m_usgLevelSpin = new QDoubleSpinBox;
    m_usgLevelSpin->setDecimals(2);
    m_usgLevelSpin->setSingleStep(1.0);
    m_usgLevelSpin->setSuffix(QStringLiteral(" dBm"));
    m_usgLevelSpin->setKeyboardTracking(false);
    m_usgLevelSpin->setAlignment(Qt::AlignRight);
    m_usgLevelSpin->setMinimum(usg::kMinLevelCentiDbm / 100.0);
    m_usgLevelSpin->setMaximum(usg::kDefaultMaxLimitCentiDbm / 100.0);
    m_usgLevelSpin->setValue(usg::kDefaultTargetLevelCentiDbm / 100.0);
    m_usgLevelSpin->setToolTip(QStringLiteral("单位锁定为 dBm；不可超过右侧“安全上限”。"));

    m_usgApplyLevelButton = new QPushButton(QStringLiteral("设置电平"));
    m_usgLevelActualLabel = new QLabel(QStringLiteral("回读: -- dBm"));
    m_usgLevelActualLabel->setMinimumWidth(98);

    row2->addWidget(m_usgLevelSpin);
    row2->addWidget(m_usgApplyLevelButton);
    row2->addWidget(m_usgLevelActualLabel);

    row2->addWidget(new QLabel(QStringLiteral("安全上限")));
    m_usgMaxLevelSpin = new QDoubleSpinBox;
    m_usgMaxLevelSpin->setDecimals(2);
    m_usgMaxLevelSpin->setRange(usg::kMinLevelCentiDbm / 100.0, usg::kMaxLevelCentiDbm / 100.0);
    m_usgMaxLevelSpin->setSingleStep(1.0);
    m_usgMaxLevelSpin->setSuffix(QStringLiteral(" dBm"));
    m_usgMaxLevelSpin->setKeyboardTracking(false);
    m_usgMaxLevelSpin->setAlignment(Qt::AlignRight);
    m_usgMaxLevelSpin->setValue(usg::kDefaultMaxLimitCentiDbm / 100.0);
    m_usgMaxLevelSpin->setToolTip(QStringLiteral("软件允许设置与开启 RF Out 的最大电平上限（默认 -4.00 dBm）。"));
    row2->addWidget(m_usgMaxLevelSpin);
    row2->addStretch(1);

    root->addLayout(row1);
    root->addLayout(row2);

    connect(m_usgRefreshButton, &QPushButton::clicked, this, &MainWindow::refreshUsgResources);
    connect(m_usgConnectButton, &QPushButton::clicked, this, &MainWindow::toggleUsgConnection);
    connect(m_usgSyncButton, &QPushButton::clicked, this, &MainWindow::syncUsgStatus);
    connect(m_usgApplyFreqButton, &QPushButton::clicked, this, &MainWindow::applyUsgFrequency);
    connect(m_usgApplyLevelButton, &QPushButton::clicked, this, &MainWindow::applyUsgLevel);
    connect(m_usgRfButton, &QPushButton::clicked, this, &MainWindow::toggleUsgRfOutput);
    connect(m_usgFreqUnitCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onUsgFreqUnitChanged);
    connect(m_usgFreqSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onUsgFreqSpinEdited);
    connect(m_usgMaxLevelSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onUsgMaxLevelChanged);
    connect(m_usgAutoOffCheck, &QCheckBox::toggled, this, &MainWindow::onUsgAutoOffToggled);
    return box;
}

QWidget *MainWindow::buildPlotArea()
{
    auto *area = new QWidget;
    auto *grid = new QGridLayout(area);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(6);
    for (int ch = 0; ch < kChannelCount; ++ch) {
        auto *cell = new QFrame;
        cell->setFrameShape(QFrame::StyledPanel);
        auto *cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(2, 2, 2, 2);
        cellLayout->setSpacing(2);

        auto *label = new QLabel;
        QFont font = label->font();
        font.setPointSizeF(font.pointSizeF() * 1.35);
        font.setBold(true);
        label->setFont(font);
        label->setMargin(4);
        m_channelLabels[static_cast<size_t>(ch)] = label;

        auto *plot = new QCustomPlot;
        plot->setMinimumSize(320, 200);
        m_plots[static_cast<size_t>(ch)] = plot;
        setupPlot(ch, plot);

        cellLayout->addWidget(label);
        cellLayout->addWidget(plot, 1);
        grid->addWidget(cell, ch / 2, ch % 2);
    }
    return area;
}

QWidget *MainWindow::buildLogPanel()
{
    auto *box = new QGroupBox(QStringLiteral("通信报文"));
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(6, 4, 6, 6);
    auto *top = new QHBoxLayout;
    m_logEnabledCheck = new QCheckBox(QStringLiteral("记录收发报文 (Modbus HEX / USG SCPI)"));
    m_logEnabledCheck->setChecked(true);
    auto *clearLog = new QPushButton(QStringLiteral("清空报文"));
    top->addWidget(m_logEnabledCheck);
    top->addStretch(1);
    top->addWidget(clearLog);
    m_logView = new QPlainTextEdit;
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    m_logView->setFont(QFont(QStringLiteral("Consolas"), 9));
    m_logView->setMinimumHeight(80);
    layout->addLayout(top);
    layout->addWidget(m_logView);
    connect(clearLog, &QPushButton::clicked, m_logView, &QPlainTextEdit::clear);
    return box;
}

void MainWindow::setupPlot(int channel, QCustomPlot *plot)
{
    configurePlotBase(plot, kChannelColors[channel], QStringLiteral("CH%1").arg(channel + 1),
                      QStringLiteral("温度 (℃)"), 0.0, 100.0, windowSeconds());

    auto *line = new QCPItemStraightLine(plot);
    line->setPen(QPen(QColor(220, 0, 0), 1.2, Qt::DashLine));
    line->setSelectable(false);
    line->setClipToAxisRect(true);
    m_thresholdLines[static_cast<size_t>(channel)] = line;

    connect(plot->xAxis, QOverload<const QCPRange &>::of(&QCPAxis::rangeChanged),
            this, &MainWindow::onPlotXRangeChanged);
    connect(plot, &QCustomPlot::mousePress, this, &MainWindow::onUserPlotInteraction);
    connect(plot, &QCustomPlot::mouseWheel, this, &MainWindow::onUserPlotInteraction);
    connect(plot, &QCustomPlot::mouseDoubleClick, this, &MainWindow::resetView);
}

// ================================================================ settings

void MainWindow::restoreWindowGeometry()
{
    QSettings s(QSettings::IniFormat, QSettings::UserScope, kSettingsOrg, kSettingsApp);
    if (s.contains(QStringLiteral("ui/geometry")))
        restoreGeometry(s.value(QStringLiteral("ui/geometry")).toByteArray());
}

void MainWindow::loadSettings()
{
    if (!m_portCombo || m_settingsLoaded)
        return;
    m_settingsLoaded = true;

    QSettings s(QSettings::IniFormat, QSettings::UserScope, kSettingsOrg, kSettingsApp);
    if (s.contains(QStringLiteral("ui/geometry")))
        restoreGeometry(s.value(QStringLiteral("ui/geometry")).toByteArray());

    m_portCombo->setProperty("preferredPort", s.value(QStringLiteral("serial/port")));
    selectComboData(m_baudCombo, s.value(QStringLiteral("serial/baud"), 9600).toInt());
    selectComboData(m_dataBitsCombo, s.value(QStringLiteral("serial/dataBits"), int(QSerialPort::Data8)).toInt());
    selectComboData(m_parityCombo, s.value(QStringLiteral("serial/parity"), int(QSerialPort::NoParity)).toInt());
    selectComboData(m_stopBitsCombo, s.value(QStringLiteral("serial/stopBits"), int(QSerialPort::OneStop)).toInt());
    m_stationSpin->setValue(s.value(QStringLiteral("serial/station"), 1).toInt());
    m_periodSpin->setValue(s.value(QStringLiteral("acq/periodMs"), 1000).toInt());
    m_timeoutSpin->setValue(s.value(QStringLiteral("acq/timeoutMs"), 500).toInt());

    const QSignalBlocker b1(m_thresholdSpin);
    const QSignalBlocker b2(m_alarmEnabledCheck);
    const QSignalBlocker b3(m_windowCombo);
    m_thresholdSpin->setValue(
        s.value(QStringLiteral("alarm/thresholdC"), AlarmMonitor::kDefaultThresholdTenths / 10.0).toDouble());
    m_alarmEnabledCheck->setChecked(s.value(QStringLiteral("alarm/enabled"), true).toBool());
    m_windowCombo->setCurrentIndex(
        qBound(0, s.value(QStringLiteral("view/windowIndex"), 1).toInt(), m_windowCombo->count() - 1));
    m_logEnabledCheck->setChecked(s.value(QStringLiteral("log/enabled"), true).toBool());
    m_lastExportDir = s.value(QStringLiteral("export/lastDir")).toString();

    const QString savedUsgRes = s.value(QStringLiteral("usg/resource")).toString();
    m_usgResourceCombo->setProperty("preferredUsgResource", savedUsgRes);
    if (!savedUsgRes.isEmpty())
        m_usgResourceCombo->setEditText(savedUsgRes);

    const int unitIdx = qBound(0, s.value(QStringLiteral("usg/freqUnitIndex"), 2).toInt(), 3);
    {
        const QSignalBlocker bUnit(m_usgFreqUnitCombo);
        const QSignalBlocker bFreq(m_usgFreqSpin);
        m_usgFreqUnitCombo->setCurrentIndex(unitIdx);
        m_usgFreqUnitIndex = unitIdx;
        configureFreqSpinForUnit(unitIdx);
        const qint64 freqMilliHz = qBound(
            usg::kMinFreqMilliHz,
            s.value(QStringLiteral("usg/targetFreqMilliHz"), QVariant::fromValue(usg::kDefaultFreqMilliHz))
                .toLongLong(),
            usg::kMaxFreqMilliHz);
        syncFreqSpinFromMilliHz(freqMilliHz);
    }

    const double maxLimitDbm = qBound(
        usg::kMinLevelCentiDbm / 100.0,
        s.value(QStringLiteral("usg/maxLevelDbm"), usg::kDefaultMaxLimitCentiDbm / 100.0).toDouble(),
        usg::kMaxLevelCentiDbm / 100.0);
    {
        const QSignalBlocker bMax(m_usgMaxLevelSpin);
        const QSignalBlocker bLvl(m_usgLevelSpin);
        m_usgMaxLevelSpin->setValue(maxLimitDbm);
        m_usgLevelSpin->setMaximum(maxLimitDbm);
        const double targetDbm = qBound(
            usg::kMinLevelCentiDbm / 100.0,
            s.value(QStringLiteral("usg/targetLevelDbm"), usg::kDefaultTargetLevelCentiDbm / 100.0).toDouble(),
            maxLimitDbm);
        m_usgLevelSpin->setValue(targetDbm);
    }
    m_usg->setMaxLevelCentiDbm(qRound(maxLimitDbm * 100.0));
    const QSignalBlocker bAutoOff(m_usgAutoOffCheck);
    m_usgAutoOffCheck->setChecked(s.value(QStringLiteral("usg/autoRfOffOnAlarm"), true).toBool());

    // DAQ settings
    m_daqPortCombo->setProperty("preferredPort", s.value(QStringLiteral("daq/serial/port")));
    selectComboData(m_daqBaudCombo, s.value(QStringLiteral("daq/serial/baud"), 9600).toInt());
    selectComboData(m_daqDataBitsCombo, s.value(QStringLiteral("daq/serial/dataBits"), int(QSerialPort::Data8)).toInt());
    selectComboData(m_daqParityCombo, s.value(QStringLiteral("daq/serial/parity"), int(QSerialPort::NoParity)).toInt());
    selectComboData(m_daqStopBitsCombo, s.value(QStringLiteral("daq/serial/stopBits"), int(QSerialPort::OneStop)).toInt());
    m_daqStationSpin->setValue(qBound(1, s.value(QStringLiteral("daq/serial/station"), 1).toInt(), 255));
    m_daqPeriodSpin->setValue(qBound(50, s.value(QStringLiteral("daq/acq/periodMs"), 1000).toInt(), 60000));
    m_daqTimeoutSpin->setValue(qBound(10, s.value(QStringLiteral("daq/acq/timeoutMs"), 500).toInt(), 10000));
    {
        const QSignalBlocker bMode(m_daqRangeModeCombo);
        selectComboData(m_daqRangeModeCombo, s.value(QStringLiteral("daq/acq/useDeviceRanges"), true).toBool());
    }
    {
        const QSignalBlocker bWin(m_daqWindowCombo);
        m_daqWindowCombo->setCurrentIndex(
            qBound(0, s.value(QStringLiteral("daq/view/windowIndex"), 1).toInt(), m_daqWindowCombo->count() - 1));
    }
    {
        const QSignalBlocker bDaqThresh(m_daqThresholdSpin);
        const QSignalBlocker bDaqAlarmEn(m_daqAlarmEnabledCheck);
        m_daqThresholdSpin->setValue(
            s.value(QStringLiteral("daq/alarm/threshold"), daq::DaqAlarmMonitor::kDefaultThreshold).toDouble());
        m_daqAlarmEnabledCheck->setChecked(s.value(QStringLiteral("daq/alarm/enabled"), true).toBool());
    }
    m_expPrefixEdit->setText(s.value(QStringLiteral("exp/prefix")).toString());

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const daq::ChannelConfig defCfg = daq::defaultChannelConfig(ch);
        daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
        const QString prefix = QStringLiteral("daq/ch%1/").arg(ch);
        cfg.enabled = s.value(prefix + QStringLiteral("enabled"), defCfg.enabled).toBool();
        cfg.showPlot = s.value(prefix + QStringLiteral("showPlot"), defCfg.showPlot).toBool();
        cfg.name = s.value(prefix + QStringLiteral("name"), defCfg.name).toString().trimmed();
        if (cfg.name.isEmpty())
            cfg.name = defCfg.name;
        cfg.manualRangeCode = static_cast<quint16>(
            s.value(prefix + QStringLiteral("manualRangeCode"), defCfg.manualRangeCode).toUInt());
        if (!daq::rangeSpecFromCode(cfg.manualRangeCode).known)
            cfg.manualRangeCode = defCfg.manualRangeCode;
        cfg.scaleK = s.value(prefix + QStringLiteral("scaleK"), defCfg.scaleK).toDouble();
        if (!qIsFinite(cfg.scaleK))
            cfg.scaleK = defCfg.scaleK;
        cfg.offsetB = s.value(prefix + QStringLiteral("offsetB"), defCfg.offsetB).toDouble();
        if (!qIsFinite(cfg.offsetB))
            cfg.offsetB = defCfg.offsetB;
        cfg.customUnit = s.value(prefix + QStringLiteral("customUnit"), defCfg.customUnit).toString().trimmed();
    }
}

void MainWindow::saveSettings() const
{
    QSettings s(QSettings::IniFormat, QSettings::UserScope, kSettingsOrg, kSettingsApp);
    s.setValue(QStringLiteral("ui/geometry"), saveGeometry());
    const QString portName = m_portCombo->currentData().toString();
    if (!portName.isEmpty())
        s.setValue(QStringLiteral("serial/port"), portName);
    s.setValue(QStringLiteral("serial/baud"), m_baudCombo->currentData());
    s.setValue(QStringLiteral("serial/dataBits"), m_dataBitsCombo->currentData());
    s.setValue(QStringLiteral("serial/parity"), m_parityCombo->currentData());
    s.setValue(QStringLiteral("serial/stopBits"), m_stopBitsCombo->currentData());
    s.setValue(QStringLiteral("serial/station"), m_stationSpin->value());
    s.setValue(QStringLiteral("acq/periodMs"), m_periodSpin->value());
    s.setValue(QStringLiteral("acq/timeoutMs"), m_timeoutSpin->value());
    s.setValue(QStringLiteral("alarm/thresholdC"), m_thresholdSpin->value());
    s.setValue(QStringLiteral("alarm/enabled"), m_alarmEnabledCheck->isChecked());
    s.setValue(QStringLiteral("view/windowIndex"), m_windowCombo->currentIndex());
    s.setValue(QStringLiteral("log/enabled"), m_logEnabledCheck->isChecked());
    s.setValue(QStringLiteral("export/lastDir"), m_lastExportDir);
    const QString usgRes = m_usgResourceCombo->currentText().trimmed();
    if (!usgRes.isEmpty())
        s.setValue(QStringLiteral("usg/resource"), usgRes);
    s.setValue(QStringLiteral("usg/freqUnitIndex"), m_usgFreqUnitCombo->currentIndex());
    s.setValue(QStringLiteral("usg/targetFreqMilliHz"), QVariant::fromValue(currentTargetFreqMilliHz()));
    s.setValue(QStringLiteral("usg/targetLevelDbm"), m_usgLevelSpin->value());
    s.setValue(QStringLiteral("usg/maxLevelDbm"), m_usgMaxLevelSpin->value());
    s.setValue(QStringLiteral("usg/autoRfOffOnAlarm"), m_usgAutoOffCheck->isChecked());

    // DAQ settings
    const QString daqPortName = m_daqPortCombo->currentData().toString();
    if (!daqPortName.isEmpty())
        s.setValue(QStringLiteral("daq/serial/port"), daqPortName);
    s.setValue(QStringLiteral("daq/serial/baud"), m_daqBaudCombo->currentData());
    s.setValue(QStringLiteral("daq/serial/dataBits"), m_daqDataBitsCombo->currentData());
    s.setValue(QStringLiteral("daq/serial/parity"), m_daqParityCombo->currentData());
    s.setValue(QStringLiteral("daq/serial/stopBits"), m_daqStopBitsCombo->currentData());
    s.setValue(QStringLiteral("daq/serial/station"), m_daqStationSpin->value());
    s.setValue(QStringLiteral("daq/acq/periodMs"), m_daqPeriodSpin->value());
    s.setValue(QStringLiteral("daq/acq/timeoutMs"), m_daqTimeoutSpin->value());
    s.setValue(QStringLiteral("daq/acq/useDeviceRanges"), m_daqRangeModeCombo->currentData().toBool());
    s.setValue(QStringLiteral("daq/view/windowIndex"), m_daqWindowCombo->currentIndex());
    s.setValue(QStringLiteral("daq/alarm/threshold"), m_daqThresholdSpin->value());
    s.setValue(QStringLiteral("daq/alarm/enabled"), m_daqAlarmEnabledCheck->isChecked());
    s.setValue(QStringLiteral("exp/prefix"), m_expPrefixEdit->text().trimmed());

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
        const QString prefix = QStringLiteral("daq/ch%1/").arg(ch);
        s.setValue(prefix + QStringLiteral("enabled"), cfg.enabled);
        s.setValue(prefix + QStringLiteral("showPlot"), cfg.showPlot);
        s.setValue(prefix + QStringLiteral("name"), cfg.name);
        s.setValue(prefix + QStringLiteral("manualRangeCode"), cfg.manualRangeCode);
        s.setValue(prefix + QStringLiteral("scaleK"), cfg.scaleK);
        s.setValue(prefix + QStringLiteral("offsetB"), cfg.offsetB);
        s.setValue(prefix + QStringLiteral("customUnit"), cfg.customUnit);
    }
}

// ============================================================== connection

void MainWindow::refreshPorts()
{
    const auto ports = QSerialPortInfo::availablePorts();
    auto populate = [&ports](QComboBox *combo) {
        if (!combo)
            return;
        QString preferred = combo->currentData().toString();
        if (preferred.isEmpty())
            preferred = combo->property("preferredPort").toString();

        combo->clear();
        for (const QSerialPortInfo &info : ports) {
            QString text = info.portName();
            if (!info.description().isEmpty())
                text += QStringLiteral(" (%1)").arg(info.description());
            combo->addItem(text, info.portName());
            combo->setItemData(combo->count() - 1, info.systemLocation(), Qt::ToolTipRole);
        }
        if (ports.isEmpty())
            combo->addItem(QStringLiteral("未检测到串口"), QString());
        else
            selectComboData(combo, preferred);
    };

    populate(m_portCombo);
    populate(m_daqPortCombo);
}

void MainWindow::toggleConnection()
{
    if (m_serial->isOpen()) {
        closePort();
        return;
    }
    const QString name = m_portCombo->currentData().toString();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("打开串口"), QStringLiteral("未选择串口，请先刷新并选择端口。"));
        return;
    }
    if (m_daqSerial && m_daqSerial->isOpen() && m_daqSerial->portName() == name) {
        QMessageBox::warning(
            this, QStringLiteral("端口冲突"),
            QStringLiteral("串口 %1 已被 DAQ-41C02 占用。\n请为 NTC 温度模块选择另一个独立串口。").arg(name));
        return;
    }
    m_serial->setPortName(name);
    m_serial->setBaudRate(m_baudCombo->currentData().toInt());
    m_serial->setDataBits(static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentData().toInt()));
    m_serial->setParity(static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt()));
    m_serial->setStopBits(static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt()));
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        QMessageBox::warning(this, QStringLiteral("打开串口失败"),
                             QStringLiteral("无法打开 %1：%2\n\n请确认端口未被其他程序（如旧版上位机）占用。")
                                 .arg(name, m_serial->errorString()));
        updateUiState();
        return;
    }
    appendLog(QStringLiteral("已打开 %1，%2 bps，%3%4%5")
                  .arg(name)
                  .arg(m_baudCombo->currentText())
                  .arg(m_dataBitsCombo->currentText())
                  .arg(m_parityCombo->currentText().left(1) == QStringLiteral("无") ? QStringLiteral("N")
                       : m_parityCombo->currentText().left(1) == QStringLiteral("偶") ? QStringLiteral("E")
                                                                                       : QStringLiteral("O"))
                  .arg(m_stopBitsCombo->currentText()));
    updateUiState();
}

void MainWindow::closePort()
{
    stopAcquisition(QStringLiteral("串口关闭"));
    if (m_serial->isOpen()) {
        m_serial->close();
        appendLog(QStringLiteral("已关闭 %1").arg(m_serial->portName()));
    }
    updateUiState();
}

void MainWindow::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;
    appendLog(QStringLiteral("串口错误 (%1)：%2").arg(int(error)).arg(m_serial->errorString()),
              QColor(200, 0, 0));
    if (error == QSerialPort::ResourceError && m_serial->isOpen()) {
        m_acqErrorHandledInStart = true;
        const QString portName = m_serial->portName();
        stopAcquisition(QStringLiteral("串口连接中断"));
        m_serial->close();
        updateUiState();
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("串口连接中断"),
            QStringLiteral("串口 %1 连接中断（可能已拔出），采集已停止。\n已采集的数据仍保留，可导出。")
                .arg(portName));
    }
}

// ============================================================= acquisition

AcquisitionController::Config MainWindow::currentConfig() const
{
    AcquisitionController::Config cfg;
    cfg.station = static_cast<quint8>(m_stationSpin->value());
    cfg.startRegister = protocol::kDefaultStartRegister;
    cfg.periodMs = m_periodSpin->value();
    cfg.timeoutMs = m_timeoutSpin->value();
    cfg.acceptLegacyBroadcastReply = true; // same as legacy V1.7
    cfg.baudRate = m_baudCombo->currentData().toInt();
    cfg.bitsPerByte = computeBitsPerByte(
        static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentData().toInt()),
        static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt()),
        static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt()));
    return cfg;
}

void MainWindow::toggleAcquisition()
{
    if (m_controller->isRunning()) {
        stopAcquisition(QStringLiteral("用户停止"));
        return;
    }
    if (!m_serial->isOpen())
        return;

    const AcquisitionController::Config cfg = currentConfig();
    QString error;
    if (!AcquisitionController::validateConfig(cfg, &error)) {
        QMessageBox::warning(this, QStringLiteral("参数错误"), error);
        return;
    }

    const bool daqWasRunning = m_daqController->isRunning();
    const bool ntcHadData = !m_history.isEmpty();
    const bool daqHadData = !m_daqHistory.isEmpty();
    bool choseNewExperiment = false;

    if (ntcHadData) {
        const int unexported = unexportedRowCount();
        QMessageBox box(QMessageBox::Question, QStringLiteral("开始采集"),
                        QStringLiteral("当前已有 %1 条历史数据%2。\n\n"
                                       "新实验：清空历史数据和曲线后开始。\n"
                                       "继续追加：保留现有数据，接着记录。")
                            .arg(m_history.size())
                            .arg(unexported > 0 ? QStringLiteral("（其中 %1 条尚未导出）").arg(unexported)
                                                : QStringLiteral("（已全部导出）")),
                        QMessageBox::NoButton, this);
        QPushButton *newButton = box.addButton(QStringLiteral("新实验（清空）"), QMessageBox::DestructiveRole);
        QPushButton *appendButton = box.addButton(QStringLiteral("继续追加"), QMessageBox::AcceptRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(appendButton);
        box.exec();
        if (!m_serial->isOpen() || m_controller->isRunning())
            return;
        if (box.clickedButton() == newButton) {
            choseNewExperiment = true;
            resetData();
        } else if (box.clickedButton() != appendButton) {
            return;
        }
    }

    m_controller->setConfig(cfg);
    m_controller->resetStats();
    m_alarm.reset();
    m_acqErrorHandledInStart = false;
    if (!m_controller->start(&error)) {
        if (!m_acqErrorHandledInStart)
            QMessageBox::warning(this, QStringLiteral("无法开始采集"), error);
        return;
    }
    m_expSession.onAcquisitionStarted(true, false, false, daqWasRunning, choseNewExperiment,
                                      ntcHadData && !choseNewExperiment, daqHadData,
                                      m_history.totalAppended(), m_daqHistory.totalAppended());
    appendLog(QStringLiteral("开始采集：站号 %1，起始寄存器 0x%2，4 路，周期 %3 ms，超时 %4 ms")
                  .arg(cfg.station)
                  .arg(cfg.startRegister, 4, 16, QLatin1Char('0'))
                  .arg(cfg.periodMs)
                  .arg(cfg.timeoutMs));
    m_followCheck->setChecked(true);
    updateUiState();
}

void MainWindow::stopAcquisition(const QString &reason)
{
    if (!m_controller->isRunning())
        return;
    m_controller->stop();
    appendPlotGap(QDateTime::currentMSecsSinceEpoch() / 1000.0);
    replotAll();
    updateAlarmStateLabel();
    appendLog(QStringLiteral("采集停止：%1（历史数据已保留）").arg(reason));
    updateUiState();
}

void MainWindow::onRunningChanged(bool)
{
    updateUiState();
}

void MainWindow::onAcquisitionFailure(const QString &message)
{
    m_acqErrorHandledInStart = true;
    appendLog(message, QColor(200, 0, 0));
    stopAcquisition(message);
    updateUiState();
    showNonModalMessage(QMessageBox::Warning, QStringLiteral("采集错误"), message);
}

void MainWindow::onSample(const Sample &sample)
{
    m_history.append(sample);
    m_expSession.onNtcSampleRecorded();
    m_lastNtcSampleMs = sample.timestampMs;
    updateStatusBarLabels();

    const double key = sample.timestampMs / 1000.0;
    if (!m_hasPlotData)
        m_hasPlotData = true;
    m_lastKey = qMax(m_lastKey, key);

    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t chIdx = static_cast<size_t>(ch);
        const ChannelReading &reading = sample.channels[chIdx];
        QCPGraph *graph = m_plots[chIdx]->graph(0);
        if (reading.isValid()) {
            const double val = reading.celsius();
            graph->addData(key, val);
            if (!m_hasAllTimeRange[chIdx]) {
                m_allTimeMin[chIdx] = val;
                m_allTimeMax[chIdx] = val;
                m_hasAllTimeRange[chIdx] = true;
            } else {
                m_allTimeMin[chIdx] = qMin(m_allTimeMin[chIdx], val);
                m_allTimeMax[chIdx] = qMax(m_allTimeMax[chIdx], val);
            }
            const bool above = m_alarm.isEnabled() && m_alarm.isAbove(reading);
            setChannelDisplay(ch, formatTenths(reading.tenths()) + QStringLiteral(" ℃"),
                              above ? ChannelState::Alarm : ChannelState::Normal);
        } else {
            graph->addData(key, std::numeric_limits<double>::quiet_NaN());
            setChannelDisplay(ch, QStringLiteral("传感器故障"), ChannelState::Fault);
        }
        trimChannelGraph(ch);
    }

    updateMaxLabel(&sample);

    const bool wasInterlockActive = isAnyInterlockActive();
    m_interlock.evaluateSample(sample);
    syncInterlockStateToUsg();
    if (isAnyInterlockActive())
        enforceOverTempInterlock(!wasInterlockActive);

    AlarmEvent event;
    if (m_alarm.evaluate(sample, &event))
        raiseAlarm(event, sample);
    updateAlarmStateLabel();

    updateHistoryLabel();
    updateExperimentUiState();
    updateFollowRange();
    replotAll();
}

void MainWindow::onRequestTimedOut(qint64 timestampMs, int)
{
    const double key = timestampMs / 1000.0;
    appendPlotGap(key);
    m_lastKey = qMax(m_lastKey, key);
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("通信超时"), ChannelState::Stale);
    updateMaxLabel(nullptr);
    appendLog(QStringLiteral("请求超时（%1 ms 内未收到完整应答）").arg(m_controller->config().timeoutMs),
              QColor(230, 120, 0));
    updateFollowRange();
    replotAll();
}

void MainWindow::onDeviceException(quint8 code)
{
    const double key = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    appendPlotGap(key);
    m_lastKey = qMax(m_lastKey, key);
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("设备异常 0x%1").arg(code, 2, 16, QLatin1Char('0')),
                          ChannelState::Stale);
    updateMaxLabel(nullptr);
    appendLog(QStringLiteral("设备返回 Modbus 异常码 0x%1").arg(code, 2, 16, QLatin1Char('0')),
              QColor(200, 0, 0));
    updateFollowRange();
    replotAll();
}

void MainWindow::onBytesSent(const QByteArray &bytes)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("NTC TX → ") + protocol::toHex(bytes), QColor(0, 70, 200));
}

void MainWindow::onBytesReceived(const QByteArray &bytes)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("NTC RX ← ") + protocol::toHex(bytes), QColor(0, 120, 0));
}

void MainWindow::updateStats()
{
    updateStatusBarLabels();
}

// ==================================================================== data

void MainWindow::resetData()
{
    m_history.clear();
    m_expSession.onNtcCleared();
    m_exportedTotalAppended = 0;
    clearPlots();
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("--"), ChannelState::Idle);
    updateMaxLabel(nullptr);
    m_alarm.reset();
    onThresholdChanged();
    updateHistoryLabel();
    updateExperimentUiState();
    appendLog(QStringLiteral("历史数据已清空，开始新实验"));
}

void MainWindow::clearData()
{
    if (m_history.isEmpty() && !m_hasPlotData)
        return;
    if (hasUnexportedData()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("清空数据"),
            QStringLiteral("有 %1 条数据尚未导出，清空后无法恢复。确定清空？").arg(unexportedRowCount()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }
    resetData();
    replotAll();
}

int MainWindow::unexportedRowCount() const
{
    const quint64 total = m_history.totalAppended();
    const quint64 exported = qMin(total, m_exportedTotalAppended);
    return static_cast<int>(qMin<quint64>(static_cast<quint64>(m_history.size()), total - exported));
}

bool MainWindow::hasUnexportedData() const
{
    return unexportedRowCount() > 0;
}

void MainWindow::updateHistoryLabel()
{
    const int total = m_history.size();
    if (total == 0) {
        m_historyLabel->setText(QStringLiteral("历史记录：0 条"));
    } else {
        const int unexported = unexportedRowCount();
        const int exportedInWindow = total - unexported;
        QString text = QStringLiteral("历史记录：%1 条（已导出 %2 条）\n起始：%3")
                           .arg(total)
                           .arg(exportedInWindow)
                           .arg(formatLocalTime(m_history.at(0).timestampMs));
        if (m_history.droppedSamples() > 0) {
            text += QStringLiteral("\n已滚动淘汰最旧 %1 条（内存上限 %2 条）")
                        .arg(m_history.droppedSamples())
                        .arg(m_history.maxSamples());
        }
        m_historyLabel->setText(text);
    }
    m_exportButton->setEnabled(!isAnyExportRunning() && total > 0);
}

void MainWindow::exportCsv()
{
    if (isAnyExportRunning())
        return;
    if (m_history.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出 CSV"), QStringLiteral("当前没有可导出的数据。"));
        return;
    }
    QString dir = m_lastExportDir;
    if (dir.isEmpty() || !QDir(dir).exists())
        dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString suggested = QDir(dir).filePath(
        QStringLiteral("NTC_%1.csv").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 CSV"), suggested,
                                                QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
        path += QStringLiteral(".csv");
    m_lastExportDir = QFileInfo(path).absolutePath();

    // Snapshot taken now; acquisition keeps appending to the live history.
    const QVector<Sample> snapshot = m_history.snapshot();
    const quint64 session = m_history.sessionId();
    const quint64 totalAppended = m_history.totalAppended();
    m_exportWatcher.setFuture(QtConcurrent::run([path, snapshot, session, totalAppended]() {
        ExportResult result;
        result.path = path;
        result.rows = snapshot.size();
        result.sessionId = session;
        result.totalAppended = totalAppended;
        result.ok = csv::write(path, snapshot, &result.error);
        return result;
    }));
    appendLog(QStringLiteral("NTC 开始导出 %1 条记录 → %2").arg(snapshot.size()).arg(QDir::toNativeSeparators(path)));
    updateHistoryLabel();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
}

void MainWindow::onExportFinished()
{
    const ExportResult r = m_exportWatcher.result();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
    if (r.ok) {
        if (r.sessionId == m_history.sessionId())
            m_exportedTotalAppended = qMax(m_exportedTotalAppended, r.totalAppended);
        updateHistoryLabel();
        const QString msg = QStringLiteral("NTC 已导出 %1 条记录：%2").arg(r.rows).arg(QDir::toNativeSeparators(r.path));
        appendLog(msg);
        statusBar()->showMessage(msg, 10000);
        showNonModalMessage(QMessageBox::Information, QStringLiteral("导出完成"), msg);
    } else {
        updateHistoryLabel();
        appendLog(QStringLiteral("NTC 导出失败：%1").arg(r.error), QColor(200, 0, 0));
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("导出失败"),
            QStringLiteral("导出失败：%1\n\n文件：%2\n\n可能文件正被 Excel 等程序打开。"
                           "内存中的数据未受影响，可关闭文件后重新导出。")
                .arg(r.error, QDir::toNativeSeparators(r.path)));
    }
}

// =================================================================== alarm

void MainWindow::updateAlarmStateLabel()
{
    if (m_alarm.isEnabled() && m_alarm.isLatched()) {
        m_alarmStateLabel->setText(QStringLiteral("<b style='color:#b71c1c'>超温中</b>"));
    } else if (m_interlock.isActive()) {
        QStringList chNames;
        for (int ch : m_interlock.latchedChannels())
            chNames << QStringLiteral("CH%1").arg(ch + 1);
        m_alarmStateLabel->setText(
            QStringLiteral("<b style='color:#b71c1c'>超温联锁中 (%1)</b>").arg(chNames.join(QStringLiteral("/"))));
    } else if (!m_alarm.isEnabled()) {
        m_alarmStateLabel->setText(QStringLiteral("<span style='color:#757575'>告警已关闭</span>"));
    } else {
        m_alarmStateLabel->setText(QStringLiteral("<span style='color:#1b5e20'>正常</span>"));
    }
}

QString MainWindow::buildInterlockReason() const
{
    QStringList parts;
    int maxTenths = 0;
    int maxCh = -1;
    if (m_interlock.maxLatchedInfo(&maxTenths, &maxCh)) {
        parts << QStringLiteral("NTC CH%1 %2 ℃ > %3 ℃")
                     .arg(maxCh + 1)
                     .arg(formatTenths(maxTenths))
                     .arg(formatTenths(m_interlock.thresholdTenths()));
    }
    double daqMax = 0.0;
    int daqCh = -1;
    QString daqName;
    QString daqUnit;
    if (m_daqInterlock.maxLatchedInfo(&daqMax, &daqCh, &daqName, &daqUnit)) {
        QString chLabel = QStringLiteral("IN%1").arg(daqCh);
        if (!daqName.isEmpty() && daqName != chLabel)
            chLabel += QStringLiteral(" (%1)").arg(daqName);
        const QString valText = daqUnit.isEmpty()
            ? QString::number(daqMax, 'g', 6)
            : QStringLiteral("%1 %2").arg(QString::number(daqMax, 'g', 6), daqUnit);
        parts << QStringLiteral("DAQ %1 %2 > %3")
                     .arg(chLabel, valText, QString::number(m_daqInterlock.threshold(), 'g', 6));
    }
    if (!parts.isEmpty())
        return parts.join(QStringLiteral("；")) + QStringLiteral("，已触发超限自动关断 RF Out");
    return QStringLiteral("当前处于超限联锁状态，已触发自动关断 RF Out");
}

bool MainWindow::isAnyInterlockActive() const
{
    return m_interlock.isActive() || m_daqInterlock.isActive();
}

void MainWindow::enforceOverTempInterlock(bool newlyActive)
{
    syncInterlockStateToUsg();
    if (!m_usgAutoOffCheck->isChecked() || !m_usg->isConnected())
        return;

    const usg::UsgController::State st = m_usg->state();
    const bool pendingOn = m_usg->hasPendingRfOn();
    if (newlyActive || pendingOn || !st.hasRfOutput || st.rfOutputOn || st.rfStateUnknown)
        requestInterlockRfOff(newlyActive || pendingOn);
}

void MainWindow::syncInterlockStateToUsg()
{
    const bool blocked = m_usgAutoOffCheck && m_usgAutoOffCheck->isChecked() && isAnyInterlockActive();
    if (m_usg)
        m_usg->setRfOnBlocked(blocked);

    const bool shouldWatch = blocked && m_usg && m_usg->isConnected() && !m_closePromptOpen;
    if (m_usgInterlockWatchTimer) {
        if (shouldWatch) {
            if (m_usgInterlockWatchTimer->interval() != m_interlockVerifyIntervalMs)
                m_usgInterlockWatchTimer->setInterval(m_interlockVerifyIntervalMs);
            if (!m_usgInterlockWatchTimer->isActive())
                m_usgInterlockWatchTimer->start();
        } else if (m_usgInterlockWatchTimer->isActive()) {
            m_usgInterlockWatchTimer->stop();
        }
    }

    if (!blocked || !m_usg || !m_usg->isConnected())
        resetInterlockOffFaultState(!blocked);
}

void MainWindow::requestInterlockRfOff(bool immediate)
{
    if (!m_usgAutoOffCheck || !m_usgAutoOffCheck->isChecked() || !m_usg || !m_usg->isConnected())
        return;
    if (!immediate && m_interlockOffRetryTimer.isValid()
        && m_interlockOffRetryTimer.elapsed() < m_interlockOffRetryIntervalMs) {
        return;
    }
    m_interlockOffRetryTimer.restart();
    m_usg->emergencyRfOff(buildInterlockReason());
}

void MainWindow::resetInterlockOffFaultState(bool closeDialog)
{
    m_interlockOffFailureActive = false;
    m_interlockOffFailureCount = 0;
    m_interlockOffRetryTimer.invalidate();
    if (closeDialog && m_usgInterlockFaultBox)
        m_usgInterlockFaultBox->close();
}

void MainWindow::onUsgInterlockWatchTimeout()
{
    if (m_closePromptOpen || !isAnyInterlockActive() || !m_usgAutoOffCheck->isChecked()
        || !m_usg || !m_usg->isConnected()) {
        if (m_usgInterlockWatchTimer)
            m_usgInterlockWatchTimer->stop();
        return;
    }
    if (m_usg->isBusy())
        return;

    const usg::UsgController::State st = m_usg->state();
    if (!st.hasRfOutput || st.rfOutputOn || st.rfStateUnknown)
        requestInterlockRfOff(false);
    else
        m_usg->verifyRfOutputStatus();
}

void MainWindow::onThresholdChanged()
{
    const int newThresholdTenths = qRound(m_thresholdSpin->value() * 10.0);
    m_alarm.setThresholdTenths(newThresholdTenths);
    m_alarm.setEnabled(m_alarmEnabledCheck->isChecked());

    const bool wasNtcInterlockActive = m_interlock.isActive();
    const bool wasAnyInterlockActive = isAnyInterlockActive();
    m_interlock.setThresholdTenths(newThresholdTenths);
    const bool ntcNewlyActive = !wasNtcInterlockActive && m_interlock.isActive();
    const bool anyNewlyActive = !wasAnyInterlockActive && isAnyInterlockActive();

    syncInterlockStateToUsg();
    if (isAnyInterlockActive())
        enforceOverTempInterlock(anyNewlyActive);

    if (ntcNewlyActive && m_alarm.isEnabled()) {
        AlarmEvent ev;
        Sample snap;
        if (m_interlock.buildAlarmEvent(&ev, &snap, true)) {
            m_alarm.latch();
            raiseAlarm(ev, snap);
        }
    }

    updateAlarmStateLabel();
    updateThresholdLines();
    updateStatusBarLabels();
}

void MainWindow::updateThresholdLines()
{
    const double value = m_alarm.thresholdTenths() / 10.0;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        QCPItemStraightLine *line = m_thresholdLines[static_cast<size_t>(ch)];
        if (!line)
            continue;
        line->point1->setCoords(0.0, value);
        line->point2->setCoords(1.0, value);
        line->setVisible(m_alarm.isEnabled());
    }
    replotAll();
}

void MainWindow::raiseAlarm(const AlarmEvent &event, const Sample &sample)
{
    QStringList exceeded;
    for (int ch : event.exceededChannels) {
        exceeded << QStringLiteral("CH%1 %2 ℃")
                        .arg(ch + 1)
                        .arg(formatTenths(sample.channels[static_cast<size_t>(ch)].tenths()));
    }
    const QString triggerLine = event.triggeredByThresholdChange
        ? QStringLiteral("触发方式：阈值变更触发（基于已有最新有效读数）\n")
        : QString();
    const QString timeLabel = event.triggeredByThresholdChange
        ? QStringLiteral("原读数采样时间：%1\n")
        : QStringLiteral("时间：%1\n");
    const QString text =
        QStringLiteral("检测到温度超过阈值！\n\n"
                       "%1%2"
                       "超限通道：%3\n"
                       "最大温度：CH%4  %5 ℃\n"
                       "告警阈值：%6 ℃（严格大于时触发）\n\n"
                       "温度回落到阈值及以下后，再次超限会重新提醒。")
            .arg(triggerLine)
            .arg(timeLabel.arg(formatLocalTime(event.timestampMs)))
            .arg(exceeded.join(QStringLiteral("，")))
            .arg(event.maxChannel + 1)
            .arg(formatTenths(event.maxTenths))
            .arg(formatTenths(event.thresholdTenths));

    if (!m_alarmBox) {
        m_alarmBox = new QDialog(this);
        m_alarmBox->setAttribute(Qt::WA_DeleteOnClose);
        m_alarmBox->setWindowTitle(QStringLiteral("温度超限警告"));
        m_alarmBox->setWindowModality(Qt::NonModal);
        m_alarmBox->setModal(false);

        auto *layout = new QVBoxLayout(m_alarmBox);
        auto *body = new QHBoxLayout;
        auto *iconLabel = new QLabel;
        const int iconSize = style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, m_alarmBox);
        iconLabel->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning, nullptr, m_alarmBox)
                                 .pixmap(iconSize, iconSize));
        iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

        m_alarmDialogLabel = new QLabel(text);
        m_alarmDialogLabel->setWordWrap(true);
        m_alarmDialogLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_alarmDialogLabel->setMinimumWidth(340);

        body->addWidget(iconLabel);
        body->addSpacing(12);
        body->addWidget(m_alarmDialogLabel, 1);
        layout->addLayout(body);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
        connect(buttons, &QDialogButtonBox::accepted, m_alarmBox, &QDialog::accept);
        layout->addWidget(buttons);
        m_alarmBox->show();
    } else if (m_alarmDialogLabel) {
        m_alarmDialogLabel->setText(text); // reuse the open box instead of stacking windows
        if (m_alarmBox->isMinimized())
            m_alarmBox->setWindowState(m_alarmBox->windowState() & ~Qt::WindowMinimized);
        if (!m_alarmBox->isVisible())
            m_alarmBox->show();
    }
    m_alarmBox->raise();
    m_alarmBox->activateWindow();
    QApplication::beep();
    appendLog(QStringLiteral("温度超限%1：%2，阈值 %3 ℃")
                  .arg(event.triggeredByThresholdChange ? QStringLiteral("（阈值变更触发）") : QString())
                  .arg(exceeded.join(QStringLiteral("，")))
                  .arg(formatTenths(event.thresholdTenths)),
              QColor(200, 0, 0));
}

void MainWindow::showNonModalMessage(QMessageBox::Icon icon, const QString &title, const QString &text)
{
    auto *dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(title);
    dlg->setWindowModality(Qt::NonModal);
    dlg->setModal(false);

    auto *layout = new QVBoxLayout(dlg);
    auto *body = new QHBoxLayout;

    QStyle::StandardPixmap sp = QStyle::SP_MessageBoxInformation;
    if (icon == QMessageBox::Warning)
        sp = QStyle::SP_MessageBoxWarning;
    else if (icon == QMessageBox::Critical)
        sp = QStyle::SP_MessageBoxCritical;
    else if (icon == QMessageBox::Question)
        sp = QStyle::SP_MessageBoxQuestion;

    auto *iconLabel = new QLabel;
    const int iconSize = style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, dlg);
    iconLabel->setPixmap(style()->standardIcon(sp, nullptr, dlg).pixmap(iconSize, iconSize));
    iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    auto *msgLabel = new QLabel(text);
    msgLabel->setWordWrap(true);
    msgLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    msgLabel->setMinimumWidth(300);

    body->addWidget(iconLabel);
    body->addSpacing(12);
    body->addWidget(msgLabel, 1);
    layout->addLayout(body);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
    layout->addWidget(buttons);

    dlg->show();
    dlg->raise();
}

void MainWindow::updateMaxLabel(const Sample *sample)
{
    int maxTenths = 0;
    int maxChannel = -1;
    if (sample && AlarmMonitor::maxValid(*sample, &maxTenths, &maxChannel))
        m_maxLabel->setText(QStringLiteral("CH%1  %2 ℃").arg(maxChannel + 1).arg(formatTenths(maxTenths)));
    else
        m_maxLabel->setText(QStringLiteral("--"));
}

// =================================================================== plots

void MainWindow::setChannelDisplay(int channel, const QString &value, ChannelState state)
{
    QLabel *label = m_channelLabels[static_cast<size_t>(channel)];
    if (!label)
        return;
    const char *style = "";
    switch (state) {
    case ChannelState::Idle:
        style = "background:#eceff1; color:#546e7a;";
        break;
    case ChannelState::Normal:
        style = "background:#e8f5e9; color:#1b5e20;";
        break;
    case ChannelState::Alarm:
        style = "background:#ffcdd2; color:#b71c1c;";
        break;
    case ChannelState::Fault:
        style = "background:#e0e0e0; color:#424242;";
        break;
    case ChannelState::Stale:
        style = "background:#fff3e0; color:#e65100;";
        break;
    }
    label->setStyleSheet(QStringLiteral("QLabel { %1 border-radius:3px; }").arg(QLatin1String(style)));
    label->setText(QStringLiteral("通道 %1    %2").arg(channel + 1).arg(value));
}

void MainWindow::trimChannelGraph(int channel)
{
    QCPGraph *graph = m_plots[static_cast<size_t>(channel)]->graph(0);
    const int count = graph->dataCount();
    if (count <= kMaxPlotPointsPerChannel)
        return;
    const auto data = graph->data();
    const int excess = count - kMaxPlotPointsPerChannel;
    const double cutoffKey = (data->constBegin() + excess)->key;
    data->removeBefore(cutoffKey);
    while (graph->dataCount() > kMaxPlotPointsPerChannel && !data->isEmpty()) {
        const int prevCount = graph->dataCount();
        data->remove(data->constBegin()->key);
        if (graph->dataCount() == prevCount)
            break;
    }
    m_allTimeRangeDirty[static_cast<size_t>(channel)] = true;
}

void MainWindow::recomputeAllTimeRange(int channel)
{
    const size_t chIdx = static_cast<size_t>(channel);
    const auto data = m_plots[chIdx]->graph(0)->data();
    bool found = false;
    double lo = 0.0;
    double hi = 0.0;
    for (auto it = data->constBegin(); it != data->constEnd(); ++it) {
        if (qIsNaN(it->value))
            continue;
        if (!found) {
            lo = hi = it->value;
            found = true;
        } else {
            lo = qMin(lo, it->value);
            hi = qMax(hi, it->value);
        }
    }
    m_hasAllTimeRange[chIdx] = found;
    m_allTimeMin[chIdx] = lo;
    m_allTimeMax[chIdx] = hi;
    m_allTimeRangeDirty[chIdx] = false;
}

void MainWindow::appendPlotGap(double key)
{
    if (!m_hasPlotData)
        return;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        QCPGraph *graph = m_plots[static_cast<size_t>(ch)]->graph(0);
        const auto data = graph->data();
        if (!data->isEmpty() && qIsNaN((data->constEnd() - 1)->value))
            continue;
        graph->addData(key, std::numeric_limits<double>::quiet_NaN());
        trimChannelGraph(ch);
    }
}

void MainWindow::clearPlots()
{
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t chIdx = static_cast<size_t>(ch);
        m_plots[chIdx]->graph(0)->data()->clear();
        m_allTimeMin[chIdx] = 0.0;
        m_allTimeMax[chIdx] = 0.0;
        m_hasAllTimeRange[chIdx] = false;
        m_allTimeRangeDirty[chIdx] = false;
    }
    m_hasPlotData = false;
    m_lastKey = 0.0;
}

double MainWindow::windowSeconds() const
{
    return m_windowCombo ? m_windowCombo->currentData().toDouble() : 300.0;
}

void MainWindow::updateFollowRange()
{
    if (!m_followCheck->isChecked() || !m_hasPlotData)
        return;

    const double upper = m_lastKey;
    double lower;
    const double window = windowSeconds();
    if (window > 0.0) {
        lower = upper - window;
    } else {
        const auto data = m_plots[0]->graph(0)->data();
        lower = data->isEmpty() ? upper - 60.0 : data->constBegin()->key;
        if (upper - lower < 10.0)
            lower = upper - 10.0;
    }
    const double margin = qMax(1.0, (upper - lower) * 0.02);

    m_syncingRange = true;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t chIdx = static_cast<size_t>(ch);
        QCustomPlot *plot = m_plots[chIdx];
        plot->xAxis->setRange(lower, upper + margin);

        // Auto-scale Y on visible, finite values (NaN gaps skipped).
        bool found = false;
        double lo = 0.0;
        double hi = 0.0;
        if (window <= 0.0) {
            if (m_allTimeRangeDirty[chIdx])
                recomputeAllTimeRange(ch);
            if (m_hasAllTimeRange[chIdx]) {
                lo = m_allTimeMin[chIdx];
                hi = m_allTimeMax[chIdx];
                found = true;
            }
        } else {
            const auto data = plot->graph(0)->data();
            for (auto it = data->findBegin(lower, false); it != data->constEnd() && it->key <= upper; ++it) {
                if (qIsNaN(it->value))
                    continue;
                if (!found) {
                    lo = hi = it->value;
                    found = true;
                } else {
                    lo = qMin(lo, it->value);
                    hi = qMax(hi, it->value);
                }
            }
        }
        if (found) {
            const double span = qMax(hi - lo, 1.0);
            const double mid = (hi + lo) / 2.0;
            const double half = span / 2.0 * 1.25;
            plot->yAxis->setRange(mid - half, mid + half);
        }
    }
    m_syncingRange = false;
}

void MainWindow::onPlotXRangeChanged(const QCPRange &range)
{
    if (m_syncingRange)
        return;
    auto *source = qobject_cast<QCPAxis *>(sender());
    m_syncingRange = true;
    for (QCustomPlot *plot : m_plots) {
        if (plot->xAxis != source) {
            plot->xAxis->setRange(range);
            plot->replot(QCustomPlot::rpQueuedReplot);
        }
    }
    m_syncingRange = false;
}

void MainWindow::onUserPlotInteraction()
{
    if (m_followCheck->isChecked())
        m_followCheck->setChecked(false);
}

void MainWindow::resetView()
{
    if (!m_followCheck->isChecked())
        m_followCheck->setChecked(true); // triggers update via toggled()
    else {
        updateFollowRange();
        replotAll();
    }
}

void MainWindow::replotAll()
{
    for (QCustomPlot *plot : m_plots) {
        if (plot)
            plot->replot(QCustomPlot::rpQueuedReplot);
    }
}

// ====================================================================== ui

void MainWindow::updateUiState()
{
    const bool open = m_serial->isOpen();
    const bool running = m_controller->isRunning();
    const bool exporting = isAnyExportRunning();

    for (QWidget *w : {static_cast<QWidget *>(m_portCombo), static_cast<QWidget *>(m_refreshPortsButton),
                       static_cast<QWidget *>(m_baudCombo), static_cast<QWidget *>(m_dataBitsCombo),
                       static_cast<QWidget *>(m_parityCombo), static_cast<QWidget *>(m_stopBitsCombo)})
        w->setEnabled(!open);
    m_stationSpin->setEnabled(!running);
    m_periodSpin->setEnabled(!running);
    m_timeoutSpin->setEnabled(!running);

    m_connectButton->setText(open ? QStringLiteral("关闭串口") : QStringLiteral("打开串口"));
    m_startButton->setEnabled(open);
    m_startButton->setText(running ? QStringLiteral("停止采集") : QStringLiteral("开始采集"));
    m_exportButton->setText(m_exportWatcher.isRunning() || m_batchExportWatcher.isRunning()
                                ? QStringLiteral("正在导出…")
                                : QStringLiteral("导出 CSV"));
    m_exportButton->setEnabled(!exporting && !m_history.isEmpty());

    updateStatusBarLabels();
    updateExperimentUiState();
}

void MainWindow::appendLog(const QString &text, const QColor &color)
{
    const QString line = QStringLiteral("[%1] %2")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")))
                             .arg(text.toHtmlEscaped());
    if (color.isValid())
        m_logView->appendHtml(QStringLiteral("<span style='color:%1'>%2</span>").arg(color.name(), line));
    else
        m_logView->appendHtml(line);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_closePromptOpen) {
        event->ignore();
        return;
    }
    if (isAnyExportRunning()) {
        QMessageBox::information(this, QStringLiteral("请稍候"), QStringLiteral("CSV 正在导出，请等待完成后再退出。"));
        event->ignore();
        return;
    }

    m_closePromptOpen = true;
    if (m_usgInterlockWatchTimer)
        m_usgInterlockWatchTimer->stop();
    struct ClosePromptGuard
    {
        MainWindow *self;
        bool &flag;
        ~ClosePromptGuard()
        {
            flag = false;
            if (self)
                self->syncInterlockStateToUsg();
        }
    } closeGuard{this, m_closePromptOpen};

    if (m_usg)
        m_usg->settlePendingDeviceJobs();

    const usg::UsgController::State usgState = m_usg ? m_usg->state() : usg::UsgController::State();
    const bool rfKnownOn = usgState.connected && usgState.hasRfOutput && usgState.rfOutputOn;
    const bool rfConnectedUnknown = usgState.connected && (!usgState.hasRfOutput || usgState.rfStateUnknown);
    const bool rfDisconnectedUnknown = !usgState.connected && usgState.rfStateUnknown;
    const bool ntcRunning = m_controller->isRunning();
    const bool daqRunning = m_daqController->isRunning();
    const bool ntcUnexported = hasUnexportedData();
    const bool daqUnexported = hasUnexportedDaqData();

    auto appendCommonWarnings = [&](QString &text) {
        if (ntcRunning)
            text += QStringLiteral("NTC 温度采集仍在进行。\n");
        if (daqRunning)
            text += QStringLiteral("DAQ 模拟量采集仍在进行。\n");
        if (ntcUnexported)
            text += QStringLiteral("NTC 有 %1 条数据尚未导出，退出后将丢失。\n").arg(unexportedRowCount());
        if (daqUnexported)
            text += QStringLiteral("DAQ 有 %1 帧数据尚未导出，退出后将丢失。\n").arg(unexportedDaqRowCount());
    };

    if (rfKnownOn || rfConnectedUnknown) {
        QString text = rfKnownOn
            ? QStringLiteral("USG3045M 的 RF Out 仍处于开启状态。\n")
            : QStringLiteral("USG3045M 已连接，但当前 RF Out 状态未知（无法确认已关闭）。\n");
        appendCommonWarnings(text);
        text += QStringLiteral("\n建议在退出前关闭射频输出并确认状态，是否继续退出？");

        QMessageBox box(QMessageBox::Warning, QStringLiteral("退出确认"), text, QMessageBox::NoButton, this);
        QPushButton *offAndExit = box.addButton(QStringLiteral("关闭 RF 并退出"), QMessageBox::AcceptRole);
        QPushButton *keepAndExit = box.addButton(QStringLiteral("保持 RF 并退出"), QMessageBox::DestructiveRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(offAndExit);
        box.exec();

        if (isAnyExportRunning()) {
            event->ignore();
            return;
        }
        if (box.clickedButton() == offAndExit) {
            const usg::RfOffResult offRes = m_usg->turnOffRfBlocking();
            if (!offRes.confirmedOff) {
                const bool stillConfirmedOn = offRes.hasRfOutput && offRes.rfOutputOn;
                const QString title = stillConfirmedOn
                    ? QStringLiteral("关闭 RF 失败 — 仪器仍在输出")
                    : QStringLiteral("关闭 RF 失败 — RF 状态未知");
                QString failText = stillConfirmedOn
                    ? QStringLiteral("尝试关闭 USG3045M 的 RF Out 失败，仪器回读仍为 ON！\n\n")
                    : QStringLiteral("尝试关闭 USG3045M 的 RF Out 失败，当前 RF 状态未知！\n\n");
                if (!offRes.error.isEmpty())
                    failText += QStringLiteral("原因：%1\n\n").arg(offRes.error);
                failText += QStringLiteral("请立即检查信号源面板确认射频输出状态。是否仍要退出程序？");

                QMessageBox failBox(QMessageBox::Critical, title, failText, QMessageBox::NoButton, this);
                QPushButton *cancelExit = failBox.addButton(QStringLiteral("取消退出"), QMessageBox::RejectRole);
                QPushButton *forceExit = failBox.addButton(QStringLiteral("仍要退出"), QMessageBox::DestructiveRole);
                failBox.setDefaultButton(cancelExit);
                failBox.exec();
                if (failBox.clickedButton() != forceExit || isAnyExportRunning()) {
                    event->ignore();
                    return;
                }
            }
        } else if (box.clickedButton() != keepAndExit) {
            event->ignore();
            return;
        }
    } else if (rfDisconnectedUnknown) {
        QString text = QStringLiteral("USG3045M 上次关闭 RF Out 未确认成功，当前 RF 状态未知！\n"
                                      "仪器可能仍处于射频输出状态，请检查信号源面板。\n\n");
        appendCommonWarnings(text);
        text += QStringLiteral("\n是否仍要退出程序？");

        QMessageBox box(QMessageBox::Warning, QStringLiteral("RF 状态未知"), text, QMessageBox::NoButton, this);
        QPushButton *cancelExit = box.addButton(QStringLiteral("取消退出"), QMessageBox::RejectRole);
        QPushButton *forceExit = box.addButton(QStringLiteral("仍要退出"), QMessageBox::DestructiveRole);
        box.setDefaultButton(cancelExit);
        box.exec();
        if (box.clickedButton() != forceExit || isAnyExportRunning()) {
            event->ignore();
            return;
        }
    } else if (ntcRunning || daqRunning || ntcUnexported || daqUnexported) {
        QString text;
        appendCommonWarnings(text);
        text += QStringLiteral("\n确定退出？");
        const auto ans = QMessageBox::question(this, QStringLiteral("退出"), text,
                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ans != QMessageBox::Yes || isAnyExportRunning()) {
            event->ignore();
            return;
        }
    }

    m_controller->stop();
    if (m_serial->isOpen())
        m_serial->close();
    m_daqController->stop();
    if (m_daqSerial->isOpen())
        m_daqSerial->close();
    if (m_usg)
        m_usg->shutdown(false);
    saveSettings();
    event->accept();
}

// =========================================================== USG3045M RF

void MainWindow::configureFreqSpinForUnit(int unitIndex)
{
    switch (unitIndex) {
    case 0: // Hz
        m_usgFreqSpin->setDecimals(3);
        m_usgFreqSpin->setRange(9000.0, 4500000000.0);
        m_usgFreqSpin->setSingleStep(1000.0);
        break;
    case 1: // kHz
        m_usgFreqSpin->setDecimals(6);
        m_usgFreqSpin->setRange(9.0, 4500000.0);
        m_usgFreqSpin->setSingleStep(100.0);
        break;
    case 2: // MHz
        m_usgFreqSpin->setDecimals(6);
        m_usgFreqSpin->setRange(0.009, 4500.0);
        m_usgFreqSpin->setSingleStep(1.0);
        break;
    case 3: // GHz
        m_usgFreqSpin->setDecimals(6);
        m_usgFreqSpin->setRange(0.000009, 4.5);
        m_usgFreqSpin->setSingleStep(0.1);
        break;
    default:
        break;
    }
}

void MainWindow::syncFreqSpinFromMilliHz(qint64 milliHz)
{
    const qint64 clamped = qBound(usg::kMinFreqMilliHz, milliHz, usg::kMaxFreqMilliHz);
    m_usgTargetFreqMilliHz = clamped;
    const double scaled = static_cast<double>(clamped) / static_cast<double>(freqUnitScaleMilliHz(m_usgFreqUnitIndex));
    const QSignalBlocker blocker(m_usgFreqSpin);
    m_usgFreqSpin->setValue(scaled);
}

qint64 MainWindow::currentTargetFreqMilliHz() const
{
    return m_usgTargetFreqMilliHz;
}

void MainWindow::onUsgFreqSpinEdited(double value)
{
    const qint64 scale = freqUnitScaleMilliHz(m_usgFreqUnitIndex);
    const qint64 raw = qRound64(value * static_cast<double>(scale));
    m_usgTargetFreqMilliHz = qBound(usg::kMinFreqMilliHz, raw, usg::kMaxFreqMilliHz);
}

void MainWindow::onUsgFreqUnitChanged(int newIndex)
{
    const qint64 milliHz = m_usgTargetFreqMilliHz;
    m_usgFreqUnitIndex = newIndex;
    const QSignalBlocker blocker(m_usgFreqSpin);
    configureFreqSpinForUnit(newIndex);
    m_usgFreqSpin->setValue(static_cast<double>(milliHz) / static_cast<double>(freqUnitScaleMilliHz(newIndex)));
}

void MainWindow::onUsgMaxLevelChanged(double value)
{
    const qint32 limitCenti = qRound(value * 100.0);
    m_usg->setMaxLevelCentiDbm(limitCenti);
    m_usgLevelSpin->setMaximum(value);
    updateUsgUiState();
}

void MainWindow::onUsgAutoOffToggled(bool checked)
{
    syncInterlockStateToUsg();
    if (checked && isAnyInterlockActive() && m_usg->isConnected()) {
        const usg::UsgController::State st = m_usg->state();
        if (!st.hasRfOutput || st.rfOutputOn || st.rfStateUnknown || m_usg->hasPendingRfOn())
            requestInterlockRfOff(true);
    }
}

void MainWindow::refreshUsgResources()
{
    m_usg->refreshResources();
}

void MainWindow::toggleUsgConnection()
{
    if (m_usg->isConnected()) {
        const usg::UsgController::State st = m_usg->state();
        bool turnOffRf = false;
        if (st.rfOutputOn || !st.hasRfOutput || st.rfStateUnknown) {
            const QString msg = st.rfOutputOn
                ? QStringLiteral("USG3045M 的 RF Out 当前处于开启状态，断开前是否关闭射频输出？")
                : QStringLiteral("USG3045M 的 RF Out 状态当前未知，断开前是否先尝试关闭射频输出？");
            QMessageBox box(QMessageBox::Question, QStringLiteral("断开信号源"), msg, QMessageBox::NoButton, this);
            QPushButton *offBtn = box.addButton(QStringLiteral("关闭 RF 并断开"), QMessageBox::AcceptRole);
            QPushButton *keepBtn = box.addButton(QStringLiteral("保持输出并断开"), QMessageBox::DestructiveRole);
            box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
            box.setDefaultButton(offBtn);
            box.exec();
            if (!m_usg->isConnected())
                return;
            if (box.clickedButton() == offBtn)
                turnOffRf = true;
            else if (box.clickedButton() != keepBtn)
                return;
        }
        m_usg->disconnectDevice(turnOffRf);
        return;
    }

    const QString resource = m_usgResourceCombo->currentText().trimmed();
    m_usg->connectDevice(resource);
}

void MainWindow::syncUsgStatus()
{
    m_usg->syncStatus();
}

void MainWindow::applyUsgFrequency()
{
    m_usg->setFrequencyMilliHz(currentTargetFreqMilliHz());
}

void MainWindow::applyUsgLevel()
{
    const qint32 centiDbm = qRound(m_usgLevelSpin->value() * 100.0);
    m_usg->setLevelCentiDbm(centiDbm);
}

void MainWindow::toggleUsgRfOutput()
{
    const usg::UsgController::State st = m_usg->state();
    const bool targetOn = st.hasRfOutput ? !st.rfOutputOn : false;
    if (targetOn && m_usgAutoOffCheck->isChecked() && isAnyInterlockActive()) {
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("安全联锁禁止开启"),
            QStringLiteral("存在未解除的超限通道且已启用“超限自动关断 RF”，禁止开启射频输出。\n\n原因：%1")
                .arg(buildInterlockReason()));
        return;
    }
    m_usg->setRfOutput(targetOn);
}

void MainWindow::onUsgResourcesListed(const QStringList &resources, const QString &error)
{
    const QString currentText = m_usgResourceCombo->currentText().trimmed();
    const QString preferred = m_usgResourceCombo->property("preferredUsgResource").toString().trimmed();

    m_usgResourceCombo->clear();
    for (const QString &res : resources)
        m_usgResourceCombo->addItem(res, res);

    if (!currentText.isEmpty()) {
        const int idx = m_usgResourceCombo->findText(currentText);
        if (idx >= 0)
            m_usgResourceCombo->setCurrentIndex(idx);
        else
            m_usgResourceCombo->setEditText(currentText);
    } else if (!preferred.isEmpty()) {
        const int idx = m_usgResourceCombo->findText(preferred);
        if (idx >= 0)
            m_usgResourceCombo->setCurrentIndex(idx);
        else
            m_usgResourceCombo->setEditText(preferred);
    }

    if (!error.isEmpty()) {
        appendLog(QStringLiteral("USG 枚举 USB 设备提示：%1").arg(error), QColor(230, 120, 0));
    } else if (!resources.isEmpty()) {
        appendLog(QStringLiteral("检测到 %1 台 USB-TMC 仪器：%2")
                      .arg(resources.size())
                      .arg(resources.join(QStringLiteral(", "))));
    }
}

void MainWindow::onUsgStateChanged(const usg::UsgController::State &state)
{
    const bool justConnected = !m_usgWasConnectedForInterlock && state.connected;
    const bool rfJustDetectedOn =
        state.connected && !m_usgWasRfOnForInterlock && state.hasRfOutput && state.rfOutputOn;
    const bool rfUnknownNow = state.connected && (!state.hasRfOutput || state.rfStateUnknown);
    const bool rfJustBecameUnknown = rfUnknownNow && !m_usgWasRfUnknownForInterlock;
    m_usgWasConnectedForInterlock = state.connected;
    m_usgWasRfOnForInterlock = state.connected && state.hasRfOutput && state.rfOutputOn;
    m_usgWasRfUnknownForInterlock = rfUnknownNow;

    updateUsgUiState();
    syncInterlockStateToUsg();

    if (isAnyInterlockActive() && m_usgAutoOffCheck->isChecked() && state.connected
        && (justConnected || rfJustDetectedOn || rfJustBecameUnknown)
        && (!state.hasRfOutput || state.rfOutputOn || state.rfStateUnknown)) {
        requestInterlockRfOff(true);
    }
}

void MainWindow::onUsgTargetReadbackSynced(bool syncFrequency, bool syncLevel)
{
    const usg::UsgController::State st = m_usg->state();
    if (!st.connected)
        return;
    if (syncFrequency && st.hasFrequency)
        syncFreqSpinFromMilliHz(st.frequencyMilliHz);
    if (syncLevel && st.hasLevel && st.levelCentiDbm <= m_usg->maxLevelCentiDbm()) {
        const QSignalBlocker blocker(m_usgLevelSpin);
        m_usgLevelSpin->setValue(st.levelCentiDbm / 100.0);
    }
}

void MainWindow::onUsgBusyChanged(bool)
{
    updateUsgUiState();
}

void MainWindow::onUsgCommandSent(const QString &command)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("USG TX → ") + command, QColor(90, 45, 160));
}

void MainWindow::onUsgResponseReceived(const QString &response)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("USG RX ← ") + response, QColor(0, 110, 110));
}

void MainWindow::onUsgOperationRejected(const QString &reason)
{
    appendLog(QStringLiteral("USG 操作被阻止：%1").arg(reason), QColor(230, 120, 0));
    showNonModalMessage(QMessageBox::Warning, QStringLiteral("射频控制受限"), reason);
}

void MainWindow::onUsgOperationFailed(const QString &error)
{
    if (m_usg && m_usg->lastFailureWasEmergencyOff())
        return;
    appendLog(QStringLiteral("USG 操作失败：%1").arg(error), QColor(200, 0, 0));
    updateUsgUiState();
    if (!m_closePromptOpen)
        showNonModalMessage(QMessageBox::Warning, QStringLiteral("USG3045M 错误"), error);
}

void MainWindow::onUsgConnectionLost(const QString &error)
{
    appendLog(QStringLiteral("USG 连接中断：%1").arg(error), QColor(200, 0, 0));
    updateUsgUiState();
    syncInterlockStateToUsg();
    if (!m_closePromptOpen) {
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("USG3045M 连接中断"),
            QStringLiteral("信号源通信中断：%1\n请检查 USB-TMC 线缆或供电后重新连接。").arg(error));
    }
}

void MainWindow::onUsgEmergencyOffTriggered(const QString &reason)
{
    appendLog(reason, QColor(183, 28, 28));
    statusBar()->showMessage(reason, 10000);
}

void MainWindow::onUsgEmergencyOffConfirmed()
{
    if (m_interlockOffFailureActive) {
        appendLog(QStringLiteral("紧急关断 RF 重试成功，仪器已确认 OFF"), QColor(27, 94, 32));
        statusBar()->showMessage(QStringLiteral("紧急关断 RF 已确认关闭"), 6000);
    }
    resetInterlockOffFaultState(true);
}

void MainWindow::onUsgEmergencyOffFailed(const QString &error, const usg::UsgController::State &state)
{
    m_interlockOffFailureActive = true;
    ++m_interlockOffFailureCount;
    m_interlockOffRetryTimer.restart();
    appendLog(QStringLiteral("紧急关断 RF 失败（第 %1 次）：%2").arg(m_interlockOffFailureCount).arg(error),
              QColor(200, 0, 0));
    updateUsgUiState();
    if (!m_closePromptOpen)
        showOrUpdateInterlockFaultDialog(error, state);
}

void MainWindow::onUsgRfOutputVerifyFailed(const QString &error)
{
    appendLog(QStringLiteral("联锁期间 RF 状态核验回读失败（RF 状态未知）：%1").arg(error),
              QColor(200, 0, 0));
    updateUsgUiState();
}

void MainWindow::showOrUpdateInterlockFaultDialog(const QString &error, const usg::UsgController::State &state)
{
    const QString readbackStatus = (state.connected && state.hasRfOutput && state.rfOutputOn)
        ? QStringLiteral("RF Out 仍为 ON（仪器仍在输出！）")
        : QStringLiteral("RF 状态未知（未能确认关闭）");
    const QString retryInfo = m_interlockOffRetryIntervalMs > 0
        ? QStringLiteral("软件将每 %1 秒自动重试关断；请立即检查信号源面板并手动关闭 RF Out！")
              .arg(QString::number(m_interlockOffRetryIntervalMs / 1000.0, 'f', 1))
        : QStringLiteral("请立即检查信号源面板并手动关闭 RF Out！");

    const QString text =
        QStringLiteral("超限安全联锁尝试关闭 USG3045M 的 RF Out 失败！\n\n"
                       "触发原因：%1\n"
                       "最近回读状态：%2\n"
                       "失败详情：%3\n"
                       "累计重试失败次数：%4 次\n"
                       "最近一次尝试：%5\n\n"
                       "%6")
            .arg(buildInterlockReason())
            .arg(readbackStatus)
            .arg(error.isEmpty() ? QStringLiteral("未确认关闭") : error)
            .arg(m_interlockOffFailureCount)
            .arg(formatLocalTime(QDateTime::currentMSecsSinceEpoch()))
            .arg(retryInfo);

    if (!m_usgInterlockFaultBox) {
        m_usgInterlockFaultBox = new QDialog(this);
        m_usgInterlockFaultBox->setAttribute(Qt::WA_DeleteOnClose);
        m_usgInterlockFaultBox->setWindowTitle(QStringLiteral("紧急关断 RF 失败"));
        m_usgInterlockFaultBox->setWindowModality(Qt::NonModal);
        m_usgInterlockFaultBox->setModal(false);

        auto *layout = new QVBoxLayout(m_usgInterlockFaultBox);
        auto *body = new QHBoxLayout;
        auto *iconLabel = new QLabel;
        const int iconSize =
            style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, m_usgInterlockFaultBox);
        iconLabel->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxCritical, nullptr, m_usgInterlockFaultBox)
                                 .pixmap(iconSize, iconSize));
        iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

        m_usgInterlockFaultLabel = new QLabel(text);
        m_usgInterlockFaultLabel->setWordWrap(true);
        m_usgInterlockFaultLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_usgInterlockFaultLabel->setMinimumWidth(360);

        body->addWidget(iconLabel);
        body->addSpacing(12);
        body->addWidget(m_usgInterlockFaultLabel, 1);
        layout->addLayout(body);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
        connect(buttons, &QDialogButtonBox::accepted, m_usgInterlockFaultBox, &QDialog::accept);
        layout->addWidget(buttons);
        m_usgInterlockFaultBox->show();
    } else if (m_usgInterlockFaultLabel) {
        m_usgInterlockFaultLabel->setText(text);
        if (m_usgInterlockFaultBox->isMinimized())
            m_usgInterlockFaultBox->setWindowState(m_usgInterlockFaultBox->windowState() & ~Qt::WindowMinimized);
        if (!m_usgInterlockFaultBox->isVisible())
            m_usgInterlockFaultBox->show();
    }
    m_usgInterlockFaultBox->raise();
    if (m_interlockOffFailureCount == 1) {
        m_usgInterlockFaultBox->activateWindow();
        QApplication::beep();
    }
}

void MainWindow::updateUsgUiState()
{
    const usg::UsgController::State st = m_usg->state();
    const bool connected = st.connected;
    const bool busy = m_usg->isBusy();

    m_usgResourceCombo->setEnabled(!connected && !busy);
    m_usgRefreshButton->setEnabled(!connected && !busy);
    m_usgConnectButton->setEnabled(!busy);
    m_usgConnectButton->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_usgSyncButton->setEnabled(connected && !busy);

    m_usgApplyFreqButton->setEnabled(connected && !busy);
    m_usgApplyLevelButton->setEnabled(connected && !busy);
    m_usgMaxLevelSpin->setEnabled(!busy);
    m_usgRfButton->setEnabled(connected && !busy);

    if (!connected) {
        if (st.rfStateUnknown) {
            m_usgStatusLabel->setText(busy ? QStringLiteral("● 通信中…")
                                           : QStringLiteral("● 未连接 · RF 状态未知"));
            m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#b71c1c; font-weight:bold;"));
            m_usgRfButton->setText(QStringLiteral("RF Out: 未知"));
            m_usgRfButton->setStyleSheet(
                QStringLiteral("QPushButton { background:#ffe0b2; color:#b71c1c; border-radius:3px; padding:4px 10px; }"));
        } else if (st.disconnectedWithRfOn) {
            m_usgStatusLabel->setText(busy ? QStringLiteral("● 通信中…")
                                           : QStringLiteral("● 已断开 · 上次回读 ON"));
            m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#c62828; font-weight:bold;"));
            m_usgRfButton->setText(QStringLiteral("RF Out: 上次 ON"));
            m_usgRfButton->setStyleSheet(
                QStringLiteral("QPushButton { background:#ffcdd2; color:#b71c1c; border-radius:3px; padding:4px 10px; }"));
        } else if (st.disconnectedConfirmedOff) {
            m_usgStatusLabel->setText(busy ? QStringLiteral("● 通信中…") : QStringLiteral("● 未连接"));
            m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#757575;"));
            m_usgRfButton->setText(QStringLiteral("RF Out: OFF"));
            m_usgRfButton->setStyleSheet(
                QStringLiteral("QPushButton { background:#eceff1; color:#455a64; padding:4px 10px; }"));
        } else {
            m_usgStatusLabel->setText(busy ? QStringLiteral("● 通信中…") : QStringLiteral("● 未连接"));
            m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#757575;"));
            m_usgRfButton->setText(QStringLiteral("RF Out: --"));
            m_usgRfButton->setStyleSheet(
                QStringLiteral("QPushButton { background:#eceff1; color:#455a64; padding:4px 10px; }"));
        }
        m_usgFreqActualLabel->setText(QStringLiteral("回读: --"));
        m_usgLevelActualLabel->setText(QStringLiteral("回读: -- dBm"));
        m_usgLevelActualLabel->setStyleSheet(QString());
        return;
    }

    QString idText = st.idn.model.isEmpty() ? QStringLiteral("USG3045M") : st.idn.model;
    if (!st.idn.serial.isEmpty())
        idText += QStringLiteral(" (%1)").arg(st.idn.serial);
    const bool rfUnknown = !st.hasRfOutput || st.rfStateUnknown;
    if (rfUnknown)
        idText += QStringLiteral(" · RF 状态未知");
    if (busy)
        idText += QStringLiteral(" · 忙碌");
    m_usgStatusLabel->setText(QStringLiteral("● ") + idText);
    m_usgStatusLabel->setStyleSheet(rfUnknown ? QStringLiteral("color:#e65100; font-weight:bold;")
                                              : QStringLiteral("color:#1b5e20; font-weight:bold;"));

    m_usgFreqActualLabel->setText(
        st.hasFrequency ? QStringLiteral("回读: %1").arg(usg::formatFrequencySummary(st.frequencyMilliHz))
                        : QStringLiteral("回读: --"));

    if (st.hasLevel) {
        const bool overLimit = st.levelCentiDbm > m_usg->maxLevelCentiDbm();
        m_usgLevelActualLabel->setText(
            QStringLiteral("回读: %1 dBm%2")
                .arg(usg::formatCentiDbm(st.levelCentiDbm))
                .arg(overLimit ? QStringLiteral(" (超上限!)") : QString()));
        m_usgLevelActualLabel->setStyleSheet(
            overLimit ? QStringLiteral("color:#b71c1c; font-weight:bold;") : QString());
    } else {
        m_usgLevelActualLabel->setText(QStringLiteral("回读: 非 dBm/未知"));
        m_usgLevelActualLabel->setStyleSheet(QStringLiteral("color:#e65100;"));
    }

    if (!st.hasRfOutput || st.rfStateUnknown) {
        m_usgRfButton->setText(QStringLiteral("RF Out: 未知"));
        m_usgRfButton->setStyleSheet(
            QStringLiteral("QPushButton { background:#ffe0b2; color:#e65100; border-radius:3px; padding:4px 10px; }"));
    } else if (st.rfOutputOn) {
        m_usgRfButton->setText(QStringLiteral("RF Out: ON"));
        m_usgRfButton->setStyleSheet(
            QStringLiteral("QPushButton { background:#c62828; color:#ffffff; border-radius:3px; padding:4px 10px; }"));
    } else {
        m_usgRfButton->setText(QStringLiteral("RF Out: OFF"));
        m_usgRfButton->setStyleSheet(
            QStringLiteral("QPushButton { background:#e0e0e0; color:#212121; border-radius:3px; padding:4px 10px; }"));
    }
}

// ================================================================= helpers

QString MainWindow::formatLocalTime(qint64 timestampMs)
{
    return QDateTime::fromMSecsSinceEpoch(timestampMs).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
}

QString MainWindow::formatShortTime(qint64 timestampMs)
{
    return QDateTime::fromMSecsSinceEpoch(timestampMs).toString(QStringLiteral("HH:mm:ss"));
}

QString MainWindow::formatTenths(int tenths)
{
    return QString::number(tenths / 10.0, 'f', 1);
}

// ====================================================== DAQ-41C02 & Experiment

QWidget *MainWindow::buildExperimentBar()
{
    auto *box = new QGroupBox(QStringLiteral("实验协同控制"));
    auto *row = new QHBoxLayout(box);
    row->setContentsMargins(8, 4, 8, 4);
    row->setSpacing(6);

    row->addWidget(new QLabel(QStringLiteral("实验前缀")));
    m_expPrefixEdit = new QLineEdit;
    m_expPrefixEdit->setPlaceholderText(QStringLiteral("留空自动使用 exp_YYYYMMDD_HHMMSS"));
    m_expPrefixEdit->setMinimumWidth(210);
    m_expPrefixEdit->setMaximumWidth(280);
    row->addWidget(m_expPrefixEdit);

    m_expStartAllButton = new QPushButton(QStringLiteral("全部开始"));
    m_expStopAllButton = new QPushButton(QStringLiteral("全部停止"));
    m_expExportAllButton = new QPushButton(QStringLiteral("一键导出实验"));
    m_expExportAllButton->setToolTip(
        QStringLiteral("将当前实验的 NTC 与 DAQ 数据按同一实验前缀导出到同一目录（各自保留原始时间戳）"));

    row->addWidget(m_expStartAllButton);
    row->addWidget(m_expStopAllButton);
    row->addWidget(makeVerticalDivider());
    row->addWidget(m_expExportAllButton);
    row->addStretch(1);

    connect(m_expStartAllButton, &QPushButton::clicked, this, &MainWindow::startAllAcquisitions);
    connect(m_expStopAllButton, &QPushButton::clicked, this, &MainWindow::stopAllAcquisitions);
    connect(m_expExportAllButton, &QPushButton::clicked, this, &MainWindow::exportExperimentCsv);
    return box;
}

QWidget *MainWindow::buildDaqControlPanel()
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 4, 0);

    // ---- DAQ serial connection
    auto *serialBox = new QGroupBox(QStringLiteral("DAQ-41C02 串口连接"));
    auto *serialForm = new QFormLayout(serialBox);
    m_daqPortCombo = new QComboBox;
    m_daqPortCombo->setMinimumContentsLength(10);
    m_daqPortCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_daqRefreshPortsButton = new QPushButton(QStringLiteral("刷新"));
    m_daqRefreshPortsButton->setMaximumWidth(56);
    auto *portRow = new QHBoxLayout;
    portRow->addWidget(m_daqPortCombo, 1);
    portRow->addWidget(m_daqRefreshPortsButton);
    serialForm->addRow(QStringLiteral("端口"), portRow);

    m_daqBaudCombo = new QComboBox;
    m_daqDataBitsCombo = new QComboBox;
    m_daqParityCombo = new QComboBox;
    m_daqStopBitsCombo = new QComboBox;
    populateSerialParameterCombos(m_daqBaudCombo, m_daqDataBitsCombo, m_daqParityCombo, m_daqStopBitsCombo);
    serialForm->addRow(QStringLiteral("波特率"), m_daqBaudCombo);
    serialForm->addRow(QStringLiteral("数据位"), m_daqDataBitsCombo);
    serialForm->addRow(QStringLiteral("校验位"), m_daqParityCombo);
    serialForm->addRow(QStringLiteral("停止位"), m_daqStopBitsCombo);

    m_daqStationSpin = new QSpinBox;
    m_daqStationSpin->setRange(1, 255);
    m_daqStationSpin->setValue(1);
    m_daqStationSpin->setToolTip(QStringLiteral("DAQ-41C02 Modbus 站号（1–255），严格匹配站号，不接受 0xFE 通配。"));
    serialForm->addRow(QStringLiteral("站号"), m_daqStationSpin);

    m_daqConnectButton = new QPushButton(QStringLiteral("打开 DAQ 串口"));
    m_daqSyncButton = new QPushButton(QStringLiteral("读取模块信息与量程"));
    m_daqModuleInfoLabel = new QLabel(QStringLiteral("模块信息：未读取"));
    m_daqModuleInfoLabel->setWordWrap(true);
    m_daqModuleInfoLabel->setStyleSheet(QStringLiteral("color:#546e7a;"));
    serialForm->addRow(m_daqConnectButton);
    serialForm->addRow(m_daqSyncButton);
    serialForm->addRow(m_daqModuleInfoLabel);
    layout->addWidget(serialBox);

    // ---- DAQ acquisition
    auto *acqBox = new QGroupBox(QStringLiteral("DAQ 采集"));
    auto *acqForm = new QFormLayout(acqBox);
    m_daqPeriodSpin = new QSpinBox;
    m_daqPeriodSpin->setRange(50, 60000);
    m_daqPeriodSpin->setSingleStep(100);
    m_daqPeriodSpin->setValue(1000);
    m_daqPeriodSpin->setSuffix(QStringLiteral(" ms"));
    m_daqPeriodSpin->setToolTip(QStringLiteral("手册标称总通道采样率 10 sps，建议周期不低于 100 ms。"));
    acqForm->addRow(QStringLiteral("采集周期"), m_daqPeriodSpin);

    m_daqTimeoutSpin = new QSpinBox;
    m_daqTimeoutSpin->setRange(10, 10000);
    m_daqTimeoutSpin->setSingleStep(50);
    m_daqTimeoutSpin->setValue(500);
    m_daqTimeoutSpin->setSuffix(QStringLiteral(" ms"));
    m_daqTimeoutSpin->setToolTip(
        QStringLiteral("等待一次应答的最长时间（建议大于设备最坏响应延迟且必须小于采集周期）。"));
    acqForm->addRow(QStringLiteral("响应超时"), m_daqTimeoutSpin);

    m_daqRangeModeCombo = new QComboBox;
    m_daqRangeModeCombo->addItem(QStringLiteral("自动读取设备量程 (0x03)"), true);
    m_daqRangeModeCombo->addItem(QStringLiteral("手动指定各通道量程"), false);
    m_daqRangeModeCombo->setToolTip(
        QStringLiteral("首版采用只读采集：默认启动时自动读取设备保持寄存器 0x0040×8 同步各通道量程。"));
    acqForm->addRow(QStringLiteral("量程来源"), m_daqRangeModeCombo);

    m_daqStartButton = new QPushButton(QStringLiteral("开始 DAQ 采集"));
    m_daqClearButton = new QPushButton(QStringLiteral("清空 DAQ 数据"));
    auto *acqButtons = new QHBoxLayout;
    acqButtons->addWidget(m_daqStartButton);
    acqButtons->addWidget(m_daqClearButton);
    acqForm->addRow(acqButtons);
    layout->addWidget(acqBox);

    // ---- DAQ alarm & interlock
    auto *daqAlarmBox = new QGroupBox(QStringLiteral("DAQ 阈值告警与联锁"));
    auto *daqAlarmForm = new QFormLayout(daqAlarmBox);
    m_daqThresholdSpin = new QDoubleSpinBox;
    m_daqThresholdSpin->setObjectName(QStringLiteral("daqThresholdSpin"));
    m_daqThresholdSpin->setRange(-100000.0, 100000.0);
    m_daqThresholdSpin->setDecimals(1);
    m_daqThresholdSpin->setSingleStep(1.0);
    m_daqThresholdSpin->setValue(daq::DaqAlarmMonitor::kDefaultThreshold);
    m_daqThresholdSpin->setKeyboardTracking(false);
    m_daqThresholdSpin->setToolTip(
        QStringLiteral("已启用 DAQ 通道的换算物理值严格大于该上限时触发告警与联锁。"));
    daqAlarmForm->addRow(QStringLiteral("上限阈值"), m_daqThresholdSpin);

    m_daqAlarmEnabledCheck = new QCheckBox(QStringLiteral("启用 DAQ 告警与联锁"));
    m_daqAlarmEnabledCheck->setChecked(true);
    m_daqAlarmEnabledCheck->setToolTip(
        QStringLiteral("勾选后，DAQ 已启用通道超限时触发弹窗并参与 USG RF Out 联锁；取消勾选可关闭 DAQ 告警并解除 DAQ 联锁。"));
    daqAlarmForm->addRow(m_daqAlarmEnabledCheck);

    m_daqAlarmStateLabel = new QLabel;
    daqAlarmForm->addRow(QStringLiteral("状态"), m_daqAlarmStateLabel);
    m_daqMaxLabel = new QLabel;
    daqAlarmForm->addRow(QStringLiteral("当前最大"), m_daqMaxLabel);
    layout->addWidget(daqAlarmBox);

    // ---- DAQ export
    auto *exportBox = new QGroupBox(QStringLiteral("DAQ 数据导出"));
    auto *exportLayout = new QVBoxLayout(exportBox);
    m_daqHistoryLabel = new QLabel;
    m_daqHistoryLabel->setWordWrap(true);
    m_daqExportButton = new QPushButton(QStringLiteral("导出 DAQ CSV"));
    m_daqExportButton->setToolTip(QStringLiteral("导出长表格式 DAQ CSV（采集中导出不会中断采集）"));
    exportLayout->addWidget(m_daqHistoryLabel);
    exportLayout->addWidget(m_daqExportButton);
    layout->addWidget(exportBox);

    // ---- DAQ view
    auto *viewBox = new QGroupBox(QStringLiteral("DAQ 曲线显示"));
    auto *viewForm = new QFormLayout(viewBox);
    m_daqWindowCombo = new QComboBox;
    populateWindowCombo(m_daqWindowCombo);
    viewForm->addRow(QStringLiteral("时间窗口"), m_daqWindowCombo);
    m_daqFollowCheck = new QCheckBox(QStringLiteral("跟随最新数据"));
    m_daqFollowCheck->setChecked(true);
    viewForm->addRow(m_daqFollowCheck);
    m_daqResetViewButton = new QPushButton(QStringLiteral("重置 DAQ 视图"));
    viewForm->addRow(m_daqResetViewButton);
    layout->addWidget(viewBox);

    layout->addStretch(1);

    connect(m_daqRefreshPortsButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_daqConnectButton, &QPushButton::clicked, this, &MainWindow::toggleDaqConnection);
    connect(m_daqSyncButton, &QPushButton::clicked, this, &MainWindow::syncDaqMetadata);
    connect(m_daqStartButton, &QPushButton::clicked, this, &MainWindow::toggleDaqAcquisition);
    connect(m_daqClearButton, &QPushButton::clicked, this, &MainWindow::clearDaqData);
    connect(m_daqExportButton, &QPushButton::clicked, this, &MainWindow::exportDaqCsv);
    connect(m_daqRangeModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onDaqRangeModeChanged);
    connect(m_daqThresholdSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onDaqThresholdChanged);
    connect(m_daqAlarmEnabledCheck, &QCheckBox::toggled, this, &MainWindow::onDaqThresholdChanged);
    connect(m_daqStationSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
        if (!m_daqController->isRunning() && !m_daqController->isSyncingMetadata())
            m_daqController->setConfig(currentDaqConfig());
    });
    connect(m_daqWindowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::resetDaqView);
    connect(m_daqFollowCheck, &QCheckBox::toggled, this, [this](bool on) {
        if (on)
            scheduleDaqReplot(true);
    });
    connect(m_daqResetViewButton, &QPushButton::clicked, this, &MainWindow::resetDaqView);
    return panel;
}

QWidget *MainWindow::buildDaqPage()
{
    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->setChildrenCollapsible(false);

    m_daqTable = new QTableWidget(daq::kChannelCount, ColCount);
    initDaqTable();
    m_daqTable->setMinimumHeight(210);
    m_daqTable->setMaximumHeight(290);

    m_daqPlotContainer = new QWidget;
    m_daqPlotGrid = new QGridLayout(m_daqPlotContainer);
    m_daqPlotGrid->setContentsMargins(0, 0, 0, 0);
    m_daqPlotGrid->setSpacing(6);

    m_daqEmptyPlotsLabel = new QLabel(QStringLiteral("请在上方通道表中勾选“启用”和“曲线”以显示实时模拟量波形"));
    m_daqEmptyPlotsLabel->setAlignment(Qt::AlignCenter);
    m_daqEmptyPlotsLabel->setStyleSheet(QStringLiteral("color:#757575; font-size:13px;"));

    const QVector<daq::RangeSpec> knownRanges = daq::allKnownRanges();
    Q_UNUSED(knownRanges);

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        auto *cell = new QFrame;
        cell->setFrameShape(QFrame::StyledPanel);
        auto *cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(2, 2, 2, 2);
        cellLayout->setSpacing(2);

        auto *title = new QLabel;
        QFont font = title->font();
        font.setPointSizeF(font.pointSizeF() * 1.1);
        font.setBold(true);
        title->setFont(font);
        title->setMargin(3);
        title->setStyleSheet(QStringLiteral("QLabel { background:#eceff1; color:#37474f; border-radius:3px; }"));
        m_daqPlotTitles[static_cast<size_t>(ch)] = title;

        auto *plot = new QCustomPlot;
        plot->setMinimumSize(220, 150);
        m_daqPlots[static_cast<size_t>(ch)] = plot;
        setupDaqPlot(ch, plot);

        cellLayout->addWidget(title);
        cellLayout->addWidget(plot, 1);
        m_daqPlotCells[static_cast<size_t>(ch)] = cell;
    }

    splitter->addWidget(m_daqTable);
    splitter->addWidget(m_daqPlotContainer);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    return splitter;
}

void MainWindow::setupDaqPlot(int channel, QCustomPlot *plot)
{
    configurePlotBase(plot, kDaqChannelColors[channel], QStringLiteral("IN%1").arg(channel),
                      QStringLiteral("读数"), -10.0, 25.0, daqWindowSeconds());

    auto *line = new QCPItemStraightLine(plot);
    line->setPen(QPen(QColor(220, 0, 0), 1.2, Qt::DashLine));
    line->setSelectable(false);
    line->setClipToAxisRect(true);
    m_daqThresholdLines[static_cast<size_t>(channel)] = line;

    connect(plot->xAxis, QOverload<const QCPRange &>::of(&QCPAxis::rangeChanged),
            this, &MainWindow::onDaqPlotXRangeChanged);
    connect(plot, &QCustomPlot::mousePress, this, &MainWindow::onDaqUserPlotInteraction);
    connect(plot, &QCustomPlot::mouseWheel, this, &MainWindow::onDaqUserPlotInteraction);
    connect(plot, &QCustomPlot::mouseDoubleClick, this, &MainWindow::resetDaqView);
}

void MainWindow::initDaqTable()
{
    m_updatingDaqTable = true;
    const QStringList headers = {
        QStringLiteral("启用"),
        QStringLiteral("曲线"),
        QStringLiteral("通道"),
        QStringLiteral("名称"),
        QStringLiteral("实时物理值"),
        QStringLiteral("电信号"),
        QStringLiteral("量程"),
        QStringLiteral("比例 k"),
        QStringLiteral("偏置 b"),
        QStringLiteral("物理单位"),
        QStringLiteral("状态")
    };
    m_daqTable->setHorizontalHeaderLabels(headers);
    m_daqTable->verticalHeader()->setVisible(false);
    m_daqTable->verticalHeader()->setDefaultSectionSize(25);
    m_daqTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_daqTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_daqTable->setAlternatingRowColors(true);

    const QVector<daq::RangeSpec> knownRanges = daq::allKnownRanges();

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        auto makeCheckItem = []() {
            auto *item = new QTableWidgetItem;
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            item->setTextAlignment(Qt::AlignCenter);
            item->setCheckState(Qt::Checked);
            return item;
        };
        auto makeReadOnlyItem = [](const QString &text, Qt::Alignment align = Qt::AlignCenter) {
            auto *item = new QTableWidgetItem(text);
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            item->setTextAlignment(align);
            return item;
        };
        auto makeEditableItem = [](const QString &text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
            auto *item = new QTableWidgetItem(text);
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
            item->setTextAlignment(align);
            return item;
        };

        m_daqTable->setItem(ch, ColEnabled, makeCheckItem());
        m_daqTable->setItem(ch, ColPlot, makeCheckItem());
        m_daqTable->setItem(ch, ColChannel, makeReadOnlyItem(QStringLiteral("IN%1").arg(ch)));
        m_daqTable->setItem(ch, ColName, makeEditableItem(QStringLiteral("IN%1").arg(ch)));

        auto *valItem = makeReadOnlyItem(QStringLiteral("--"), Qt::AlignRight | Qt::AlignVCenter);
        QFont boldFont = valItem->font();
        boldFont.setBold(true);
        valItem->setFont(boldFont);
        m_daqTable->setItem(ch, ColValue, valItem);

        m_daqTable->setItem(ch, ColElec, makeReadOnlyItem(QStringLiteral("--"), Qt::AlignRight | Qt::AlignVCenter));

        auto *rangeCombo = new QComboBox;
        for (const daq::RangeSpec &spec : knownRanges)
            rangeCombo->addItem(spec.label, spec.rawCode);
        m_daqRangeCombos[static_cast<size_t>(ch)] = rangeCombo;
        m_daqTable->setCellWidget(ch, ColRange, rangeCombo);
        connect(rangeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this, ch](int) { onDaqTableRangeComboChanged(ch); });

        m_daqTable->setItem(ch, ColScaleK, makeEditableItem(QStringLiteral("1"), Qt::AlignRight | Qt::AlignVCenter));
        m_daqTable->setItem(ch, ColOffsetB, makeEditableItem(QStringLiteral("0"), Qt::AlignRight | Qt::AlignVCenter));
        m_daqTable->setItem(ch, ColUnit, makeEditableItem(QString()));
        m_daqTable->setItem(ch, ColStatus, makeReadOnlyItem(QStringLiteral("空闲")));
    }

    QHeaderView *hh = m_daqTable->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::Interactive);
    hh->setStretchLastSection(true);
    m_daqTable->setColumnWidth(ColEnabled, 42);
    m_daqTable->setColumnWidth(ColPlot, 42);
    m_daqTable->setColumnWidth(ColChannel, 48);
    m_daqTable->setColumnWidth(ColName, 90);
    m_daqTable->setColumnWidth(ColValue, 120);
    m_daqTable->setColumnWidth(ColElec, 110);
    m_daqTable->setColumnWidth(ColRange, 125);
    m_daqTable->setColumnWidth(ColScaleK, 70);
    m_daqTable->setColumnWidth(ColOffsetB, 70);
    m_daqTable->setColumnWidth(ColUnit, 76);

    connect(m_daqTable, &QTableWidget::itemChanged, this, &MainWindow::onDaqTableItemChanged);
    m_updatingDaqTable = false;
}

void MainWindow::syncDaqTableFromConfig()
{
    if (!m_daqTable)
        return;
    m_updatingDaqTable = true;
    const QSignalBlocker tableBlocker(m_daqTable);
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
        m_daqTable->item(ch, ColEnabled)->setCheckState(cfg.enabled ? Qt::Checked : Qt::Unchecked);
        m_daqTable->item(ch, ColPlot)->setCheckState(cfg.showPlot ? Qt::Checked : Qt::Unchecked);
        m_daqTable->item(ch, ColName)->setText(cfg.name);
        m_daqTable->item(ch, ColScaleK)->setText(QString::number(cfg.scaleK, 'g', 8));
        m_daqTable->item(ch, ColOffsetB)->setText(QString::number(cfg.offsetB, 'g', 8));
        m_daqTable->item(ch, ColUnit)->setText(cfg.customUnit);
        updateDaqPlotTitle(ch);
    }
    m_updatingDaqTable = false;
    updateDaqRangeColumnDisplay();
}

void MainWindow::updateDaqRangeColumnDisplay()
{
    const bool autoMode = m_daqRangeModeCombo->currentData().toBool();
    const bool running = m_daqController->isRunning();
    const bool hasDev = m_daqController->hasDeviceRanges();
    const auto devRanges = m_daqController->deviceRanges();

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        QComboBox *combo = m_daqRangeCombos[static_cast<size_t>(ch)];
        if (!combo)
            continue;
        const QSignalBlocker blocker(combo);

        // Remove any transient auto-mode status item at the end.
        for (int i = combo->count() - 1; i >= 0; --i) {
            if (combo->itemData(i, Qt::UserRole + 1).toBool())
                combo->removeItem(i);
        }

        if (autoMode) {
            if (hasDev) {
                const quint16 code = devRanges[static_cast<size_t>(ch)];
                const int idx = combo->findData(code);
                if (idx >= 0) {
                    combo->setCurrentIndex(idx);
                } else {
                    combo->addItem(
                        QStringLiteral("未知 (0x%1)")
                            .arg(QStringLiteral("%1").arg(code, 4, 16, QLatin1Char('0')).toUpper()),
                        code);
                    combo->setItemData(combo->count() - 1, true, Qt::UserRole + 1);
                    combo->setCurrentIndex(combo->count() - 1);
                }
            } else {
                combo->addItem(QStringLiteral("待读取 (0x03)"), static_cast<quint16>(daq::RangeCode::Unknown));
                combo->setItemData(combo->count() - 1, true, Qt::UserRole + 1);
                combo->setCurrentIndex(combo->count() - 1);
            }
        } else {
            selectComboData(combo, m_daqChannelConfigs[static_cast<size_t>(ch)].manualRangeCode);
        }

        combo->setEnabled(!autoMode && !running);
    }
}

void MainWindow::onDaqTableRangeComboChanged(int channel)
{
    if (m_updatingDaqTable || channel < 0 || channel >= daq::kChannelCount)
        return;
    if (m_daqRangeModeCombo->currentData().toBool())
        return;
    QComboBox *combo = m_daqRangeCombos[static_cast<size_t>(channel)];
    if (!combo)
        return;
    const quint16 code = static_cast<quint16>(combo->currentData().toUInt());
    if (!daq::rangeSpecFromCode(code).known)
        return;
    m_daqChannelConfigs[static_cast<size_t>(channel)].manualRangeCode = code;
    m_daqController->setChannelConfig(channel, m_daqChannelConfigs[static_cast<size_t>(channel)]);
}

void MainWindow::onDaqTableItemChanged(QTableWidgetItem *item)
{
    if (m_updatingDaqTable || !item)
        return;
    const int ch = item->row();
    if (ch < 0 || ch >= daq::kChannelCount)
        return;
    daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
    bool layoutDirty = false;
    bool titleDirty = false;

    switch (item->column()) {
    case ColEnabled:
        cfg.enabled = (item->checkState() == Qt::Checked);
        m_daqInterlock.setChannelEnabled(ch, cfg.enabled);
        syncInterlockStateToUsg();
        updateDaqAlarmStateLabel();
        updateStatusBarLabels();
        layoutDirty = true;
        break;
    case ColPlot:
        cfg.showPlot = (item->checkState() == Qt::Checked);
        layoutDirty = true;
        break;
    case ColName: {
        QString name = item->text().trimmed();
        if (name.isEmpty()) {
            name = QStringLiteral("IN%1").arg(ch);
            m_updatingDaqTable = true;
            item->setText(name);
            m_updatingDaqTable = false;
        }
        cfg.name = name;
        titleDirty = true;
        break;
    }
    case ColScaleK: {
        bool ok = false;
        const double val = item->text().trimmed().toDouble(&ok);
        if (!ok || !qIsFinite(val)) {
            m_updatingDaqTable = true;
            item->setText(QString::number(cfg.scaleK, 'g', 8));
            m_updatingDaqTable = false;
            return;
        }
        cfg.scaleK = val;
        break;
    }
    case ColOffsetB: {
        bool ok = false;
        const double val = item->text().trimmed().toDouble(&ok);
        if (!ok || !qIsFinite(val)) {
            m_updatingDaqTable = true;
            item->setText(QString::number(cfg.offsetB, 'g', 8));
            m_updatingDaqTable = false;
            return;
        }
        cfg.offsetB = val;
        break;
    }
    case ColUnit:
        cfg.customUnit = item->text().trimmed();
        titleDirty = true;
        break;
    default:
        return;
    }

    m_daqController->setChannelConfig(ch, cfg);
    if (titleDirty)
        updateDaqPlotTitle(ch);
    if (layoutDirty) {
        rebuildDaqPlotLayout();
        scheduleDaqReplot(true);
    }
}

void MainWindow::setDaqChannelConfigForTest(int channel, const daq::ChannelConfig &config)
{
    if (channel < 0 || channel >= daq::kChannelCount)
        return;
    m_daqChannelConfigs[static_cast<size_t>(channel)] = config;
    m_daqController->setChannelConfig(channel, config);
    m_daqInterlock.setChannelEnabled(channel, config.enabled);
    syncInterlockStateToUsg();
    syncDaqTableFromConfig();
    rebuildDaqPlotLayout();
    updateDaqAlarmStateLabel();
    updateStatusBarLabels();
}

void MainWindow::setInterlockVerifyIntervalMsForTest(int ms)
{
    m_interlockVerifyIntervalMs = qMax(10, ms);
    if (m_usgInterlockWatchTimer)
        m_usgInterlockWatchTimer->setInterval(m_interlockVerifyIntervalMs);
}

void MainWindow::setInterlockOffRetryIntervalMsForTest(int ms)
{
    m_interlockOffRetryIntervalMs = qMax(0, ms);
}

void MainWindow::setDaqAlarmConfigForTest(bool enabled, double threshold)
{
    if (m_daqAlarmEnabledCheck) {
        const QSignalBlocker b(m_daqAlarmEnabledCheck);
        m_daqAlarmEnabledCheck->setChecked(enabled);
    }
    if (m_daqThresholdSpin) {
        const QSignalBlocker b(m_daqThresholdSpin);
        m_daqThresholdSpin->setValue(threshold);
    }
    onDaqThresholdChanged();
}

void MainWindow::injectDaqSampleForTest(const daq::Sample &sample)
{
    onDaqSample(sample);
}

void MainWindow::updateDaqPlotTitle(int channel, const QString &statusSuffix, bool alarm)
{
    QLabel *title = m_daqPlotTitles[static_cast<size_t>(channel)];
    if (!title)
        return;
    const daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(channel)];
    QString nameText = QStringLiteral("IN%1").arg(channel);
    if (!cfg.name.isEmpty() && cfg.name != nameText)
        nameText += QStringLiteral(" (%1)").arg(cfg.name);
    if (!statusSuffix.isEmpty())
        nameText += QStringLiteral("    %1").arg(statusSuffix);
    title->setText(nameText);
    title->setStyleSheet(alarm
                             ? QStringLiteral("QLabel { background:#ffcdd2; color:#b71c1c; border-radius:3px; }")
                             : QStringLiteral("QLabel { background:#eceff1; color:#37474f; border-radius:3px; }"));

    QCustomPlot *plot = m_daqPlots[static_cast<size_t>(channel)];
    if (plot) {
        const QString yUnit = cfg.customUnit.trimmed();
        plot->yAxis->setLabel(yUnit.isEmpty() ? QStringLiteral("读数") : yUnit);
    }
}

void MainWindow::rebuildDaqPlotLayout()
{
    if (!m_daqPlotGrid)
        return;
    while (QLayoutItem *item = m_daqPlotGrid->takeAt(0))
        delete item;

    QVector<int> visibleChannels;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
        const bool show = cfg.enabled && cfg.showPlot;
        if (m_daqPlotCells[static_cast<size_t>(ch)])
            m_daqPlotCells[static_cast<size_t>(ch)]->setVisible(show);
        if (show)
            visibleChannels.append(ch);
    }

    if (visibleChannels.isEmpty()) {
        m_daqEmptyPlotsLabel->setVisible(true);
        m_daqPlotGrid->addWidget(m_daqEmptyPlotsLabel, 0, 0);
        return;
    }

    m_daqEmptyPlotsLabel->setVisible(false);
    int cols = 1;
    const int n = visibleChannels.size();
    if (n == 2 || n == 3 || n == 4)
        cols = 2;
    else if (n == 5 || n == 6)
        cols = 3;
    else if (n >= 7)
        cols = 4;

    for (int i = 0; i < n; ++i) {
        const int ch = visibleChannels.at(i);
        m_daqPlotGrid->addWidget(m_daqPlotCells[static_cast<size_t>(ch)], i / cols, i % cols);
    }
}

void MainWindow::toggleDaqConnection()
{
    if (m_daqSerial->isOpen()) {
        closeDaqPort();
        return;
    }
    const QString name = m_daqPortCombo->currentData().toString();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("打开 DAQ 串口"),
                             QStringLiteral("未选择 DAQ 串口，请先刷新并选择端口。"));
        return;
    }
    if (m_serial && m_serial->isOpen() && m_serial->portName() == name) {
        QMessageBox::warning(
            this, QStringLiteral("端口冲突"),
            QStringLiteral("串口 %1 已被 NTC 温度模块占用。\n请为 DAQ-41C02 选择另一个独立串口。").arg(name));
        return;
    }

    m_daqSerial->setPortName(name);
    m_daqSerial->setBaudRate(m_daqBaudCombo->currentData().toInt());
    m_daqSerial->setDataBits(static_cast<QSerialPort::DataBits>(m_daqDataBitsCombo->currentData().toInt()));
    m_daqSerial->setParity(static_cast<QSerialPort::Parity>(m_daqParityCombo->currentData().toInt()));
    m_daqSerial->setStopBits(static_cast<QSerialPort::StopBits>(m_daqStopBitsCombo->currentData().toInt()));
    m_daqSerial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_daqSerial->open(QIODevice::ReadWrite)) {
        QMessageBox::warning(this, QStringLiteral("打开 DAQ 串口失败"),
                             QStringLiteral("无法打开 %1：%2\n\n请确认端口未被厂商 DAQ4000 等程序占用。")
                                 .arg(name, m_daqSerial->errorString()));
        updateDaqUiState();
        return;
    }

    m_daqController->setConfig(currentDaqConfig());
    m_daqController->resetDeviceMetadata();
    appendLog(QStringLiteral("DAQ 已打开 %1，%2 bps").arg(name, m_daqBaudCombo->currentText()));
    updateDaqUiState();
}

void MainWindow::closeDaqPort()
{
    stopDaqAcquisition(QStringLiteral("串口关闭"));
    m_daqController->resetDeviceMetadata();
    if (m_daqSerial->isOpen()) {
        m_daqSerial->close();
        appendLog(QStringLiteral("DAQ 已关闭 %1").arg(m_daqSerial->portName()));
    }
    updateDaqUiState();
}

void MainWindow::onDaqSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;
    appendLog(QStringLiteral("DAQ 串口错误 (%1)：%2").arg(int(error)).arg(m_daqSerial->errorString()),
              QColor(200, 0, 0));
    if (error == QSerialPort::ResourceError && m_daqSerial->isOpen()) {
        m_daqErrorHandledInStart = true;
        const QString portName = m_daqSerial->portName();
        stopDaqAcquisition(QStringLiteral("串口连接中断"));
        m_daqController->resetDeviceMetadata();
        m_daqSerial->close();
        updateDaqUiState();
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("DAQ 串口连接中断"),
            QStringLiteral("DAQ 串口 %1 连接中断（可能已拔出），采集已停止。\nNTC 与 USG 未受影响，DAQ 历史数据仍保留。")
                .arg(portName));
    }
}

daq::DaqController::Config MainWindow::currentDaqConfig() const
{
    daq::DaqController::Config cfg;
    cfg.station = static_cast<quint8>(m_daqStationSpin->value());
    cfg.periodMs = m_daqPeriodSpin->value();
    cfg.timeoutMs = m_daqTimeoutSpin->value();
    cfg.useDeviceRanges = m_daqRangeModeCombo->currentData().toBool();
    cfg.syncMetadataOnStart = true;
    cfg.baudRate = m_daqBaudCombo->currentData().toInt();
    cfg.bitsPerByte = computeBitsPerByte(
        static_cast<QSerialPort::DataBits>(m_daqDataBitsCombo->currentData().toInt()),
        static_cast<QSerialPort::Parity>(m_daqParityCombo->currentData().toInt()),
        static_cast<QSerialPort::StopBits>(m_daqStopBitsCombo->currentData().toInt()));
    return cfg;
}

void MainWindow::syncDaqMetadata()
{
    if (!m_daqSerial->isOpen())
        return;
    const daq::DaqController::Config cfg = currentDaqConfig();
    QString err;
    if (!daq::DaqController::validateConfig(cfg, &err)) {
        QMessageBox::warning(this, QStringLiteral("DAQ 参数错误"), err);
        return;
    }
    m_daqController->setConfig(cfg);
    if (!m_daqController->syncDeviceMetadata(&err)) {
        QMessageBox::warning(this, QStringLiteral("同步失败"), err);
        return;
    }
    appendLog(QStringLiteral("DAQ 开始读取模块信息与 8 路量程配置（站号 %1）...").arg(cfg.station));
    updateDaqUiState();
}

void MainWindow::onDaqModuleInfoUpdated(const daq::ModuleInfo &info)
{
    if (!info.valid) {
        m_daqModuleInfoLabel->setText(QStringLiteral("模块信息：未读取"));
        m_daqModuleInfoLabel->setStyleSheet(QStringLiteral("color:#546e7a;"));
        return;
    }
    m_daqModuleInfoLabel->setText(
        QStringLiteral("型号: 0x%1 | %2 | 站号 %3 | %4 bps | %5")
            .arg(info.moduleType, 4, 16, QLatin1Char('0'))
            .arg(info.versionText())
            .arg(info.address)
            .arg(info.baudRateText(), info.parityText()));
    m_daqModuleInfoLabel->setStyleSheet(QStringLiteral("color:#1b5e20;"));
}

void MainWindow::onDaqRangesUpdated(bool)
{
    updateDaqRangeColumnDisplay();
}

void MainWindow::onDaqMetadataSyncFinished(bool rangesOk, const QString &summary)
{
    appendLog(QStringLiteral("DAQ 参数同步完成：%1").arg(summary),
              rangesOk ? QColor(27, 94, 32) : QColor(230, 120, 0));
    updateDaqUiState();
}

void MainWindow::onDaqRangeModeChanged()
{
    if (!m_daqController->isRunning() && !m_daqController->isSyncingMetadata())
        m_daqController->setConfig(currentDaqConfig());
    updateDaqRangeColumnDisplay();
    updateDaqUiState();
}

void MainWindow::toggleDaqAcquisition()
{
    if (m_daqController->isRunning()) {
        stopDaqAcquisition(QStringLiteral("用户停止"));
        return;
    }
    if (!m_daqSerial->isOpen())
        return;

    const daq::DaqController::Config cfg = currentDaqConfig();
    QString error;
    if (!daq::DaqController::validateConfig(cfg, &error)) {
        QMessageBox::warning(this, QStringLiteral("DAQ 参数错误"), error);
        return;
    }

    const bool ntcWasRunning = m_controller->isRunning();
    const bool ntcHadData = !m_history.isEmpty();
    const bool daqHadData = !m_daqHistory.isEmpty();
    bool choseNewExperiment = false;

    if (daqHadData) {
        const int unexported = unexportedDaqRowCount();
        QMessageBox box(QMessageBox::Question, QStringLiteral("开始 DAQ 采集"),
                        QStringLiteral("当前已有 %1 帧 DAQ 历史数据%2。\n\n"
                                       "新实验：清空 DAQ 历史数据和曲线后开始。\n"
                                       "继续追加：保留现有数据，接着记录。")
                            .arg(m_daqHistory.size())
                            .arg(unexported > 0 ? QStringLiteral("（其中 %1 帧尚未导出）").arg(unexported)
                                                : QStringLiteral("（已全部导出）")),
                        QMessageBox::NoButton, this);
        QPushButton *newButton = box.addButton(QStringLiteral("新实验（清空）"), QMessageBox::DestructiveRole);
        QPushButton *appendButton = box.addButton(QStringLiteral("继续追加"), QMessageBox::AcceptRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(appendButton);
        box.exec();
        if (!m_daqSerial->isOpen() || m_daqController->isRunning())
            return;
        if (box.clickedButton() == newButton) {
            choseNewExperiment = true;
            resetDaqData();
        } else if (box.clickedButton() != appendButton) {
            return;
        }
    }

    m_daqController->setChannelConfigs(m_daqChannelConfigs);
    m_daqController->setConfig(cfg);
    m_daqController->resetStats();
    m_daqAlarm.reset();
    m_daqErrorHandledInStart = false;
    if (!m_daqController->start(&error)) {
        if (!m_daqErrorHandledInStart)
            QMessageBox::warning(this, QStringLiteral("无法开始 DAQ 采集"), error);
        return;
    }
    m_expSession.onAcquisitionStarted(false, true, ntcWasRunning, false, choseNewExperiment,
                                      ntcHadData, daqHadData && !choseNewExperiment,
                                      m_history.totalAppended(), m_daqHistory.totalAppended());
    appendLog(QStringLiteral("DAQ 开始采集：站号 %1，周期 %2 ms，超时 %3 ms，量程模式：%4")
                  .arg(cfg.station)
                  .arg(cfg.periodMs)
                  .arg(cfg.timeoutMs)
                  .arg(cfg.useDeviceRanges ? QStringLiteral("自动读取") : QStringLiteral("手动")));
    m_daqFollowCheck->setChecked(true);
    updateDaqUiState();
}

void MainWindow::stopDaqAcquisition(const QString &reason)
{
    if (!m_daqController->isRunning())
        return;
    m_daqController->stop();
    appendDaqPlotGap(QDateTime::currentMSecsSinceEpoch() / 1000.0);
    scheduleDaqReplot(true);
    appendLog(QStringLiteral("DAQ 采集停止：%1（历史数据已保留）").arg(reason));
    updateDaqUiState();
}

void MainWindow::onDaqRunningChanged(bool)
{
    updateDaqUiState();
}

void MainWindow::onDaqAcquisitionFailure(const QString &message)
{
    m_daqErrorHandledInStart = true;
    appendLog(message, QColor(200, 0, 0));
    stopDaqAcquisition(message);
    updateDaqUiState();
    showNonModalMessage(QMessageBox::Warning, QStringLiteral("DAQ 采集错误"), message);
}

void MainWindow::updateDaqTableRowFromReading(const daq::ChannelReading &reading)
{
    const int ch = reading.channel;
    if (ch < 0 || ch >= daq::kChannelCount || !m_daqTable)
        return;

    m_updatingDaqTable = true;
    QTableWidgetItem *valItem = m_daqTable->item(ch, ColValue);
    QTableWidgetItem *elecItem = m_daqTable->item(ch, ColElec);
    QTableWidgetItem *statusItem = m_daqTable->item(ch, ColStatus);

    const QString elecText = reading.isValid()
        ? QStringLiteral("%1 %2").arg(QString::number(reading.elecValue, 'f', 4), reading.elecUnit)
        : QStringLiteral("--");
    const QString rawTip = reading.hasRaw
        ? QStringLiteral("raw: %1 (0x%2) | 量程: %3")
              .arg(reading.raw)
              .arg(reading.raw, 4, 16, QLatin1Char('0'))
              .arg(reading.rangeLabel)
        : QString();

    if (reading.status == daq::ChannelStatus::Valid) {
        const QString valText = QStringLiteral("%1 %2")
                                    .arg(QString::number(reading.value, 'g', 6), reading.unit);
        const bool above = m_daqAlarm.isEnabled() && m_daqAlarm.isAbove(reading);
        valItem->setText(valText);
        valItem->setForeground(QBrush(above ? QColor(0xb7, 0x1c, 0x1c) : QColor(0x1b, 0x5e, 0x20)));
        elecItem->setText(elecText);
        elecItem->setToolTip(rawTip);
        statusItem->setText(above ? QStringLiteral("超限") : QStringLiteral("正常"));
        statusItem->setBackground(above ? QColor(0xff, 0xcd, 0xd2) : QColor(0xe8, 0xf5, 0xe9));
        statusItem->setForeground(above ? QColor(0xb7, 0x1c, 0x1c) : QColor(0x1b, 0x5e, 0x20));
        updateDaqPlotTitle(ch, valText, above);
    } else if (reading.status == daq::ChannelStatus::Disabled) {
        valItem->setText(QStringLiteral("--"));
        valItem->setForeground(QBrush(QColor(0x75, 0x75, 0x75)));
        elecItem->setText(QStringLiteral("--"));
        elecItem->setToolTip(rawTip);
        statusItem->setText(QStringLiteral("已禁用"));
        statusItem->setBackground(QColor(0xec, 0xef, 0xf1));
        statusItem->setForeground(QColor(0x75, 0x75, 0x75));
        updateDaqPlotTitle(ch, QStringLiteral("已禁用"));
    } else {
        valItem->setText(QStringLiteral("--"));
        valItem->setForeground(QBrush(QColor(0xe6, 0x51, 0x00)));
        elecItem->setText(QStringLiteral("--"));
        elecItem->setToolTip(rawTip);
        statusItem->setText(QStringLiteral("未知量程"));
        statusItem->setBackground(QColor(0xff, 0xf3, 0xe0));
        statusItem->setForeground(QColor(0xe6, 0x51, 0x00));
        updateDaqPlotTitle(ch, QStringLiteral("未知量程 (%1)").arg(reading.rangeLabel));
    }
    m_updatingDaqTable = false;
}

void MainWindow::updateDaqTableStatusAll(const QString &text, const QColor &bg, const QColor &fg)
{
    if (!m_daqTable)
        return;
    m_updatingDaqTable = true;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        QTableWidgetItem *statusItem = m_daqTable->item(ch, ColStatus);
        if (statusItem) {
            statusItem->setText(text);
            statusItem->setBackground(bg);
            statusItem->setForeground(fg);
        }
        updateDaqPlotTitle(ch, text);
    }
    m_updatingDaqTable = false;
}

void MainWindow::onDaqSample(const daq::Sample &sample)
{
    m_daqHistory.append(sample);
    m_expSession.onDaqSampleRecorded();
    m_lastDaqSampleMs = sample.timestampMs;

    const double key = sample.timestampMs / 1000.0;
    m_daqHasPlotData = true;
    m_daqLastKey = qMax(m_daqLastKey, key);

    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        const daq::ChannelReading &reading = sample.channels[idx];
        updateDaqTableRowFromReading(reading);

        QCPGraph *graph = m_daqPlots[idx]->graph(0);
        if (reading.isValid()) {
            const double val = reading.value;
            graph->addData(key, val);
            if (!m_daqHasAllTimeRange[idx]) {
                m_daqAllTimeMin[idx] = val;
                m_daqAllTimeMax[idx] = val;
                m_daqHasAllTimeRange[idx] = true;
            } else {
                m_daqAllTimeMin[idx] = qMin(m_daqAllTimeMin[idx], val);
                m_daqAllTimeMax[idx] = qMax(m_daqAllTimeMax[idx], val);
            }
            const QString yLabel = reading.unit.isEmpty() ? QStringLiteral("读数") : reading.unit;
            if (m_daqPlots[idx]->yAxis->label() != yLabel)
                m_daqPlots[idx]->yAxis->setLabel(yLabel);
        } else {
            graph->addData(key, std::numeric_limits<double>::quiet_NaN());
        }
        trimDaqChannelGraph(ch);
    }

    updateDaqMaxLabel(&sample);

    const bool wasInterlockActive = isAnyInterlockActive();
    m_daqInterlock.evaluateSample(sample);
    syncInterlockStateToUsg();
    if (isAnyInterlockActive())
        enforceOverTempInterlock(!wasInterlockActive);

    daq::AlarmEvent event;
    if (m_daqAlarm.evaluate(sample, &event))
        raiseDaqAlarm(event, sample);
    updateDaqAlarmStateLabel();
    updateStatusBarLabels();

    updateDaqHistoryLabel();
    updateExperimentUiState();
    scheduleDaqReplot(!m_daqController->isRunning());
}

void MainWindow::onDaqThresholdChanged()
{
    const double newThreshold = m_daqThresholdSpin->value();
    const bool enabled = m_daqAlarmEnabledCheck->isChecked();
    m_daqAlarm.setThreshold(newThreshold);
    m_daqAlarm.setEnabled(enabled);

    const bool wasDaqInterlockActive = m_daqInterlock.isActive();
    const bool wasAnyInterlockActive = isAnyInterlockActive();
    m_daqInterlock.setEnabled(enabled);
    m_daqInterlock.setThreshold(newThreshold);
    const bool daqNewlyActive = !wasDaqInterlockActive && m_daqInterlock.isActive();
    const bool anyNewlyActive = !wasAnyInterlockActive && isAnyInterlockActive();

    syncInterlockStateToUsg();
    if (isAnyInterlockActive())
        enforceOverTempInterlock(anyNewlyActive);

    if (daqNewlyActive) {
        daq::AlarmEvent event;
        daq::Sample snap;
        if (m_daqInterlock.buildAlarmEvent(&event, &snap, true)) {
            m_daqAlarm.latch();
            raiseDaqAlarm(event, snap);
        }
    }

    updateDaqAlarmStateLabel();
    updateDaqThresholdLines();
    updateStatusBarLabels();
}

void MainWindow::updateDaqThresholdLines()
{
    const double value = m_daqAlarm.threshold();
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        QCPItemStraightLine *line = m_daqThresholdLines[static_cast<size_t>(ch)];
        if (!line)
            continue;
        line->point1->setCoords(0.0, value);
        line->point2->setCoords(1.0, value);
        line->setVisible(m_daqAlarm.isEnabled());
    }
    scheduleDaqReplot(true);
}

void MainWindow::updateDaqAlarmStateLabel()
{
    if (!m_daqAlarmStateLabel)
        return;
    if (m_daqAlarm.isEnabled() && m_daqAlarm.isLatched()) {
        m_daqAlarmStateLabel->setText(QStringLiteral("<b style='color:#b71c1c'>超限中</b>"));
    } else if (m_daqInterlock.isActive()) {
        QStringList chNames;
        for (int ch : m_daqInterlock.latchedChannels())
            chNames << QStringLiteral("IN%1").arg(ch);
        m_daqAlarmStateLabel->setText(
            QStringLiteral("<b style='color:#b71c1c'>超限联锁中 (%1)</b>").arg(chNames.join(QStringLiteral("/"))));
    } else if (!m_daqAlarm.isEnabled()) {
        m_daqAlarmStateLabel->setText(QStringLiteral("<span style='color:#757575'>告警与联锁已关闭</span>"));
    } else {
        m_daqAlarmStateLabel->setText(QStringLiteral("<span style='color:#1b5e20'>正常</span>"));
    }
}

void MainWindow::updateDaqMaxLabel(const daq::Sample *sample)
{
    if (!m_daqMaxLabel)
        return;
    double maxVal = 0.0;
    int maxCh = -1;
    if (sample && daq::DaqAlarmMonitor::maxValid(*sample, &maxVal, &maxCh)) {
        const daq::ChannelReading &r = sample->channels[static_cast<size_t>(maxCh)];
        const QString unitSuffix = r.unit.isEmpty() ? QString() : QStringLiteral(" %1").arg(r.unit);
        m_daqMaxLabel->setText(QStringLiteral("IN%1  %2%3")
                                   .arg(maxCh)
                                   .arg(QString::number(maxVal, 'g', 6), unitSuffix));
    } else {
        m_daqMaxLabel->setText(QStringLiteral("--"));
    }
}

void MainWindow::raiseDaqAlarm(const daq::AlarmEvent &event, const daq::Sample &sample)
{
    auto formatChVal = [&sample](int ch) {
        const daq::ChannelReading &r = sample.channels[static_cast<size_t>(ch)];
        QString label = QStringLiteral("IN%1").arg(ch);
        if (!r.name.isEmpty() && r.name != label)
            label += QStringLiteral("(%1)").arg(r.name);
        const QString val = r.unit.isEmpty()
            ? QString::number(r.value, 'g', 6)
            : QStringLiteral("%1 %2").arg(QString::number(r.value, 'g', 6), r.unit);
        return QStringLiteral("%1 %2").arg(label, val);
    };

    QStringList exceeded;
    for (int ch : event.exceededChannels)
        exceeded << formatChVal(ch);

    const QString triggerLine = event.triggeredByThresholdChange
        ? QStringLiteral("触发方式：阈值变更触发（基于已有最新有效读数）\n")
        : QString();
    const QString timeLabel = event.triggeredByThresholdChange
        ? QStringLiteral("原读数采样时间：%1\n")
        : QStringLiteral("时间：%1\n");
    const QString text =
        QStringLiteral("检测到 DAQ 通道数值超过上限阈值！\n\n"
                       "%1%2"
                       "超限通道：%3\n"
                       "当前最大：%4\n"
                       "告警阈值：%5（严格大于时触发）\n\n"
                       "读数回落到阈值及以下后，再次超限会重新提醒。")
            .arg(triggerLine)
            .arg(timeLabel.arg(formatLocalTime(event.timestampMs)))
            .arg(exceeded.join(QStringLiteral("，")))
            .arg(formatChVal(event.maxChannel))
            .arg(QString::number(event.threshold, 'g', 6));

    if (!m_daqAlarmBox) {
        m_daqAlarmBox = new QDialog(this);
        m_daqAlarmBox->setAttribute(Qt::WA_DeleteOnClose);
        m_daqAlarmBox->setWindowTitle(QStringLiteral("DAQ 超限警告"));
        m_daqAlarmBox->setWindowModality(Qt::NonModal);
        m_daqAlarmBox->setModal(false);

        auto *layout = new QVBoxLayout(m_daqAlarmBox);
        auto *body = new QHBoxLayout;
        auto *iconLabel = new QLabel;
        const int iconSize = style()->pixelMetric(QStyle::PM_MessageBoxIconSize, nullptr, m_daqAlarmBox);
        iconLabel->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning, nullptr, m_daqAlarmBox)
                                 .pixmap(iconSize, iconSize));
        iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

        m_daqAlarmDialogLabel = new QLabel(text);
        m_daqAlarmDialogLabel->setWordWrap(true);
        m_daqAlarmDialogLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_daqAlarmDialogLabel->setMinimumWidth(340);

        body->addWidget(iconLabel);
        body->addSpacing(12);
        body->addWidget(m_daqAlarmDialogLabel, 1);
        layout->addLayout(body);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
        connect(buttons, &QDialogButtonBox::accepted, m_daqAlarmBox, &QDialog::accept);
        layout->addWidget(buttons);
        m_daqAlarmBox->show();
    } else if (m_daqAlarmDialogLabel) {
        m_daqAlarmDialogLabel->setText(text);
        if (m_daqAlarmBox->isMinimized())
            m_daqAlarmBox->setWindowState(m_daqAlarmBox->windowState() & ~Qt::WindowMinimized);
        if (!m_daqAlarmBox->isVisible())
            m_daqAlarmBox->show();
    }
    m_daqAlarmBox->raise();
    m_daqAlarmBox->activateWindow();
    QApplication::beep();
    appendLog(QStringLiteral("DAQ 超限%1：%2，阈值 %3")
                  .arg(event.triggeredByThresholdChange ? QStringLiteral("（阈值变更触发）") : QString())
                  .arg(exceeded.join(QStringLiteral("，")))
                  .arg(QString::number(event.threshold, 'g', 6)),
              QColor(200, 0, 0));
}

void MainWindow::onDaqRequestTimedOut(qint64 timestampMs, int)
{
    const double key = timestampMs / 1000.0;
    appendDaqPlotGap(key);
    m_daqLastKey = qMax(m_daqLastKey, key);
    updateDaqTableStatusAll(QStringLiteral("通信超时"), QColor(0xff, 0xf3, 0xe0), QColor(0xe6, 0x51, 0x00));
    appendLog(QStringLiteral("DAQ 请求超时（%1 ms 内未收到完整应答）")
                  .arg(m_daqController->config().timeoutMs),
              QColor(230, 120, 0));
    scheduleDaqReplot(true);
}

void MainWindow::onDaqDeviceException(quint8 functionCode, quint8 exceptionCode)
{
    const double key = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    appendDaqPlotGap(key);
    m_daqLastKey = qMax(m_daqLastKey, key);
    const QString text = QStringLiteral("异常 0x%1").arg(exceptionCode, 2, 16, QLatin1Char('0'));
    updateDaqTableStatusAll(text, QColor(0xff, 0xeb, 0xee), QColor(0xc6, 0x28, 0x28));
    appendLog(QStringLiteral("DAQ 功能码 0x%1 返回 Modbus 异常码 0x%2")
                  .arg(functionCode, 2, 16, QLatin1Char('0'))
                  .arg(exceptionCode, 2, 16, QLatin1Char('0')),
              QColor(200, 0, 0));
    scheduleDaqReplot(true);
}

void MainWindow::onDaqBytesSent(const QByteArray &bytes)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("DAQ TX → ") + protocol::toHex(bytes), QColor(21, 101, 192));
}

void MainWindow::onDaqBytesReceived(const QByteArray &bytes)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("DAQ RX ← ") + protocol::toHex(bytes), QColor(46, 125, 50));
}

void MainWindow::updateDaqStats()
{
    updateStatusBarLabels();
}

void MainWindow::resetDaqData()
{
    m_daqHistory.clear();
    m_expSession.onDaqCleared();
    m_daqExportedTotalAppended = 0;
    clearDaqPlots();
    m_updatingDaqTable = true;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        m_daqTable->item(ch, ColValue)->setText(QStringLiteral("--"));
        m_daqTable->item(ch, ColElec)->setText(QStringLiteral("--"));
        m_daqTable->item(ch, ColElec)->setToolTip(QString());
        m_daqTable->item(ch, ColStatus)->setText(QStringLiteral("空闲"));
        m_daqTable->item(ch, ColStatus)->setBackground(QBrush());
        m_daqTable->item(ch, ColStatus)->setForeground(QBrush());
        updateDaqPlotTitle(ch);
    }
    m_updatingDaqTable = false;
    m_daqAlarm.reset();
    updateDaqMaxLabel(nullptr);
    updateDaqAlarmStateLabel();
    updateStatusBarLabels();
    updateDaqHistoryLabel();
    updateExperimentUiState();
    appendLog(QStringLiteral("DAQ 历史数据已清空"));
}

void MainWindow::clearDaqData()
{
    if (m_daqHistory.isEmpty() && !m_daqHasPlotData)
        return;
    if (hasUnexportedDaqData()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("清空 DAQ 数据"),
            QStringLiteral("DAQ 有 %1 帧数据尚未导出，清空后无法恢复。确定清空？")
                .arg(unexportedDaqRowCount()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }
    resetDaqData();
    replotDaqVisible();
}

int MainWindow::unexportedDaqRowCount() const
{
    const quint64 total = m_daqHistory.totalAppended();
    const quint64 exported = qMin(total, m_daqExportedTotalAppended);
    return static_cast<int>(qMin<quint64>(static_cast<quint64>(m_daqHistory.size()), total - exported));
}

bool MainWindow::hasUnexportedDaqData() const
{
    return unexportedDaqRowCount() > 0;
}

bool MainWindow::isAnyExportRunning() const
{
    return m_exportWatcher.isRunning() || m_daqExportWatcher.isRunning() || m_batchExportWatcher.isRunning();
}

void MainWindow::updateDaqHistoryLabel()
{
    const int total = m_daqHistory.size();
    if (total == 0) {
        m_daqHistoryLabel->setText(QStringLiteral("DAQ 历史记录：0 帧"));
    } else {
        const int unexported = unexportedDaqRowCount();
        const int exportedInWindow = total - unexported;
        QString text = QStringLiteral("DAQ 历史记录：%1 帧（已导出 %2 帧）\n起始：%3")
                           .arg(total)
                           .arg(exportedInWindow)
                           .arg(formatLocalTime(m_daqHistory.at(0).timestampMs));
        if (m_daqHistory.droppedSamples() > 0) {
            text += QStringLiteral("\n已滚动淘汰最旧 %1 帧（内存上限 %2 帧）")
                        .arg(m_daqHistory.droppedSamples())
                        .arg(m_daqHistory.maxSamples());
        }
        m_daqHistoryLabel->setText(text);
    }
    m_daqExportButton->setEnabled(!isAnyExportRunning() && total > 0);
}

void MainWindow::exportDaqCsv()
{
    if (isAnyExportRunning())
        return;
    if (m_daqHistory.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出 DAQ CSV"),
                                 QStringLiteral("当前没有可导出的 DAQ 数据。"));
        return;
    }
    QString dir = m_lastExportDir;
    if (dir.isEmpty() || !QDir(dir).exists())
        dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString suggested = QDir(dir).filePath(
        QStringLiteral("DAQ_%1.csv").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 DAQ CSV"), suggested,
                                                QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
        path += QStringLiteral(".csv");
    m_lastExportDir = QFileInfo(path).absolutePath();

    const daq::DaqHistory::Snapshot snapshot = m_daqHistory.snapshot();
    const quint64 session = m_daqHistory.sessionId();
    const quint64 totalAppended = m_daqHistory.totalAppended();
    m_daqExportWatcher.setFuture(QtConcurrent::run([path, snapshot, session, totalAppended]() {
        ExportResult result;
        result.path = path;
        result.rows = snapshot.size();
        result.sessionId = session;
        result.totalAppended = totalAppended;
        result.ok = daq::csv::write(path, snapshot, &result.error, false);
        return result;
    }));
    appendLog(QStringLiteral("DAQ 开始导出 %1 帧记录 → %2").arg(snapshot.size()).arg(QDir::toNativeSeparators(path)));
    updateDaqHistoryLabel();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
}

void MainWindow::onDaqExportFinished()
{
    const ExportResult r = m_daqExportWatcher.result();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
    if (r.ok) {
        if (r.sessionId == m_daqHistory.sessionId())
            m_daqExportedTotalAppended = qMax(m_daqExportedTotalAppended, r.totalAppended);
        updateDaqHistoryLabel();
        const QString msg = QStringLiteral("DAQ 已导出 %1 帧记录：%2")
                                .arg(r.rows)
                                .arg(QDir::toNativeSeparators(r.path));
        appendLog(msg);
        statusBar()->showMessage(msg, 10000);
        showNonModalMessage(QMessageBox::Information, QStringLiteral("DAQ 导出完成"), msg);
    } else {
        updateDaqHistoryLabel();
        appendLog(QStringLiteral("DAQ 导出失败：%1").arg(r.error), QColor(200, 0, 0));
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("DAQ 导出失败"),
            QStringLiteral("导出失败：%1\n\n文件：%2\n\n可能文件正被 Excel 等程序打开。"
                           "内存中的数据未受影响，可关闭文件后重新导出。")
                .arg(r.error, QDir::toNativeSeparators(r.path)));
    }
}

void MainWindow::trimDaqChannelGraph(int channel)
{
    QCPGraph *graph = m_daqPlots[static_cast<size_t>(channel)]->graph(0);
    const int count = graph->dataCount();
    if (count <= kMaxPlotPointsPerChannel)
        return;
    const auto data = graph->data();
    const int excess = count - kMaxPlotPointsPerChannel;
    const double cutoffKey = (data->constBegin() + excess)->key;
    data->removeBefore(cutoffKey);
    while (graph->dataCount() > kMaxPlotPointsPerChannel && !data->isEmpty()) {
        const int prevCount = graph->dataCount();
        data->remove(data->constBegin()->key);
        if (graph->dataCount() == prevCount)
            break;
    }
    m_daqAllTimeRangeDirty[static_cast<size_t>(channel)] = true;
}

void MainWindow::recomputeDaqAllTimeRange(int channel)
{
    const size_t chIdx = static_cast<size_t>(channel);
    const auto data = m_daqPlots[chIdx]->graph(0)->data();
    bool found = false;
    double lo = 0.0;
    double hi = 0.0;
    for (auto it = data->constBegin(); it != data->constEnd(); ++it) {
        if (qIsNaN(it->value))
            continue;
        if (!found) {
            lo = hi = it->value;
            found = true;
        } else {
            lo = qMin(lo, it->value);
            hi = qMax(hi, it->value);
        }
    }
    m_daqHasAllTimeRange[chIdx] = found;
    m_daqAllTimeMin[chIdx] = lo;
    m_daqAllTimeMax[chIdx] = hi;
    m_daqAllTimeRangeDirty[chIdx] = false;
}

void MainWindow::appendDaqPlotGap(double key)
{
    if (!m_daqHasPlotData)
        return;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        QCPGraph *graph = m_daqPlots[static_cast<size_t>(ch)]->graph(0);
        const auto data = graph->data();
        if (!data->isEmpty() && qIsNaN((data->constEnd() - 1)->value))
            continue;
        graph->addData(key, std::numeric_limits<double>::quiet_NaN());
        trimDaqChannelGraph(ch);
    }
}

void MainWindow::clearDaqPlots()
{
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const size_t chIdx = static_cast<size_t>(ch);
        m_daqPlots[chIdx]->graph(0)->data()->clear();
        m_daqAllTimeMin[chIdx] = 0.0;
        m_daqAllTimeMax[chIdx] = 0.0;
        m_daqHasAllTimeRange[chIdx] = false;
        m_daqAllTimeRangeDirty[chIdx] = false;
    }
    m_daqHasPlotData = false;
    m_daqLastKey = 0.0;
}

double MainWindow::daqWindowSeconds() const
{
    return m_daqWindowCombo ? m_daqWindowCombo->currentData().toDouble() : 300.0;
}

void MainWindow::updateDaqFollowRange()
{
    if (!m_daqFollowCheck->isChecked() || !m_daqHasPlotData)
        return;

    const double upper = m_daqLastKey;
    double lower = upper - 60.0;
    const double window = daqWindowSeconds();
    if (window > 0.0) {
        lower = upper - window;
    } else {
        bool foundEarliest = false;
        double earliest = upper - 60.0;
        for (int ch = 0; ch < daq::kChannelCount; ++ch) {
            const auto data = m_daqPlots[static_cast<size_t>(ch)]->graph(0)->data();
            if (!data->isEmpty()) {
                const double k = data->constBegin()->key;
                if (!foundEarliest || k < earliest) {
                    earliest = k;
                    foundEarliest = true;
                }
            }
        }
        lower = earliest;
        if (upper - lower < 10.0)
            lower = upper - 10.0;
    }
    const double margin = qMax(1.0, (upper - lower) * 0.02);

    m_daqSyncingRange = true;
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        const size_t chIdx = static_cast<size_t>(ch);
        QCustomPlot *plot = m_daqPlots[chIdx];
        plot->xAxis->setRange(lower, upper + margin);

        bool found = false;
        double lo = 0.0;
        double hi = 0.0;
        if (window <= 0.0) {
            if (m_daqAllTimeRangeDirty[chIdx])
                recomputeDaqAllTimeRange(ch);
            if (m_daqHasAllTimeRange[chIdx]) {
                lo = m_daqAllTimeMin[chIdx];
                hi = m_daqAllTimeMax[chIdx];
                found = true;
            }
        } else {
            const auto data = plot->graph(0)->data();
            for (auto it = data->findBegin(lower, false); it != data->constEnd() && it->key <= upper; ++it) {
                if (qIsNaN(it->value))
                    continue;
                if (!found) {
                    lo = hi = it->value;
                    found = true;
                } else {
                    lo = qMin(lo, it->value);
                    hi = qMax(hi, it->value);
                }
            }
        }
        if (found) {
            const double span = qMax(hi - lo, 0.05);
            const double mid = (hi + lo) / 2.0;
            const double half = span / 2.0 * 1.25;
            plot->yAxis->setRange(mid - half, mid + half);
        }
    }
    m_daqSyncingRange = false;
}

void MainWindow::onDaqPlotXRangeChanged(const QCPRange &range)
{
    if (m_daqSyncingRange)
        return;
    auto *source = qobject_cast<QCPAxis *>(sender());
    m_daqSyncingRange = true;
    for (QCustomPlot *plot : m_daqPlots) {
        if (plot && plot->xAxis != source) {
            plot->xAxis->setRange(range);
            if (plot->isVisible())
                plot->replot(QCustomPlot::rpQueuedReplot);
        }
    }
    m_daqSyncingRange = false;
}

void MainWindow::onDaqUserPlotInteraction()
{
    if (m_daqFollowCheck->isChecked())
        m_daqFollowCheck->setChecked(false);
}

void MainWindow::resetDaqView()
{
    if (!m_daqFollowCheck->isChecked())
        m_daqFollowCheck->setChecked(true);
    else
        scheduleDaqReplot(true);
}

void MainWindow::replotDaqVisible()
{
    for (int ch = 0; ch < daq::kChannelCount; ++ch) {
        QCustomPlot *plot = m_daqPlots[static_cast<size_t>(ch)];
        const daq::ChannelConfig &cfg = m_daqChannelConfigs[static_cast<size_t>(ch)];
        if (plot && cfg.enabled && cfg.showPlot)
            plot->replot(QCustomPlot::rpQueuedReplot);
    }
}

void MainWindow::scheduleDaqReplot(bool immediate)
{
    if (immediate) {
        if (m_daqReplotTimer && m_daqReplotTimer->isActive())
            m_daqReplotTimer->stop();
        m_daqReplotPending = false;
        updateDaqFollowRange();
        replotDaqVisible();
        return;
    }
    m_daqReplotPending = true;
    if (m_daqReplotTimer && !m_daqReplotTimer->isActive())
        m_daqReplotTimer->start(50);
}

void MainWindow::flushDaqReplot()
{
    if (!m_daqReplotPending)
        return;
    m_daqReplotPending = false;
    updateDaqFollowRange();
    replotDaqVisible();
}

void MainWindow::updateDaqUiState()
{
    const bool open = m_daqSerial->isOpen();
    const bool running = m_daqController->isRunning();
    const bool syncing = m_daqController->isSyncingMetadata();
    const bool busy = running || syncing;
    const bool exporting = isAnyExportRunning();

    for (QWidget *w : {static_cast<QWidget *>(m_daqPortCombo), static_cast<QWidget *>(m_daqRefreshPortsButton),
                       static_cast<QWidget *>(m_daqBaudCombo), static_cast<QWidget *>(m_daqDataBitsCombo),
                       static_cast<QWidget *>(m_daqParityCombo), static_cast<QWidget *>(m_daqStopBitsCombo)})
        w->setEnabled(!open);
    m_daqStationSpin->setEnabled(!busy);
    m_daqPeriodSpin->setEnabled(!busy);
    m_daqTimeoutSpin->setEnabled(!busy);
    m_daqRangeModeCombo->setEnabled(!busy);

    m_daqConnectButton->setText(open ? QStringLiteral("关闭 DAQ 串口") : QStringLiteral("打开 DAQ 串口"));
    m_daqConnectButton->setEnabled(!syncing);
    m_daqSyncButton->setEnabled(open && !busy);
    m_daqStartButton->setEnabled(open && (running || !syncing));
    m_daqStartButton->setText(running ? QStringLiteral("停止 DAQ 采集") : QStringLiteral("开始 DAQ 采集"));
    m_daqExportButton->setText(m_daqExportWatcher.isRunning() || m_batchExportWatcher.isRunning()
                                   ? QStringLiteral("正在导出…")
                                   : QStringLiteral("导出 DAQ CSV"));
    m_daqExportButton->setEnabled(!exporting && !m_daqHistory.isEmpty());

    if (m_daqTable) {
        m_updatingDaqTable = true;
        for (int ch = 0; ch < daq::kChannelCount; ++ch) {
            auto setItemEditable = [running](QTableWidgetItem *item, bool canEdit, bool checkable) {
                if (!item)
                    return;
                Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
                if (checkable && canEdit)
                    f |= Qt::ItemIsUserCheckable;
                else if (!checkable && canEdit)
                    f |= Qt::ItemIsEditable;
                item->setFlags(f);
            };
            setItemEditable(m_daqTable->item(ch, ColEnabled), !running, true);
            setItemEditable(m_daqTable->item(ch, ColPlot), true, true);
            setItemEditable(m_daqTable->item(ch, ColName), !running, false);
            setItemEditable(m_daqTable->item(ch, ColScaleK), !running, false);
            setItemEditable(m_daqTable->item(ch, ColOffsetB), !running, false);
            setItemEditable(m_daqTable->item(ch, ColUnit), !running, false);
        }
        m_updatingDaqTable = false;
    }
    updateDaqRangeColumnDisplay();
    updateStatusBarLabels();
    updateExperimentUiState();
}

void MainWindow::updateExperimentUiState()
{
    if (!m_expStartAllButton)
        return;
    const bool canStartNtc = m_serial->isOpen() && !m_controller->isRunning();
    const bool canStartDaq = m_daqSerial->isOpen() && !m_daqController->isRunning()
        && !m_daqController->isSyncingMetadata();
    const bool anyRunning = m_controller->isRunning() || m_daqController->isRunning();
    const bool hasCurrentNtc = m_expSession.shouldBatchExportNtc(m_history.size(), m_history.totalAppended());
    const bool hasCurrentDaq =
        m_expSession.shouldBatchExportDaq(m_daqHistory.size(), m_daqHistory.totalAppended());

    m_expStartAllButton->setEnabled(canStartNtc || canStartDaq);
    m_expStopAllButton->setEnabled(anyRunning);
    m_expExportAllButton->setEnabled(!isAnyExportRunning() && (hasCurrentNtc || hasCurrentDaq));
    m_expExportAllButton->setText(m_batchExportWatcher.isRunning()
                                      ? QStringLiteral("正在导出实验…")
                                      : QStringLiteral("一键导出实验"));
}

void MainWindow::updateStatusBarLabels()
{
    if (m_connectionLabel) {
        const bool ntcOpen = m_serial->isOpen();
        const bool ntcRun = m_controller->isRunning();
        const bool ntcInterlock = m_interlock.isActive();
        QString ntcText = ntcOpen
            ? QStringLiteral("NTC: ● %1 (%2)").arg(m_serial->portName(),
                                                  ntcRun ? QStringLiteral("采集中") : QStringLiteral("空闲"))
            : QStringLiteral("NTC: ● 未连接");
        if (m_lastNtcSampleMs >= 0)
            ntcText += QStringLiteral(" · %1").arg(formatShortTime(m_lastNtcSampleMs));
        if (ntcInterlock)
            ntcText += QStringLiteral(" · [超温联锁]");
        m_connectionLabel->setText(ntcText);
        m_connectionLabel->setStyleSheet(ntcInterlock
                                             ? QStringLiteral("color:#b71c1c; font-weight:bold;")
                                             : (ntcOpen ? (ntcRun ? QStringLiteral("color:#1b5e20;")
                                                                  : QStringLiteral("color:#0d47a1;"))
                                                        : QStringLiteral("color:#757575;")));
    }

    if (m_daqConnectionLabel) {
        const bool daqOpen = m_daqSerial->isOpen();
        const bool daqRun = m_daqController->isRunning();
        const bool daqSync = m_daqController->isSyncingMetadata();
        const bool daqInterlock = m_daqInterlock.isActive();
        QString daqState = QStringLiteral("空闲");
        if (daqSync)
            daqState = QStringLiteral("同步中");
        else if (daqRun)
            daqState = QStringLiteral("采集中");
        QString daqText = daqOpen
            ? QStringLiteral("DAQ: ● %1 (%2)").arg(m_daqSerial->portName(), daqState)
            : QStringLiteral("DAQ: ● 未连接");
        if (m_lastDaqSampleMs >= 0)
            daqText += QStringLiteral(" · %1").arg(formatShortTime(m_lastDaqSampleMs));
        if (daqInterlock)
            daqText += QStringLiteral(" · [超限联锁]");
        m_daqConnectionLabel->setText(daqText);
        m_daqConnectionLabel->setStyleSheet(daqInterlock
                                                ? QStringLiteral("color:#b71c1c; font-weight:bold;")
                                                : (daqOpen ? (daqRun ? QStringLiteral("color:#1b5e20;")
                                                                     : QStringLiteral("color:#0d47a1;"))
                                                           : QStringLiteral("color:#757575;")));
    }

    if (m_statsLabel) {
        const bool daqTabActive = m_mainTabs && m_mainTabs->currentIndex() == 1;
        if (daqTabActive) {
            const daq::DaqController::Stats st = m_daqController->stats();
            m_statsLabel->setText(
                QStringLiteral("DAQ 请求 %1 | 成功 %2 | 超时 %3 | CRC错 %4 | 异常 %5 | 跳过 %6 | 延迟 %7")
                    .arg(st.requests)
                    .arg(st.samples)
                    .arg(st.timeouts)
                    .arg(st.crcErrors)
                    .arg(st.exceptions)
                    .arg(st.skippedTicks)
                    .arg(st.lastLatencyMs >= 0 ? QStringLiteral("%1 ms").arg(st.lastLatencyMs)
                                               : QStringLiteral("--")));
        } else {
            const AcquisitionController::Stats st = m_controller->stats();
            m_statsLabel->setText(
                QStringLiteral("NTC 请求 %1 | 成功 %2 | 超时 %3 | CRC错 %4 | 异常 %5 | 跳过 %6 | 延迟 %7")
                    .arg(st.requests)
                    .arg(st.samples)
                    .arg(st.timeouts)
                    .arg(st.crcErrors)
                    .arg(st.exceptions)
                    .arg(st.skippedTicks)
                    .arg(st.lastLatencyMs >= 0 ? QStringLiteral("%1 ms").arg(st.lastLatencyMs)
                                               : QStringLiteral("--")));
        }
    }
}

void MainWindow::startAllAcquisitions()
{
    const bool wantNtc = m_serial->isOpen() && !m_controller->isRunning();
    const bool wantDaq = m_daqSerial->isOpen() && !m_daqController->isRunning()
        && !m_daqController->isSyncingMetadata();
    if (!wantNtc && !wantDaq) {
        QMessageBox::information(this, QStringLiteral("全部开始"),
                                 QStringLiteral("没有待启动的已连接串口设备。"));
        return;
    }

    const AcquisitionController::Config ntcCfg = currentConfig();
    QString err;
    if (wantNtc && !AcquisitionController::validateConfig(ntcCfg, &err)) {
        QMessageBox::warning(this, QStringLiteral("NTC 参数错误"), err);
        return;
    }
    const daq::DaqController::Config daqCfg = currentDaqConfig();
    if (wantDaq && !daq::DaqController::validateConfig(daqCfg, &err)) {
        QMessageBox::warning(this, QStringLiteral("DAQ 参数错误"), err);
        return;
    }

    const bool ntcWasRunning = m_controller->isRunning();
    const bool daqWasRunning = m_daqController->isRunning();
    const bool ntcHadData = !m_history.isEmpty();
    const bool daqHadData = !m_daqHistory.isEmpty();
    const bool ntcHasData = wantNtc && ntcHadData;
    const bool daqHasData = wantDaq && daqHadData;
    bool choseNewExperiment = false;
    if (ntcHasData || daqHasData) {
        QString msg = QStringLiteral("检测到已有历史数据：\n");
        if (ntcHasData)
            msg += QStringLiteral("- NTC：%1 条（未导出 %2 条）\n").arg(m_history.size()).arg(unexportedRowCount());
        if (daqHasData)
            msg += QStringLiteral("- DAQ：%1 帧（未导出 %2 帧）\n")
                       .arg(m_daqHistory.size())
                       .arg(unexportedDaqRowCount());
        msg += QStringLiteral("\n新实验：清空待启动设备的历史并开始。\n继续追加：保留历史接着记录。");

        QMessageBox box(QMessageBox::Question, QStringLiteral("全部开始采集"), msg, QMessageBox::NoButton, this);
        QPushButton *newBtn = box.addButton(QStringLiteral("新实验（清空）"), QMessageBox::DestructiveRole);
        QPushButton *appendBtn = box.addButton(QStringLiteral("继续追加"), QMessageBox::AcceptRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(appendBtn);
        box.exec();

        if (box.clickedButton() == newBtn) {
            choseNewExperiment = true;
            if (ntcHasData)
                resetData();
            if (daqHasData)
                resetDaqData();
        } else if (box.clickedButton() != appendBtn) {
            return;
        }
    }

    bool ntcStarted = false;
    bool daqStarted = false;

    if (wantNtc && m_serial->isOpen() && !m_controller->isRunning()) {
        m_controller->setConfig(ntcCfg);
        m_controller->resetStats();
        m_alarm.reset();
        m_acqErrorHandledInStart = false;
        if (m_controller->start(&err)) {
            ntcStarted = true;
            m_followCheck->setChecked(true);
            appendLog(QStringLiteral("NTC 已随实验一键启动"));
        } else if (!m_acqErrorHandledInStart) {
            showNonModalMessage(QMessageBox::Warning, QStringLiteral("NTC 启动失败"), err);
        }
    }

    if (wantDaq && m_daqSerial->isOpen() && !m_daqController->isRunning()) {
        m_daqController->setChannelConfigs(m_daqChannelConfigs);
        m_daqController->setConfig(daqCfg);
        m_daqController->resetStats();
        m_daqAlarm.reset();
        m_daqErrorHandledInStart = false;
        if (m_daqController->start(&err)) {
            daqStarted = true;
            m_daqFollowCheck->setChecked(true);
            appendLog(QStringLiteral("DAQ 已随实验一键启动"));
        } else if (!m_daqErrorHandledInStart) {
            showNonModalMessage(QMessageBox::Warning, QStringLiteral("DAQ 启动失败"), err);
        }
    }

    if (ntcStarted || daqStarted) {
        m_expSession.onAcquisitionStarted(ntcStarted, daqStarted, ntcWasRunning, daqWasRunning,
                                          choseNewExperiment, ntcHadData && !choseNewExperiment,
                                          daqHadData && !choseNewExperiment,
                                          m_history.totalAppended(), m_daqHistory.totalAppended());
    }

    updateUiState();
    updateDaqUiState();
}

void MainWindow::stopAllAcquisitions()
{
    stopAcquisition(QStringLiteral("全局全部停止"));
    stopDaqAcquisition(QStringLiteral("全局全部停止"));
}

void MainWindow::exportExperimentCsv()
{
    if (isAnyExportRunning())
        return;

    // Freeze both device snapshots and session bounds at the exact same instant
    // before any modal directory/conflict dialog runs.
    const int ntcSize = m_history.size();
    const quint64 ntcTotal = m_history.totalAppended();
    const quint64 ntcSession = m_history.sessionId();
    const int ntcStartIdx = m_expSession.ntcBatchExportStartIndex(ntcSize, ntcTotal);
    const quint64 ntcSliceStartTotal = m_expSession.ntcSessionStartTotal();
    const bool ntcStale = m_expSession.hasStaleNtcData(ntcSize, ntcTotal);
    const bool hasNtc = m_expSession.shouldBatchExportNtc(ntcSize, ntcTotal);

    const int daqSize = m_daqHistory.size();
    const quint64 daqTotal = m_daqHistory.totalAppended();
    const quint64 daqSession = m_daqHistory.sessionId();
    const int daqStartIdx = m_expSession.daqBatchExportStartIndex(daqSize, daqTotal);
    const quint64 daqSliceStartTotal = m_expSession.daqSessionStartTotal();
    const bool daqStale = m_expSession.hasStaleDaqData(daqSize, daqTotal);
    const bool hasDaq = m_expSession.shouldBatchExportDaq(daqSize, daqTotal);

    if (!hasNtc && !hasDaq) {
        QString msg = QStringLiteral("当前实验会话没有可导出的数据。");
        if (ntcStale || daqStale) {
            msg += QStringLiteral("\n\n注：上一次实验残留的设备历史数据未纳入本次一键导出，仍可在对应设备页面单独导出。");
        }
        QMessageBox::information(this, QStringLiteral("一键导出实验"), msg);
        return;
    }

    QVector<Sample> ntcSnapshot;
    if (hasNtc) {
        const QVector<Sample> fullNtc = m_history.snapshot();
        ntcSnapshot = (ntcStartIdx > 0) ? fullNtc.mid(ntcStartIdx) : fullNtc;
    }
    daq::DaqHistory::Snapshot daqSnapshot;
    if (hasDaq)
        daqSnapshot = m_daqHistory.snapshot().sliceFrom(daqStartIdx);

    QString dir = m_lastExportDir;
    if (dir.isEmpty() || !QDir(dir).exists())
        dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString chosenDir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择实验导出目录"), dir);
    if (chosenDir.isEmpty())
        return;
    m_lastExportDir = chosenDir;

    QString prefix = sanitizeExperimentPrefix(m_expPrefixEdit->text());
    if (prefix.isEmpty())
        prefix = QStringLiteral("exp_%1").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));

    ExperimentExportPlan plan = planExperimentExport(chosenDir, prefix, hasNtc, hasDaq);
    if (!plan.conflictingFiles.isEmpty()) {
        const QString nextPrefix = findNextAvailableExperimentPrefix(chosenDir, prefix, hasNtc, hasDaq);
        QStringList displayFiles;
        for (const QString &p : qAsConst(plan.conflictingFiles))
            displayFiles << QStringLiteral("- ") + QDir::toNativeSeparators(p);

        QMessageBox box(
            QMessageBox::Warning, QStringLiteral("文件已存在"),
            QStringLiteral("目录中已存在以下同名实验文件：\n%1\n\n请选择处理方式：").arg(displayFiles.join(QLatin1Char('\n'))),
            QMessageBox::NoButton, this);
        QPushButton *renumberBtn =
            box.addButton(QStringLiteral("生成新编号 (%1)").arg(nextPrefix), QMessageBox::AcceptRole);
        QPushButton *overwriteBtn = box.addButton(QStringLiteral("确认覆盖"), QMessageBox::DestructiveRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(renumberBtn);
        box.exec();

        if (isAnyExportRunning())
            return;
        if (box.clickedButton() == renumberBtn) {
            plan = planExperimentExport(chosenDir, nextPrefix, hasNtc, hasDaq);
        } else if (box.clickedButton() != overwriteBtn) {
            return;
        }
    }

    if (ntcStale) {
        appendLog(hasNtc
                      ? QStringLiteral("一键导出提示：NTC 已跳过更早实验的前 %1 条旧记录，仅导出本次新增区间")
                            .arg(ntcStartIdx)
                      : QStringLiteral("一键导出提示：NTC 内存数据属于上一次实验，已排除（可在 NTC 页单独导出）"),
                  QColor(120, 120, 120));
    }
    if (daqStale) {
        appendLog(hasDaq
                      ? QStringLiteral("一键导出提示：DAQ 已跳过更早实验的前 %1 帧旧记录，仅导出本次新增区间")
                            .arg(daqStartIdx)
                      : QStringLiteral("一键导出提示：DAQ 内存数据属于上一次实验，已排除（可在 DAQ 页单独导出）"),
                  QColor(120, 120, 120));
    }

    const QString ntcPath = plan.ntcPath;
    const QString daqPath = plan.daqPath;

    m_batchExportWatcher.setFuture(QtConcurrent::run(
        [hasNtc, ntcPath, ntcSnapshot, ntcSession, ntcTotal, ntcSliceStartTotal,
         hasDaq, daqPath, daqSnapshot, daqSession, daqTotal, daqSliceStartTotal]() {
            BatchExportResult res;
            if (hasNtc) {
                res.ntcAttempted = true;
                res.ntcPath = ntcPath;
                res.ntcRows = ntcSnapshot.size();
                res.ntcSessionId = ntcSession;
                res.ntcTotalAppended = ntcTotal;
                res.ntcSliceStartTotal = ntcSliceStartTotal;
                res.ntcOk = csv::write(ntcPath, ntcSnapshot, &res.ntcError);
            }
            if (hasDaq) {
                res.daqAttempted = true;
                res.daqPath = daqPath;
                res.daqSamples = daqSnapshot.size();
                res.daqSessionId = daqSession;
                res.daqTotalAppended = daqTotal;
                res.daqSliceStartTotal = daqSliceStartTotal;
                res.daqOk = daq::csv::write(daqPath, daqSnapshot, &res.daqError, false);
            }
            return res;
        }));

    appendLog(QStringLiteral("开始一键导出实验 [%1] → %2")
                  .arg(plan.prefix, QDir::toNativeSeparators(chosenDir)));
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();
}

void MainWindow::onBatchExportFinished()
{
    const BatchExportResult r = m_batchExportWatcher.result();
    updateUiState();
    updateDaqUiState();
    updateExperimentUiState();

    QStringList okLines;
    QStringList errLines;

    if (r.ntcAttempted) {
        if (r.ntcOk) {
            if (r.ntcSessionId == m_history.sessionId()
                && r.ntcSliceStartTotal <= m_exportedTotalAppended)
                m_exportedTotalAppended = qMax(m_exportedTotalAppended, r.ntcTotalAppended);
            okLines << QStringLiteral("NTC (%1 条)：%2")
                           .arg(r.ntcRows)
                           .arg(QDir::toNativeSeparators(r.ntcPath));
        } else {
            errLines << QStringLiteral("NTC 导出失败 (%1)：%2")
                            .arg(r.ntcError, QDir::toNativeSeparators(r.ntcPath));
        }
    }
    if (r.daqAttempted) {
        if (r.daqOk) {
            if (r.daqSessionId == m_daqHistory.sessionId()
                && r.daqSliceStartTotal <= m_daqExportedTotalAppended)
                m_daqExportedTotalAppended = qMax(m_daqExportedTotalAppended, r.daqTotalAppended);
            okLines << QStringLiteral("DAQ (%1 帧)：%2")
                           .arg(r.daqSamples)
                           .arg(QDir::toNativeSeparators(r.daqPath));
        } else {
            errLines << QStringLiteral("DAQ 导出失败 (%1)：%2")
                            .arg(r.daqError, QDir::toNativeSeparators(r.daqPath));
        }
    }

    updateHistoryLabel();
    updateDaqHistoryLabel();

    if (errLines.isEmpty()) {
        const QString msg = okLines.join(QLatin1Char('\n'));
        appendLog(QStringLiteral("实验一键导出完成：") + okLines.join(QStringLiteral("；")));
        statusBar()->showMessage(QStringLiteral("实验数据已导出"), 10000);
        showNonModalMessage(QMessageBox::Information, QStringLiteral("实验导出完成"), msg);
    } else {
        const QString msg = (okLines + errLines).join(QLatin1Char('\n'));
        appendLog(QStringLiteral("实验导出出现错误：") + errLines.join(QStringLiteral("；")), QColor(200, 0, 0));
        showNonModalMessage(QMessageBox::Warning, QStringLiteral("实验导出部分失败"), msg);
    }
}
