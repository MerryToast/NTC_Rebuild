#include "MainWindow.h"

#include "CsvExporter.h"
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
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent>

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

const QString kSettingsOrg = QStringLiteral("ZYNLAB");
const QString kSettingsApp = QStringLiteral("NtcMonitor");

void selectComboData(QComboBox *combo, const QVariant &value)
{
    const int index = combo->findData(value);
    if (index >= 0)
        combo->setCurrentIndex(index);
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
{
    setWindowTitle(QStringLiteral("NTC 四通道温度监测 v%1").arg(QStringLiteral(APP_VERSION)));

    m_serial = new QSerialPort(this);
    m_controller = new AcquisitionController(this);
    m_controller->setDevice(m_serial);
    m_usg = new usg::UsgController(this);

    auto *rightSplitter = new QSplitter(Qt::Vertical);
    rightSplitter->addWidget(buildPlotArea());
    rightSplitter->addWidget(buildLogPanel());
    rightSplitter->setStretchFactor(0, 5);
    rightSplitter->setStretchFactor(1, 1);
    rightSplitter->setChildrenCollapsible(false);

    auto *rightContainer = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);
    rightLayout->addWidget(buildUsgToolbar(), 0);
    rightLayout->addWidget(rightSplitter, 1);

    auto *scroll = new QScrollArea;
    scroll->setWidget(buildControlPanel());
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
    m_statsLabel = new QLabel;
    statusBar()->addPermanentWidget(m_statsLabel);
    statusBar()->addWidget(m_connectionLabel);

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

    loadSettings();
    refreshPorts();
    onThresholdChanged();
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("--"), ChannelState::Idle);
    updateMaxLabel(nullptr);
    updateHistoryLabel();
    updateStats();
    updateUiState();
    updateUsgUiState();
    resize(1366, 860);
    restoreWindowGeometry();

    if (!QStandardPaths::isTestModeEnabled())
        QTimer::singleShot(0, this, &MainWindow::refreshUsgResources);
}

