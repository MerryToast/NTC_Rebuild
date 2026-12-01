#ifndef TEMPERATURE_PROTOCOL_H
#define TEMPERATURE_PROTOCOL_H

#include "NtcTypes.h"

#include <QByteArray>
#include <QString>
#include <QVector>

namespace ntc {
namespace protocol {

// Baseline recovered from the legacy V1.7 program (Form1.cs). Must be
// confirmed against the real four-channel module.
constexpr quint8 kFunctionReadHolding = 0x03;
constexpr quint8 kExceptionFlag = 0x80;
constexpr quint16 kDefaultStartRegister = 0x0000;
constexpr quint16 kSensorFaultRaw = 0xEC78; // 60536, reported by legacy UI as "故障"
// The legacy program also accepted replies whose address byte was 0xFE.
constexpr quint8 kLegacyBroadcastReplyAddress = 0xFE;

// Modbus RTU CRC16: init 0xFFFF, reflected polynomial 0xA001.
quint16 crc16(const char *data, int length);
quint16 crc16(const QByteArray &data);

// Appends CRC low byte then high byte.
void appendCrc(QByteArray &frame);

// Checks the trailing two CRC bytes of a complete frame.
bool hasValidCrc(const QByteArray &frame);

QByteArray buildReadRequest(quint8 station,
                            quint16 startRegister = kDefaultStartRegister,
                            quint16 registerCount = static_cast<quint16>(kChannelCount));

// Fault code is checked before the signed conversion.
ChannelReading decodeRegister(quint16 raw);

QString toHex(const QByteArray &bytes);

struct ParsedFrame
{
    enum class Kind {
        Registers,
        Exception
    };

    Kind kind = Kind::Registers;
    quint8 address = 0;
    QVector<quint16> registers;
    quint8 exceptionCode = 0;
    QByteArray raw;
};

// Buffered Modbus RTU response parser. Handles fragmented delivery,
// back-to-back frames, leading garbage and CRC failures (resync by one byte).
class ResponseParser
{
public:
    void configure(quint8 station, quint16 registerCount, bool acceptLegacyBroadcastReply = true);

    // Drops buffered bytes; counters are kept.
    void reset();

    QVector<ParsedFrame> feed(const QByteArray &bytes);

    int bufferedBytes() const { return m_buffer.size(); }
    quint64 crcErrors() const { return m_crcErrors; }
    quint64 discardedBytes() const { return m_discardedBytes; }
    void resetCounters();

private:
    bool isAcceptedAddress(quint8 address) const;

    QByteArray m_buffer;
    quint8 m_station = 1;
    quint16 m_registerCount = static_cast<quint16>(kChannelCount);
    bool m_acceptLegacyBroadcast = true;
    quint64 m_crcErrors = 0;
    quint64 m_discardedBytes = 0;
};

} // namespace protocol
} // namespace ntc

#endif // TEMPERATURE_PROTOCOL_H
