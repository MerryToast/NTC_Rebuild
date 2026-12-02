#ifndef USG_CONTROLLER_H
#define USG_CONTROLLER_H

#include "ScpiBackend.h"
#include "UsgProtocol.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <atomic>
#include <memory>

namespace ntc {
namespace usg {

struct RfOffResult
{
    bool confirmedOff = false;
    bool transportFailed = false;
    bool hasRfOutput = false;
    bool rfOutputOn = false;
    QString error;
    QString deviceError;
};

namespace detail {

struct UsgJob
{
    enum class Type {
        ListResources,
        Connect,
        Disconnect,
        SyncStatus,
        VerifyRfOutput,
        SetFrequency,
        SetLevel,
        SetRfOutput
    };

    Type type = Type::ListResources;
    QString resource;
    int timeoutMs = 2000;
    qint64 frequencyMilliHz = 0;
    qint32 levelCentiDbm = 0;
    qint32 maxLevelCentiDbm = kDefaultMaxLimitCentiDbm;
    quint64 rfOnEpoch = 0;
    bool rfOutputOn = false;
    bool isEmergencyOff = false;
    bool turnOffRfOnDisconnect = false;
    QString reason;
};

struct UsgJobResult
{
    UsgJob::Type type = UsgJob::Type::ListResources;
    bool ok = false;
    bool rejected = false;
    bool transportFailed = false;
    bool isEmergencyOff = false;
    QString error;
    QString deviceError;

    QStringList resources;
    QString resource;
    IdnInfo idn;

    bool hasFrequency = false;
    qint64 frequencyMilliHz = 0;
    bool levelChecked = false;
    bool hasLevel = false;
    qint32 levelCentiDbm = 0;
    bool rfOutputChecked = false;
    bool hasRfOutput = false;
    bool rfOutputOn = false;
    QString reason;
};

class ScpiWorker : public QObject
{
    Q_OBJECT

public:
    explicit ScpiWorker(std::unique_ptr<IScpiBackend> backend = nullptr,
                        std::shared_ptr<std::atomic<qint32>> sharedMaxLevelCentiDbm = nullptr,
                        std::shared_ptr<std::atomic<quint64>> sharedRfOnCancelEpoch = nullptr,
                        std::shared_ptr<std::atomic<bool>> sharedRfOnBlocked = nullptr);
    ~ScpiWorker() override;

    void setBackend(std::unique_ptr<IScpiBackend> backend);
    void setSharedMaxLevelLimit(std::shared_ptr<std::atomic<qint32>> sharedMaxLevelCentiDbm);
    void setSharedRfOnGuards(std::shared_ptr<std::atomic<quint64>> sharedRfOnCancelEpoch,
                             std::shared_ptr<std::atomic<bool>> sharedRfOnBlocked);

public slots:
    void execute(const ntc::usg::detail::UsgJob &job);
    ntc::usg::RfOffResult turnOffRfAndVerify(bool closeOnTransportFailure);
    void shutdownBackend(bool turnOffRfFirst, ntc::usg::RfOffResult *outResult = nullptr);

signals:
    void finished(const ntc::usg::detail::UsgJobResult &result);
    void commandSent(const QString &command);
    void responseReceived(const QString &response);

private:
    IScpiBackend *ensureBackend();
    bool sendCommand(const QByteArray &cmd, QString *error);
    bool queryCommand(const QByteArray &cmd, QByteArray *response, QString *error);
    bool queryAllParameters(UsgJobResult *result, QString *error);
    void checkSystemError(UsgJobResult *result);

    std::unique_ptr<IScpiBackend> m_backend;
    std::shared_ptr<std::atomic<qint32>> m_sharedMaxLevelCentiDbm;
    std::shared_ptr<std::atomic<quint64>> m_sharedRfOnCancelEpoch;
    std::shared_ptr<std::atomic<bool>> m_sharedRfOnBlocked;
};

} // namespace detail

// Asynchronous single-flight SCPI controller for UNI-T USG3045M.
// Owns a dedicated worker thread so VISA I/O never blocks the GUI or NTC polling.
class UsgController : public QObject
{
    Q_OBJECT

public:
    struct State
    {
        bool connected = false;
        QString resource;
        IdnInfo idn;
        bool hasFrequency = false;
        qint64 frequencyMilliHz = 0;
        bool hasLevel = false;
        qint32 levelCentiDbm = 0;
        bool hasRfOutput = false;
        bool rfOutputOn = false;
        bool rfStateUnknown = false;
        bool disconnectedWithRfOn = false;
        bool disconnectedConfirmedOff = false;
    };

