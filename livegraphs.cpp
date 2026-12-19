
#include "livegraphs.h"

#include <QVBoxLayout>
#include <QPainter>
#include <QColor>
#include <QPen>
#include <QBrush>
#include <QLegend>
#include <QFont>

LiveGraphs::LiveGraphs(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    layout->addWidget(
        createChart(
            "RSSI vs Time",
            "RSSI (dBm)",
            -110,
            -20,
            QColor("#38bdf8"),
            rssiSeries,
            rssiTimeAxis
            )
        );

    layout->addWidget(
        createChart(
            "Packet Delivery Ratio vs Time",
            "PDR (%)",
            0,
            100,
            QColor("#22c55e"),
            pdrSeries,
            pdrTimeAxis
            )
        );

    layout->addWidget(
        createChart(
            "Packet Loss Ratio vs Time",
            "PLR (%)",
            0,
            100,
            QColor("#ef4444"),
            plrSeries,
            plrTimeAxis
            )
        );

    elapsedTimer.start();
}

QChartView *LiveGraphs::createChart(
    const QString &title,
    const QString &unit,
    double minimum,
    double maximum,
    const QColor &color,
    QLineSeries *&series,
    QValueAxis *&timeAxis)
{
    series = new QLineSeries();

    QPen pen(color);
    pen.setWidth(2);
    series->setPen(pen);

    QChart *chart = new QChart();

    chart->setTheme(QChart::ChartThemeDark);

    chart->addSeries(series);
    chart->setTitle(title);

    chart->setTitleBrush(
        QBrush(QColor("#ffffff")));

    chart->setBackgroundBrush(
        QBrush(QColor("#172438")));

    chart->legend()->hide();

    chart->setAnimationOptions(
        QChart::NoAnimation);

    // Horizontal axis

    timeAxis = new QValueAxis();

    timeAxis->setTitleText("Time (seconds)");
    timeAxis->setRange(0, 30);
    timeAxis->setTickCount(7);
    timeAxis->setLabelFormat("%.0f");

    // Vertical axis

    QValueAxis *valueAxis =
        new QValueAxis();

    valueAxis->setTitleText(unit);

    valueAxis->setRange(
        minimum, maximum);

    valueAxis->setTickCount(6);
    valueAxis->setLabelFormat("%.0f");

    chart->addAxis(
        timeAxis, Qt::AlignBottom);

    chart->addAxis(
        valueAxis, Qt::AlignLeft);

    series->attachAxis(timeAxis);
    series->attachAxis(valueAxis);

    QChartView *view =
        new QChartView(chart);

    view->setRenderHint(
        QPainter::Antialiasing);

    view->setMinimumHeight(200);

    return view;
}

void LiveGraphs::addData(
    int rssi,
    double pdr,
    double plr,
    bool rssiValid)
{
    double time =
        elapsedTimer.elapsed() / 1000.0;

    if (rssiValid)
    {
        updateSeries(
            rssiSeries,
            rssiTimeAxis,
            time,
            rssi);
    }
    else
    {
        // Do not plot a fabricated RSSI reading
        // when the virtual receiver is OFF.

        rssiSeries->clear();

        rssiTimeAxis->setRange(
            qMax(0.0, time - 30.0),
            qMax(30.0, time));
    }

    updateSeries(
        pdrSeries,
        pdrTimeAxis,
        time,
        pdr);

    updateSeries(
        plrSeries,
        plrTimeAxis,
        time,
        plr);
}

void LiveGraphs::updateSeries(
    QLineSeries *series,
    QValueAxis *axis,
    double time,
    double value)
{
    series->append(time, value);

    // Keep the most recent 30 seconds.

    double minimumTime =
        qMax(0.0, time - 30.0);

    while (series->count() > 0 &&
           series->at(0).x() < minimumTime)
    {
        series->remove(0);
    }

    axis->setRange(
        minimumTime,
        qMax(30.0, time));
}

void LiveGraphs::clearGraphs()
{
    rssiSeries->clear();
    pdrSeries->clear();
    plrSeries->clear();

    rssiTimeAxis->setRange(0, 30);
    pdrTimeAxis->setRange(0, 30);
    plrTimeAxis->setRange(0, 30);

    elapsedTimer.restart();
}
