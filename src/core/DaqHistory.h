#ifndef DAQ_HISTORY_H
#define DAQ_HISTORY_H

#include "DaqTypes.h"

#include <QVector>

namespace ntc {
namespace daq {

// Chunked acquisition history for DAQ-41C02.
// Avoids a single multi-GB contiguous QVector allocation in 32-bit-indexed Qt 5 containers.
class DaqHistory
{
public:
    static constexpr int kChunkSize = 4096;
    static constexpr int kDefaultMaxSamples = 500000;

    struct Snapshot
    {
        QVector<QVector<Sample>> chunks;
        int totalSize = 0;

        int size() const { return totalSize; }
        bool isEmpty() const { return totalSize == 0; }
        const Sample &at(int index) const;
        Snapshot sliceFrom(int startIndex) const;
        QVector<Sample> toVector() const;
    };

    void setMaxSamples(int maxSamples);
    int maxSamples() const { return m_maxSamples; }

    void append(const Sample &sample);
    void clear();

    int size() const { return m_size; }
    bool isEmpty() const { return m_size == 0; }
    const Sample &at(int index) const;
    const Sample &last() const;

    Snapshot snapshot() const;

    quint64 sessionId() const { return m_sessionId; }
    quint64 totalAppended() const { return m_totalAppended; }
    quint64 droppedSamples() const { return m_droppedSamples; }

private:
    void dropFrontSamples(int count);

    QVector<QVector<Sample>> m_chunks;
    int m_size = 0;
    int m_maxSamples = kDefaultMaxSamples;
    quint64 m_sessionId = 1;
    quint64 m_totalAppended = 0;
    quint64 m_droppedSamples = 0;
};

} // namespace daq
} // namespace ntc

#endif // DAQ_HISTORY_H
