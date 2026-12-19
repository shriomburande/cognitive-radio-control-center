
#ifndef LIVEGRAPHS_H
#define LIVEGRAPHS_H

#include <QWidget>
#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include <QElapsedTimer>
#include <QtGlobal>

class LiveGraphs : public QWidget
{
    Q_OBJECT

public:
    explicit LiveGraphs(QWidget *parent = nullptr);

    void addData(
        int rssi,
        double pdr,
        double plr,
        bool rssiValid
        );

    void clearGraphs();

private:
    QLineSeries *rssiSeries;
    QLineSeries *pdrSeries;
    QLineSeries *plrSeries;

    QValueAxis *rssiTimeAxis;
    QValueAxis *pdrTimeAxis;
    QValueAxis *plrTimeAxis;

    QElapsedTimer elapsedTimer;

    QChartView *createChart(
        const QString &title,
        const QString &unit,
        double minimum,
        double maximum,
        const QColor &color,
        QLineSeries *&series,
        QValueAxis *&timeAxis
        );

    void updateSeries(
        QLineSeries *series,
        QValueAxis *axis,
        double time,
        double value
        );
};

#endif
