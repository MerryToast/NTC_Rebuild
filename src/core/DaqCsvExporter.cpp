#include "DaqCsvExporter.h"
#include "CsvExporter.h"

#include <QSaveFile>
#include <QStringList>

namespace ntc {
namespace daq {
namespace csv {

namespace {
const char kLineEnd[] = "\r\n";
}

QString header()
{
    return QStringLiteral("timestamp,channel,name,range,raw,elec_value,elec_unit,value,unit,status");
}

QString escapeField(const QString &field)
{
    bool needsQuotes = false;
    for (const QChar ch : field) {
        if (ch == QLatin1Char(',') || ch == QLatin1Char('"')
            || ch == QLatin1Char('\n') || ch == QLatin1Char('\r')) {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes)
        return field;
    QString escaped = field;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QString formatChannelRow(qint64 timestampMs, int utcOffsetSec, const ChannelReading &reading)
{
    QStringList cols;
    cols.reserve(10);
    cols << ntc::csv::formatTimestamp(timestampMs, utcOffsetSec);
    cols << QStringLiteral("IN%1").arg(reading.channel);
    cols << escapeField(reading.name);
    cols << escapeField(reading.rangeLabel);
    cols << (reading.hasRaw ? QString::number(reading.raw) : QString());
    cols << (reading.isValid() ? QString::number(reading.elecValue, 'g', 8) : QString());
    cols << escapeField(reading.isValid() ? reading.elecUnit : QString());
    cols << (reading.isValid() ? QString::number(reading.value, 'g', 8) : QString());
    cols << escapeField(reading.isValid() ? reading.unit : QString());
    cols << statusToString(reading.status);
    return cols.join(QLatin1Char(','));
}

bool write(const QString &path,
           const QVector<Sample> &samples,
           QString *error,
           bool includeDisabled)
{
    DaqHistory::Snapshot snapshot;
    if (!samples.isEmpty()) {
        snapshot.chunks.append(samples);
        snapshot.totalSize = samples.size();
    }
    return write(path, snapshot, error, includeDisabled);
}

bool write(const QString &path,
           const DaqHistory::Snapshot &snapshot,
           QString *error,
           bool includeDisabled)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QByteArray chunk;
    chunk.reserve(64 * 1024);
    chunk += header().toUtf8();
    chunk += kLineEnd;

    for (const QVector<Sample> &sampleChunk : snapshot.chunks) {
        for (const Sample &sample : sampleChunk) {
            for (const ChannelReading &reading : sample.channels) {
                if (!includeDisabled && reading.status == ChannelStatus::Disabled)
                    continue;
                chunk += formatChannelRow(sample.timestampMs, sample.utcOffsetSec, reading).toUtf8();
                chunk += kLineEnd;
                if (chunk.size() >= 60 * 1024) {
                    if (file.write(chunk) != chunk.size()) {
                        if (error)
                            *error = file.errorString();
                        file.cancelWriting();
                        return false;
                    }
                    chunk.resize(0);
                }
            }
        }
    }
    if (!chunk.isEmpty() && file.write(chunk) != chunk.size()) {
        if (error)
            *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace csv
} // namespace daq
} // namespace ntc
