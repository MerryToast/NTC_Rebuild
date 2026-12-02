#ifndef DAQ_ALARM_MONITOR_H
#define DAQ_ALARM_MONITOR_H

#include "DaqTypes.h"

#include <QString>
#include <QVector>

#include <array>

namespace ntc {
namespace daq {

struct AlarmEvent
{
    qint64 timestampMs = 0;
    int utcOffsetSec = 0;
    double threshold = 0.0;
    double maxValue = 0.0;
    int maxChannel = -1; // 0-based
    QString maxChannelName;
    QString maxUnit;
    QVector<int> exceededChannels; // 0-based, value strictly above threshold
    bool triggeredByThresholdChange = false;
};

// Over-limit detector for DAQ analog physical values:
//  - triggers when max(valid finite channels) > threshold (strictly greater);
//  - triggers once per excursion (latched), re-arms when max <= threshold;
//  - disabled / non-valid / non-finite channels never participate; an all-invalid sample keeps state;
//  - changing threshold / toggling enable / reset() re-arms.
class DaqAlarmMonitor
{
public:
    static constexpr double kDefaultThreshold = 200.0;

    void setThreshold(double value);
    double threshold() const { return m_threshold; }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    void reset() { m_latched = false; }
    void latch();
    bool isLatched() const { return m_latched; }

    // Returns true when a new alarm must be raised; event is filled then.
    bool evaluate(const Sample &sample, AlarmEvent *event = nullptr);

    static bool maxValid(const Sample &sample, double *maxValue, int *maxChannel);
    bool isAbove(const ChannelReading &reading) const;

private:
    double m_threshold = kDefaultThreshold;
    bool m_enabled = true;
    bool m_latched = false;
};

// Per-channel safety interlock latch for DAQ channels feeding USG RF Out OR-interlock:
//  - latches a channel when its valid finite value exceeds threshold (while enabled);
//  - preserves the latch across UnknownRange / CommTimeout / DeviceException;
//  - clears a channel latch when that channel returns valid <= threshold, threshold is raised
//    above its last valid reading, or that channel is disabled;
//  - disabling the DAQ alarm/interlock switch clears all latches and cached valid readings.
class DaqOverLimitInterlock
{
public:
    bool setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    bool setThreshold(double threshold);
    double threshold() const { return m_threshold; }

    bool setChannelEnabled(int channel, bool enabled);

    bool evaluateSample(const Sample &sample);
    bool isActive() const;
    QVector<int> latchedChannels() const;
    bool maxLatchedInfo(double *value, int *channel, QString *name = nullptr, QString *unit = nullptr) const;
    bool buildAlarmEvent(AlarmEvent *event, Sample *snapshotSample = nullptr,
                         bool triggeredByThresholdChange = false) const;

private:
    double m_threshold = DaqAlarmMonitor::kDefaultThreshold;
    bool m_enabled = true;
    std::array<bool, kChannelCount> m_latchedChannels{};
    std::array<bool, kChannelCount> m_hasLastValid{};
    std::array<double, kChannelCount> m_lastValidValue{};
    std::array<qint64, kChannelCount> m_lastValidTimestampMs{};
    std::array<int, kChannelCount> m_lastValidUtcOffsetSec{};
    std::array<QString, kChannelCount> m_lastValidName{};
    std::array<QString, kChannelCount> m_lastValidUnit{};
};

} // namespace daq
} // namespace ntc

#endif // DAQ_ALARM_MONITOR_H
