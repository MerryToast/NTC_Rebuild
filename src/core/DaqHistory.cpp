#include "DaqHistory.h"

namespace ntc {
namespace daq {

constexpr int DaqHistory::kChunkSize;
constexpr int DaqHistory::kDefaultMaxSamples;

const Sample &DaqHistory::Snapshot::at(int index) const
{
    Q_ASSERT(index >= 0 && index < totalSize);
    const int firstSize = chunks.first().size();
    if (index < firstSize)
        return chunks.first().at(index);
    const int adjusted = index - firstSize;
    return chunks.at(1 + adjusted / kChunkSize).at(adjusted % kChunkSize);
}

DaqHistory::Snapshot DaqHistory::Snapshot::sliceFrom(int startIndex) const
{
    if (startIndex <= 0)
        return *this;
    if (startIndex >= totalSize)
        return Snapshot();

    Snapshot out;
    out.totalSize = totalSize - startIndex;
    int skip = startIndex;
    for (const QVector<Sample> &chunk : chunks) {
        if (skip >= chunk.size()) {
            skip -= chunk.size();
            continue;
        }
        if (skip > 0) {
            out.chunks.append(chunk.mid(skip));
            skip = 0;
        } else {
            out.chunks.append(chunk);
        }
    }
    return out;
}

QVector<Sample> DaqHistory::Snapshot::toVector() const
{
    QVector<Sample> out;
    out.reserve(totalSize);
    for (const QVector<Sample> &chunk : chunks)
        out += chunk;
    return out;
}

void DaqHistory::setMaxSamples(int maxSamples)
{
    m_maxSamples = qMax(1, maxSamples);
    if (m_size > m_maxSamples)
        dropFrontSamples(m_size - m_maxSamples);
}

void DaqHistory::append(const Sample &sample)
{
    if (m_maxSamples > 0 && m_size >= m_maxSamples) {
        if (m_chunks.size() > 1 && m_chunks.first().size() <= qMax(kChunkSize, m_maxSamples / 16)) {
            const int dropped = m_chunks.first().size();
            m_chunks.removeFirst();
            m_size -= dropped;
            m_droppedSamples += static_cast<quint64>(dropped);
        } else {
            dropFrontSamples(qBound(1, m_maxSamples / 16, m_size));
        }
    }

    if (m_chunks.isEmpty() || m_chunks.last().size() >= kChunkSize) {
        m_chunks.append(QVector<Sample>());
        m_chunks.last().reserve(qMin(kChunkSize, m_maxSamples));
    }
    m_chunks.last().append(sample);
    ++m_size;
    ++m_totalAppended;
}

void DaqHistory::clear()
{
    m_chunks.clear();
    m_chunks.squeeze();
    m_size = 0;
    ++m_sessionId;
    m_totalAppended = 0;
    m_droppedSamples = 0;
}

const Sample &DaqHistory::at(int index) const
{
    Q_ASSERT(index >= 0 && index < m_size);
    const int firstSize = m_chunks.first().size();
    if (index < firstSize)
        return m_chunks.first().at(index);
    const int adjusted = index - firstSize;
    return m_chunks.at(1 + adjusted / kChunkSize).at(adjusted % kChunkSize);
}

const Sample &DaqHistory::last() const
{
    Q_ASSERT(!m_chunks.isEmpty() && !m_chunks.last().isEmpty());
    return m_chunks.last().last();
}

DaqHistory::Snapshot DaqHistory::snapshot() const
{
    Snapshot snap;
    snap.chunks = m_chunks;
    snap.totalSize = m_size;
    return snap;
}

void DaqHistory::dropFrontSamples(int count)
{
    while (count > 0 && !m_chunks.isEmpty()) {
        QVector<Sample> &front = m_chunks.first();
        if (count >= front.size()) {
            const int removed = front.size();
            m_chunks.removeFirst();
            m_size -= removed;
            m_droppedSamples += static_cast<quint64>(removed);
            count -= removed;
        } else {
            front.remove(0, count);
            m_size -= count;
            m_droppedSamples += static_cast<quint64>(count);
            count = 0;
        }
    }
}

} // namespace daq
} // namespace ntc
