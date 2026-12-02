#include "ExperimentExport.h"

#include <QDir>
#include <QFileInfo>

namespace ntc {

namespace {

int sessionSliceStartIndex(quint64 currentSessionId,
                           quint64 deviceSessionId,
                           quint64 sessionStartTotal,
                           int historySize,
                           quint64 totalAppended)
{
    if (historySize <= 0 || deviceSessionId != currentSessionId)
        return historySize;
    if (totalAppended <= sessionStartTotal)
        return historySize;
    const quint64 currentCount = totalAppended - sessionStartTotal;
    const int retainedCount =
        static_cast<int>(qMin<quint64>(static_cast<quint64>(historySize), currentCount));
    return historySize - retainedCount;
}

int sessionSliceCount(quint64 currentSessionId,
                      quint64 deviceSessionId,
                      quint64 sessionStartTotal,
                      int historySize,
                      quint64 totalAppended)
{
    const int startIdx = sessionSliceStartIndex(currentSessionId, deviceSessionId, sessionStartTotal,
                                                historySize, totalAppended);
    return qMax(0, historySize - startIdx);
}

bool hasStalePrefix(quint64 currentSessionId,
                    quint64 deviceSessionId,
                    quint64 sessionStartTotal,
                    int historySize,
                    quint64 totalAppended)
{
    if (historySize <= 0)
        return false;
    if (deviceSessionId != currentSessionId)
        return true;
    return sessionSliceStartIndex(currentSessionId, deviceSessionId, sessionStartTotal,
                                  historySize, totalAppended) > 0;
}

} // namespace

void ExperimentSessionTracker::onNtcCleared()
{
    m_ntcSessionId = 0;
    m_ntcSessionStartTotal = 0;
}

void ExperimentSessionTracker::onDaqCleared()
{
    m_daqSessionId = 0;
    m_daqSessionStartTotal = 0;
}

void ExperimentSessionTracker::onNtcSampleRecorded()
{
    if (m_ntcSessionId == 0) {
        m_ntcSessionId = m_currentSessionId;
        m_ntcSessionStartTotal = 0;
    }
}

void ExperimentSessionTracker::onDaqSampleRecorded()
{
    if (m_daqSessionId == 0) {
        m_daqSessionId = m_currentSessionId;
        m_daqSessionStartTotal = 0;
    }
}

void ExperimentSessionTracker::onAcquisitionStarted(bool startNtc,
                                                    bool startDaq,
                                                    bool ntcAlreadyRunning,
                                                    bool daqAlreadyRunning,
                                                    bool newExperiment,
                                                    bool ntcHasDataBeforeStart,
                                                    bool daqHasDataBeforeStart,
                                                    quint64 ntcTotalBeforeStart,
                                                    quint64 daqTotalBeforeStart)
{
    const bool noDeviceRunning = !ntcAlreadyRunning && !daqAlreadyRunning;
    const bool startingNtcOnlyWithStaleDaq =
        startNtc && !startDaq && !ntcHasDataBeforeStart && daqHasDataBeforeStart;
    const bool startingDaqOnlyWithStaleNtc =
        startDaq && !startNtc && !daqHasDataBeforeStart && ntcHasDataBeforeStart;

    if (noDeviceRunning && (newExperiment || startingNtcOnlyWithStaleDaq || startingDaqOnlyWithStaleNtc))
        ++m_currentSessionId;

    if (startNtc) {
        if (newExperiment || !ntcHasDataBeforeStart || m_ntcSessionId == 0
            || m_ntcSessionId != m_currentSessionId) {
            m_ntcSessionId = m_currentSessionId;
            m_ntcSessionStartTotal = ntcTotalBeforeStart;
        }
    }

    if (startDaq) {
        if (newExperiment || !daqHasDataBeforeStart || m_daqSessionId == 0
            || m_daqSessionId != m_currentSessionId) {
            m_daqSessionId = m_currentSessionId;
            m_daqSessionStartTotal = daqTotalBeforeStart;
        }
    }
}

int ExperimentSessionTracker::ntcBatchExportStartIndex(int historySize, quint64 totalAppended) const
{
    return sessionSliceStartIndex(m_currentSessionId, m_ntcSessionId, m_ntcSessionStartTotal,
                                  historySize, totalAppended);
}

int ExperimentSessionTracker::daqBatchExportStartIndex(int historySize, quint64 totalAppended) const
{
    return sessionSliceStartIndex(m_currentSessionId, m_daqSessionId, m_daqSessionStartTotal,
                                  historySize, totalAppended);
}

int ExperimentSessionTracker::ntcBatchExportCount(int historySize, quint64 totalAppended) const
{
    return sessionSliceCount(m_currentSessionId, m_ntcSessionId, m_ntcSessionStartTotal,
                             historySize, totalAppended);
}

int ExperimentSessionTracker::daqBatchExportCount(int historySize, quint64 totalAppended) const
{
    return sessionSliceCount(m_currentSessionId, m_daqSessionId, m_daqSessionStartTotal,
                             historySize, totalAppended);
}

bool ExperimentSessionTracker::shouldBatchExportNtc(int historySize, quint64 totalAppended) const
{
    return ntcBatchExportCount(historySize, totalAppended) > 0;
}

bool ExperimentSessionTracker::shouldBatchExportDaq(int historySize, quint64 totalAppended) const
{
    return daqBatchExportCount(historySize, totalAppended) > 0;
}

bool ExperimentSessionTracker::hasStaleNtcData(int historySize, quint64 totalAppended) const
{
    return hasStalePrefix(m_currentSessionId, m_ntcSessionId, m_ntcSessionStartTotal,
                          historySize, totalAppended);
}

bool ExperimentSessionTracker::hasStaleDaqData(int historySize, quint64 totalAppended) const
{
    return hasStalePrefix(m_currentSessionId, m_daqSessionId, m_daqSessionStartTotal,
                          historySize, totalAppended);
}

QString sanitizeExperimentPrefix(QString prefix)
{
    for (const QChar bad : {QLatin1Char('\\'), QLatin1Char('/'), QLatin1Char(':'),
                            QLatin1Char('*'), QLatin1Char('?'), QLatin1Char('"'),
                            QLatin1Char('<'), QLatin1Char('>'), QLatin1Char('|')}) {
        prefix.replace(bad, QLatin1Char('_'));
    }
    prefix = prefix.trimmed();
    while (prefix.endsWith(QLatin1Char('.')))
        prefix.chop(1);
    return prefix.trimmed();
}

ExperimentExportPlan planExperimentExport(const QString &directory,
                                          const QString &prefix,
                                          bool includeNtc,
                                          bool includeDaq)
{
    ExperimentExportPlan plan;
    plan.prefix = prefix;
    const QDir dir(directory);

    if (includeNtc) {
        plan.ntcPath = dir.filePath(prefix + QStringLiteral("_ntc.csv"));
        plan.targetFiles.append(plan.ntcPath);
        if (QFileInfo::exists(plan.ntcPath))
            plan.conflictingFiles.append(plan.ntcPath);
    }
    if (includeDaq) {
        plan.daqPath = dir.filePath(prefix + QStringLiteral("_daq.csv"));
        plan.targetFiles.append(plan.daqPath);
        if (QFileInfo::exists(plan.daqPath))
            plan.conflictingFiles.append(plan.daqPath);
    }
    return plan;
}

QString findNextAvailableExperimentPrefix(const QString &directory,
                                          const QString &basePrefix,
                                          bool includeNtc,
                                          bool includeDaq)
{
    for (int index = 2; index < 100000; ++index) {
        const QString candidate = QStringLiteral("%1_%2").arg(basePrefix).arg(index);
        if (planExperimentExport(directory, candidate, includeNtc, includeDaq).conflictingFiles.isEmpty())
            return candidate;
    }
    return QStringLiteral("%1_%2").arg(basePrefix).arg(100000);
}

} // namespace ntc
