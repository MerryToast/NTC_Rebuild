#ifndef ALARM_MONITOR_H
#define ALARM_MONITOR_H

#include "NtcTypes.h"

#include <QVector>

#include <array>

namespace ntc {

struct AlarmEvent
{
    qint64 timestampMs = 0;
    int utcOffsetSec = 0;
    int thresholdTenths = 0;
    int maxTenths = 0;
    int maxChannel = -1;             // 0-based
    QVector<int> exceededChannels;   // 0-based, value strictly above threshold
    bool triggeredByThresholdChange = false;
};

// Over-temperature detector:
//  - triggers when max(valid channels) > threshold (strictly greater);
//  - triggers once per excursion (latched), re-arms when max <= threshold;
//  - sensor faults never take part; an all-fault sample keeps the state;
//  - changing threshold / enabling / reset() re-arms.
class AlarmMonitor
{
public:
    static constexpr int kDefaultThresholdTenths = 900; // 90.0 degC

    void setThresholdTenths(int tenths);
    int thresholdTenths() const { return m_thresholdTenths; }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    void reset() { m_latched = false; }
    void latch();
    bool isLatched() const { return m_latched; }

    // Returns true when a new alarm must be raised; event is filled then.
    bool evaluate(const Sample &sample, AlarmEvent *event = nullptr);

    // Helpers shared with the UI.
    static bool maxValid(const Sample &sample, int *maxTenths, int *maxChannel);
    bool isAbove(const ChannelReading &reading) const;

private:
    int m_thresholdTenths = kDefaultThresholdTenths;
    bool m_enabled = true;
    bool m_latched = false;
};

// Per-channel safety interlock latch for USG RF Out:
//  - latches a channel when its valid temperature exceeds threshold;
//  - preserves the latch if that channel later reports SensorFault (0xEC78);
//  - clears the channel latch only when that channel returns valid <= threshold
//    (or threshold is raised above its last valid reading);
//  - channels that are always SensorFault never latch.
class OverTempInterlock
{
public:
    bool setThresholdTenths(int tenths);
    int thresholdTenths() const { return m_thresholdTenths; }

    bool evaluateSample(const Sample &sample);
    bool isActive() const;
    QVector<int> latchedChannels() const;
    bool maxLatchedInfo(int *tenths, int *channel) const;
    bool buildAlarmEvent(AlarmEvent *event, Sample *snapshotSample = nullptr,
                         bool triggeredByThresholdChange = false) const;

private:
    int m_thresholdTenths = AlarmMonitor::kDefaultThresholdTenths;
    std::array<bool, kChannelCount> m_latchedChannels{};
    std::array<bool, kChannelCount> m_hasLastValid{};
    std::array<int, kChannelCount> m_lastValidTenths{};
    std::array<qint64, kChannelCount> m_lastValidTimestampMs{};
    std::array<int, kChannelCount> m_lastValidUtcOffsetSec{};
};

} // namespace ntc

#endif // ALARM_MONITOR_H
