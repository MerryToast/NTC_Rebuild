#include "UsgProtocol.h"

#include <QStringList>

#include <cmath>

namespace ntc {
namespace usg {

bool IdnInfo::isUsgModel() const
{
    return model.contains(QStringLiteral("USG"), Qt::CaseInsensitive)
        || raw.contains(QStringLiteral("USG"), Qt::CaseInsensitive);
}

bool isValidFrequencyMilliHz(qint64 milliHz)
{
    return milliHz >= kMinFreqMilliHz && milliHz <= kMaxFreqMilliHz;
}

bool isValidHardwareLevelCentiDbm(qint32 centiDbm)
{
    return centiDbm >= kMinLevelCentiDbm && centiDbm <= kMaxLevelCentiDbm;
}

QByteArray buildClearStatusCommand()
{
    return QByteArrayLiteral("*CLS\n");
}

QByteArray buildIdnQuery()
{
    return QByteArrayLiteral("*IDN?\n");
}

QByteArray buildSetFrequencyCommand(qint64 milliHz)
{
    const bool neg = milliHz < 0;
    const quint64 absMilli = neg ? static_cast<quint64>(-(milliHz + 1)) + 1ULL
                                 : static_cast<quint64>(milliHz);
    const quint64 wholeHz = absMilli / 1000ULL;
    const quint64 fracMilliHz = absMilli % 1000ULL;
    const QString sign = neg ? QStringLiteral("-") : QString();
    if (fracMilliHz == 0) {
        return QStringLiteral(":SOURce:FREQuency:CW %1%2Hz\n")
            .arg(sign)
            .arg(wholeHz)
            .toLatin1();
    }
    return QStringLiteral(":SOURce:FREQuency:CW %1%2.%3Hz\n")
        .arg(sign)
        .arg(wholeHz)
        .arg(fracMilliHz, 3, 10, QLatin1Char('0'))
        .toLatin1();
}

QByteArray buildQueryFrequencyCommand()
{
    return QByteArrayLiteral(":SOURce:FREQuency:CW?\n");
}

QByteArray buildSetLevelDbmCommand(qint32 centiDbm)
{
    return QStringLiteral(":SOURce:POWer:LEVel:IMMediate:AMPLitude %1dBm\n")
        .arg(formatCentiDbm(centiDbm))
        .toLatin1();
}

QByteArray buildQueryLevelCommand()
{
    return QByteArrayLiteral(":SOURce:POWer:LEVel:IMMediate:AMPLitude?\n");
}

QByteArray buildSetRfOutputCommand(bool on)
{
    return on ? QByteArrayLiteral(":SOURce:OUTPut:STATe ON\n")
              : QByteArrayLiteral(":SOURce:OUTPut:STATe OFF\n");
}

QByteArray buildQueryRfOutputCommand()
{
    return QByteArrayLiteral(":SOURce:OUTPut:STATe?\n");
}

QByteArray buildSystemErrorQuery()
{
    return QByteArrayLiteral(":SYSTem:ERRor?\n");
}

bool parseIdnResponse(const QByteArray &line, IdnInfo *info)
{
    const QString text = QString::fromUtf8(line).trimmed();
    if (text.isEmpty())
        return false;

    const QStringList parts = text.split(QLatin1Char(','));
    IdnInfo parsed;
    parsed.raw = text;
    if (parts.size() > 0)
        parsed.vendor = parts.at(0).trimmed();
    if (parts.size() > 1)
        parsed.model = parts.at(1).trimmed();
    if (parts.size() > 2)
        parsed.serial = parts.at(2).trimmed();
    if (parts.size() > 3)
        parsed.firmware = parts.mid(3).join(QStringLiteral(",")).trimmed();

    if (parsed.vendor.isEmpty() && parsed.model.isEmpty())
        return false;

    if (info)
        *info = parsed;
    return true;
}

bool parseFrequencyResponse(const QByteArray &line, qint64 *milliHz)
{
    QString text = QString::fromLatin1(line).trimmed();
    if (text.isEmpty())
        return false;

    double multiplier = 1000.0; // default Hz -> milliHz
    struct UnitSuffix {
        const char *suffix;
        double scaleToMilliHz;
    };
    static const UnitSuffix kUnits[] = {
        {"GHZ", 1e12},
        {"MHZ", 1e9},
        {"KHZ", 1e6},
        {"HZ", 1e3},
    };
    for (const UnitSuffix &u : kUnits) {
        const QString s = QLatin1String(u.suffix);
        if (text.endsWith(s, Qt::CaseInsensitive)) {
            text.chop(s.size());
            text = text.trimmed();
            multiplier = u.scaleToMilliHz;
            break;
        }
    }

    bool ok = false;
    const double val = text.toDouble(&ok);
    if (!ok || !std::isfinite(val) || val <= 0.0)
        return false;

    const double scaled = val * multiplier;
    if (!std::isfinite(scaled) || scaled > 9e15)
        return false;

    const qint64 parsed = qRound64(scaled);
    if (parsed <= 0)
        return false;
    if (milliHz)
        *milliHz = parsed;
    return true;
}

bool parseLevelDbmResponse(const QByteArray &line, qint32 *centiDbm)
{
    QString text = QString::fromLatin1(line).trimmed();
    if (text.isEmpty())
        return false;

    const QString dbmSuffix = QStringLiteral("dBm");
    if (text.endsWith(dbmSuffix, Qt::CaseInsensitive)) {
        text.chop(dbmSuffix.size());
        text = text.trimmed();
    }

    bool ok = false;
    const double val = text.toDouble(&ok);
    if (!ok || !std::isfinite(val))
        return false;

    const double scaled = val * 100.0;
    if (!std::isfinite(scaled) || scaled < -1e6 || scaled > 1e6)
        return false;

    const qint32 rounded = qRound(scaled);
    if (!isValidHardwareLevelCentiDbm(rounded))
        return false;

    if (centiDbm)
        *centiDbm = rounded;
    return true;
}

bool parseRfOutputResponse(const QByteArray &line, bool *on)
{
    const QString text = QString::fromLatin1(line).trimmed().toUpper();
    if (text == QLatin1String("1") || text == QLatin1String("ON")) {
        if (on)
            *on = true;
        return true;
    }
    if (text == QLatin1String("0") || text == QLatin1String("OFF")) {
        if (on)
            *on = false;
        return true;
    }
    return false;
}

bool parseSystemErrorResponse(const QByteArray &line, int *code, QString *message)
{
    const QString text = QString::fromUtf8(line).trimmed();
    if (text.isEmpty())
        return false;

    const int comma = text.indexOf(QLatin1Char(','));
    if (comma < 0)
        return false;

    bool ok = false;
    const int parsedCode = text.left(comma).trimmed().toInt(&ok);
    if (!ok)
        return false;

    QString msg = text.mid(comma + 1).trimmed();
    if (msg.size() >= 2 && msg.startsWith(QLatin1Char('"')) && msg.endsWith(QLatin1Char('"')))
        msg = msg.mid(1, msg.size() - 2);

    if (code)
        *code = parsedCode;
    if (message)
        *message = msg;
    return true;
}

QString formatCentiDbm(qint32 centiDbm)
{
    const bool negative = centiDbm < 0;
    const qint64 absCenti = negative ? -static_cast<qint64>(centiDbm) : static_cast<qint64>(centiDbm);
    const qint64 whole = absCenti / 100;
    const qint64 frac = absCenti % 100;
    return QStringLiteral("%1%2.%3")
        .arg(negative ? QStringLiteral("-") : QString())
        .arg(whole)
        .arg(frac, 2, 10, QLatin1Char('0'));
}

QString formatFrequencySummary(qint64 milliHz)
{
    if (milliHz < 0)
        return QStringLiteral("--");

    qint64 divisor = 1000LL;
    int maxDecimals = 3;
    int minDecimals = 0;
    const char *unit = "Hz";

    if (milliHz >= 1000000000000LL) {
        divisor = 1000000000000LL;
        maxDecimals = 12;
        minDecimals = 3;
        unit = "GHz";
    } else if (milliHz >= 1000000000LL) {
        divisor = 1000000000LL;
        maxDecimals = 9;
        minDecimals = 3;
        unit = "MHz";
    } else if (milliHz >= 1000000LL) {
        divisor = 1000000LL;
        maxDecimals = 6;
        minDecimals = 3;
        unit = "kHz";
    }

    const qint64 whole = milliHz / divisor;
    const qint64 rem = milliHz % divisor;
    QString frac = QStringLiteral("%1").arg(rem, maxDecimals, 10, QLatin1Char('0'));
    while (frac.size() > minDecimals && frac.endsWith(QLatin1Char('0')))
        frac.chop(1);

    if (frac.isEmpty())
        return QStringLiteral("%1 %2").arg(whole).arg(QLatin1String(unit));
    return QStringLiteral("%1.%2 %3").arg(whole).arg(frac, QLatin1String(unit));
}

} // namespace usg
} // namespace ntc
