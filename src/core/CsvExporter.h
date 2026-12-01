#ifndef CSV_EXPORTER_H
#define CSV_EXPORTER_H

#include "NtcTypes.h"

#include <QString>
#include <QVector>

namespace ntc {
namespace csv {

// Column layout: timestamp,ch1_c,ch2_c,ch3_c,ch4_c
QString header();

// ISO 8601 with milliseconds and explicit UTC offset,
// e.g. 2026-11-30T08:24:04.123-08:00
QString formatTimestamp(qint64 timestampMs, int utcOffsetSec);

// One decimal, '.' separator; empty field for sensor faults.
QString formatTemperature(const ChannelReading &reading);

QString formatRow(const Sample &sample);

// Writes atomically (QSaveFile). Thread-safe for an immutable snapshot.
bool write(const QString &path, const QVector<Sample> &samples, QString *error = nullptr);

} // namespace csv
} // namespace ntc

#endif // CSV_EXPORTER_H