MainWindow::~MainWindow()
{
    m_controller->stop();
    if (m_serial->isOpen())
        m_serial->close();
    if (m_usg)
        m_usg->shutdown(false);
    m_exportWatcher.waitForFinished();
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
    for (int baud : {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200})
        m_baudCombo->addItem(QString::number(baud), baud);
    selectComboData(m_baudCombo, 9600);
    serialForm->addRow(QStringLiteral("波特率"), m_baudCombo);

    m_dataBitsCombo = new QComboBox;
    m_dataBitsCombo->addItem(QStringLiteral("8"), int(QSerialPort::Data8));
    m_dataBitsCombo->addItem(QStringLiteral("7"), int(QSerialPort::Data7));
    serialForm->addRow(QStringLiteral("数据位"), m_dataBitsCombo);

    m_parityCombo = new QComboBox;
    m_parityCombo->addItem(QStringLiteral("无 (None)"), int(QSerialPort::NoParity));
    m_parityCombo->addItem(QStringLiteral("偶 (Even)"), int(QSerialPort::EvenParity));
    m_parityCombo->addItem(QStringLiteral("奇 (Odd)"), int(QSerialPort::OddParity));
    serialForm->addRow(QStringLiteral("校验位"), m_parityCombo);

    m_stopBitsCombo = new QComboBox;
    m_stopBitsCombo->addItem(QStringLiteral("1"), int(QSerialPort::OneStop));
    m_stopBitsCombo->addItem(QStringLiteral("2"), int(QSerialPort::TwoStop));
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
    m_timeoutSpin->setToolTip(QStringLiteral("等待一次应答的最长时间，必须小于采集周期。"));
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
    m_windowCombo->addItem(QStringLiteral("最近 1 分钟"), 60);
    m_windowCombo->addItem(QStringLiteral("最近 5 分钟"), 300);
    m_windowCombo->addItem(QStringLiteral("最近 10 分钟"), 600);
    m_windowCombo->addItem(QStringLiteral("最近 30 分钟"), 1800);
    m_windowCombo->addItem(QStringLiteral("最近 1 小时"), 3600);
    m_windowCombo->addItem(QStringLiteral("全部"), 0);
    m_windowCombo->setCurrentIndex(1);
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

    m_usgAutoOffCheck = new QCheckBox(QStringLiteral("超温自动关断 RF"));
    m_usgAutoOffCheck->setChecked(true);
    m_usgAutoOffCheck->setToolTip(
        QStringLiteral("NTC 有效通道最大值超过温度告警阈值时，立即自动关闭信号源 RF Out。"));
    row1->addWidget(m_usgAutoOffCheck);

    m_usgRfButton = new QPushButton(QStringLiteral("RF Out: OFF"));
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
    plot->addGraph();
    QPen pen(kChannelColors[channel]);
    pen.setWidthF(1.6);
    plot->graph(0)->setPen(pen);
    plot->graph(0)->setName(QStringLiteral("CH%1").arg(channel + 1));
    plot->graph(0)->setLineStyle(QCPGraph::lsLine);

    QSharedPointer<QCPAxisTickerDateTime> ticker(new QCPAxisTickerDateTime);
    ticker->setDateTimeFormat(QStringLiteral("HH:mm:ss"));
    ticker->setDateTimeSpec(Qt::LocalTime);
    plot->xAxis->setTicker(ticker);
    plot->xAxis->setLabel(QStringLiteral("时间"));
    plot->yAxis->setLabel(QStringLiteral("温度 (℃)"));
    plot->xAxis->grid()->setSubGridVisible(true);
    plot->yAxis->grid()->setSubGridVisible(true);
    plot->xAxis->grid()->setSubGridPen(QPen(QColor(230, 230, 230), 1, Qt::DotLine));
    plot->yAxis->grid()->setSubGridPen(QPen(QColor(230, 230, 230), 1, Qt::DotLine));

    plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    plot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    plot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);
    plot->setNoAntialiasingOnDrag(true);

    const double now = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    plot->xAxis->setRange(now - windowSeconds(), now);
    plot->yAxis->setRange(0.0, 100.0);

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
}

// ============================================================== connection

void MainWindow::refreshPorts()
{
    QString preferred = m_portCombo->currentData().toString();
    if (preferred.isEmpty())
        preferred = m_portCombo->property("preferredPort").toString();

    m_portCombo->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString text = info.portName();
        if (!info.description().isEmpty())
            text += QStringLiteral(" (%1)").arg(info.description());
        m_portCombo->addItem(text, info.portName());
        m_portCombo->setItemData(m_portCombo->count() - 1, info.systemLocation(), Qt::ToolTipRole);
    }
    if (ports.isEmpty())
        m_portCombo->addItem(QStringLiteral("未检测到串口"), QString());
    else
        selectComboData(m_portCombo, preferred);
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

    if (!m_history.isEmpty()) {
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
        if (box.clickedButton() == newButton)
            resetData();
        else if (box.clickedButton() != appendButton)
            return;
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
    m_overTempActive = false;
    m_hasLatestValidMax = false;
    appendPlotGap(QDateTime::currentMSecsSinceEpoch() / 1000.0);
    replotAll();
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

    int maxTenths = 0;
    int maxCh = -1;
    const bool validFound = AlarmMonitor::maxValid(sample, &maxTenths, &maxCh);
    if (validFound) {
        m_hasLatestValidMax = true;
        m_latestMaxTenths = maxTenths;
        m_latestMaxChannel = maxCh;
        evaluateOverTempInterlock(maxTenths, maxCh);
    }

    AlarmEvent event;
    if (m_alarm.evaluate(sample, &event))
        raiseAlarm(event, sample);
    updateAlarmStateLabel();

    updateHistoryLabel();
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
        appendLog(QStringLiteral("TX → ") + protocol::toHex(bytes), QColor(0, 70, 200));
}

void MainWindow::onBytesReceived(const QByteArray &bytes)
{
    if (m_logEnabledCheck->isChecked())
        appendLog(QStringLiteral("RX ← ") + protocol::toHex(bytes), QColor(0, 120, 0));
}

