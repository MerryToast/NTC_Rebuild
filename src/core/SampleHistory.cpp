#include "SampleHistory.h"

namespace ntc {

constexpr int SampleHistory::kDefaultMaxSamples;

void SampleHistory::setMaxSamples(int maxSamples)
{
    m_maxSamples = qMax(1, maxSamples);
    if (m_samples.size() > m_maxSamples) {
        const int excess = m_samples.size() - m_maxSamples;
        m_samples.remove(0, excess);
        m_droppedSamples += static_cast<quint64>(excess);
    }
}

void SampleHistory::append(const Sample &sample)
{
    if (m_maxSamples > 0 && m_samples.size() >= m_maxSamples) {
        const int dropCount = qBound(1, m_maxSamples / 16, m_samples.size());
        m_samples.remove(0, dropCount);
        m_droppedSamples += static_cast<quint64>(dropCount);
    }
    m_samples.append(sample);
    ++m_totalAppended;
}

void SampleHistory::clear()
{
    m_samples.clear();
    m_samples.squeeze();
    ++m_sessionId;
    m_totalAppended = 0;
    m_droppedSamples = 0;
}

} // namespace ntc
