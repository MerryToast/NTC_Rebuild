#include <QApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSerialPort>
#include <QSysInfo>
#include <QTextStream>
#include "qcustomplot.h"

// Offline environment probe: no serial port is opened and no device is queried.
int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QSerialPort serial;
    QCustomPlot plots[4];
    QJsonArray pointCounts;
    const double sampleTime = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    for (int channel = 0; channel < 4; ++channel) {
        QCustomPlot &plot = plots[channel];
        plot.resize(480, 300);
        plot.addGraph();
        QSharedPointer<QCPAxisTickerDateTime> ticker(new QCPAxisTickerDateTime);
        ticker->setDateTimeFormat("HH:mm:ss");
        plot.xAxis->setTicker(ticker);
        plot.setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        plot.graph(0)->addData(sampleTime, 25.0 + channel);
        plot.xAxis->setRange(sampleTime - 10.0, sampleTime + 1.0);
        plot.yAxis->setRange(20.0, 35.0);
        plot.replot();
        pointCounts.append(plot.graph(0)->dataCount());
    }

    QJsonObject result;
    result["qt_version"] = qVersion();
    result["architecture"] = QSysInfo::buildCpuArchitecture();
    result["plot_backend"] = plots[0].metaObject()->className();
    result["qcustomplot_version"] = QCUSTOMPLOT_VERSION_STR;
    result["independent_plot_count"] = 4;
    result["points_per_plot"] = pointCounts;
    result["qt_charts_used"] = false;
    result["serialport_available"] = serial.metaObject()->className();
    result["serial_port_opened"] = serial.isOpen();
    QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Indented);
    return 0;
}
