#ifndef DAQ_TYPES_H
#define DAQ_TYPES_H

#include <QMetaType>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include <array>

namespace ntc {
namespace daq {

constexpr int kChannelCount = 8;

enum class RangeCode : quint16 {
    Volt_PM150mV = 0x0004,
    Volt_PM500mV = 0x0005,
    Volt_PM1V = 0x0006,
    Volt_PM5V = 0x0008,
    Volt_PM10V = 0x0009,
    Curr_PM20mA = 0x000A,
    Curr_0_20mA = 0x000B,
    Curr_4_20mA = 0x000C,
    Volt_0_5V = 0x000D,
    Volt_0_10V = 0x000E,
    Curr_0_22mA = 0x0080,
    Volt_1_5V = 0x0082,
    Unknown = 0xFFFF
};

struct RangeSpec
{
    RangeCode code = RangeCode::Unknown;
    quint16 rawCode = 0xFFFF;
    QString label;
    QString unit;
    double minValue = 0.0;
    double maxValue = 0.0;
    bool known = false;
};

RangeSpec rangeSpecFromCode(quint16 code);
QVector<RangeSpec> allKnownRanges();

struct ChannelConfig
{
    bool enabled = true;
    bool showPlot = false;
    QString name;
    quint16 manualRangeCode = static_cast<quint16>(RangeCode::Curr_4_20mA);
    double scaleK = 1.0;
    double offsetB = 0.0;
    QString customUnit;
};

using ChannelConfigArray = std::array<ChannelConfig, kChannelCount>;

inline ChannelConfig defaultChannelConfig(int channel)
{
    ChannelConfig cfg;
    cfg.enabled = true;
    cfg.showPlot = (channel >= 0 && channel < 4);
    cfg.name = QStringLiteral("IN%1").arg(channel);
    cfg.manualRangeCode = static_cast<quint16>(RangeCode::Curr_4_20mA);
    cfg.scaleK = 1.0;
    cfg.offsetB = 0.0;
    return cfg;
}

inline ChannelConfigArray defaultChannelConfigs()
{
    ChannelConfigArray configs;
    for (int ch = 0; ch < kChannelCount; ++ch)
        configs[static_cast<size_t>(ch)] = defaultChannelConfig(ch);
    return configs;
}

struct ModuleInfo
{
    bool valid = false;
    quint16 moduleType = 0;
    quint16 typeSuffix = 0;
    quint16 protocolId = 0;
    quint16 versionRaw = 0;
    quint16 address = 0;
    quint16 baudCode = 0;
    quint16 parityCode = 0;

    QString versionText() const
    {
        return QStringLiteral("V%1.%2")
            .arg((versionRaw >> 8) & 0xFF)
            .arg(versionRaw & 0xFF, 2, 10, QLatin1Char('0'));
    }

    QString baudRateText() const
    {
        switch (baudCode) {
        case 0x0000:
            return QStringLiteral("1200");
        case 0x0001:
            return QStringLiteral("2400");
        case 0x0002:
            return QStringLiteral("4800");
        case 0x0003:
            return QStringLiteral("9600");
        case 0x0004:
            return QStringLiteral("19200");
        case 0x0005:
            return QStringLiteral("38400");
        case 0x0006:
            return QStringLiteral("57600");
        case 0x0007:
            return QStringLiteral("115200");
        default:
            return QStringLiteral("0x") + QStringLiteral("%1").arg(baudCode, 4, 16, QLatin1Char('0')).toUpper();
        }
    }

    QString parityText() const
    {
        switch (parityCode) {
        case 0x0000:
            return QStringLiteral("无校验 (N)");
        case 0x0001:
            return QStringLiteral("偶校验 (E)");
        case 0x0002:
            return QStringLiteral("奇校验 (O)");
        default:
            return QStringLiteral("0x") + QStringLiteral("%1").arg(parityCode, 4, 16, QLatin1Char('0')).toUpper();
        }
    }
};

enum class ChannelStatus : quint8 {
    Valid,
    Disabled,
    UnknownRange,
    CommTimeout,
    DeviceException
};

inline QString statusToString(ChannelStatus status)
{
    switch (status) {
    case ChannelStatus::Valid:
        return QStringLiteral("valid");
    case ChannelStatus::Disabled:
        return QStringLiteral("disabled");
    case ChannelStatus::UnknownRange:
        return QStringLiteral("unknown_range");
    case ChannelStatus::CommTimeout:
        return QStringLiteral("timeout");
    case ChannelStatus::DeviceException:
        return QStringLiteral("exception");
    }
    return QStringLiteral("unknown");
}

struct ChannelReading
{
    int channel = 0;
    ChannelStatus status = ChannelStatus::Disabled;
    QString name;
    quint16 raw = 0;
    bool hasRaw = false;
    quint16 rangeCode = 0xFFFF;
    QString rangeLabel;
    double elecValue = 0.0;
    QString elecUnit;
    double value = 0.0;
    QString unit;

    bool isValid() const { return status == ChannelStatus::Valid; }
};

using ChannelArray = std::array<ChannelReading, kChannelCount>;

struct Sample
{
    qint64 timestampMs = 0;
    int utcOffsetSec = 0;
    ChannelArray channels;
};

} // namespace daq
} // namespace ntc

Q_DECLARE_METATYPE(ntc::daq::Sample)
Q_DECLARE_METATYPE(ntc::daq::ModuleInfo)

#endif // DAQ_TYPES_H
