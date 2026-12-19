
#include "linkanalyzer.h"

#include <QtGlobal>
#include <cmath>

LinkAnalyzer::LinkAnalyzer()
{
    elapsedTimer.start();
}

void LinkAnalyzer::addSample(
    int rssi,
    bool successful,
    int quality,
    bool signalValid)
{
    LinkSample sample;

    sample.time =
        elapsedTimer.elapsed() / 1000.0;

    sample.rssi =
        qBound(-110, rssi, -20);

    sample.successful = successful;

    sample.channelQuality =
        qBound(0, quality, 100);

    sample.signalValid = signalValid;

    history.push_back(sample);

    // Keep only the latest 20 samples.

    while (history.size() > WINDOW_SIZE)
    {
        history.pop_front();
    }
}

double LinkAnalyzer::normalizeRSSI(
    double rssi) const
{
    // -100 dBm corresponds to score 0.
    // -50 dBm corresponds to score 100.

    double score =
        ((rssi + 100.0) / 50.0) * 100.0;

    return qBound(0.0, score, 100.0);
}

AnalysisResult LinkAnalyzer::analyze(
    bool devicesReady) const
{
    AnalysisResult result;

    if (history.empty())
        return result;

    result.sampleCount =
        int(history.size());

    result.currentRSSI =
        history.back().rssi;

    result.channelQuality =
        history.back().channelQuality;

    result.signalValid =
        history.back().signalValid &&
        devicesReady;

    int successfulPackets = 0;

    double sumRSSI = 0.0;

    int validSamples = 0;

    // Calculate packet statistics
    // and average valid RSSI.

    for (const LinkSample &sample : history)
    {
        if (sample.successful)
        {
            successfulPackets++;
        }

        if (sample.signalValid)
        {
            sumRSSI += sample.rssi;

            validSamples++;
        }
    }

    result.validRSSICount = validSamples;

    result.rollingPDR =
        double(successfulPackets) /
        double(history.size()) * 100.0;

    result.rollingPLR =
        100.0 - result.rollingPDR;

    if (validSamples > 0)
    {
        result.averageRSSI =
            sumRSSI / validSamples;

        double variance = 0.0;

        for (const LinkSample &sample : history)
        {
            if (!sample.signalValid)
                continue;

            double difference =
                sample.rssi -
                result.averageRSSI;

            variance +=
                difference * difference;
        }

        result.standardDeviation =
            std::sqrt(
                variance / validSamples);
    }

    double rssiScore =
        normalizeRSSI(
            result.averageRSSI);

    result.healthScore =
        0.4 * rssiScore +
        0.4 * result.rollingPDR +
        0.2 * result.channelQuality;

    result.healthScore = qBound(
        0.0,
        result.healthScore,
        100.0);

    // Device availability overrides
    // the normal classification.

    if (!devicesReady)
    {
        result.healthScore = 0.0;

        result.classification = "FAILURE";

        result.recommendation =
            "A virtual device is unavailable. "
            "Check power and boot status.";

        return result;
    }

    if (result.signalValid)
    {
        calculateRegression(result);
    }

    // Wait for sufficient packet samples.

    if (result.sampleCount < 5)
    {
        result.classification = "COLLECTING";

        result.recommendation =
            "Collecting initial packet data.";

        return result;
    }

    // Rule-based classification.

    if (result.rollingPDR <= 20.0 ||
        result.healthScore < 25.0)
    {
        result.classification = "FAILURE";

        result.recommendation =
            "Severe packet loss. Check virtual "
            "device status, distance and channel.";
    }
    else if (result.healthScore < 55.0)
    {
        result.classification = "CRITICAL";

        result.recommendation =
            "Poor link quality. Reduce distance "
            "or select a better virtual channel.";
    }
    else if (result.healthScore < 80.0)
    {
        result.classification = "DEGRADED";

        result.recommendation =
            "Communication is degraded. "
            "Monitor packet loss and channel quality.";
    }
    else
    {
        result.classification = "NORMAL";

        result.recommendation =
            "Communication conditions are healthy.";
    }

    // Early warning from predicted RSSI.

    if (result.predictionAvailable &&
        result.slope < -0.5 &&
        result.predictedRSSI < -80.0 &&
        result.classification != "FAILURE")
    {
        result.recommendation +=
            " Early warning: RSSI may fall "
            "below -80 dBm within five seconds.";
    }

    return result;
}

void LinkAnalyzer::calculateRegression(
    AnalysisResult &result) const
{
    // Use only the most recent contiguous
    // sequence of valid RSSI samples.

    QVector<LinkSample> valid;

    for (auto it = history.rbegin();
         it != history.rend();
         ++it)
    {
        if (!it->signalValid)
            break;

        valid.prepend(*it);
    }

    if (valid.size() < 5)
        return;

    double origin = valid.first().time;

    double sumX = 0.0;
    double sumY = 0.0;
    double sumXY = 0.0;
    double sumXX = 0.0;

    int n = int(valid.size());

    for (const LinkSample &sample : valid)
    {
        double x = sample.time - origin;

        double y = sample.rssi;

        sumX += x;

        sumY += y;

        sumXY += x * y;

        sumXX += x * x;
    }

    double denominator =
        n * sumXX - sumX * sumX;

    if (std::abs(denominator) < 0.000001)
        return;

    // Linear regression slope.

    double slope =
        (n * sumXY - sumX * sumY) /
        denominator;

    double intercept =
        (sumY - slope * sumX) / n;

    double futureTime =
        valid.last().time +
        PREDICTION_SECONDS;

    double predicted =
        slope * (futureTime - origin) +
        intercept;

    result.slope = slope;

    result.predictedRSSI =
        qBound(-110.0, predicted, -20.0);

    result.predictionTime = futureTime;

    result.predictionAvailable = true;

    if (slope > 0.5)
    {
        result.trend = "RISING";
    }
    else if (slope < -0.5)
    {
        result.trend = "FALLING";
    }
    else
    {
        result.trend = "STABLE";
    }
}

QVector<LinkSample> LinkAnalyzer::samples() const
{
    QVector<LinkSample> result;

    for (const LinkSample &sample : history)
    {
        result.append(sample);
    }

    return result;
}

void LinkAnalyzer::reset()
{
    history.clear();

    elapsedTimer.restart();
}
