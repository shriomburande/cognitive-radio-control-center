
#ifndef ANALYSISPAGE_H
#define ANALYSISPAGE_H

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QPlainTextEdit>

#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>

#include "linkanalyzer.h"

class AnalysisPage : public QWidget
{
    Q_OBJECT

public:
    explicit AnalysisPage(
        QWidget *parent = nullptr);

    void setDevicesReady(bool ready);

    void setRunning(bool running);

    void resetAnalysis();

public slots:
    void recordPacket(
        bool successful,
        int rssi,
        int quality);

private:
    LinkAnalyzer analyzer;

    bool devicesReady = false;

    bool running = false;

    QString previousClassification;

    QLabel *rssiLabel;

    QLabel *averageLabel;

    QLabel *pdrLabel;

    QLabel *plrLabel;

    QLabel *qualityLabel;

    QLabel *predictionLabel;

    QLabel *trendLabel;

    QLabel *stabilityLabel;

    QLabel *classificationLabel;

    QLabel *sampleLabel;

    QLabel *recommendationLabel;

    QProgressBar *healthBar;

    QPlainTextEdit *analysisLog;

    QLineSeries *observedSeries;

    QLineSeries *predictedSeries;

    QValueAxis *timeAxis;

    QValueAxis *rssiAxis;

    void setupGUI();

    QChartView *createPredictionChart();

    void updateDisplay();

    void updateChart(
        const AnalysisResult &result);

    void appendLog(
        const QString &message);
};

#endif
