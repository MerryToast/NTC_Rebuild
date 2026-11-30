#ifndef NTC_TYPES_H
#define NTC_TYPES_H

#include <QMetaType>
#include <QtGlobal>

#include <array>

namespace ntc {

constexpr int kChannelCount = 4;

// One temperature channel as reported by the module.
// Temperatures are kept as the raw register (signed 0.1 degC units) so that
// threshold comparisons are exact integer comparisons.
struct ChannelReading
{
    enum class Status : quint8 {
        Valid,
        SensorFault
    };

    Status status = Status::SensorFault;
    quint16 raw = 0;

    bool isValid() const { return status == Status::Valid; }
    qint16 tenths() const { return static_cast<qint16>(raw); }
    double celsius() const { return tenths() / 10.0; }
};

using ChannelArray = std::array<ChannelReading, kChannelCount>;

// One complete, CRC-checked response. All four channels share the host-side
// receive timestamp of that response.
struct Sample
{
    qint64 timestampMs = 0; // milliseconds since Unix epoch (UTC)
    int utcOffsetSec = 0;   // local UTC offset at acquisition time
    ChannelArray channels;
};

} // namespace ntc

Q_DECLARE_METATYPE(ntc::Sample)

#endif // NTC_TYPES_H
