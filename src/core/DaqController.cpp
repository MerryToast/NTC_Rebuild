#include "DaqController.h"

#include <QSerialPort>
#include <QStringList>

namespace ntc {
namespace daq {

DaqController::DaqController(QObject *parent)
    : QObject(parent)
    , m_channelConfigs(defaultChannelConfigs())
    , m_periodTimer(this)
    , m_timeoutTimer(this)
    , m_drainTimer(this)
    , m_clock([] { return QDateTime::currentDateTime(); })
{
    m_deviceRanges.fill(static_cast<quint16>(RangeCode::Unknown));
    m_periodTimer.setTimerType(Qt::PreciseTimer);
    m_timeoutTimer.setTimerType(Qt::PreciseTimer);
    m_timeoutTimer.setSingleShot(true);
    m_drainTimer.setTimerType(Qt::PreciseTimer);
    m_drainTimer.setSingleShot(true);
    connect(&m_periodTimer, &QTimer::timeout, this, &DaqController::onTick);
    connect(&m_timeoutTimer, &QTimer::timeout, this, &DaqController::onResponseTimeout);
    connect(&m_drainTimer, &QTimer::timeout, this, &DaqController::onDrainTimeout);
}

void DaqController::setDevice(QIODevice *device)
{
    if (m_device == device)
        return;
    if (m_running || m_phase != Phase::Idle)
        stop();
    if (m_device)
        disconnect(m_device, nullptr, this, nullptr);
    m_device = device;
    resetDeviceMetadata();
    if (m_device)
        connect(m_device, &QIODevice::readyRead, this, &DaqController::onReadyRead);
}

void DaqController::setConfig(const Config &config)
{
    const bool stationChanged = (m_config.station != config.station);
    m_config = config;
    if (stationChanged)
        resetDeviceMetadata();
    if (m_waiting) {
        m_timeoutTimer.stop();
        m_waiting = false;
        ++m_activeRequestId;
    }
    resetRecoveryState();
    if (m_phase == Phase::Polling) {
        m_parser.configure(m_config.station, protocol::kFunctionReadInput, protocol::kInputRegisterCount);
    }
    if (m_running) {
        QString err;
        if (!validateConfig(m_config, &err)) {
            stop();
            emit failure(err);
            return;
        }
        if (m_phase == Phase::Polling)
            m_periodTimer.start(m_config.periodMs);
    }
}

void DaqController::setChannelConfigs(const ChannelConfigArray &configs)
{
    m_channelConfigs = configs;
}

void DaqController::setChannelConfig(int channel, const ChannelConfig &config)
{
    if (channel >= 0 && channel < kChannelCount)
        m_channelConfigs[static_cast<size_t>(channel)] = config;
}

int DaqController::minimumWireTimeoutMs(int baudRate, int bitsPerByte)
{
    if (baudRate <= 0)
        return 10;
    const int bits = qBound(9, bitsPerByte, 12);
    // 8-byte request + 21-byte input response + ~4-byte Modbus RTU inter-frame gap + 10 ms turnaround margin.
    const qint64 wireMs = (33LL * bits * 1000LL + baudRate - 1) / baudRate;
    return qMax(10, static_cast<int>(wireMs + 10));
}

bool DaqController::validateConfig(const Config &config, QString *error)
{
    QString message;
    if (config.station < 1)
        message = tr("站号必须在 1–255 之间");
    else if (config.periodMs < 50)
        message = tr("采集周期不能小于 50 ms");
    else if (config.timeoutMs < 10)
        message = tr("响应超时不能小于 10 ms");
    else if (config.baudRate > 0 && config.timeoutMs < minimumWireTimeoutMs(config.baudRate, config.bitsPerByte))
        message = tr("波特率 %1 bps 下，响应超时至少需 %2 ms（含帧传输与轮询间隙）")
                      .arg(config.baudRate)
                      .arg(minimumWireTimeoutMs(config.baudRate, config.bitsPerByte));
    else if (config.timeoutMs >= config.periodMs)
        message = tr("响应超时（%1 ms）必须小于采集周期（%2 ms）")
                      .arg(config.timeoutMs)
                      .arg(config.periodMs);
    if (!message.isEmpty()) {
        if (error)
            *error = message;
        return false;
    }
    return true;
}

void DaqController::resetDeviceMetadata()
{
    m_moduleInfo = ModuleInfo();
    m_deviceRanges.fill(static_cast<quint16>(RangeCode::Unknown));
    m_hasDeviceRanges = false;
    emit moduleInfoUpdated(m_moduleInfo);
    emit rangesUpdated(false);
}

bool DaqController::syncDeviceMetadata(QString *error)
{
    if (m_running || m_phase != Phase::Idle) {
        if (error)
            *error = tr("DAQ 当前正在采集或同步中，请先停止后再同步");
        return false;
    }
    QString message;
    if (!validateConfig(m_config, &message)) {
        if (error)
            *error = message;
        return false;
    }
    if (!m_device || !m_device->isOpen()) {
        if (error)
            *error = tr("DAQ 串口未打开");
        return false;
    }

    m_syncOnly = true;
    m_syncModuleInfoOk = false;
    m_syncRangesOk = false;
    m_waiting = false;
    m_phase = Phase::SyncModuleInfo;
    sendMetadataStep();
    if (m_phase == Phase::Idle && !m_syncRangesOk) {
        if (error && error->isEmpty())
            *error = tr("发送同步请求失败");
        return false;
    }
    return true;
}

bool DaqController::start(QString *error)
{
    if (m_running)
        return true;
    if (m_phase != Phase::Idle) {
        if (error)
            *error = tr("正在同步设备参数，请稍候");
        return false;
    }
    QString message;
    if (!validateConfig(m_config, &message)) {
        if (error)
            *error = message;
        return false;
    }
    if (!m_device || !m_device->isOpen()) {
        if (error)
            *error = tr("DAQ 串口未打开");
        return false;
    }

    resetRecoveryState();
    m_waiting = false;
    m_running = true;
    emit runningChanged(true);
    if (!m_running) {
        if (error && error->isEmpty())
            *error = tr("采集被中止");
        return false;
    }

    if (m_config.useDeviceRanges && m_config.syncMetadataOnStart && !m_hasDeviceRanges) {
        m_syncOnly = false;
        m_syncModuleInfoOk = false;
        m_syncRangesOk = false;
        m_phase = Phase::SyncModuleInfo;
        sendMetadataStep();
        if (!m_running) {
            if (error && error->isEmpty())
                *error = tr("首次发送同步请求失败");
            return false;
        }
        return true;
    }

    m_phase = Phase::Polling;
    m_parser.configure(m_config.station, protocol::kFunctionReadInput, protocol::kInputRegisterCount);
    m_periodTimer.start(m_config.periodMs);
    onTick();
    if (!m_running) {
        if (error && error->isEmpty())
            *error = tr("首次发送采集请求失败");
        return false;
    }
    return true;
}

void DaqController::stop()
{
    const bool wasRunning = m_running;
    m_periodTimer.stop();
    m_timeoutTimer.stop();
    resetRecoveryState();
    m_waiting = false;
    ++m_activeRequestId;
    m_expectedFunction = 0;
    m_expectedRegisterCount = 0;
    m_phase = Phase::Idle;
    m_running = false;
    m_syncOnly = false;
    m_parser.reset();
    if (wasRunning)
        emit runningChanged(false);
}

void DaqController::resetRecoveryState()
{
    m_drainTimer.stop();
    m_drainingAfterTimeout = false;
    m_verifyNextReply = false;
    m_awaitingQuietCommit = false;
    m_hasPendingReply = false;
    m_replyAmbiguous = false;
    m_drainExtensions = 0;
}

void DaqController::resetStats()
{
    m_stats = Stats();
    m_staleBytes = 0;
    m_parser.resetCounters();
    emit statsChanged();
}

void DaqController::setClock(std::function<QDateTime()> clock)
{
    m_clock = clock ? std::move(clock) : [] { return QDateTime::currentDateTime(); };
}

void DaqController::discardPendingInput()
{
    if (!m_device)
        return;
    const QByteArray stale = m_device->readAll();
    if (auto *serial = qobject_cast<QSerialPort *>(m_device.data()))
        serial->clear(QSerialPort::Input);
    if (!stale.isEmpty()) {
        m_staleBytes += static_cast<quint64>(stale.size());
        emit bytesReceived(stale);
    }
}

bool DaqController::sendRequest(const QByteArray &request, quint8 functionCode, quint16 registerCount)
{
    if (!m_device || !m_device->isOpen()) {
        const bool wasRunning = m_running;
        stop();
        if (wasRunning || m_syncOnly)
            emit failure(tr("DAQ 串口已关闭"));
        return false;
    }

    discardPendingInput();
    m_parser.configure(m_config.station, functionCode, registerCount);
    m_expectedFunction = functionCode;
    m_expectedRegisterCount = registerCount;
    ++m_activeRequestId;
    m_hasPendingReply = false;
    m_replyAmbiguous = false;

    ++m_stats.requests;
    m_waiting = true;
    m_requestElapsed.start();
    m_timeoutTimer.start(m_config.timeoutMs);

    const qint64 written = m_device->write(request);
    if (written != request.size()) {
        m_timeoutTimer.stop();
        m_waiting = false;
        ++m_stats.writeErrors;
        const QString errStr = m_device ? m_device->errorString() : tr("设备不可用");
        stop();
        syncParserStats();
        emit statsChanged();
        emit failure(tr("DAQ 发送请求失败：%1").arg(errStr));
        return false;
    }

    emit bytesSent(request);
    syncParserStats();
    emit statsChanged();
    return true;
}

void DaqController::sendMetadataStep()
{
    if (m_phase == Phase::SyncModuleInfo) {
        const QByteArray req = protocol::buildReadModuleInfoRequest(m_config.station);
        sendRequest(req, protocol::kFunctionReadHolding, protocol::kModuleInfoRegisterCount);
    } else if (m_phase == Phase::SyncRanges) {
        const QByteArray req = protocol::buildReadRangesRequest(m_config.station);
        sendRequest(req, protocol::kFunctionReadHolding, protocol::kRangeRegisterCount);
    }
}

void DaqController::onTick()
{
    if (!m_running || m_phase != Phase::Polling)
        return;
    if (!m_device || !m_device->isOpen()) {
        stop();
        emit failure(tr("DAQ 串口已关闭，采集停止"));
        return;
    }
    if (m_awaitingQuietCommit) {
        bool lateTraffic = (m_parser.bufferedBytes() > 0);
        if (m_device->bytesAvailable() > 0) {
            const QByteArray extra = m_device->readAll();
            if (!extra.isEmpty()) {
                emit bytesReceived(extra);
                m_stats.unsolicitedBytes += static_cast<quint64>(extra.size());
                m_parser.feed(extra);
                lateTraffic = true;
            }
        }
        if (lateTraffic) {
            m_stats.unsolicitedBytes += static_cast<quint64>(m_pendingReplyFrame.raw.size());
            abortPollingRecoveryAsAmbiguous(m_clock());
            return;
        }
        m_awaitingQuietCommit = false;
        m_verifyNextReply = false;
        m_hasPendingReply = false;
        m_replyAmbiguous = false;
        m_stats.lastLatencyMs = m_pendingReplyLatencyMs;
        processVerifiedPollingFrame(m_pendingReplyFrame, m_pendingReplyTime);
        syncParserStats();
        emit statsChanged();
        if (!m_running || m_phase != Phase::Polling)
            return;
    }

    if (m_waiting || m_drainingAfterTimeout) {
        ++m_stats.skippedTicks;
        emit statsChanged();
        return;
    }

    const QByteArray req = protocol::buildReadInputsRequest(m_config.station);
    sendRequest(req, protocol::kFunctionReadInput, protocol::kInputRegisterCount);
}

void DaqController::onReadyRead()
{
    if (!m_device)
        return;
    const QByteArray data = m_device->readAll();
    if (data.isEmpty())
        return;
    emit bytesReceived(data);

    if (m_phase == Phase::Polling && m_awaitingQuietCommit) {
        m_stats.unsolicitedBytes += static_cast<quint64>(data.size());
        const QVector<protocol::ParsedFrame> frames = m_parser.feed(data);
        for (const protocol::ParsedFrame &frame : frames) {
            if (isExpectedFrame(frame)) {
                m_stats.unsolicitedBytes += static_cast<quint64>(m_pendingReplyFrame.raw.size());
                abortPollingRecoveryAsAmbiguous(m_clock());
                return;
            }
        }
        syncParserStats();
        emit statsChanged();
        return;
    }

    if (m_phase == Phase::Idle || !m_waiting) {
        m_stats.unsolicitedBytes += static_cast<quint64>(data.size());
        if (m_phase == Phase::Polling && m_drainingAfterTimeout && m_drainExtensions < 2) {
            ++m_drainExtensions;
            m_drainTimer.start(m_config.timeoutMs);
        }
        emit statsChanged();
        return;
    }

    const quint64 requestId = m_activeRequestId;
    const Phase requestPhase = m_phase;
    const QVector<protocol::ParsedFrame> frames = m_parser.feed(data);
    for (const protocol::ParsedFrame &frame : frames) {
        if (!m_waiting || m_phase == Phase::Idle || m_phase != requestPhase || m_activeRequestId != requestId) {
            m_stats.unsolicitedBytes += static_cast<quint64>(frame.raw.size());
            continue;
        }
        if (m_phase == Phase::Polling && m_verifyNextReply) {
            if (!isExpectedFrame(frame) || m_replyAmbiguous) {
                m_stats.unsolicitedBytes += static_cast<quint64>(frame.raw.size());
                continue;
            }
            if (!m_hasPendingReply) {
                m_hasPendingReply = true;
                m_pendingReplyFrame = frame;
                m_pendingReplyTime = m_clock();
                m_pendingReplyLatencyMs = m_requestElapsed.isValid() ? m_requestElapsed.elapsed() : -1;
            } else {
                // Multiple matching frames within one post-timeout response window: attribution is ambiguous.
                m_stats.unsolicitedBytes +=
                    static_cast<quint64>(m_pendingReplyFrame.raw.size() + frame.raw.size());
                m_hasPendingReply = false;
                m_replyAmbiguous = true;
            }
            continue;
        }
        handleFrame(frame);
    }
    syncParserStats();
    emit statsChanged();
}

void DaqController::finishWaiting()
{
    m_timeoutTimer.stop();
    m_waiting = false;
    m_stats.lastLatencyMs = m_requestElapsed.isValid() ? m_requestElapsed.elapsed() : -1;
}

bool DaqController::isExpectedFrame(const protocol::ParsedFrame &frame) const
{
    const bool expectedException =
        (frame.kind == protocol::ParsedFrame::Kind::Exception)
        && (frame.function == static_cast<quint8>(m_expectedFunction | protocol::kExceptionFlag));
    const bool expectedRegisters =
        (frame.kind == protocol::ParsedFrame::Kind::Registers)
        && (frame.function == m_expectedFunction)
        && (frame.registers.size() == m_expectedRegisterCount);
    return expectedException || expectedRegisters;
}

void DaqController::handleFrame(const protocol::ParsedFrame &frame)
{
    if (!isExpectedFrame(frame)) {
        m_stats.unsolicitedBytes += static_cast<quint64>(frame.raw.size());
        return;
    }

    finishWaiting();

    if (m_phase == Phase::Polling) {
        processVerifiedPollingFrame(frame, m_clock());
        return;
    }

    if (frame.kind == protocol::ParsedFrame::Kind::Exception) {
        ++m_stats.exceptions;
        emit deviceException(static_cast<quint8>(frame.function & ~protocol::kExceptionFlag),
                             frame.exceptionCode);
        if (m_phase == Phase::SyncModuleInfo || m_phase == Phase::SyncRanges) {
            advanceAfterMetadataStep();
        }
        return;
    }

    if (m_phase == Phase::SyncModuleInfo) {
        if (frame.function == protocol::kFunctionReadHolding
            && frame.registers.size() == protocol::kModuleInfoRegisterCount) {
            m_moduleInfo = protocol::decodeModuleInfo(frame.registers);
            m_syncModuleInfoOk = m_moduleInfo.valid;
            emit moduleInfoUpdated(m_moduleInfo);
        }
        advanceAfterMetadataStep();
        return;
    }

    if (m_phase == Phase::SyncRanges) {
        if (frame.function == protocol::kFunctionReadHolding
            && frame.registers.size() == protocol::kRangeRegisterCount) {
            m_deviceRanges = protocol::decodeRangeCodes(frame.registers);
            m_hasDeviceRanges = true;
            m_syncRangesOk = true;
            emit rangesUpdated(true);
        } else {
            m_hasDeviceRanges = false;
            m_syncRangesOk = false;
            emit rangesUpdated(false);
        }
        advanceAfterMetadataStep();
        return;
    }
}

void DaqController::processVerifiedPollingFrame(const protocol::ParsedFrame &frame,
                                                const QDateTime &timestamp)
{
    if (frame.kind == protocol::ParsedFrame::Kind::Exception) {
        ++m_stats.exceptions;
        emit deviceException(static_cast<quint8>(frame.function & ~protocol::kExceptionFlag),
                             frame.exceptionCode);
        return;
    }

    if (m_phase != Phase::Polling || frame.function != protocol::kFunctionReadInput
        || frame.registers.size() != kChannelCount)
        return;

    Sample sample;
    sample.timestampMs = timestamp.toMSecsSinceEpoch();
    sample.utcOffsetSec = timestamp.offsetFromUtc();
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        const quint16 rangeCode = m_config.useDeviceRanges
            ? (m_hasDeviceRanges ? m_deviceRanges[idx] : static_cast<quint16>(RangeCode::Unknown))
            : m_channelConfigs[idx].manualRangeCode;
        sample.channels[idx] = protocol::decodeChannel(ch, frame.registers.at(ch), rangeCode,
                                                       m_channelConfigs[idx]);
    }

