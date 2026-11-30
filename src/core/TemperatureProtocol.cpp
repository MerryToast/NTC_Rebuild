#include "TemperatureProtocol.h"

namespace ntc {
namespace protocol {

quint16 crc16(const char *data, int length)
{
    quint16 crc = 0xFFFF;
    for (int i = 0; i < length; ++i) {
        crc ^= static_cast<quint8>(data[i]);
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 0x0001)
                crc = static_cast<quint16>((crc >> 1) ^ 0xA001);
            else
                crc = static_cast<quint16>(crc >> 1);
        }
    }
    return crc;
}

quint16 crc16(const QByteArray &data)
{
    return crc16(data.constData(), data.size());
}

void appendCrc(QByteArray &frame)
{
    const quint16 crc = crc16(frame);
    frame.append(static_cast<char>(crc & 0xFF));
    frame.append(static_cast<char>((crc >> 8) & 0xFF));
}

namespace {

bool hasValidCrcPtr(const char *data, int length)
{
    if (length < 3)
        return false;
    const int payload = length - 2;
    const quint16 crc = crc16(data, payload);
    return static_cast<quint8>(data[payload]) == (crc & 0xFF)
        && static_cast<quint8>(data[payload + 1]) == ((crc >> 8) & 0xFF);
}

} // namespace

bool hasValidCrc(const QByteArray &frame)
{
    return hasValidCrcPtr(frame.constData(), frame.size());
}

QByteArray buildReadRequest(quint8 station, quint16 startRegister, quint16 registerCount)
{
    QByteArray frame;
    frame.reserve(8);
    frame.append(static_cast<char>(station));
    frame.append(static_cast<char>(kFunctionReadHolding));
    frame.append(static_cast<char>((startRegister >> 8) & 0xFF));
    frame.append(static_cast<char>(startRegister & 0xFF));
    frame.append(static_cast<char>((registerCount >> 8) & 0xFF));
    frame.append(static_cast<char>(registerCount & 0xFF));
    appendCrc(frame);
    return frame;
}

ChannelReading decodeRegister(quint16 raw)
{
    ChannelReading reading;
    reading.raw = raw;
    reading.status = (raw == kSensorFaultRaw) ? ChannelReading::Status::SensorFault
                                              : ChannelReading::Status::Valid;
    return reading;
}

QString toHex(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}

void ResponseParser::configure(quint8 station, quint16 registerCount, bool acceptLegacyBroadcastReply)
{
    m_station = station;
    m_registerCount = qBound<quint16>(1, registerCount, 125);
    m_acceptLegacyBroadcast = acceptLegacyBroadcastReply;
    m_buffer.clear();
}

void ResponseParser::reset()
{
    m_buffer.clear();
}

void ResponseParser::resetCounters()
{
    m_crcErrors = 0;
    m_discardedBytes = 0;
}

bool ResponseParser::isAcceptedAddress(quint8 address) const
{
    return address == m_station
        || (m_acceptLegacyBroadcast && address == kLegacyBroadcastReplyAddress);
}

QVector<ParsedFrame> ResponseParser::feed(const QByteArray &bytes)
{
    QVector<ParsedFrame> frames;
    m_buffer.append(bytes);

    const int dataBytes = 2 * m_registerCount;
    const int registerFrameLength = 3 + dataBytes + 2;
    const int exceptionFrameLength = 5;
    const int total = m_buffer.size();
    const char *rawBuf = m_buffer.constData();
    int offset = 0;

    while (offset < total) {
        const quint8 address = static_cast<quint8>(rawBuf[offset]);
        if (!isAcceptedAddress(address)) {
            ++offset;
            ++m_discardedBytes;
            continue;
        }
        const int remaining = total - offset;
        if (remaining < 2)
            break;

        const quint8 function = static_cast<quint8>(rawBuf[offset + 1]);
        if (function == kFunctionReadHolding) {
            if (remaining < 3)
                break;
            if (static_cast<quint8>(rawBuf[offset + 2]) != dataBytes) {
                ++offset;
                ++m_discardedBytes;
                continue;
            }
            if (remaining < registerFrameLength)
                break;

            if (!hasValidCrcPtr(rawBuf + offset, registerFrameLength)) {
                ++m_crcErrors;
                ++offset;
                ++m_discardedBytes;
                continue;
            }

            ParsedFrame frame;
            frame.kind = ParsedFrame::Kind::Registers;
            frame.address = address;
            frame.raw = m_buffer.mid(offset, registerFrameLength);
            frame.registers.reserve(m_registerCount);
            for (int i = 0; i < m_registerCount; ++i) {
                const quint8 hi = static_cast<quint8>(rawBuf[offset + 3 + 2 * i]);
                const quint8 lo = static_cast<quint8>(rawBuf[offset + 4 + 2 * i]);
                frame.registers.append(static_cast<quint16>((hi << 8) | lo));
            }
            frames.append(frame);
            offset += registerFrameLength;
        } else if (function == (kFunctionReadHolding | kExceptionFlag)) {
            if (remaining < exceptionFrameLength)
                break;
            if (!hasValidCrcPtr(rawBuf + offset, exceptionFrameLength)) {
                ++m_crcErrors;
                ++offset;
                ++m_discardedBytes;
                continue;
            }
            ParsedFrame frame;
            frame.kind = ParsedFrame::Kind::Exception;
            frame.address = address;
            frame.exceptionCode = static_cast<quint8>(rawBuf[offset + 2]);
            frame.raw = m_buffer.mid(offset, exceptionFrameLength);
            frames.append(frame);
            offset += exceptionFrameLength;
        } else {
            ++offset;
            ++m_discardedBytes;
        }
    }

    if (offset > 0)
        m_buffer.remove(0, offset);
    return frames;
}

} // namespace protocol
} // namespace ntc
