#include "CsvExporter.h"

#include <QDateTime>
#include <QSaveFile>

namespace ntc {
namespace csv {

namespace {
const char kLineEnd[] = "\r\n";
}

QString header()
{
    QString text = QStringLiteral("timestamp");
    for (int i = 1; i <= kChannelCount; ++i)
        text += QStringLiteral(",ch%1_c").arg(i);
    return text;
}

QString formatTimestamp(qint64 timestampMs, int utcOffsetSec)
{
    // Shift to local wall-clock time, format as if UTC, then append offset.
    const QDateTime wall =
        QDateTime::fromMSecsSinceEpoch(timestampMs + qint64(utcOffsetSec) * 1000, Qt::UTC);
    const int absOffset = qAbs(utcOffsetSec);
    const QChar sign = utcOffsetSec < 0 ? QLatin1Char('-') : QLatin1Char('+');
    return wall.toString(QStringLiteral("yyyy-MM-dd'T'HH:mm:ss.zzz"))
        + sign
        + QStringLiteral("%1:%2")
              .arg(absOffset / 3600, 2, 10, QLatin1Char('0'))
              .arg((absOffset % 3600) / 60, 2, 10, QLatin1Char('0'));
}

QString formatTemperature(const ChannelReading &reading)
{
    if (!reading.isValid())
        return QString();
    return QString::number(reading.celsius(), 'f', 1);
}

QString formatRow(const Sample &sample)
{
    QString row = formatTimestamp(sample.timestampMs, sample.utcOffsetSec);
    for (const ChannelReading &reading : sample.channels) {
        row += QLatin1Char(',');
        row += formatTemperature(reading);
    }
    return row;
}

bool write(const QString &path, const QVector<Sample> &samples, QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QByteArray chunk;
    chunk.reserve(64 * 1024);
    chunk += header().toLatin1();
    chunk += kLineEnd;

    for (const Sample &sample : samples) {
        chunk += formatRow(sample).toLatin1();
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
} // namespace ntc
