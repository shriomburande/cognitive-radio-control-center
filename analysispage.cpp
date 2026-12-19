#include "analysispage.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QDateTime>
#include <QPainter>
#include <QPen>
#include <QColor>
#include <QLegend>
#include <QtGlobal>

AnalysisPage::AnalysisPage(QWidget *parent) : QWidget(parent)
{
    setupGUI();
    updateDisplay();
}

void AnalysisPage::setupGUI()
{
    auto *outer = new QVBoxLayout(this);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    outer->addWidget(scroll);
    auto *content = new QWidget;
    scroll->setWidget(content);
    auto *layout = new QVBoxLayout(content);
    auto *title = new QLabel("INTELLIGENT LINK QUALITY ANALYSIS");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:24px;font-weight:bold;color:#38bdf8;");
    layout->addWidget(title);
    auto *mode = new QLabel("SIMULATION MODE - Statistical Prediction");
    mode->setAlignment(Qt::AlignCenter);
    mode->setStyleSheet("color:#fbbf24;");
    layout->addWidget(mode);
    auto *metrics = new QGroupBox("Extracted Link Features");
    auto *grid = new QGridLayout(metrics);
    auto addMetric = [grid](const QString &name, QLabel *&value, int row, int col) {
        grid->addWidget(new QLabel(name), row*2, col);
        value = new QLabel("N/A");
        value->setStyleSheet("font-size:20px;font-weight:bold;color:#38bdf8;");
        grid->addWidget(value, row*2+1, col);
    };
    addMetric("Current RSSI", rssiLabel, 0, 0);
    addMetric("Average RSSI", averageLabel, 0, 1);
    addMetric("Rolling PDR", pdrLabel, 0, 2);
    addMetric("Rolling PLR", plrLabel, 1, 0);
    addMetric("Channel Quality", qualityLabel, 1, 1);
    addMetric("Predicted RSSI (+5s)", predictionLabel, 1, 2);
    addMetric("Signal Trend", trendLabel, 2, 0);
    addMetric("RSSI Std. Deviation", stabilityLabel, 2, 1);
    addMetric("Window Samples", sampleLabel, 2, 2);
    layout->addWidget(metrics);
    auto *healthGroup = new QGroupBox("Link Health Classification");
    auto *healthLayout = new QVBoxLayout(healthGroup);
    classificationLabel = new QLabel("WAITING");
    classificationLabel->setAlignment(Qt::AlignCenter);
    healthLayout->addWidget(classificationLabel);
    healthBar = new QProgressBar;
    healthBar->setRange(0,100);
    healthBar->setFormat("Health Score: %v / 100");
    healthBar->setMinimumHeight(28);
    healthLayout->addWidget(healthBar);
    layout->addWidget(healthGroup);
    layout->addWidget(createPredictionChart());
    auto *recommendationGroup = new QGroupBox("Intelligent Recommendation");
    auto *recommendationLayout = new QVBoxLayout(recommendationGroup);
    recommendationLabel = new QLabel;
    recommendationLabel->setWordWrap(true);
    recommendationLabel->setStyleSheet("color:#fbbf24;font-size:15px;padding:8px;");
    recommendationLayout->addWidget(recommendationLabel);
    layout->addWidget(recommendationGroup);
    layout->addWidget(new QLabel("Intelligent Analysis Log"));
    analysisLog = new QPlainTextEdit;
    analysisLog->setReadOnly(true);
    analysisLog->setMaximumBlockCount(500);
    analysisLog->setMinimumHeight(130);
    layout->addWidget(analysisLog);
}

QChartView *AnalysisPage::createPredictionChart()
{
    observedSeries = new QLineSeries;
    predictedSeries = new QLineSeries;
    observedSeries->setName("Observed RSSI");
    predictedSeries->setName("Predicted RSSI");
    auto *chart = new QChart;
    chart->setTheme(QChart::ChartThemeDark);
    chart->setTitle("RSSI Trend and Five-Second Prediction");
    chart->addSeries(observedSeries);
    chart->addSeries(predictedSeries);
    chart->setAnimationOptions(QChart::NoAnimation);
    chart->legend()->setVisible(true);
    timeAxis = new QValueAxis;
    timeAxis->setTitleText("Time (seconds)");
    timeAxis->setRange(0,15);
    timeAxis->setLabelFormat("%.1f");
    rssiAxis = new QValueAxis;
    rssiAxis->setTitleText("RSSI (dBm)");
    rssiAxis->setRange(-110,-20);
    rssiAxis->setLabelFormat("%.0f");
    chart->addAxis(timeAxis, Qt::AlignBottom);
    chart->addAxis(rssiAxis, Qt::AlignLeft);
    observedSeries->attachAxis(timeAxis);
    observedSeries->attachAxis(rssiAxis);
    predictedSeries->attachAxis(timeAxis);
    predictedSeries->attachAxis(rssiAxis);
    QPen observedPen(QColor("#38bdf8"));
    observedPen.setWidth(2);
    observedSeries->setPen(observedPen);
    QPen predictedPen(QColor("#eab308"));
    predictedPen.setWidth(2);
    predictedPen.setStyle(Qt::DashLine);
    predictedSeries->setPen(predictedPen);
    auto *view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumHeight(280);
    return view;
}