    explicit UsgController(QObject *parent = nullptr);
    ~UsgController() override;

    // For offline tests: must be called while disconnected and idle.
    bool setBackend(std::unique_ptr<IScpiBackend> backend);

    State state() const { return m_state; }
    bool isConnected() const { return m_state.connected; }
    bool isBusy() const { return m_busy; }

    void setMaxLevelCentiDbm(qint32 centiDbm);
    qint32 maxLevelCentiDbm() const { return m_maxLevelCentiDbm; }

    void setRfOnBlocked(bool blocked);
    bool isRfOnBlocked() const;
    bool hasPendingRfOn() const;
    bool lastFailureWasEmergencyOff() const { return m_lastFailureWasEmergencyOff; }

    void refreshResources();
    bool connectDevice(const QString &resource, int timeoutMs = 2000);
    void disconnectDevice(bool turnOffRfFirst = false);
    bool syncStatus();
    bool verifyRfOutputStatus();

    bool setFrequencyMilliHz(qint64 milliHz);
    bool setLevelCentiDbm(qint32 centiDbm);
    bool setRfOutput(bool on, const QString &reason = QString());

    // Preempts queued set/sync jobs and forces RF Out OFF.
    void emergencyRfOff(const QString &reason);

    // Cancels unstarted non-safety jobs and waits for in-flight device commands to settle.
    void settlePendingDeviceJobs();

    // Settles pending jobs, then sends RF OFF and verifies readback + system error synchronously.
    RfOffResult turnOffRfBlocking();

    // Cleanly stops worker thread on application exit.
    RfOffResult shutdown(bool turnOffRfFirst);

signals:
    void stateChanged(const ntc::usg::UsgController::State &state);
    void targetReadbackSynced(bool syncFrequency, bool syncLevel);
    void busyChanged(bool busy);
    void maxLevelLimitChanged(qint32 centiDbm);
    void resourcesListed(const QStringList &resources, const QString &error);
    void commandSent(const QString &command);
    void responseReceived(const QString &response);
    void operationRejected(const QString &reason);
    void operationFailed(const QString &error);
    void connectionLost(const QString &error);
    void emergencyOffTriggered(const QString &reason);
    void emergencyOffConfirmed();
    void emergencyOffFailed(const QString &error, const ntc::usg::UsgController::State &state);
    void rfOutputVerifyFailed(const QString &error);

private slots:
    void onWorkerFinished(const ntc::usg::detail::UsgJobResult &result);

private:
    void enqueueJob(const detail::UsgJob &job);
    void purgeDeviceJobsFromQueue();
    void pumpQueue();
    void setBusy(bool busy);

    QThread m_workerThread;
    detail::ScpiWorker *m_worker = nullptr;
    State m_state;
    qint32 m_maxLevelCentiDbm = kDefaultMaxLimitCentiDbm;
    std::shared_ptr<std::atomic<qint32>> m_sharedMaxLevelCentiDbm;
    std::shared_ptr<std::atomic<quint64>> m_sharedRfOnCancelEpoch;
    std::shared_ptr<std::atomic<bool>> m_sharedRfOnBlocked;
    QList<detail::UsgJob> m_queue;
    bool m_busy = false;
    detail::UsgJob m_activeJob;
    bool m_lastFailureWasEmergencyOff = false;
    bool m_shuttingDown = false;
};

} // namespace usg
} // namespace ntc

Q_DECLARE_METATYPE(ntc::usg::UsgController::State)
Q_DECLARE_METATYPE(ntc::usg::RfOffResult)
Q_DECLARE_METATYPE(ntc::usg::detail::UsgJob)
Q_DECLARE_METATYPE(ntc::usg::detail::UsgJobResult)

#endif // USG_CONTROLLER_H
