#include "AcquisitionController.h"

#include <QIODevice>
#include <QSerialPort>

namespace ntc {

AcquisitionController::AcquisitionController(QObject *parent)
    : QObject(parent)
    , m_periodTimer(this)
    , m_timeoutTimer(this)
    , m_drainTimer(this)
    , m_clock([] { return QDateTime::currentDateTime(); })
{
    m_periodTimer.setTimerType(Qt::PreciseTimer);
    m_timeoutTimer.setTimerType(Qt::PreciseTimer);
    m_timeoutTimer.setSingleShot(true);
    m_drainTimer.setTimerType(Qt::PreciseTimer);
    m_drainTimer.setSingleShot(true);
    connect(&m_periodTimer, &QTimer::timeout, this, &AcquisitionController::onTick);
    connect(&m_timeoutTimer, &QTimer::timeout, this, &AcquisitionController::onResponseTimeout);
    connect(&m_drainTimer, &QTimer::timeout, this, &AcquisitionController::onDrainTimeout);
}

void AcquisitionController::setDevice(QIODevice *device)
{
    if (m_device == device)
        return;
    if (m_running)
        stop();
    if (m_device)
        disconnect(m_device, nullptr, this, nullptr);
    m_device = device;
    if (m_device)
        connect(m_device, &QIODevice::readyRead, this, &AcquisitionController::onReadyRead);
}

void AcquisitionController::setConfig(const Config &config)
{
    m_config = config;
    if (m_waiting) {
        m_timeoutTimer.stop();
        m_waiting = false;
    }
    resetRecoveryState();
    m_parser.configure(m_config.station, static_cast<quint16>(kChannelCount),
                       m_config.acceptLegacyBroadcastReply);
    if (m_running) {
        QString err;
        if (!validateConfig(m_config, &err)) {
            stop();
            emit failure(err);
            return;
        }
        m_periodTimer.start(m_config.periodMs);
    }
}

int AcquisitionController::minimumWireTimeoutMs(int baudRate, int bitsPerByte)
{
    if (baudRate <= 0)
        return 10;
    const int bits = qBound(9, bitsPerByte, 12);
    // 8-byte request + 13-byte response + ~4-byte Modbus RTU inter-frame gap + 10 ms turnaround margin.
    const qint64 wireMs = (25LL * bits * 1000LL + baudRate - 1) / baudRate;
    return qMax(10, static_cast<int>(wireMs + 10));
}

bool AcquisitionController::validateConfig(const Config &config, QString *error)
{
    QString message;
    if (config.station < 1 || config.station > 247)
        message = tr("站号必须在 1–247 之间");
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

bool AcquisitionController::start(QString *error)
{
    if (m_running)
        return true;
    QString message;
    if (!validateConfig(m_config, &message)) {
        if (error)
            *error = message;
        return false;
    }
    if (!m_device || !m_device->isOpen()) {
        if (error)
            *error = tr("串口未打开");
        return false;
    }
    m_parser.configure(m_config.station, static_cast<quint16>(kChannelCount),
                       m_config.acceptLegacyBroadcastReply);
    resetRecoveryState();
    m_waiting = false;
    m_running = true;
    emit runningChanged(true);
    if (!m_running) {
        if (error && error->isEmpty())
            *error = tr("采集被中止");
        return false;
    }
    m_periodTimer.start(m_config.periodMs);
    onTick(); // first request immediately
    if (!m_running) {
        if (error && error->isEmpty())
            *error = tr("首次发送请求失败");
        return false;
    }
    return true;
}

void AcquisitionController::stop()
{
    const bool wasRunning = m_running;
    m_periodTimer.stop();
    m_timeoutTimer.stop();
    resetRecoveryState();
    m_waiting = false;
    m_running = false;
    m_parser.reset();
    if (wasRunning)
        emit runningChanged(false);
}

void AcquisitionController::resetRecoveryState()
{
    m_drainTimer.stop();
    m_drainingAfterTimeout = false;
    m_verifyNextReply = false;
    m_awaitingQuietCommit = false;
    m_hasPendingReply = false;
    m_replyAmbiguous = false;
    m_drainExtensions = 0;
}

void AcquisitionController::resetStats()
{
    m_stats = Stats();
    m_staleBytes = 0;
    m_parser.resetCounters();
    emit statsChanged();
}

void AcquisitionController::setClock(std::function<QDateTime()> clock)
{
    m_clock = clock ? std::move(clock) : [] { return QDateTime::currentDateTime(); };
}

void AcquisitionController::discardPendingInput()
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

void AcquisitionController::onTick()
{
    if (!m_running)
        return;
    if (!m_device || !m_device->isOpen()) {
        stop();
        emit failure(tr("串口已关闭，采集停止"));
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
            abortRecoveryAsAmbiguous(m_clock());
            return;
        }
        m_awaitingQuietCommit = false;
        m_verifyNextReply = false;
        m_hasPendingReply = false;
        m_replyAmbiguous = false;
        m_stats.lastLatencyMs = m_pendingReplyLatencyMs;
        processVerifiedFrame(m_pendingReplyFrame, m_pendingReplyTime);
        syncParserStats();
        emit statsChanged();
        if (!m_running)
            return;
    }

    if (m_waiting || m_drainingAfterTimeout) {
        ++m_stats.skippedTicks;
        emit statsChanged();
        return;
    }

    discardPendingInput();
    m_parser.reset();
    m_hasPendingReply = false;
    m_replyAmbiguous = false;

    const QByteArray request =
        protocol::buildReadRequest(m_config.station, m_config.startRegister,
                                   static_cast<quint16>(kChannelCount));
    const qint64 written = m_device->write(request);
    if (!m_running) {
        syncParserStats();
        emit statsChanged();
        return;
    }
    if (written != request.size()) {
        ++m_stats.writeErrors;
        const QString errStr = m_device ? m_device->errorString() : tr("设备不可用");
        stop();
        syncParserStats();
        emit statsChanged();
        emit failure(tr("发送请求失败：%1").arg(errStr));
        return;
    }

    ++m_stats.requests;
    m_waiting = true;
    m_requestElapsed.start();
    m_timeoutTimer.start(m_config.timeoutMs);
    emit bytesSent(request);
    syncParserStats();
    emit statsChanged();
}

void AcquisitionController::onReadyRead()
{
    if (!m_device)
        return;
    const QByteArray data = m_device->readAll();
    if (data.isEmpty())
        return;
    emit bytesReceived(data);

    if (!m_running) {
        m_stats.unsolicitedBytes += static_cast<quint64>(data.size());
        emit statsChanged();
        return;
    }

    if (m_awaitingQuietCommit) {
        m_stats.unsolicitedBytes += static_cast<quint64>(data.size());
        const QVector<protocol::ParsedFrame> frames = m_parser.feed(data);
        if (!frames.isEmpty()) {
            m_stats.unsolicitedBytes += static_cast<quint64>(m_pendingReplyFrame.raw.size());
            abortRecoveryAsAmbiguous(m_clock());
            return;
        }
        syncParserStats();
        emit statsChanged();
        return;
    }

    if (!m_waiting) {
        // Late reply after a timeout, or noise: never attribute it to a sample.
        m_stats.unsolicitedBytes += static_cast<quint64>(data.size());
        if (m_drainingAfterTimeout && m_drainExtensions < 2) {
            ++m_drainExtensions;
            m_drainTimer.start(m_config.timeoutMs);
        }
        emit statsChanged();
        return;
    }

    const QVector<protocol::ParsedFrame> frames = m_parser.feed(data);
    for (const protocol::ParsedFrame &frame : frames) {
        if (!m_waiting) {
            m_stats.unsolicitedBytes += static_cast<quint64>(frame.raw.size());
            continue;
        }
        if (m_verifyNextReply) {
            if (m_replyAmbiguous) {
                m_stats.unsolicitedBytes += static_cast<quint64>(frame.raw.size());
                continue;
            }
            if (!m_hasPendingReply) {
                m_hasPendingReply = true;
                m_pendingReplyFrame = frame;
                m_pendingReplyTime = m_clock();
                m_pendingReplyLatencyMs = m_requestElapsed.isValid() ? m_requestElapsed.elapsed() : -1;
            } else {
                // Multiple valid frames within one post-timeout response window: attribution is ambiguous.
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

void AcquisitionController::finishWaiting()
{
    m_timeoutTimer.stop();
    m_waiting = false;
    m_stats.lastLatencyMs = m_requestElapsed.isValid() ? m_requestElapsed.elapsed() : -1;
}

void AcquisitionController::handleFrame(const protocol::ParsedFrame &frame)
{
    finishWaiting();
    processVerifiedFrame(frame, m_clock());
}

void AcquisitionController::processVerifiedFrame(const protocol::ParsedFrame &frame,
                                                 const QDateTime &timestamp)
{
    if (frame.kind == protocol::ParsedFrame::Kind::Exception) {
        ++m_stats.exceptions;
        emit deviceException(frame.exceptionCode);
        return;
    }
    if (frame.registers.size() != kChannelCount)
        return;

    Sample sample;
    sample.timestampMs = timestamp.toMSecsSinceEpoch();
    sample.utcOffsetSec = timestamp.offsetFromUtc();
    for (int i = 0; i < kChannelCount; ++i)
        sample.channels[static_cast<size_t>(i)] = protocol::decodeRegister(frame.registers.at(i));

    ++m_stats.samples;
    emit sampleReady(sample);
}

void AcquisitionController::abortRecoveryAsAmbiguous(const QDateTime &timestamp)
{
    m_timeoutTimer.stop();
    m_waiting = false;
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

void AcquisitionController::onResponseTimeout()
{
    if (!m_waiting)
        return;

    if (m_verifyNextReply && m_hasPendingReply && !m_replyAmbiguous) {
        // Keep watching the bus until the next poll tick to catch replies arriving after timeoutMs.
        m_waiting = false;
        m_awaitingQuietCommit = true;
        return;
    }

    abortRecoveryAsAmbiguous(m_clock());
}

void AcquisitionController::onDrainTimeout()
{
    m_drainingAfterTimeout = false;
    if (!m_running)
        return;
    discardPendingInput();
    m_parser.reset();
    syncParserStats();
    emit statsChanged();
}

void AcquisitionController::syncParserStats()
{
    m_stats.crcErrors = m_parser.crcErrors();
    m_stats.discardedBytes = m_parser.discardedBytes() + m_staleBytes;
}

} // namespace ntc
