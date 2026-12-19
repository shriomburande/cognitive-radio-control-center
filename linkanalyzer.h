
#ifndef LINKANALYZER_H
#define LINKANALYZER_H

#include <QString>
#include <QElapsedTimer>
#include <QVector>

#include <deque>

struct LinkSample
{
    double time = 0.0;

    int rssi = -110;

    bool successful = false;

    int channelQuality = 0;

    bool signalValid = false;
};

struct AnalysisResult
{
    int sampleCount = 0;

    int validRSSICount = 0;

    int currentRSSI = -110;

    int channelQuality = 0;

    double averageRSSI = -110.0;

    double rollingPDR = 0.0;

    double rollingPLR = 0.0;

    double standardDeviation = 0.0;

    double healthScore = 0.0;

    double slope = 0.0;

    double predictedRSSI = -110.0;

    double predictionTime = 0.0;

    bool signalValid = false;

    bool predictionAvailable = false;

    QString classification = "WAITING";

    QString trend = "UNKNOWN";

    QString recommendation =
        "Start the simulation.";
};

class LinkAnalyzer
{
public:
    LinkAnalyzer();

    void addSample(
        int rssi,
        bool successful,
        int quality,
        bool signalValid);

    AnalysisResult analyze(
        bool devicesReady) const;

    void reset();

    QVector<LinkSample> samples() const;

private:
    static constexpr int WINDOW_SIZE = 20;

    static constexpr double
        PREDICTION_SECONDS = 5.0;

    std::deque<LinkSample> history;

    QElapsedTimer elapsedTimer;

    double normalizeRSSI(
        double rssi) const;

    void calculateRegression(
        AnalysisResult &result) const;
};

#endif
