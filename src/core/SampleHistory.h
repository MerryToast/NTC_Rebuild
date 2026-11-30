#ifndef SAMPLE_HISTORY_H
#define SAMPLE_HISTORY_H

#include "NtcTypes.h"

#include <QVector>

namespace ntc {

// Full acquisition history of the current experiment. Independent of the
// (bounded) plot buffers. snapshot() is O(1) thanks to implicit sharing.
class SampleHistory
{
public:
    static constexpr int kDefaultMaxSamples = 5000000;

    void setMaxSamples(int maxSamples);
    int maxSamples() const { return m_maxSamples; }

    void append(const Sample &sample);
    void clear();

    int size() const { return m_samples.size(); }
    bool isEmpty() const { return m_samples.isEmpty(); }
    const Sample &at(int index) const { return m_samples.at(index); }
    const Sample &last() const { return m_samples.last(); }

    QVector<Sample> snapshot() const { return m_samples; }

    // Incremented on clear(); lets callers detect exports of an older session.
    quint64 sessionId() const { return m_sessionId; }
    quint64 totalAppended() const { return m_totalAppended; }
    quint64 droppedSamples() const { return m_droppedSamples; }

private:
    QVector<Sample> m_samples;
    int m_maxSamples = kDefaultMaxSamples;
    quint64 m_sessionId = 1;
    quint64 m_totalAppended = 0;
    quint64 m_droppedSamples = 0;
};

} // namespace ntc

#endif // SAMPLE_HISTORY_H