void MainWindow::updateStats()
{
    const AcquisitionController::Stats st = m_controller->stats();
    m_statsLabel->setText(QStringLiteral("请求 %1 | 成功 %2 | 超时 %3 | CRC错 %4 | 异常 %5 | 跳过 %6 | 延迟 %7")
                              .arg(st.requests)
                              .arg(st.samples)
                              .arg(st.timeouts)
                              .arg(st.crcErrors)
                              .arg(st.exceptions)
                              .arg(st.skippedTicks)
                              .arg(st.lastLatencyMs >= 0 ? QStringLiteral("%1 ms").arg(st.lastLatencyMs)
                                                         : QStringLiteral("--")));
}

// ==================================================================== data

void MainWindow::resetData()
{
    m_history.clear();
    m_exportedTotalAppended = 0;
    clearPlots();
    for (int ch = 0; ch < kChannelCount; ++ch)
        setChannelDisplay(ch, QStringLiteral("--"), ChannelState::Idle);
    updateMaxLabel(nullptr);
    m_overTempActive = false;
    m_hasLatestValidMax = false;
    m_alarm.reset();
    onThresholdChanged();
    updateHistoryLabel();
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
    m_exportButton->setEnabled(!m_exportWatcher.isRunning() && total > 0);
}

void MainWindow::exportCsv()
{
    if (m_exportWatcher.isRunning())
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
    appendLog(QStringLiteral("开始导出 %1 条记录 → %2").arg(snapshot.size()).arg(QDir::toNativeSeparators(path)));
    updateHistoryLabel();
    updateUiState();
}