    ++m_stats.samples;
    emit sampleReady(sample);
}

void DaqController::advanceAfterMetadataStep()
{
    if (m_phase == Phase::SyncModuleInfo) {
        m_phase = Phase::SyncRanges;
        sendMetadataStep();
        return;
    }

    if (m_phase == Phase::SyncRanges) {
        if (!m_syncRangesOk) {
            m_hasDeviceRanges = false;
            emit rangesUpdated(false);
        }
        const QString summary = buildMetadataSummary();
        if (m_syncOnly || !m_running) {
            m_phase = Phase::Idle;
            m_syncOnly = false;
            emit metadataSyncFinished(m_syncRangesOk, summary);
            return;
        }
        m_phase = Phase::Polling;
        m_parser.configure(m_config.station, protocol::kFunctionReadInput, protocol::kInputRegisterCount);
        emit metadataSyncFinished(m_syncRangesOk, summary);
        if (!m_running || m_phase != Phase::Polling)
            return;
        m_periodTimer.start(m_config.periodMs);
        onTick();
    }
}

void DaqController::abortPollingRecoveryAsAmbiguous(const QDateTime &timestamp)
{
    m_timeoutTimer.stop();
    m_waiting = false;
    ++m_activeRequestId;
    m_awaitingQuietCommit = false;
    m_hasPendingReply = false;
    m_replyAmbiguous = false;
    m_staleBytes += static_cast<quint64>(m_parser.bufferedBytes());
    m_parser.reset();
    ++m_stats.timeouts;
    m_drainingAfterTimeout = true;
    m_verifyNextReply = true;
    m_drainExtensions = 0;
    m_drainTimer.start(m_config.timeoutMs);
    syncParserStats();
    emit statsChanged();
    emit requestTimedOut(timestamp.toMSecsSinceEpoch(), timestamp.offsetFromUtc());
}

void DaqController::onResponseTimeout()
{
    if (!m_waiting)
        return;

    if (m_phase == Phase::Polling && m_verifyNextReply && m_hasPendingReply && !m_replyAmbiguous) {
        // Keep watching the bus until the next poll tick to catch replies arriving after timeoutMs.
        m_waiting = false;
        ++m_activeRequestId;
        m_awaitingQuietCommit = true;
        return;
    }

    if (m_phase == Phase::Polling) {
        abortPollingRecoveryAsAmbiguous(m_clock());
        return;
    }

    m_waiting = false;
    ++m_activeRequestId;
    m_hasPendingReply = false;
    m_replyAmbiguous = false;
    m_staleBytes += static_cast<quint64>(m_parser.bufferedBytes());
    m_parser.reset();
    ++m_stats.timeouts;
    const QDateTime now = m_clock();
    syncParserStats();
    emit statsChanged();
    emit requestTimedOut(now.toMSecsSinceEpoch(), now.offsetFromUtc());

    if (m_phase == Phase::SyncModuleInfo || m_phase == Phase::SyncRanges)
        advanceAfterMetadataStep();
}

void DaqController::onDrainTimeout()
{
    m_drainingAfterTimeout = false;
    if (!m_running)
        return;
    discardPendingInput();
    m_parser.reset();
    syncParserStats();
    emit statsChanged();
}

void DaqController::syncParserStats()
{
    m_stats.crcErrors = m_parser.crcErrors();
    m_stats.discardedBytes = m_parser.discardedBytes() + m_staleBytes;
}

QString DaqController::buildMetadataSummary() const
{
    QStringList parts;
    if (m_syncModuleInfoOk && m_moduleInfo.valid) {
        parts << QStringLiteral("模块 0x%1 (%2, 波特率 %3, %4)")
                     .arg(m_moduleInfo.moduleType, 4, 16, QLatin1Char('0'))
                     .arg(m_moduleInfo.versionText(),
                          m_moduleInfo.baudRateText(),
                          m_moduleInfo.parityText());
    } else {
        parts << QStringLiteral("模块信息未读出");
    }

    if (m_syncRangesOk && m_hasDeviceRanges) {
        QStringList rangeTexts;
        for (int ch = 0; ch < kChannelCount; ++ch) {
            rangeTexts << QStringLiteral("IN%1=%2")
                              .arg(ch)
                              .arg(rangeSpecFromCode(m_deviceRanges[static_cast<size_t>(ch)]).label);
        }
        parts << QStringLiteral("量程: ") + rangeTexts.join(QStringLiteral(", "));
    } else {
        parts << QStringLiteral("通道量程同步失败");
    }
    return parts.join(QStringLiteral("；"));
}

} // namespace daq
} // namespace ntc
