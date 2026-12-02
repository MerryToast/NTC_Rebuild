#include "DaqAlarmMonitor.h"

#include <QtNumeric>

namespace ntc {
namespace daq {

constexpr double DaqAlarmMonitor::kDefaultThreshold;

void DaqAlarmMonitor::setThreshold(double value)
{
    if (!qIsFinite(value))
        return;
    if (value != m_threshold) {
        m_threshold = value;
        m_latched = false;
    }
}

void DaqAlarmMonitor::setEnabled(bool enabled)
{
    if (enabled != m_enabled) {
        m_enabled = enabled;
        m_latched = false;
    }
}

void DaqAlarmMonitor::latch()
{
    if (m_enabled)
        m_latched = true;
}

bool DaqAlarmMonitor::maxValid(const Sample &sample, double *maxValue, int *maxChannel)
{
    bool found = false;
    double best = 0.0;
    int bestChannel = -1;
    for (int i = 0; i < kChannelCount; ++i) {
        const ChannelReading &reading = sample.channels[static_cast<size_t>(i)];
        if (!reading.isValid() || !qIsFinite(reading.value))
            continue;
        if (!found || reading.value > best) {
            best = reading.value;
            bestChannel = i;
            found = true;
        }
    }
    if (found) {
        if (maxValue)
            *maxValue = best;
        if (maxChannel)
            *maxChannel = bestChannel;
    }
    return found;
}

bool DaqAlarmMonitor::isAbove(const ChannelReading &reading) const
{
    return reading.isValid() && qIsFinite(reading.value) && reading.value > m_threshold;
}

bool DaqAlarmMonitor::evaluate(const Sample &sample, AlarmEvent *event)
{
    if (!m_enabled) {
        m_latched = false;
        return false;
    }

    double maxVal = 0.0;
    int maxCh = -1;
    if (!maxValid(sample, &maxVal, &maxCh))
        return false; // no valid finite channel: preserve latch state

    if (maxVal <= m_threshold) {
        m_latched = false;
        return false;
    }
    if (m_latched)
        return false;

    m_latched = true;
    if (event) {
        const ChannelReading &bestReading = sample.channels[static_cast<size_t>(maxCh)];
        event->timestampMs = sample.timestampMs;
        event->utcOffsetSec = sample.utcOffsetSec;
        event->threshold = m_threshold;
        event->maxValue = maxVal;
        event->maxChannel = maxCh;
        event->maxChannelName = bestReading.name;
        event->maxUnit = bestReading.unit;
        event->exceededChannels.clear();
        for (int i = 0; i < kChannelCount; ++i) {
            if (isAbove(sample.channels[static_cast<size_t>(i)]))
                event->exceededChannels.append(i);
        }
    }
    return true;
}

bool DaqOverLimitInterlock::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!m_enabled) {
        m_latchedChannels.fill(false);
        m_hasLastValid.fill(false);
        m_lastValidTimestampMs.fill(0);
        m_lastValidUtcOffsetSec.fill(0);
        return false;
    }
    return isActive();
}

bool DaqOverLimitInterlock::setThreshold(double threshold)
{
    if (qIsFinite(threshold))
        m_threshold = threshold;
    if (!m_enabled)
        return false;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        if (m_hasLastValid[idx])
            m_latchedChannels[idx] = (m_lastValidValue[idx] > m_threshold);
    }
    return isActive();
}

bool DaqOverLimitInterlock::setChannelEnabled(int channel, bool enabled)
{
    if (channel < 0 || channel >= kChannelCount)
        return isActive();
    if (!enabled) {
        const size_t idx = static_cast<size_t>(channel);
        m_latchedChannels[idx] = false;
        m_hasLastValid[idx] = false;
        m_lastValidTimestampMs[idx] = 0;
        m_lastValidUtcOffsetSec[idx] = 0;
    }
    return isActive();
}

