#ifndef ACQUISITION_CONTROLLER_H
#define ACQUISITION_CONTROLLER_H

#include "NtcTypes.h"
#include "TemperatureProtocol.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QIODevice>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

namespace ntc {

// Single-outstanding-request poller. Works on any open QIODevice
// (QSerialPort in the application, a fake device in tests).
// Never issues a new request while one is waiting for its reply.
class AcquisitionController : public QObject
{
    Q_OBJECT

public:
    struct Config
    {
        quint8 station = 1;
        quint16 startRegister = protocol::kDefaultStartRegister;
        int periodMs = 1000;
        int timeoutMs = 500;
        bool acceptLegacyBroadcastReply = true;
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
        quint64 discardedBytes = 0;   // parser resync + stale input before a request
        quint64 unsolicitedBytes = 0; // bytes arriving while no request is pending
        qint64 lastLatencyMs = -1;
    };

    explicit AcquisitionController(QObject *parent = nullptr);

    // Device is not owned. It must already be open when start() is called.
    void setDevice(QIODevice *device);
    QIODevice *device() const { return m_device; }

    void setConfig(const Config &config);
    Config config() const { return m_config; }

    // Validates configuration; returns false and fills error on failure.
    static bool validateConfig(const Config &config, QString *error);

    bool start(QString *error = nullptr);
    void stop();
    bool isRunning() const { return m_running; }
    bool isWaitingForReply() const { return m_waiting; }

    Stats stats() const { return m_stats; }
    void resetStats();

    // For tests: override the clock used to timestamp samples.
    void setClock(std::function<QDateTime()> clock);

signals:
    void sampleReady(const ntc::Sample &sample);
    void requestTimedOut(qint64 timestampMs, int utcOffsetSec);
    void deviceException(quint8 exceptionCode);
    void bytesSent(const QByteArray &bytes);
    void bytesReceived(const QByteArray &bytes);
    void failure(const QString &message);
    void statsChanged();
    void runningChanged(bool running);

private slots:
    void onTick();
    void onReadyRead();
    void onResponseTimeout();

private:
    void discardPendingInput();
    void handleFrame(const protocol::ParsedFrame &frame);
    void syncParserStats();
    void finishWaiting();

    QPointer<QIODevice> m_device;
    Config m_config;
    Stats m_stats;
    protocol::ResponseParser m_parser;
    QTimer m_periodTimer;
    QTimer m_timeoutTimer;
    QElapsedTimer m_requestElapsed;
    std::function<QDateTime()> m_clock;
    quint64 m_staleBytes = 0;
    bool m_running = false;
    bool m_waiting = false;
};

} // namespace ntc

#endif // ACQUISITION_CONTROLLER_H
