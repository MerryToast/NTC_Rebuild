#include "UsgController.h"

#include <QMetaObject>

#include <algorithm>

namespace ntc {
namespace usg {

namespace detail {

ScpiWorker::ScpiWorker(std::unique_ptr<IScpiBackend> backend)
    : m_backend(std::move(backend))
{
}

ScpiWorker::~ScpiWorker()
{
    if (m_backend)
        m_backend->close();
}

IScpiBackend *ScpiWorker::ensureBackend()
{
    if (!m_backend)
        m_backend.reset(new VisaScpiBackend);
    return m_backend.get();
}

void ScpiWorker::setBackend(std::unique_ptr<IScpiBackend> backend)
{
    if (m_backend)
        m_backend->close();
    m_backend = std::move(backend);
}

bool ScpiWorker::sendCommand(const QByteArray &cmd, QString *error)
{
    emit commandSent(QString::fromLatin1(cmd).trimmed());
    return m_backend->write(cmd, error);
}

bool ScpiWorker::queryCommand(const QByteArray &cmd, QByteArray *response, QString *error)
{
    emit commandSent(QString::fromLatin1(cmd).trimmed());
    const bool ok = m_backend->query(cmd, response, error);
    if (ok && response)
        emit responseReceived(QString::fromUtf8(*response).trimmed());
    return ok;
}

bool ScpiWorker::queryAllParameters(UsgJobResult *result, QString *error)
{
    QByteArray reply;
    if (!queryCommand(buildQueryRfOutputCommand(), &reply, error))
        return false;
    bool rfOn = false;
    if (parseRfOutputResponse(reply, &rfOn)) {
        result->hasRfOutput = true;
        result->rfOutputOn = rfOn;
    }

    reply.clear();
    if (!queryCommand(buildQueryFrequencyCommand(), &reply, error))
        return false;
    qint64 freqMilliHz = 0;
    if (parseFrequencyResponse(reply, &freqMilliHz)) {
        result->hasFrequency = true;
        result->frequencyMilliHz = freqMilliHz;
    }

    reply.clear();
    if (!queryCommand(buildQueryLevelCommand(), &reply, error))
        return false;
    qint32 centiDbm = 0;
    if (parseLevelDbmResponse(reply, &centiDbm)) {
        result->hasLevel = true;
        result->levelCentiDbm = centiDbm;
    }
    return true;
}

void ScpiWorker::checkSystemError(UsgJobResult *result)
{
    QByteArray reply;
    QString ioError;
    if (!queryCommand(buildSystemErrorQuery(), &reply, &ioError)) {
        result->transportFailed = true;
        result->error = ioError;
        m_backend->close();
        return;
    }
    int code = 0;
    QString msg;
    if (parseSystemErrorResponse(reply, &code, &msg) && code != 0) {
        result->deviceError = QStringLiteral("仪器报错 (%1): %2").arg(code).arg(msg);
    }
}

void ScpiWorker::execute(const UsgJob &job)
{
    UsgJobResult res;
    res.type = job.type;
    res.resource = job.resource;
    res.reason = job.reason;

    if (job.type == UsgJob::Type::Disconnect && !m_backend) {
        res.ok = true;
        emit finished(res);
        return;
    }

    if (!ensureBackend()) {
        res.error = QStringLiteral("SCPI 通信后端未初始化");
        emit finished(res);
        return;
    }

    switch (job.type) {
    case UsgJob::Type::ListResources: {
        res.ok = m_backend->listResources(&res.resources, &res.error);
        break;
    }
    case UsgJob::Type::Connect: {
        if (!m_backend->open(job.resource, job.timeoutMs, &res.error))
            break;

        if (!sendCommand(buildClearStatusCommand(), &res.error)) {
            m_backend->close();
            break;
        }

        QByteArray idnBytes;
        if (!queryCommand(buildIdnQuery(), &idnBytes, &res.error)) {
            m_backend->close();
            break;
        }
        IdnInfo idn;
        if (!parseIdnResponse(idnBytes, &idn) || !idn.isUsgModel()) {
            m_backend->close();
            res.error = QStringLiteral("所选设备不是 USG 系列信号发生器（*IDN? 返回：%1）")
                            .arg(QString::fromUtf8(idnBytes).trimmed());
            break;
        }
        res.idn = idn;

        if (!queryAllParameters(&res, &res.error)) {
            m_backend->close();
            break;
        }
        res.ok = true;
        break;
    }
    case UsgJob::Type::Disconnect: {
        if (job.turnOffRfOnDisconnect && m_backend->isOpen()) {
            QString ignored;
            sendCommand(buildSetRfOutputCommand(false), &ignored);
        }
        m_backend->close();
        res.ok = true;
        break;
    }
    case UsgJob::Type::SyncStatus: {
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }
        if (!queryAllParameters(&res, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        res.ok = true;
        break;
    }
    case UsgJob::Type::SetFrequency: {
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }
        if (!sendCommand(buildSetFrequencyCommand(job.frequencyMilliHz), &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        QByteArray reply;
        if (!queryCommand(buildQueryFrequencyCommand(), &reply, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        qint64 freqMilliHz = 0;
        if (parseFrequencyResponse(reply, &freqMilliHz)) {
            res.hasFrequency = true;
            res.frequencyMilliHz = freqMilliHz;
        } else {
            res.error = QStringLiteral("无法解析频率回读：%1").arg(QString::fromUtf8(reply).trimmed());
        }
        checkSystemError(&res);
        res.ok = !res.transportFailed && res.deviceError.isEmpty() && res.hasFrequency;
        if (!res.ok && res.error.isEmpty())
            res.error = res.deviceError;
        break;
    }
    case UsgJob::Type::SetLevel: {
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }
        if (!sendCommand(buildSetLevelDbmCommand(job.levelCentiDbm), &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        QByteArray reply;
        if (!queryCommand(buildQueryLevelCommand(), &reply, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        qint32 centiDbm = 0;
        if (parseLevelDbmResponse(reply, &centiDbm)) {
            res.hasLevel = true;
            res.levelCentiDbm = centiDbm;
        } else {
            res.error = QStringLiteral("无法解析 dBm 电平回读：%1").arg(QString::fromUtf8(reply).trimmed());
        }
        checkSystemError(&res);
        res.ok = !res.transportFailed && res.deviceError.isEmpty() && res.hasLevel;
        if (!res.ok && res.error.isEmpty())
            res.error = res.deviceError;
        break;
    }
    case UsgJob::Type::SetRfOutput: {
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }
        if (!sendCommand(buildSetRfOutputCommand(job.rfOutputOn), &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        QByteArray reply;
        if (!queryCommand(buildQueryRfOutputCommand(), &reply, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        bool rfOn = false;
        if (parseRfOutputResponse(reply, &rfOn)) {
            res.hasRfOutput = true;
            res.rfOutputOn = rfOn;
        } else {
            res.error = QStringLiteral("无法解析 RF Out 状态回读：%1").arg(QString::fromUtf8(reply).trimmed());
        }
        checkSystemError(&res);
        res.ok = !res.transportFailed && res.deviceError.isEmpty() && res.hasRfOutput;
        if (!res.ok && res.error.isEmpty())
            res.error = res.deviceError;
        break;
    }
    }

    emit finished(res);
}

void ScpiWorker::shutdownBackend(bool turnOffRfFirst)
{
    if (!m_backend)
        return;
    if (turnOffRfFirst && m_backend->isOpen()) {
        QString ignored;
        sendCommand(buildSetRfOutputCommand(false), &ignored);
    }
    m_backend->close();
}

} // namespace detail

// ============================================================ UsgController

UsgController::UsgController(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<State>("ntc::usg::UsgController::State");
    qRegisterMetaType<detail::UsgJob>("ntc::usg::detail::UsgJob");
    qRegisterMetaType<detail::UsgJobResult>("ntc::usg::detail::UsgJobResult");

    m_worker = new detail::ScpiWorker;
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &detail::ScpiWorker::finished, this, &UsgController::onWorkerFinished);
    connect(m_worker, &detail::ScpiWorker::commandSent, this, &UsgController::commandSent);
    connect(m_worker, &detail::ScpiWorker::responseReceived, this, &UsgController::responseReceived);

    m_workerThread.start();
}

UsgController::~UsgController()
{
    shutdown(false);
}

bool UsgController::setBackend(std::unique_ptr<IScpiBackend> backend)
{
    if (m_shuttingDown || m_state.connected || m_busy || !m_queue.isEmpty() || !m_worker
        || !m_workerThread.isRunning()) {
        return false;
    }

    if (QThread::currentThread() == &m_workerThread) {
        m_worker->setBackend(std::move(backend));
        return true;
    }

    IScpiBackend *raw = backend.release();
    const bool invoked = QMetaObject::invokeMethod(
        m_worker,
        [worker = m_worker, raw]() {
            worker->setBackend(std::unique_ptr<IScpiBackend>(raw));
        },
        Qt::BlockingQueuedConnection);
    if (!invoked) {
        delete raw;
        return false;
    }
    return true;
}

void UsgController::setMaxLevelCentiDbm(qint32 centiDbm)
{
    const qint32 clamped = qBound(kMinLevelCentiDbm, centiDbm, kMaxLevelCentiDbm);
    if (clamped == m_maxLevelCentiDbm)
        return;
    m_maxLevelCentiDbm = clamped;
    emit maxLevelLimitChanged(m_maxLevelCentiDbm);
}

void UsgController::refreshResources()
{
    detail::UsgJob job;
    job.type = detail::UsgJob::Type::ListResources;
    enqueueJob(job);
}

bool UsgController::connectDevice(const QString &resource, int timeoutMs)
{
    const QString trimmed = resource.trimmed();
    if (trimmed.isEmpty()) {
        emit operationRejected(QStringLiteral("请先选择或输入 USB-TMC VISA 资源名称。"));
        return false;
    }
    const bool connectInFlight = m_busy && m_activeJob.type == detail::UsgJob::Type::Connect;
    const bool connectQueued = std::any_of(m_queue.cbegin(), m_queue.cend(), [](const detail::UsgJob &j) {
        return j.type == detail::UsgJob::Type::Connect;
    });
    if (m_state.connected || connectInFlight || connectQueued) {
        emit operationRejected(QStringLiteral("信号源已连接或正在连接中。"));
        return false;
    }

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::Connect;
    job.resource = trimmed;
    job.timeoutMs = qMax(timeoutMs, 200);
    enqueueJob(job);
    return true;
}

void UsgController::disconnectDevice(bool turnOffRfFirst)
{
    for (const detail::UsgJob &queued : qAsConst(m_queue)) {
        if (queued.type == detail::UsgJob::Type::Disconnect && queued.turnOffRfOnDisconnect)
            turnOffRfFirst = true;
        else if (queued.type == detail::UsgJob::Type::SetRfOutput && !queued.rfOutputOn)
            turnOffRfFirst = true;
    }

    m_queue.clear();

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::Disconnect;
    job.turnOffRfOnDisconnect = turnOffRfFirst;
    enqueueJob(job);
}

bool UsgController::syncStatus()
{
    if (!m_state.connected) {
        emit operationRejected(QStringLiteral("信号源未连接。"));
        return false;
    }
    detail::UsgJob job;
    job.type = detail::UsgJob::Type::SyncStatus;
    enqueueJob(job);
    return true;
}

bool UsgController::setFrequencyMilliHz(qint64 milliHz)
{
    if (!m_state.connected) {
        emit operationRejected(QStringLiteral("信号源未连接。"));
        return false;
    }
    if (!isValidFrequencyMilliHz(milliHz)) {
        emit operationRejected(QStringLiteral("频率超出 USG3045M 允许范围（9 kHz – 4.5 GHz）。"));
        return false;
    }

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::SetFrequency;
    job.frequencyMilliHz = milliHz;
    enqueueJob(job);
    return true;
}

bool UsgController::setLevelCentiDbm(qint32 centiDbm)
{
    if (!m_state.connected) {
        emit operationRejected(QStringLiteral("信号源未连接。"));
        return false;
    }
    if (!isValidHardwareLevelCentiDbm(centiDbm)) {
        emit operationRejected(QStringLiteral("电平超出 USG3045M 硬件范围（-135.00 dBm – +25.00 dBm）。"));
        return false;
    }
    if (centiDbm > m_maxLevelCentiDbm) {
        emit operationRejected(QStringLiteral("目标电平 (%1 dBm) 超过软件安全上限 (%2 dBm)。")
                                   .arg(formatCentiDbm(centiDbm), formatCentiDbm(m_maxLevelCentiDbm)));
        return false;
    }

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::SetLevel;
    job.levelCentiDbm = centiDbm;
    enqueueJob(job);
    return true;
}

bool UsgController::setRfOutput(bool on, const QString &reason)
{
    if (!m_state.connected) {
        emit operationRejected(QStringLiteral("信号源未连接。"));
        return false;
    }
    if (on) {
        if (!m_state.hasLevel) {
            emit operationRejected(
                QStringLiteral("尚未读取到有效的 dBm 电平值，请先点击“设置电平”下发安全 dBm 电平后再开启 RF Out。"));
            return false;
        }
        if (m_state.levelCentiDbm > m_maxLevelCentiDbm) {
            emit operationRejected(
                QStringLiteral("当前仪器电平 (%1 dBm) 高于软件安全上限 (%2 dBm)，请先调低电平或修改安全上限后再开启 RF Out。")
                    .arg(formatCentiDbm(m_state.levelCentiDbm), formatCentiDbm(m_maxLevelCentiDbm)));
            return false;
        }
    }

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::SetRfOutput;
    job.rfOutputOn = on;
    job.reason = reason;
    enqueueJob(job);
    return true;
}

void UsgController::emergencyRfOff(const QString &reason)
{
    const bool activeIsConnect = m_busy && m_activeJob.type == detail::UsgJob::Type::Connect;
    const bool activeIsDisconnect = m_busy && m_activeJob.type == detail::UsgJob::Type::Disconnect;
    const bool activeIsRfOff =
        m_busy && m_activeJob.type == detail::UsgJob::Type::SetRfOutput && !m_activeJob.rfOutputOn;

    auto findFirst = [this](detail::UsgJob::Type type) {
        return std::find_if(m_queue.begin(), m_queue.end(),
                            [type](const detail::UsgJob &j) { return j.type == type; });
    };

    const bool hasQueuedConnect = findFirst(detail::UsgJob::Type::Connect) != m_queue.end();
    if (activeIsDisconnect && !hasQueuedConnect)
        return;
    if (!m_state.connected && !activeIsConnect && !hasQueuedConnect)
        return;

    m_queue.erase(
        std::remove_if(m_queue.begin(), m_queue.end(), [](const detail::UsgJob &j) {
            return j.type == detail::UsgJob::Type::SetFrequency
                || j.type == detail::UsgJob::Type::SetLevel
                || j.type == detail::UsgJob::Type::SyncStatus
                || (j.type == detail::UsgJob::Type::SetRfOutput && j.rfOutputOn);
        }),
        m_queue.end());

    const auto disconnectIt = findFirst(detail::UsgJob::Type::Disconnect);
    if (disconnectIt != m_queue.end()) {
        if (!disconnectIt->turnOffRfOnDisconnect) {
            disconnectIt->turnOffRfOnDisconnect = true;
            emit emergencyOffTriggered(reason);
        }
        pumpQueue();
        return;
    }

    const bool offAlreadyQueued = std::any_of(m_queue.cbegin(), m_queue.cend(), [](const detail::UsgJob &j) {
        return j.type == detail::UsgJob::Type::SetRfOutput && !j.rfOutputOn;
    });
    if (activeIsRfOff || offAlreadyQueued)
        return;

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::SetRfOutput;
    job.rfOutputOn = false;
    job.reason = reason;

    const auto connectIt = findFirst(detail::UsgJob::Type::Connect);
    if (connectIt != m_queue.end())
        m_queue.insert(connectIt + 1, job);
    else
        m_queue.prepend(job);

    emit emergencyOffTriggered(reason);
    pumpQueue();
}

void UsgController::shutdown(bool turnOffRfFirst)
{
    m_shuttingDown = true;
    m_queue.clear();

    if (m_workerThread.isRunning()) {
        if (m_worker) {
            if (QThread::currentThread() == &m_workerThread) {
                m_worker->shutdownBackend(turnOffRfFirst);
            } else {
                QMetaObject::invokeMethod(
                    m_worker,
                    [worker = m_worker, turnOffRfFirst]() {
                        worker->shutdownBackend(turnOffRfFirst);
                    },
                    Qt::BlockingQueuedConnection);
            }
        }
        m_workerThread.quit();
        m_workerThread.wait();
    }

    m_worker = nullptr;
    m_state = State();
    m_busy = false;
}

void UsgController::enqueueJob(const detail::UsgJob &job)
{
    if (m_shuttingDown)
        return;
    m_queue.append(job);
    pumpQueue();
}

void UsgController::purgeDeviceJobsFromQueue()
{
    m_queue.erase(
        std::remove_if(m_queue.begin(), m_queue.end(), [](const detail::UsgJob &j) {
            return j.type == detail::UsgJob::Type::SyncStatus
                || j.type == detail::UsgJob::Type::SetFrequency
                || j.type == detail::UsgJob::Type::SetLevel
                || j.type == detail::UsgJob::Type::SetRfOutput
                || j.type == detail::UsgJob::Type::Disconnect;
        }),
        m_queue.end());
}

void UsgController::pumpQueue()
{
    if (m_shuttingDown || m_busy || m_queue.isEmpty() || !m_worker)
        return;

    const detail::UsgJob job = m_queue.takeFirst();
    m_activeJob = job;
    setBusy(true);
    QMetaObject::invokeMethod(m_worker, "execute", Qt::QueuedConnection,
                              Q_ARG(ntc::usg::detail::UsgJob, job));
}

void UsgController::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged(m_busy);
}

void UsgController::onWorkerFinished(const detail::UsgJobResult &result)
{
    if (m_shuttingDown)
        return;

    setBusy(false);

    if (result.transportFailed) {
        m_queue.clear();
        m_state = State();
        emit stateChanged(m_state);
        emit connectionLost(result.error);
        return;
    }

    switch (result.type) {
    case detail::UsgJob::Type::ListResources:
        emit resourcesListed(result.resources, result.error);
        break;

    case detail::UsgJob::Type::Connect:
        if (result.ok) {
            m_state = State();
            m_state.connected = true;
            m_state.resource = result.resource;
            m_state.idn = result.idn;
            m_state.hasFrequency = result.hasFrequency;
            m_state.frequencyMilliHz = result.frequencyMilliHz;
            m_state.hasLevel = result.hasLevel;
            m_state.levelCentiDbm = result.levelCentiDbm;
            m_state.hasRfOutput = result.hasRfOutput;
            m_state.rfOutputOn = result.rfOutputOn;
            emit stateChanged(m_state);
            emit targetReadbackSynced(m_state.hasFrequency, m_state.hasLevel);
        } else {
            purgeDeviceJobsFromQueue();
            m_state = State();
            emit stateChanged(m_state);
            emit operationFailed(result.error);
        }
        break;

    case detail::UsgJob::Type::Disconnect:
        purgeDeviceJobsFromQueue();
        m_state = State();
        emit stateChanged(m_state);
        break;

    case detail::UsgJob::Type::SyncStatus:
        m_state.hasFrequency = result.hasFrequency;
        m_state.frequencyMilliHz = result.hasFrequency ? result.frequencyMilliHz : 0;
        m_state.hasLevel = result.hasLevel;
        m_state.levelCentiDbm = result.hasLevel ? result.levelCentiDbm : 0;
        m_state.hasRfOutput = result.hasRfOutput;
        m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
        emit stateChanged(m_state);
        emit targetReadbackSynced(m_state.hasFrequency, m_state.hasLevel);
        break;

    case detail::UsgJob::Type::SetFrequency:
        m_state.hasFrequency = result.hasFrequency;
        m_state.frequencyMilliHz = result.hasFrequency ? result.frequencyMilliHz : 0;
        emit stateChanged(m_state);
        if (result.hasFrequency)
            emit targetReadbackSynced(true, false);
        if (!result.ok && !result.error.isEmpty())
            emit operationFailed(result.error);
        break;

    case detail::UsgJob::Type::SetLevel:
        m_state.hasLevel = result.hasLevel;
        m_state.levelCentiDbm = result.hasLevel ? result.levelCentiDbm : 0;
        emit stateChanged(m_state);
        if (result.hasLevel)
            emit targetReadbackSynced(false, true);
        if (!result.ok && !result.error.isEmpty())
            emit operationFailed(result.error);
        break;

    case detail::UsgJob::Type::SetRfOutput:
        m_state.hasRfOutput = result.hasRfOutput;
        m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
        emit stateChanged(m_state);
        if (!result.ok && !result.error.isEmpty())
            emit operationFailed(result.error);
        break;
    }

    pumpQueue();
}

} // namespace usg
} // namespace ntc
