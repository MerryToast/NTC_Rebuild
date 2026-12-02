#ifndef EXPERIMENT_EXPORT_H
#define EXPERIMENT_EXPORT_H

#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace ntc {

// Tracks which devices (and from which totalAppended offset) belong to the current
// global experiment session so batch export ("一键导出实验") never mixes stale data
// from an older run while still supporting mid-experiment "继续追加".
class ExperimentSessionTracker
{
public:
    quint64 currentSessionId() const { return m_currentSessionId; }
    quint64 ntcSessionId() const { return m_ntcSessionId; }
    quint64 daqSessionId() const { return m_daqSessionId; }
    quint64 ntcSessionStartTotal() const { return m_ntcSessionStartTotal; }
    quint64 daqSessionStartTotal() const { return m_daqSessionStartTotal; }

    void onNtcCleared();
    void onDaqCleared();
    void onNtcSampleRecorded();
    void onDaqSampleRecorded();

    void onAcquisitionStarted(bool startNtc,
                              bool startDaq,
                              bool ntcAlreadyRunning,
                              bool daqAlreadyRunning,
                              bool newExperiment,
                              bool ntcHasDataBeforeStart,
                              bool daqHasDataBeforeStart,
                              quint64 ntcTotalBeforeStart = 0,
                              quint64 daqTotalBeforeStart = 0);

    int ntcBatchExportStartIndex(int historySize, quint64 totalAppended) const;
    int daqBatchExportStartIndex(int historySize, quint64 totalAppended) const;
    int ntcBatchExportCount(int historySize, quint64 totalAppended) const;
    int daqBatchExportCount(int historySize, quint64 totalAppended) const;

    bool shouldBatchExportNtc(int historySize, quint64 totalAppended) const;
    bool shouldBatchExportDaq(int historySize, quint64 totalAppended) const;
    bool hasStaleNtcData(int historySize, quint64 totalAppended) const;
    bool hasStaleDaqData(int historySize, quint64 totalAppended) const;

private:
    quint64 m_currentSessionId = 1;
    quint64 m_ntcSessionId = 0;
    quint64 m_daqSessionId = 0;
    quint64 m_ntcSessionStartTotal = 0;
    quint64 m_daqSessionStartTotal = 0;
};

struct ExperimentExportPlan
{
    QString prefix;
    QString ntcPath;
    QString daqPath;
    QStringList targetFiles;
    QStringList conflictingFiles;
};

QString sanitizeExperimentPrefix(QString prefix);

ExperimentExportPlan planExperimentExport(const QString &directory,
                                          const QString &prefix,
                                          bool includeNtc,
                                          bool includeDaq);

QString findNextAvailableExperimentPrefix(const QString &directory,
                                          const QString &basePrefix,
                                          bool includeNtc,
                                          bool includeDaq);

} // namespace ntc

#endif // EXPERIMENT_EXPORT_H
