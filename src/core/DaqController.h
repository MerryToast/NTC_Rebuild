#ifndef DAQ_CONTROLLER_H
#define DAQ_CONTROLLER_H

#include "DaqProtocol.h"
#include "DaqTypes.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QIODevice>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

namespace ntc {
namespace daq {

// Single-outstanding-request poller and metadata reader for DAQ-41C02.
// Works on any open QIODevice (QSerialPort in app, FakeSerialDevice in tests).
class DaqController : public QObject
{
    Q_OBJECT

public:
    struct Config
    {
        quint8 station = 1;
        int periodMs = 1000;
        int timeoutMs = 500;
        bool useDeviceRanges = true;
        bool syncMetadataOnStart = true;
        int baudRate = 0;    // 0 = unspecified (virtual/offline tests)
        int bitsPerByte = 10;
    };

    struct Stats
    {
        quint64 requests = 0;
        quint64 samples = 0;
        quint64 timeouts = 0;
        quint64 crcErrors = 0;
        quint64 exceptions = 0;
        quint64 skippedTicks = 0;
        quint64 writeErrors = 0;
        quint64 discardedBytes = 0;
        quint64 unsolicitedBytes = 0;
        qint64 lastLatencyMs = -1;
    };

    explicit DaqController(QObject *parent = nullptr);

    void setDevice(QIODevice *device);
    QIODevice *device() const { return m_device; }

    void setConfig(const Config &config);
    Config config() const { return m_config; }

    void setChannelConfigs(const ChannelConfigArray &configs);
    void setChannelConfig(int channel, const ChannelConfig &config);
    ChannelConfigArray channelConfigs() const { return m_channelConfigs; }

    static int minimumWireTimeoutMs(int baudRate, int bitsPerByte = 10);
    static bool validateConfig(const Config &config, QString *error);

    bool syncDeviceMetadata(QString *error = nullptr);
    void resetDeviceMetadata();

    bool start(QString *error = nullptr);
    void stop();
    bool isRunning() const { return m_running; }
    bool isWaitingForReply() const { return m_waiting; }
    bool isSyncingMetadata() const { return m_phase == Phase::SyncModuleInfo || m_phase == Phase::SyncRanges; }

    ModuleInfo moduleInfo() const { return m_moduleInfo; }
    bool hasDeviceRanges() const { return m_hasDeviceRanges; }
    std::array<quint16, kChannelCount> deviceRanges() const { return m_deviceRanges; }

    Stats stats() const { return m_stats; }
    void resetStats();

    void setClock(std::function<QDateTime()> clock);

signals:
    void sampleReady(const ntc::daq::Sample &sample);
    void requestTimedOut(qint64 timestampMs, int utcOffsetSec);
    void deviceException(quint8 functionCode, quint8 exceptionCode);
    void moduleInfoUpdated(const ntc::daq::ModuleInfo &info);
    void rangesUpdated(bool ok);
    void metadataSyncFinished(bool rangesOk, const QString &summary);
    void bytesSent(const QByteArray &bytes);
    void bytesReceived(const QByteArray &bytes);
    void failure(const QString &message);
    void statsChanged();
    void runningChanged(bool running);

private slots:
    void onTick();
    void onReadyRead();
    void onResponseTimeout();
    void onDrainTimeout();

private:
    enum class Phase {
        Idle,
        SyncModuleInfo,
        SyncRanges,
        Polling
    };

    void discardPendingInput();
    bool sendRequest(const QByteArray &request, quint8 functionCode, quint16 registerCount);
    void sendMetadataStep();
    bool isExpectedFrame(const protocol::ParsedFrame &frame) const;
    void handleFrame(const protocol::ParsedFrame &frame);
    void processVerifiedPollingFrame(const protocol::ParsedFrame &frame, const QDateTime &timestamp);
    void abortPollingRecoveryAsAmbiguous(const QDateTime &timestamp);
    void resetRecoveryState();
    void advanceAfterMetadataStep();
    void syncParserStats();
    void finishWaiting();
    QString buildMetadataSummary() const;

    QPointer<QIODevice> m_device;
    Config m_config;
    ChannelConfigArray m_channelConfigs;
    Stats m_stats;
    protocol::ResponseParser m_parser;
    QTimer m_periodTimer;
    QTimer m_timeoutTimer;
    QTimer m_drainTimer;
    QElapsedTimer m_requestElapsed;
    std::function<QDateTime()> m_clock;

    ModuleInfo m_moduleInfo;
    std::array<quint16, kChannelCount> m_deviceRanges{};
    bool m_hasDeviceRanges = false;
    bool m_syncModuleInfoOk = false;
    bool m_syncRangesOk = false;
    bool m_syncOnly = false;

    quint64 m_staleBytes = 0;
    quint8 m_expectedFunction = 0;
    quint16 m_expectedRegisterCount = 0;
    quint64 m_activeRequestId = 0;
    Phase m_phase = Phase::Idle;
    bool m_running = false;
    bool m_waiting = false;
    bool m_drainingAfterTimeout = false;
    bool m_verifyNextReply = false;
    bool m_awaitingQuietCommit = false;
    bool m_hasPendingReply = false;
    bool m_replyAmbiguous = false;
    int m_drainExtensions = 0;
    protocol::ParsedFrame m_pendingReplyFrame;
    QDateTime m_pendingReplyTime;
    qint64 m_pendingReplyLatencyMs = -1;
};

} // namespace daq
} // namespace ntc

#endif // DAQ_CONTROLLER_H