void MainWindow::onExportFinished()
{
    const ExportResult r = m_exportWatcher.result();
    updateUiState();
    if (r.ok) {
        if (r.sessionId == m_history.sessionId())
            m_exportedTotalAppended = qMax(m_exportedTotalAppended, r.totalAppended);
        updateHistoryLabel();
        const QString msg = QStringLiteral("已导出 %1 条记录：%2").arg(r.rows).arg(QDir::toNativeSeparators(r.path));
        appendLog(msg);
        statusBar()->showMessage(msg, 10000);
        showNonModalMessage(QMessageBox::Information, QStringLiteral("导出完成"), msg);
    } else {
        updateHistoryLabel();
        appendLog(QStringLiteral("导出失败：%1").arg(r.error), QColor(200, 0, 0));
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
    if (!m_alarm.isEnabled())
        m_alarmStateLabel->setText(QStringLiteral("<span style='color:#757575'>告警已关闭</span>"));
    else if (m_alarm.isLatched())
        m_alarmStateLabel->setText(QStringLiteral("<b style='color:#b71c1c'>超温中</b>"));
    else
        m_alarmStateLabel->setText(QStringLiteral("<span style='color:#1b5e20'>正常</span>"));
}

void MainWindow::evaluateOverTempInterlock(int maxTenths, int maxChannel)
{
    const bool overNow = maxTenths > m_alarm.thresholdTenths();
    if (overNow) {
        if (m_usgAutoOffCheck->isChecked() && m_usg->isConnected()
            && (!m_overTempActive || !m_usg->state().hasRfOutput || m_usg->state().rfOutputOn)) {
            const QString reason = QStringLiteral("CH%1 温度 %2 ℃ 超过阈值 %3 ℃，已触发超温自动关断 RF Out")
                                       .arg(maxChannel + 1)
                                       .arg(formatTenths(maxTenths))
                                       .arg(formatTenths(m_alarm.thresholdTenths()));
            m_usg->emergencyRfOff(reason);
        }
        m_overTempActive = true;
    } else {
        m_overTempActive = false;
    }
}

void MainWindow::onThresholdChanged()
{
    const int newThresholdTenths = qRound(m_thresholdSpin->value() * 10.0);
    m_alarm.setThresholdTenths(newThresholdTenths);
    m_alarm.setEnabled(m_alarmEnabledCheck->isChecked());
    if (m_hasLatestValidMax)
        evaluateOverTempInterlock(m_latestMaxTenths, m_latestMaxChannel);
    else
        m_overTempActive = false;
    updateAlarmStateLabel();
    updateThresholdLines();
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
    const QString text =
        QStringLiteral("检测到温度超过阈值！\n\n"
                       "时间：%1\n"
                       "超限通道：%2\n"
                       "最大温度：CH%3  %4 ℃\n"
                       "告警阈值：%5 ℃（严格大于时触发）\n\n"
                       "温度回落到阈值及以下后，再次超限会重新提醒。")
            .arg(formatLocalTime(event.timestampMs))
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
    appendLog(QStringLiteral("温度超限：%1，阈值 %2 ℃")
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
    const bool exporting = m_exportWatcher.isRunning();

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
    m_exportButton->setText(exporting ? QStringLiteral("正在导出…") : QStringLiteral("导出 CSV"));
    m_exportButton->setEnabled(!exporting && !m_history.isEmpty());

    if (!open)
        m_connectionLabel->setText(QStringLiteral("● 未连接"));
    else
        m_connectionLabel->setText(QStringLiteral("● %1 已连接 · %2")
                                       .arg(m_serial->portName())
                                       .arg(running ? QStringLiteral("采集中") : QStringLiteral("空闲")));
    m_connectionLabel->setStyleSheet(open ? (running ? QStringLiteral("color:#1b5e20;")
                                                     : QStringLiteral("color:#0d47a1;"))
                                          : QStringLiteral("color:#757575;"));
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
    if (m_exportWatcher.isRunning()) {
        QMessageBox::information(this, QStringLiteral("请稍候"), QStringLiteral("CSV 正在导出，请等待完成后再退出。"));
        event->ignore();
        return;
    }
    const bool rfOn = m_usg && m_usg->isConnected() && m_usg->state().rfOutputOn;
    bool turnOffRfOnExit = false;

    if (rfOn) {
        QString text = QStringLiteral("USG3045M 的 RF Out 仍处于开启状态。\n");
        if (m_controller->isRunning())
            text += QStringLiteral("NTC 温度采集仍在进行。\n");
        if (hasUnexportedData())
            text += QStringLiteral("有 %1 条数据尚未导出，退出后将丢失。\n").arg(unexportedRowCount());
        text += QStringLiteral("\n建议在退出前关闭射频输出，是否继续退出？");

        QMessageBox box(QMessageBox::Warning, QStringLiteral("退出确认"), text, QMessageBox::NoButton, this);
        QPushButton *offAndExit = box.addButton(QStringLiteral("关闭 RF 并退出"), QMessageBox::AcceptRole);
        QPushButton *keepAndExit = box.addButton(QStringLiteral("保持 RF 并退出"), QMessageBox::DestructiveRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.setDefaultButton(offAndExit);
        m_closePromptOpen = true;
        box.exec();
        m_closePromptOpen = false;

        if (m_exportWatcher.isRunning()) {
            event->ignore();
            return;
        }
        if (box.clickedButton() == offAndExit) {
            turnOffRfOnExit = true;
        } else if (box.clickedButton() != keepAndExit) {
            event->ignore();
            return;
        }
    } else if (m_controller->isRunning() || hasUnexportedData()) {
        QString text;
        if (m_controller->isRunning())
            text += QStringLiteral("采集仍在进行。\n");
        if (hasUnexportedData())
            text += QStringLiteral("有 %1 条数据尚未导出，退出后将丢失。\n").arg(unexportedRowCount());
        text += QStringLiteral("\n确定退出？");
        m_closePromptOpen = true;
        const auto ans = QMessageBox::question(this, QStringLiteral("退出"), text,
                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        m_closePromptOpen = false;
        if (ans != QMessageBox::Yes || m_exportWatcher.isRunning()) {
            event->ignore();
            return;
        }
    }

    m_controller->stop();
    if (m_serial->isOpen())
        m_serial->close();
    if (m_usg)
        m_usg->shutdown(turnOffRfOnExit);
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
    if (checked && m_hasLatestValidMax && m_overTempActive && m_usg->isConnected()
        && (!m_usg->state().hasRfOutput || m_usg->state().rfOutputOn)) {
        const QString reason = QStringLiteral("CH%1 温度 %2 ℃ 超过阈值 %3 ℃，已触发超温自动关断 RF Out")
                                   .arg(m_latestMaxChannel + 1)
                                   .arg(formatTenths(m_latestMaxTenths))
                                   .arg(formatTenths(m_alarm.thresholdTenths()));
        m_usg->emergencyRfOff(reason);
    }
}

void MainWindow::refreshUsgResources()
{
    m_usg->refreshResources();
}

void MainWindow::toggleUsgConnection()
{
    if (m_usg->isConnected()) {
        bool turnOffRf = false;
        if (m_usg->state().rfOutputOn) {
            QMessageBox box(QMessageBox::Question, QStringLiteral("断开信号源"),
                            QStringLiteral("USG3045M 的 RF Out 当前处于开启状态，断开前是否关闭射频输出？"),
                            QMessageBox::NoButton, this);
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
    const bool targetOn = !m_usg->state().rfOutputOn;
    if (targetOn && (m_controller->isRunning() || m_hasLatestValidMax)
        && m_usgAutoOffCheck->isChecked() && m_overTempActive) {
        showNonModalMessage(
            QMessageBox::Warning, QStringLiteral("安全联锁禁止开启"),
            QStringLiteral("当前 NTC 温度高于告警阈值且已启用“超温自动关断 RF”，禁止开启射频输出。"));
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

void MainWindow::onUsgStateChanged(const usg::UsgController::State &)
{
    updateUsgUiState();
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
    appendLog(QStringLiteral("USG 操作失败：%1").arg(error), QColor(200, 0, 0));
    showNonModalMessage(QMessageBox::Warning, QStringLiteral("USG3045M 错误"), error);
}

void MainWindow::onUsgConnectionLost(const QString &error)
{
    appendLog(QStringLiteral("USG 连接中断：%1").arg(error), QColor(200, 0, 0));
    updateUsgUiState();
    showNonModalMessage(
        QMessageBox::Warning, QStringLiteral("USG3045M 连接中断"),
        QStringLiteral("信号源通信中断：%1\n请检查 USB-TMC 线缆或供电后重新连接。").arg(error));
}

void MainWindow::onUsgEmergencyOffTriggered(const QString &reason)
{
    appendLog(reason, QColor(183, 28, 28));
    statusBar()->showMessage(reason, 10000);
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
    m_usgRfButton->setEnabled(connected && !busy);

    if (!connected) {
        m_usgStatusLabel->setText(busy ? QStringLiteral("● 通信中…") : QStringLiteral("● 未连接"));
        m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#757575;"));
        m_usgFreqActualLabel->setText(QStringLiteral("回读: --"));
        m_usgLevelActualLabel->setText(QStringLiteral("回读: -- dBm"));
        m_usgLevelActualLabel->setStyleSheet(QString());
        m_usgRfButton->setText(QStringLiteral("RF Out: OFF"));
        m_usgRfButton->setStyleSheet(
            QStringLiteral("QPushButton { background:#eceff1; color:#455a64; padding:4px 10px; }"));
        return;
    }

    QString idText = st.idn.model.isEmpty() ? QStringLiteral("USG3045M") : st.idn.model;
    if (!st.idn.serial.isEmpty())
        idText += QStringLiteral(" (%1)").arg(st.idn.serial);
    if (busy)
        idText += QStringLiteral(" · 忙碌");
    m_usgStatusLabel->setText(QStringLiteral("● ") + idText);
    m_usgStatusLabel->setStyleSheet(QStringLiteral("color:#1b5e20; font-weight:bold;"));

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

    if (st.hasRfOutput && st.rfOutputOn) {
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

QString MainWindow::formatTenths(int tenths)
{
    return QString::number(tenths / 10.0, 'f', 1);
}
