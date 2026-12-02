#ifndef DAQ_CSV_EXPORTER_H
#define DAQ_CSV_EXPORTER_H

#include "DaqHistory.h"
#include "DaqTypes.h"

#include <QString>
#include <QVector>

namespace ntc {
namespace daq {
namespace csv {

// Long-table layout:
// timestamp,channel,name,range,raw,elec_value,elec_unit,value,unit,status
QString header();

QString escapeField(const QString &field);

QString formatChannelRow(qint64 timestampMs, int utcOffsetSec, const ChannelReading &reading);

// Writes atomically (QSaveFile) using UTF-8. Thread-safe for an immutable snapshot.
bool write(const QString &path,
           const QVector<Sample> &samples,
           QString *error = nullptr,
           bool includeDisabled = false);

bool write(const QString &path,
           const DaqHistory::Snapshot &snapshot,
           QString *error = nullptr,
           bool includeDisabled = false);

} // namespace csv
} // namespace daq
} // namespace ntc

#endif // DAQ_CSV_EXPORTER_H
