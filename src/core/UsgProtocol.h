#ifndef USG_PROTOCOL_H
#define USG_PROTOCOL_H

#include <QByteArray>
#include <QString>

namespace ntc {
namespace usg {

// UNI-T USG3045M RF Analog Signal Generator (CW sine wave, RF Output, dBm level)
constexpr qint64 kMinFreqMilliHz = 9000LL * 1000LL;        // 9 kHz
constexpr qint64 kMaxFreqMilliHz = 4500000000LL * 1000LL;  // 4.5 GHz
constexpr qint64 kDefaultFreqMilliHz = 100000000LL * 1000LL; // 100 MHz

constexpr qint32 kMinLevelCentiDbm = -13500;               // -135.00 dBm
constexpr qint32 kMaxLevelCentiDbm = 2500;                 // +25.00 dBm
constexpr qint32 kDefaultMaxLimitCentiDbm = -400;          // -4.00 dBm software safety limit
constexpr qint32 kDefaultTargetLevelCentiDbm = -2000;       // -20.00 dBm

struct IdnInfo
{
    QString vendor;
    QString model;
    QString serial;
    QString firmware;
    QString raw;

    bool isUsgModel() const;
};

bool isValidFrequencyMilliHz(qint64 milliHz);
bool isValidHardwareLevelCentiDbm(qint32 centiDbm);

// SCPI command builders (ASCII, C-locale decimal dot, '\n' terminated)
QByteArray buildClearStatusCommand();
QByteArray buildIdnQuery();
QByteArray buildSetFrequencyCommand(qint64 milliHz);
QByteArray buildQueryFrequencyCommand();
QByteArray buildSetLevelDbmCommand(qint32 centiDbm);
QByteArray buildQueryLevelCommand();
QByteArray buildSetRfOutputCommand(bool on);
QByteArray buildQueryRfOutputCommand();
QByteArray buildSystemErrorQuery();

// SCPI response parsers
bool parseIdnResponse(const QByteArray &line, IdnInfo *info);
bool parseFrequencyResponse(const QByteArray &line, qint64 *milliHz);
bool parseLevelDbmResponse(const QByteArray &line, qint32 *centiDbm);
bool parseRfOutputResponse(const QByteArray &line, bool *on);
bool parseSystemErrorResponse(const QByteArray &line, int *code, QString *message);

// Formatting helpers
QString formatCentiDbm(qint32 centiDbm);
QString formatFrequencySummary(qint64 milliHz);

} // namespace usg
} // namespace ntc

#endif // USG_PROTOCOL_H
