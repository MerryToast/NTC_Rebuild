#ifndef DAQ_PROTOCOL_H
#define DAQ_PROTOCOL_H

#include "DaqTypes.h"
#include "TemperatureProtocol.h"

#include <QByteArray>
#include <QString>
#include <QVector>

namespace ntc {
namespace daq {
namespace protocol {

constexpr quint8 kFunctionReadHolding = 0x03;
constexpr quint8 kFunctionReadInput = 0x04;
constexpr quint8 kExceptionFlag = 0x80;

constexpr quint16 kInputStartRegister = 0x0000;
constexpr quint16 kInputRegisterCount = static_cast<quint16>(kChannelCount);
constexpr quint16 kModuleInfoStartRegister = 0x0000;
constexpr quint16 kModuleInfoRegisterCount = 7;
constexpr quint16 kRangeStartRegister = 0x0040;
constexpr quint16 kRangeRegisterCount = static_cast<quint16>(kChannelCount);

QByteArray buildReadRequest(quint8 station,
                            quint8 functionCode,
                            quint16 startRegister,
                            quint16 registerCount);

inline QByteArray buildReadInputsRequest(quint8 station)
{
    return buildReadRequest(station, kFunctionReadInput, kInputStartRegister, kInputRegisterCount);
}

inline QByteArray buildReadModuleInfoRequest(quint8 station)
{
    return buildReadRequest(station, kFunctionReadHolding, kModuleInfoStartRegister,
                            kModuleInfoRegisterCount);
}

inline QByteArray buildReadRangesRequest(quint8 station)
{
    return buildReadRequest(station, kFunctionReadHolding, kRangeStartRegister, kRangeRegisterCount);
}

ModuleInfo decodeModuleInfo(const QVector<quint16> &registers);
std::array<quint16, kChannelCount> decodeRangeCodes(const QVector<quint16> &registers);
ChannelReading decodeChannel(int channel,
                             quint16 raw,
                             quint16 rangeCode,
                             const ChannelConfig &config);

struct ParsedFrame
{
    enum class Kind {
        Registers,
        Exception
    };

    Kind kind = Kind::Registers;
    quint8 address = 0;
    quint8 function = 0;
    QVector<quint16> registers;
    quint8 exceptionCode = 0;
    QByteArray raw;
};

// Buffered Modbus RTU response parser for DAQ-41C02.
// Strictly matches the configured station (does NOT accept 0xFE wildcard) and function code.
class ResponseParser
{
public:
    void configure(quint8 station, quint8 functionCode, quint16 registerCount);
    void reset();
    QVector<ParsedFrame> feed(const QByteArray &bytes);

    int bufferedBytes() const { return m_buffer.size(); }
    quint64 crcErrors() const { return m_crcErrors; }
    quint64 discardedBytes() const { return m_discardedBytes; }
    void resetCounters();

private:
    QByteArray m_buffer;
    quint8 m_station = 1;
    quint8 m_functionCode = kFunctionReadInput;
    quint16 m_registerCount = kInputRegisterCount;
    quint64 m_crcErrors = 0;
    quint64 m_discardedBytes = 0;
};

} // namespace protocol
} // namespace daq
} // namespace ntc

#endif // DAQ_PROTOCOL_H