bool DaqOverLimitInterlock::evaluateSample(const Sample &sample)
{
    if (!m_enabled)
        return false;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        const ChannelReading &reading = sample.channels[idx];
        if (reading.status == ChannelStatus::Disabled) {
            m_latchedChannels[idx] = false;
            m_hasLastValid[idx] = false;
            m_lastValidTimestampMs[idx] = 0;
            m_lastValidUtcOffsetSec[idx] = 0;
            continue;
        }
        if (!reading.isValid() || !qIsFinite(reading.value))
            continue; // keep existing latch for transient faults / unknown range
        m_hasLastValid[idx] = true;
        m_lastValidValue[idx] = reading.value;
        m_lastValidTimestampMs[idx] = sample.timestampMs;
        m_lastValidUtcOffsetSec[idx] = sample.utcOffsetSec;
        m_lastValidName[idx] = reading.name;
        m_lastValidUnit[idx] = reading.unit;
        m_latchedChannels[idx] = (reading.value > m_threshold);
    }
    return isActive();
}

bool DaqOverLimitInterlock::isActive() const
{
    if (!m_enabled)
        return false;
    for (bool latched : m_latchedChannels) {
        if (latched)
            return true;
    }
    return false;
}

QVector<int> DaqOverLimitInterlock::latchedChannels() const
{
    QVector<int> result;
    if (!m_enabled)
        return result;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        if (m_latchedChannels[static_cast<size_t>(ch)])
            result.append(ch);
    }
    return result;
}

bool DaqOverLimitInterlock::maxLatchedInfo(double *value, int *channel, QString *name, QString *unit) const
{
    if (!m_enabled)
        return false;
    bool found = false;
    double best = 0.0;
    int bestCh = -1;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        if (!m_latchedChannels[idx] || !m_hasLastValid[idx])
            continue;
        if (!found || m_lastValidValue[idx] > best) {
            best = m_lastValidValue[idx];
            bestCh = ch;
            found = true;
        }
    }
    if (found) {
        const size_t idx = static_cast<size_t>(bestCh);
        if (value)
            *value = best;
        if (channel)
            *channel = bestCh;
        if (name)
            *name = m_lastValidName[idx];
        if (unit)
            *unit = m_lastValidUnit[idx];
    }
    return found;
}

bool DaqOverLimitInterlock::buildAlarmEvent(AlarmEvent *event, Sample *snapshotSample,
                                            bool triggeredByThresholdChange) const
{
    if (!m_enabled || !isActive())
        return false;

    bool found = false;
    double best = 0.0;
    int bestCh = -1;
    QVector<int> exceeded;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        if (!m_latchedChannels[idx] || !m_hasLastValid[idx])
            continue;
        exceeded.append(ch);
        if (!found || m_lastValidValue[idx] > best) {
            best = m_lastValidValue[idx];
            bestCh = ch;
            found = true;
        }
    }
    if (!found || bestCh < 0)
        return false;

    const size_t bestIdx = static_cast<size_t>(bestCh);
    if (event) {
        event->timestampMs = m_lastValidTimestampMs[bestIdx];
        event->utcOffsetSec = m_lastValidUtcOffsetSec[bestIdx];
        event->threshold = m_threshold;
        event->maxValue = best;
        event->maxChannel = bestCh;
        event->maxChannelName = m_lastValidName[bestIdx];
        event->maxUnit = m_lastValidUnit[bestIdx];
        event->exceededChannels = exceeded;
        event->triggeredByThresholdChange = triggeredByThresholdChange;
    }
    if (snapshotSample) {
        snapshotSample->timestampMs = m_lastValidTimestampMs[bestIdx];
        snapshotSample->utcOffsetSec = m_lastValidUtcOffsetSec[bestIdx];
        for (int ch = 0; ch < kChannelCount; ++ch) {
            const size_t idx = static_cast<size_t>(ch);
            ChannelReading &r = snapshotSample->channels[idx];
            r = ChannelReading();
            r.channel = ch;
            if (m_hasLastValid[idx]) {
                r.status = ChannelStatus::Valid;
                r.value = m_lastValidValue[idx];
                r.name = m_lastValidName[idx];
                r.unit = m_lastValidUnit[idx];
            } else {
                r.status = ChannelStatus::Disabled;
            }
        }
    }
    return true;
}

} // namespace daq
} // namespace ntc
