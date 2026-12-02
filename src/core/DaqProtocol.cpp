#include "DaqProtocol.h"

namespace ntc {
namespace daq {

namespace {

RangeSpec makeSpec(RangeCode code, const char *label, const char *unit, double minVal, double maxVal)
{
    RangeSpec spec;
    spec.code = code;
    spec.rawCode = static_cast<quint16>(code);
    spec.label = QString::fromUtf8(label);
    spec.unit = QString::fromUtf8(unit);
    spec.minValue = minVal;
    spec.maxValue = maxVal;
    spec.known = true;
    return spec;
}

} // namespace

QVector<RangeSpec> allKnownRanges()
{
    static const QVector<RangeSpec> ranges = {
        makeSpec(RangeCode::Volt_PM150mV, "±150 mV", "mV", -150.0, 150.0),
        makeSpec(RangeCode::Volt_PM500mV, "±500 mV", "mV", -500.0, 500.0),
        makeSpec(RangeCode::Volt_PM1V, "±1 V", "V", -1.0, 1.0),
        makeSpec(RangeCode::Volt_PM5V, "±5 V", "V", -5.0, 5.0),
        makeSpec(RangeCode::Volt_PM10V, "±10 V", "V", -10.0, 10.0),
        makeSpec(RangeCode::Volt_0_5V, "0–5 V", "V", 0.0, 5.0),
        makeSpec(RangeCode::Volt_1_5V, "1–5 V", "V", 1.0, 5.0),
        makeSpec(RangeCode::Volt_0_10V, "0–10 V", "V", 0.0, 10.0),
        makeSpec(RangeCode::Curr_PM20mA, "±20 mA", "mA", -20.0, 20.0),
        makeSpec(RangeCode::Curr_0_20mA, "0–20 mA", "mA", 0.0, 20.0),
        makeSpec(RangeCode::Curr_4_20mA, "4–20 mA", "mA", 4.0, 20.0),
        makeSpec(RangeCode::Curr_0_22mA, "0–22 mA", "mA", 0.0, 22.0),
    };
    return ranges;
}

RangeSpec rangeSpecFromCode(quint16 code)
{
    const quint16 lowByte = code & 0x00FF;
    for (const RangeSpec &spec : allKnownRanges()) {
        if (spec.rawCode == code || spec.rawCode == lowByte)
            return spec;
    }
    RangeSpec unknown;
    unknown.code = RangeCode::Unknown;
    unknown.rawCode = code;
    unknown.label = QStringLiteral("0x") + QStringLiteral("%1").arg(code, 4, 16, QLatin1Char('0')).toUpper();
    unknown.known = false;
    return unknown;
}

namespace protocol {

QByteArray buildReadRequest(quint8 station,
                            quint8 functionCode,
                            quint16 startRegister,
                            quint16 registerCount)
{
    QByteArray frame;
    frame.reserve(8);
    frame.append(static_cast<char>(station));
    frame.append(static_cast<char>(functionCode));
    frame.append(static_cast<char>((startRegister >> 8) & 0xFF));
    frame.append(static_cast<char>(startRegister & 0xFF));
    frame.append(static_cast<char>((registerCount >> 8) & 0xFF));
    frame.append(static_cast<char>(registerCount & 0xFF));
    ntc::protocol::appendCrc(frame);
    return frame;
}

ModuleInfo decodeModuleInfo(const QVector<quint16> &registers)
{
    ModuleInfo info;
    if (registers.size() < kModuleInfoRegisterCount)
        return info;
    info.valid = true;
    info.moduleType = registers.at(0);
    info.typeSuffix = registers.at(1);
    info.protocolId = registers.at(2);
    info.versionRaw = registers.at(3);
    info.address = registers.at(4);
    info.baudCode = registers.at(5);
    info.parityCode = registers.at(6);
    return info;
}

std::array<quint16, kChannelCount> decodeRangeCodes(const QVector<quint16> &registers)
{
    std::array<quint16, kChannelCount> codes{};
    codes.fill(static_cast<quint16>(RangeCode::Unknown));
    const int n = qMin(registers.size(), kChannelCount);
    for (int i = 0; i < n; ++i)
        codes[static_cast<size_t>(i)] = registers.at(i) & 0x00FF;
    return codes;
}

ChannelReading decodeChannel(int channel,
                             quint16 raw,
                             quint16 rangeCode,
                             const ChannelConfig &config)
{
    ChannelReading reading;
    reading.channel = channel;
    reading.name = config.name.trimmed().isEmpty() ? QStringLiteral("IN%1").arg(channel) : config.name.trimmed();
    reading.raw = raw;
    reading.hasRaw = true;

    const RangeSpec spec = rangeSpecFromCode(rangeCode);
    reading.rangeCode = spec.rawCode;
    reading.rangeLabel = spec.label;

    if (!config.enabled) {
        reading.status = ChannelStatus::Disabled;
        return reading;
    }

    if (!spec.known) {
        reading.status = ChannelStatus::UnknownRange;
        return reading;
    }

    reading.elecValue = spec.minValue + (static_cast<double>(raw) / 65535.0) * (spec.maxValue - spec.minValue);
    reading.elecUnit = spec.unit;
    reading.value = config.scaleK * reading.elecValue + config.offsetB;
    reading.unit = config.customUnit.trimmed().isEmpty() ? spec.unit : config.customUnit.trimmed();
    reading.status = ChannelStatus::Valid;
    return reading;
}

void ResponseParser::configure(quint8 station, quint8 functionCode, quint16 registerCount)
{
    m_station = station;
    m_functionCode = functionCode;
    m_registerCount = qBound<quint16>(1, registerCount, 125);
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
        if (address != m_station) {
            ++offset;
            ++m_discardedBytes;
            continue;
        }
        const int remaining = total - offset;
        if (remaining < 2)
            break;

        const quint8 function = static_cast<quint8>(rawBuf[offset + 1]);
        if (function == m_functionCode) {
            if (remaining < 3)
                break;
            if (static_cast<quint8>(rawBuf[offset + 2]) != dataBytes) {
                ++offset;
                ++m_discardedBytes;
                continue;
            }
            if (remaining < registerFrameLength)
                break;

            if (!ntc::protocol::hasValidCrc(QByteArray::fromRawData(rawBuf + offset, registerFrameLength))) {
                ++m_crcErrors;
                ++offset;
                ++m_discardedBytes;
                continue;
            }

            ParsedFrame frame;
            frame.kind = ParsedFrame::Kind::Registers;
            frame.address = address;
            frame.function = function;
            frame.raw = m_buffer.mid(offset, registerFrameLength);
            frame.registers.reserve(m_registerCount);
            for (int i = 0; i < m_registerCount; ++i) {
                const quint8 hi = static_cast<quint8>(rawBuf[offset + 3 + 2 * i]);
                const quint8 lo = static_cast<quint8>(rawBuf[offset + 4 + 2 * i]);
                frame.registers.append(static_cast<quint16>((hi << 8) | lo));
            }
            frames.append(frame);
            offset += registerFrameLength;
        } else if (function == (m_functionCode | kExceptionFlag)) {
            if (remaining < exceptionFrameLength)
                break;
            if (!ntc::protocol::hasValidCrc(QByteArray::fromRawData(rawBuf + offset, exceptionFrameLength))) {
                ++m_crcErrors;
                ++offset;
                ++m_discardedBytes;
                continue;
            }
            ParsedFrame frame;
            frame.kind = ParsedFrame::Kind::Exception;
            frame.address = address;
            frame.function = function;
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
} // namespace daq
} // namespace ntc
