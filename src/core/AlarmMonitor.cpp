#include "AlarmMonitor.h"

namespace ntc {

constexpr int AlarmMonitor::kDefaultThresholdTenths;

void AlarmMonitor::setThresholdTenths(int tenths)
{
    if (tenths != m_thresholdTenths) {
        m_thresholdTenths = tenths;
        m_latched = false;
    }
}

void AlarmMonitor::setEnabled(bool enabled)
{
    if (enabled != m_enabled) {
        m_enabled = enabled;
        m_latched = false;
    }
}

void AlarmMonitor::latch()
{
    if (m_enabled)
        m_latched = true;
}

bool AlarmMonitor::maxValid(const Sample &sample, int *maxTenths, int *maxChannel)
{
    bool found = false;
    int best = 0;
    int bestChannel = -1;
    for (int i = 0; i < kChannelCount; ++i) {
        const ChannelReading &reading = sample.channels[static_cast<size_t>(i)];
        if (!reading.isValid())
            continue;
        if (!found || reading.tenths() > best) {
            best = reading.tenths();
            bestChannel = i;
            found = true;
        }
    }
    if (found) {
        if (maxTenths)
            *maxTenths = best;
        if (maxChannel)
            *maxChannel = bestChannel;
    }
    return found;
}

bool AlarmMonitor::isAbove(const ChannelReading &reading) const
{
    return reading.isValid() && reading.tenths() > m_thresholdTenths;
}

bool AlarmMonitor::evaluate(const Sample &sample, AlarmEvent *event)
{
    if (!m_enabled) {
        m_latched = false;
        return false;
    }

    int maxTenths = 0;
    int maxChannel = -1;
    if (!maxValid(sample, &maxTenths, &maxChannel))
        return false; // no valid channel: no evidence of recovery or excursion

    if (maxTenths <= m_thresholdTenths) {
        m_latched = false;
        return false;
    }
    if (m_latched)
        return false;

    m_latched = true;
    if (event) {
        event->timestampMs = sample.timestampMs;
        event->utcOffsetSec = sample.utcOffsetSec;
        event->thresholdTenths = m_thresholdTenths;
        event->maxTenths = maxTenths;
        event->maxChannel = maxChannel;
        event->exceededChannels.clear();
        for (int i = 0; i < kChannelCount; ++i) {
            if (isAbove(sample.channels[static_cast<size_t>(i)]))
                event->exceededChannels.append(i);
        }
    }
    return true;
}

bool OverTempInterlock::setThresholdTenths(int tenths)
{
    m_thresholdTenths = tenths;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        if (m_hasLastValid[idx])
            m_latchedChannels[idx] = (m_lastValidTenths[idx] > m_thresholdTenths);
    }
    return isActive();
}

bool OverTempInterlock::evaluateSample(const Sample &sample)
{
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        const ChannelReading &reading = sample.channels[idx];
        if (!reading.isValid())
            continue; // keep existing latch for faulted channels; never latch unused fault channels
        m_hasLastValid[idx] = true;
        m_lastValidTenths[idx] = reading.tenths();
        m_lastValidTimestampMs[idx] = sample.timestampMs;
        m_lastValidUtcOffsetSec[idx] = sample.utcOffsetSec;
        m_latchedChannels[idx] = (reading.tenths() > m_thresholdTenths);
    }
    return isActive();
}

bool OverTempInterlock::isActive() const
{
    for (bool latched : m_latchedChannels) {
        if (latched)
            return true;
    }
    return false;
}

QVector<int> OverTempInterlock::latchedChannels() const
{
    QVector<int> result;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        if (m_latchedChannels[static_cast<size_t>(ch)])
            result.append(ch);
    }
    return result;
}

bool OverTempInterlock::maxLatchedInfo(int *tenths, int *channel) const
{
    bool found = false;
    int best = 0;
    int bestCh = -1;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        if (!m_latchedChannels[idx] || !m_hasLastValid[idx])
            continue;
        if (!found || m_lastValidTenths[idx] > best) {
            best = m_lastValidTenths[idx];
            bestCh = ch;
            found = true;
        }
    }
    if (found) {
        if (tenths)
            *tenths = best;
        if (channel)
            *channel = bestCh;
    }
    return found;
}

bool OverTempInterlock::buildAlarmEvent(AlarmEvent *event, Sample *snapshotSample,
                                        bool triggeredByThresholdChange) const
{
    if (!isActive())
        return false;

    bool found = false;
    int best = 0;
    int bestCh = -1;
    QVector<int> exceeded;
    for (int ch = 0; ch < kChannelCount; ++ch) {
        if (!m_latchedChannels[ch] || !m_hasLastValid[ch])
            continue;
        exceeded.append(ch);
        if (!found || m_lastValidTenths[ch] > best) {
            best = m_lastValidTenths[ch];
            bestCh = ch;
            found = true;
        }
    }
    if (!found || bestCh < 0)
        return false;

    if (event) {
        event->timestampMs = m_lastValidTimestampMs[bestCh];
        event->utcOffsetSec = m_lastValidUtcOffsetSec[bestCh];
        event->thresholdTenths = m_thresholdTenths;
        event->maxTenths = best;
        event->maxChannel = bestCh;
        event->exceededChannels = exceeded;
        event->triggeredByThresholdChange = triggeredByThresholdChange;
    }
    if (snapshotSample) {
        snapshotSample->timestampMs = m_lastValidTimestampMs[bestCh];
        snapshotSample->utcOffsetSec = m_lastValidUtcOffsetSec[bestCh];
        for (int ch = 0; ch < kChannelCount; ++ch) {
            ChannelReading &r = snapshotSample->channels[static_cast<size_t>(ch)];
            if (m_hasLastValid[ch]) {
                r.status = ChannelReading::Status::Valid;
                r.raw = static_cast<quint16>(static_cast<qint16>(m_lastValidTenths[ch]));
            } else {
                r.status = ChannelReading::Status::SensorFault;
                r.raw = 0;
            }
        }
    }
    return true;
}

} // namespace ntc