void AnalysisPage::setDevicesReady(bool ready)
{
    if (devicesReady == ready) return;
    devicesReady = ready;
    updateDisplay();
}

void AnalysisPage::setRunning(bool enabled)
{
    if (running == enabled) return;
    running = enabled;
    if (running) {
        analyzer.reset();
        previousClassification.clear();
        appendLog("Link analysis started.");
    } else {
        appendLog("Link analysis stopped.");
    }
    updateDisplay();
}

void AnalysisPage::recordPacket(bool successful, int rssi, int quality)
{
    if (!running) return;
    analyzer.addSample(rssi, successful, quality, devicesReady);
    updateDisplay();
}

void AnalysisPage::updateDisplay()
{
    const AnalysisResult result = analyzer.analyze(devicesReady);
    const bool hasData = result.sampleCount > 0;
    rssiLabel->setText(hasData && result.signalValid ? QString("%1 dBm").arg(result.currentRSSI) : "N/A");
    averageLabel->setText(result.validRSSICount > 0 ? QString("%1 dBm").arg(result.averageRSSI,0,'f',1) : "N/A");
    pdrLabel->setText(hasData ? QString("%1%").arg(result.rollingPDR,0,'f',1) : "N/A");
    plrLabel->setText(hasData ? QString("%1%").arg(result.rollingPLR,0,'f',1) : "N/A");
    qualityLabel->setText(hasData ? QString("%1%").arg(result.channelQuality) : "N/A");
    stabilityLabel->setText(result.validRSSICount > 0 ? QString("%1 dB").arg(result.standardDeviation,0,'f',2) : "N/A");
    sampleLabel->setText(QString("%1 / 20").arg(result.sampleCount));
    predictionLabel->setText(running && result.predictionAvailable ? QString("%1 dBm").arg(result.predictedRSSI,0,'f',1) : "N/A");
    trendLabel->setText(running && result.predictionAvailable ? QString("%1 (%2 dB/s)").arg(result.trend).arg(result.slope,0,'f',2) : "UNKNOWN");
    const QString classification = running ? result.classification : "STOPPED";
    QString color = "#94a3b8";
    if (classification == "NORMAL") color = "#22c55e";
    else if (classification == "DEGRADED") color = "#eab308";
    else if (classification == "CRITICAL" || classification == "FAILURE") color = "#ef4444";
    else if (classification == "COLLECTING") color = "#38bdf8";
    classificationLabel->setText(classification);
    classificationLabel->setStyleSheet("font-size:25px;font-weight:bold;color:" + color + ";");
    healthBar->setValue(qRound(result.healthScore));
    healthBar->setStyleSheet(QString("QProgressBar {background:#1e293b;border:1px solid #475569;border-radius:5px;text-align:center;color:white;} QProgressBar::chunk {background:%1;border-radius:4px;}").arg(color));
    recommendationLabel->setText(running ? result.recommendation : "Start simulation to collect new communication data.");
    if (classification != previousClassification) {
        appendLog(QString("Link classification: %1").arg(classification));
        previousClassification = classification;
    }
    updateChart(result);
}

void AnalysisPage::updateChart(const AnalysisResult &result)
{
    observedSeries->clear();
    predictedSeries->clear();
    const QVector<LinkSample> history = analyzer.samples();
    if (history.isEmpty()) {
        timeAxis->setRange(0,15);
        return;
    }
    int firstValid = int(history.size());
    for (int i = int(history.size())-1; i >= 0; --i) {
        if (!history[i].signalValid) break;
        firstValid = i;
    }
    for (int i = firstValid; i < history.size(); ++i)
        observedSeries->append(history[i].time, history[i].rssi);
    const double startTime = history.first().time;
    double lastTime = history.last().time;
    if (running && result.predictionAvailable && result.signalValid) {
        predictedSeries->append(lastTime, result.currentRSSI);
        predictedSeries->append(result.predictionTime, result.predictedRSSI);
        lastTime = result.predictionTime;
    }
    timeAxis->setRange(startTime, qMax(startTime+1.0,lastTime));
}

void AnalysisPage::appendLog(const QString &message)
{
    analysisLog->appendPlainText("[" + QDateTime::currentDateTime().toString("HH:mm:ss") + "] " + message);
}

void AnalysisPage::resetAnalysis()
{
    running = false;
    analyzer.reset();
    previousClassification.clear();
    analysisLog->clear();
    observedSeries->clear();
    predictedSeries->clear();
    timeAxis->setRange(0,15);
    appendLog("Analysis engine reset.");
    updateDisplay();
}
