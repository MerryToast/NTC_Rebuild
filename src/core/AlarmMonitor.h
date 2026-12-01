#ifndef ALARM_MONITOR_H
#define ALARM_MONITOR_H

#include "NtcTypes.h"

#include <QVector>

namespace ntc {

struct AlarmEvent
{
    qint64 timestampMs = 0;
    int utcOffsetSec = 0;
    int thresholdTenths = 0;
    int maxTenths = 0;
    int maxChannel = -1;             // 0-based
    QVector<int> exceededChannels;   // 0-based, value strictly above threshold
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

} // namespace ntc

#endif // ALARM_MONITOR_H
