#include "UsgController.h"

#include <QCoreApplication>
#include <QEvent>
#include <QMetaObject>

#include <algorithm>

namespace ntc {
namespace usg {

namespace detail {

ScpiWorker::ScpiWorker(std::unique_ptr<IScpiBackend> backend,
                       std::shared_ptr<std::atomic<qint32>> sharedMaxLevelCentiDbm,
                       std::shared_ptr<std::atomic<quint64>> sharedRfOnCancelEpoch,
                       std::shared_ptr<std::atomic<bool>> sharedRfOnBlocked)
    : m_backend(std::move(backend))
    , m_sharedMaxLevelCentiDbm(std::move(sharedMaxLevelCentiDbm))
    , m_sharedRfOnCancelEpoch(std::move(sharedRfOnCancelEpoch))
    , m_sharedRfOnBlocked(std::move(sharedRfOnBlocked))
{
}

ScpiWorker::~ScpiWorker()
{
    if (m_backend)
        m_backend->close();
}

void ScpiWorker::setSharedMaxLevelLimit(std::shared_ptr<std::atomic<qint32>> sharedMaxLevelCentiDbm)
{
    m_sharedMaxLevelCentiDbm = std::move(sharedMaxLevelCentiDbm);
}

void ScpiWorker::setSharedRfOnGuards(std::shared_ptr<std::atomic<quint64>> sharedRfOnCancelEpoch,
                                     std::shared_ptr<std::atomic<bool>> sharedRfOnBlocked)
{
    m_sharedRfOnCancelEpoch = std::move(sharedRfOnCancelEpoch);
    m_sharedRfOnBlocked = std::move(sharedRfOnBlocked);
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
    res.isEmergencyOff = job.isEmergencyOff;

    if (job.type == UsgJob::Type::Disconnect && !m_backend) {
        if (job.turnOffRfOnDisconnect) {
            res.ok = false;
            res.transportFailed = true;
            res.error = QStringLiteral("关闭 RF Out 失败（RF 状态未知）：设备未连接");
        } else {
            res.ok = true;
        }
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
        if (job.turnOffRfOnDisconnect) {
            const RfOffResult off = turnOffRfAndVerify(true);
            res.hasRfOutput = off.hasRfOutput;
            res.rfOutputOn = off.rfOutputOn;
            res.deviceError = off.deviceError;
            if (off.confirmedOff) {
                m_backend->close();
                res.ok = true;
            } else if (off.transportFailed) {
                res.ok = false;
                res.transportFailed = true;
                res.error = QStringLiteral("关闭 RF Out 失败（RF 状态未知）：%1").arg(off.error);
            } else {
                res.ok = false;
                res.transportFailed = false;
                res.error = QStringLiteral("关闭 RF Out 未确认，未断开连接：%1").arg(off.error);
            }
        } else {
            m_backend->close();
            res.ok = true;
        }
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
    case UsgJob::Type::VerifyRfOutput: {
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }
        QByteArray reply;
        if (!queryCommand(buildQueryRfOutputCommand(), &reply, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        res.rfOutputChecked = true;
        bool rfOn = false;
        if (parseRfOutputResponse(reply, &rfOn)) {
            res.hasRfOutput = true;
            res.rfOutputOn = rfOn;
            res.ok = true;
        } else {
            res.hasRfOutput = false;
            res.rfOutputOn = false;
            res.ok = false;
            res.error = QStringLiteral("无法解析 RF Out 状态回读：%1").arg(QString::fromUtf8(reply).trimmed());
        }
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
        if (!job.rfOutputOn) {
            const RfOffResult off = turnOffRfAndVerify(true);
            res.transportFailed = off.transportFailed;
            res.rfOutputChecked = true;
            res.hasRfOutput = off.hasRfOutput;
            res.rfOutputOn = off.rfOutputOn;
            res.deviceError = off.deviceError;
            res.error = off.error;
            res.ok = off.confirmedOff;
            break;
        }
        if (!m_backend->isOpen()) {
            res.transportFailed = true;
            res.error = QStringLiteral("设备未连接");
            break;
        }

        auto isRfOnRevoked = [this, &job]() {
            const bool epochChanged = m_sharedRfOnCancelEpoch
                && m_sharedRfOnCancelEpoch->load(std::memory_order_acquire) != job.rfOnEpoch;
            const bool blocked = m_sharedRfOnBlocked
                && m_sharedRfOnBlocked->load(std::memory_order_acquire);
            return epochChanged || blocked;
        };

        if (isRfOnRevoked()) {
            res.rejected = true;
            res.ok = false;
            res.error = QStringLiteral("安全联锁或紧急关断已生效，已取消开启 RF Out。");
            break;
        }

        // Always re-read live instrument level inside the same serialized worker job before RF ON.
        QByteArray levelReply;
        if (!queryCommand(buildQueryLevelCommand(), &levelReply, &res.error)) {
            res.transportFailed = true;
            m_backend->close();
            break;
        }
        res.levelChecked = true;
        qint32 liveCentiDbm = 0;
        if (!parseLevelDbmResponse(levelReply, &liveCentiDbm)) {
            res.hasLevel = false;
            res.rejected = true;
            res.ok = false;
            res.error = QStringLiteral("开启 RF Out 前回读仪器电平无效（%1），已中止开启。请先下发安全 dBm 电平。")
                            .arg(QString::fromUtf8(levelReply).trimmed());
            break;
        }
        res.hasLevel = true;
        res.levelCentiDbm = liveCentiDbm;
        const qint32 limitBeforeOn = m_sharedMaxLevelCentiDbm
            ? m_sharedMaxLevelCentiDbm->load(std::memory_order_acquire)
            : job.maxLevelCentiDbm;
        if (liveCentiDbm > limitBeforeOn) {
            res.rejected = true;
            res.ok = false;
            res.error = QStringLiteral("仪器当前实际电平 (%1 dBm) 高于软件安全上限 (%2 dBm)，已中止开启 RF Out。")
                            .arg(formatCentiDbm(liveCentiDbm), formatCentiDbm(limitBeforeOn));
            break;
        }

        if (isRfOnRevoked()) {
            res.rejected = true;
            res.ok = false;
            res.error = QStringLiteral("安全联锁或紧急关断已生效，已在发送开启命令前中止开启 RF Out。");
            break;
        }

        if (!sendCommand(buildSetRfOutputCommand(true), &res.error)) {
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
        res.rfOutputChecked = true;
        bool rfOn = false;
        if (parseRfOutputResponse(reply, &rfOn)) {
            res.hasRfOutput = true;
            res.rfOutputOn = rfOn;
        } else {
            res.error = QStringLiteral("无法解析 RF Out 状态回读：%1").arg(QString::fromUtf8(reply).trimmed());
        }
        checkSystemError(&res);

        // If safety ceiling was lowered below live level or interlock/emergency-off became active mid-command,
        // immediately turn RF back OFF inside the same serialized worker job.
        const qint32 limitAfterOn = m_sharedMaxLevelCentiDbm
            ? m_sharedMaxLevelCentiDbm->load(std::memory_order_acquire)
            : limitBeforeOn;
        const bool ceilingViolatedAfterOn = liveCentiDbm > limitAfterOn;
        const bool revokedAfterOn = isRfOnRevoked();
        if (!res.transportFailed && res.hasRfOutput && res.rfOutputOn
            && (ceilingViolatedAfterOn || revokedAfterOn)) {
            const RfOffResult off = turnOffRfAndVerify(true);
            res.transportFailed = off.transportFailed;
            res.hasRfOutput = off.hasRfOutput;
            res.rfOutputOn = off.rfOutputOn;
            res.deviceError = off.deviceError;
            res.rejected = !off.transportFailed;
            res.ok = false;
            if (revokedAfterOn) {
                if (off.confirmedOff) {
                    res.error = QStringLiteral("开启期间安全联锁或紧急关断生效，已立即自动关闭 RF Out。");
                } else {
                    res.error = QStringLiteral("开启期间安全联锁或紧急关断生效，尝试立即关闭 RF Out 失败：%1")
                                    .arg(off.error);
                }
            } else if (off.confirmedOff) {
                res.error = QStringLiteral("开启期间安全上限被下调至 %1 dBm（当前电平 %2 dBm），已立即自动关闭 RF Out。")
                                .arg(formatCentiDbm(limitAfterOn), formatCentiDbm(liveCentiDbm));
            } else {
                res.error = QStringLiteral("开启期间安全上限被下调至 %1 dBm，尝试立即关闭 RF Out 失败：%2")
                                .arg(formatCentiDbm(limitAfterOn), off.error);
            }
            break;
        }

        res.ok = !res.transportFailed && res.deviceError.isEmpty() && res.hasRfOutput;
        if (!res.ok && res.error.isEmpty())
            res.error = res.deviceError;
        break;
    }
    }

    emit finished(res);
}

RfOffResult ScpiWorker::turnOffRfAndVerify(bool closeOnTransportFailure)
{
    RfOffResult res;
    if (!m_backend || !m_backend->isOpen()) {
        res.transportFailed = true;
        res.error = QStringLiteral("设备未连接，无法确认 RF Out 已关闭");
        return res;
    }

    if (!sendCommand(buildSetRfOutputCommand(false), &res.error)) {
        res.transportFailed = true;
        if (closeOnTransportFailure)
            m_backend->close();
        return res;
    }

    QByteArray reply;
    if (!queryCommand(buildQueryRfOutputCommand(), &reply, &res.error)) {
        res.transportFailed = true;
        if (closeOnTransportFailure)
            m_backend->close();
        return res;
    }

    bool rfOn = false;
    if (parseRfOutputResponse(reply, &rfOn)) {
        res.hasRfOutput = true;
        res.rfOutputOn = rfOn;
    } else {
        res.error = QStringLiteral("无法解析 RF Out 状态回读：%1").arg(QString::fromUtf8(reply).trimmed());
    }

    QByteArray errReply;
    QString ioError;
    if (!queryCommand(buildSystemErrorQuery(), &errReply, &ioError)) {
        res.transportFailed = true;
        res.error = ioError;
        if (closeOnTransportFailure)
            m_backend->close();
        return res;
    }
    int code = 0;
    QString msg;
    if (parseSystemErrorResponse(errReply, &code, &msg) && code != 0)
        res.deviceError = QStringLiteral("仪器报错 (%1): %2").arg(code).arg(msg);

    res.confirmedOff = !res.transportFailed && res.hasRfOutput && !res.rfOutputOn && res.deviceError.isEmpty();
    if (!res.confirmedOff && res.error.isEmpty()) {
        if (res.hasRfOutput && res.rfOutputOn) {
            res.error = QStringLiteral("已发送关闭指令，但仪器回读 RF Out 仍为 ON");
            if (!res.deviceError.isEmpty())
                res.error += QStringLiteral("（%1）").arg(res.deviceError);
        } else {
            res.error = !res.deviceError.isEmpty()
                ? res.deviceError
                : QStringLiteral("无法确认 RF Out 已关闭");
        }
    }
    return res;
}

void ScpiWorker::shutdownBackend(bool turnOffRfFirst, RfOffResult *outResult)
{
    if (!m_backend) {
        if (outResult) {
            RfOffResult res;
            if (turnOffRfFirst) {
                res.transportFailed = true;
                res.error = QStringLiteral("设备未连接，无法确认 RF Out 已关闭");
            } else {
                res.confirmedOff = true;
            }
            *outResult = res;
        }
        return;
    }
    if (turnOffRfFirst) {
        const RfOffResult off = turnOffRfAndVerify(true);
        if (outResult)
            *outResult = off;
    } else if (outResult) {
        RfOffResult res;
        res.confirmedOff = true;
        *outResult = res;
    }
    if (m_backend->isOpen())
        m_backend->close();
}

} // namespace detail

// ============================================================ UsgController

UsgController::UsgController(QObject *parent)
    : QObject(parent)
    , m_sharedMaxLevelCentiDbm(std::make_shared<std::atomic<qint32>>(kDefaultMaxLimitCentiDbm))
    , m_sharedRfOnCancelEpoch(std::make_shared<std::atomic<quint64>>(0))
    , m_sharedRfOnBlocked(std::make_shared<std::atomic<bool>>(false))
{
    qRegisterMetaType<State>("ntc::usg::UsgController::State");
    qRegisterMetaType<RfOffResult>("ntc::usg::RfOffResult");
    qRegisterMetaType<detail::UsgJob>("ntc::usg::detail::UsgJob");
    qRegisterMetaType<detail::UsgJobResult>("ntc::usg::detail::UsgJobResult");

    m_worker = new detail::ScpiWorker(nullptr, m_sharedMaxLevelCentiDbm, m_sharedRfOnCancelEpoch, m_sharedRfOnBlocked);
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
    if (m_sharedMaxLevelCentiDbm)
        m_sharedMaxLevelCentiDbm->store(clamped, std::memory_order_release);
    if (clamped == m_maxLevelCentiDbm)
        return;
    m_maxLevelCentiDbm = clamped;
    emit maxLevelLimitChanged(m_maxLevelCentiDbm);
}

void UsgController::setRfOnBlocked(bool blocked)
{
    if (m_sharedRfOnBlocked)
        m_sharedRfOnBlocked->store(blocked, std::memory_order_release);
    if (blocked) {
        if (m_sharedRfOnCancelEpoch)
            m_sharedRfOnCancelEpoch->fetch_add(1, std::memory_order_acq_rel);
        m_queue.erase(
            std::remove_if(m_queue.begin(), m_queue.end(), [](const detail::UsgJob &j) {
                return j.type == detail::UsgJob::Type::SetRfOutput && j.rfOutputOn;
            }),
            m_queue.end());
    }
}

bool UsgController::isRfOnBlocked() const
{
    return m_sharedRfOnBlocked && m_sharedRfOnBlocked->load(std::memory_order_acquire);
}

bool UsgController::hasPendingRfOn() const
{
    if (m_busy && m_activeJob.type == detail::UsgJob::Type::SetRfOutput && m_activeJob.rfOutputOn)
        return true;
    return std::any_of(m_queue.cbegin(), m_queue.cend(), [](const detail::UsgJob &j) {
        return j.type == detail::UsgJob::Type::SetRfOutput && j.rfOutputOn;
    });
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

    if (turnOffRfFirst && m_sharedRfOnCancelEpoch)
        m_sharedRfOnCancelEpoch->fetch_add(1, std::memory_order_acq_rel);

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

bool UsgController::verifyRfOutputStatus()
{
    if (m_shuttingDown || !m_state.connected)
        return false;
    const bool alreadyActive = m_busy && m_activeJob.type == detail::UsgJob::Type::VerifyRfOutput;
    const bool alreadyQueued = std::any_of(m_queue.cbegin(), m_queue.cend(), [](const detail::UsgJob &j) {
        return j.type == detail::UsgJob::Type::VerifyRfOutput;
    });
    if (alreadyActive || alreadyQueued)
        return true;

    detail::UsgJob job;
    job.type = detail::UsgJob::Type::VerifyRfOutput;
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
        if (isRfOnBlocked()) {
            emit operationRejected(QStringLiteral("安全联锁已生效，禁止开启 RF Out。"));
            return false;
        }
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
    job.maxLevelCentiDbm = m_maxLevelCentiDbm;
    job.rfOnEpoch = m_sharedRfOnCancelEpoch ? m_sharedRfOnCancelEpoch->load(std::memory_order_acquire) : 0;
    job.reason = reason;
    enqueueJob(job);
    return true;
}

void UsgController::emergencyRfOff(const QString &reason)
{
    // Always bump cancel epoch before any early returns so an in-flight RF ON aborts before sending ON.
    if (m_sharedRfOnCancelEpoch)
        m_sharedRfOnCancelEpoch->fetch_add(1, std::memory_order_acq_rel);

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
                || j.type == detail::UsgJob::Type::VerifyRfOutput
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
    job.isEmergencyOff = true;
    job.reason = reason;

    const auto connectIt = findFirst(detail::UsgJob::Type::Connect);
    if (connectIt != m_queue.end())
        m_queue.insert(connectIt + 1, job);
    else
        m_queue.prepend(job);

    emit emergencyOffTriggered(reason);
    pumpQueue();
}

void UsgController::settlePendingDeviceJobs()
{
    if (m_shuttingDown || !m_worker || !m_workerThread.isRunning())
        return;

    m_queue.erase(
        std::remove_if(m_queue.begin(), m_queue.end(), [](const detail::UsgJob &j) {
            if (j.type == detail::UsgJob::Type::SetRfOutput && !j.rfOutputOn)
                return false;
            if (j.type == detail::UsgJob::Type::Disconnect && j.turnOffRfOnDisconnect)
                return false;
            return true;
        }),
        m_queue.end());

    for (int guard = 0; guard < 16 && m_busy; ++guard) {
        if (m_activeJob.type == detail::UsgJob::Type::ListResources && m_queue.isEmpty())
            break;
        if (QThread::currentThread() != &m_workerThread) {
            QMetaObject::invokeMethod(
                m_worker,
                []() {},
                Qt::BlockingQueuedConnection);
        }
        QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);
    }
}

RfOffResult UsgController::turnOffRfBlocking()
{
    RfOffResult res;
    if (m_shuttingDown || !m_worker || !m_workerThread.isRunning()) {
        res.transportFailed = true;
        res.error = QStringLiteral("USG 控制器未运行，无法确认 RF Out 已关闭");
        return res;
    }

    settlePendingDeviceJobs();

    if (QThread::currentThread() == &m_workerThread) {
        res = m_worker->turnOffRfAndVerify(true);
    } else {
        QMetaObject::invokeMethod(
            m_worker,
            [worker = m_worker, &res]() {
                res = worker->turnOffRfAndVerify(true);
            },
            Qt::BlockingQueuedConnection);
    }
    QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);

    if (res.transportFailed) {
        m_queue.clear();
        m_state = State();
        m_state.rfStateUnknown = true;
        emit stateChanged(m_state);
        emit connectionLost(QStringLiteral("关闭 RF Out 失败（RF 状态未知）：%1").arg(res.error));
    } else {
        m_state.hasRfOutput = res.hasRfOutput;
        m_state.rfOutputOn = res.hasRfOutput ? res.rfOutputOn : false;
        m_state.rfStateUnknown = !res.hasRfOutput;
        emit stateChanged(m_state);
        if (!res.confirmedOff && !res.error.isEmpty())
            emit operationFailed(res.error);
    }
    return res;
}

RfOffResult UsgController::shutdown(bool turnOffRfFirst)
{
    RfOffResult res;
    res.confirmedOff = !turnOffRfFirst;
    m_shuttingDown = true;
    m_queue.clear();

    if (m_workerThread.isRunning()) {
        if (m_worker) {
            if (QThread::currentThread() == &m_workerThread) {
                m_worker->shutdownBackend(turnOffRfFirst, &res);
            } else {
                QMetaObject::invokeMethod(
                    m_worker,
                    [worker = m_worker, turnOffRfFirst, &res]() {
                        worker->shutdownBackend(turnOffRfFirst, &res);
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
    return res;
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
                || j.type == detail::UsgJob::Type::VerifyRfOutput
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

    detail::UsgJob job = m_queue.takeFirst();
    if (job.type == detail::UsgJob::Type::SetRfOutput && job.rfOutputOn)
        job.maxLevelCentiDbm = m_maxLevelCentiDbm;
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
        const bool rfUnknown = (m_activeJob.type == detail::UsgJob::Type::SetRfOutput)
            || (m_activeJob.type == detail::UsgJob::Type::VerifyRfOutput)
            || (m_activeJob.type == detail::UsgJob::Type::Disconnect && m_activeJob.turnOffRfOnDisconnect)
            || (m_state.connected && (!m_state.hasRfOutput || m_state.rfOutputOn))
            || m_state.rfStateUnknown;
        m_queue.clear();
        m_state = State();
        m_state.rfStateUnknown = rfUnknown;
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
            m_state.rfStateUnknown = !result.hasRfOutput;
            emit stateChanged(m_state);
            emit targetReadbackSynced(m_state.hasFrequency, m_state.hasLevel);
        } else {
            purgeDeviceJobsFromQueue();
            const bool prevRfUnknown = m_state.rfStateUnknown;
            const bool prevKeptOn = m_state.disconnectedWithRfOn;
            const bool prevConfirmedOff = m_state.disconnectedConfirmedOff;
            m_state = State();
            m_state.rfStateUnknown = prevRfUnknown;
            m_state.disconnectedWithRfOn = prevKeptOn;
            m_state.disconnectedConfirmedOff = prevConfirmedOff;
            emit stateChanged(m_state);
            emit operationFailed(result.error);
        }
        break;

    case detail::UsgJob::Type::Disconnect:
        purgeDeviceJobsFromQueue();
        if (result.ok) {
            const bool confirmedOffNow =
                m_activeJob.turnOffRfOnDisconnect
                || (m_state.connected && m_state.hasRfOutput && !m_state.rfOutputOn)
                || (!m_state.connected && m_state.disconnectedConfirmedOff);
            const bool keptOnNow =
                !m_activeJob.turnOffRfOnDisconnect
                && ((m_state.connected && m_state.hasRfOutput && m_state.rfOutputOn)
                    || (!m_state.connected && m_state.disconnectedWithRfOn));
            const bool unknownNow =
                !m_activeJob.turnOffRfOnDisconnect
                && ((m_state.connected && (!m_state.hasRfOutput || m_state.rfStateUnknown))
                    || (!m_state.connected && m_state.rfStateUnknown));
            m_state = State();
            m_state.disconnectedConfirmedOff = confirmedOffNow;
            m_state.disconnectedWithRfOn = keptOnNow;
            m_state.rfStateUnknown = unknownNow;
            emit stateChanged(m_state);
        } else {
            m_state.hasRfOutput = result.hasRfOutput;
            m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
            m_state.rfStateUnknown = !result.hasRfOutput;
            emit stateChanged(m_state);
            if (!result.error.isEmpty())
                emit operationFailed(result.error);
        }
        break;

    case detail::UsgJob::Type::SyncStatus:
        m_state.hasFrequency = result.hasFrequency;
        m_state.frequencyMilliHz = result.hasFrequency ? result.frequencyMilliHz : 0;
        m_state.hasLevel = result.hasLevel;
        m_state.levelCentiDbm = result.hasLevel ? result.levelCentiDbm : 0;
        m_state.hasRfOutput = result.hasRfOutput;
        m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
        m_state.rfStateUnknown = !result.hasRfOutput;
        emit stateChanged(m_state);
        emit targetReadbackSynced(m_state.hasFrequency, m_state.hasLevel);
        break;

    case detail::UsgJob::Type::VerifyRfOutput:
        m_state.hasRfOutput = result.hasRfOutput;
        m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
        m_state.rfStateUnknown = !result.hasRfOutput;
        emit stateChanged(m_state);
        if (!result.ok && !result.error.isEmpty())
            emit rfOutputVerifyFailed(result.error);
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
        m_lastFailureWasEmergencyOff = false;
        if (result.levelChecked) {
            m_state.hasLevel = result.hasLevel;
            m_state.levelCentiDbm = result.hasLevel ? result.levelCentiDbm : 0;
        }
        if (result.rfOutputChecked) {
            m_state.hasRfOutput = result.hasRfOutput;
            m_state.rfOutputOn = result.hasRfOutput ? result.rfOutputOn : false;
            m_state.rfStateUnknown = !result.hasRfOutput;
        }
        emit stateChanged(m_state);
        if (result.levelChecked && result.hasLevel)
            emit targetReadbackSynced(false, true);
        if (result.rejected) {
            emit operationRejected(result.error);
        } else if (result.isEmergencyOff) {
            if (result.ok) {
                emit emergencyOffConfirmed();
            } else {
                m_lastFailureWasEmergencyOff = true;
                emit emergencyOffFailed(result.error, m_state);
                if (!result.error.isEmpty())
                    emit operationFailed(result.error);
                m_lastFailureWasEmergencyOff = false;
            }
        } else if (!result.ok && !result.error.isEmpty()) {
            emit operationFailed(result.error);
        }
        break;
    }

    pumpQueue();
}

} // namespace usg
} // namespace ntc
