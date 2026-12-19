
#include "simulationengine.h"

#include <QRandomGenerator>
#include <QtMath>

SimulationEngine::SimulationEngine(QObject *parent)
    : QObject(parent),
    distance(5),
    receiverPower(true),
    degraded(false),
    packetsSent(0),
    packetsReceived(0),
    currentRSSI(-49)
{
    packetTimer = new QTimer(this);

    // Generate one virtual packet every 500 ms
    packetTimer->setInterval(500);

    connect(packetTimer,
            &QTimer::timeout,
            this,
            &SimulationEngine::processPacket);
}

void SimulationEngine::start()
{
    if (packetTimer->isActive())
        return;

    packetTimer->start();

    emit logMessage("Simulation started.");
    publishTelemetry();
}

void SimulationEngine::stop()
{
    packetTimer->stop();

    emit logMessage("Simulation stopped.");
    publishTelemetry();
}

void SimulationEngine::reset()
{
    packetTimer->stop();

    packetsSent = 0;
    packetsReceived = 0;
    currentRSSI = -49;

    emit logMessage("Packet counters reset.");

    publishTelemetry();
}

bool SimulationEngine::isRunning() const
{
    return packetTimer->isActive();
}

void SimulationEngine::setDistance(int meters)
{
    distance = qBound(1, meters, 100);
}

void SimulationEngine::setReceiverPower(bool enabled)
{
    receiverPower = enabled;

    if (enabled)
        emit logMessage("Receiver powered ON.");
    else
        emit logMessage("Receiver powered OFF.");

    publishTelemetry();
}

void SimulationEngine::setDegradation(bool enabled)
{
    degraded = enabled;

    if (enabled)
        emit logMessage("Signal degradation enabled.");
    else
        emit logMessage("Signal degradation disabled.");

    publishTelemetry();
}
void SimulationEngine::setChannelQuality(int quality)
{
    channelQuality = qBound(0, quality, 100);
}
void SimulationEngine::setDevicesReady(bool ready)
{
    devicesAvailable = ready;
}
void SimulationEngine::processPacket()
{
    packetsSent++;

    // Simplified logarithmic path-loss model
    double pathLoss =
        20.0 * qLn(double(distance)) / qLn(10.0);

    int noise =
        QRandomGenerator::global()->bounded(-3, 4);

    currentRSSI =
        qRound(-35.0 - pathLoss) + noise;

    if (degraded)
        currentRSSI -= 20;

    currentRSSI = qBound(-110, currentRSSI, -20);

    // Calculate virtual packet delivery probability
    double probability = 1.0;

    if (currentRSSI < -65)
    {
        probability =
            1.0 - (-currentRSSI - 65) * 0.03;
    }

    probability = qBound(0.0, probability, 1.0);
    probability *= double(channelQuality) / 100.0;

    bool delivered =
        receiverPower &&
        devicesAvailable &&
        QRandomGenerator::global()->generateDouble()
            < probability;
    if (delivered)
    {
        packetsReceived++;

        emit logMessage(
            QString("DATA #%1 -> ACK received")
                .arg(packetsSent)
            );
    }
    else
    {
        emit logMessage(
            QString("DATA #%1 -> ACK timeout (simulated)")
                .arg(packetsSent)
            );
    }
    emit packetResult(
        delivered,
        currentRSSI,
        channelQuality);

    publishTelemetry();
}



void SimulationEngine::publishTelemetry()
{
    double pdr = 0.0;
    double plr = 0.0;

    if (packetsSent > 0)
    {
        pdr = (double(packetsReceived) /
               double(packetsSent)) * 100.0;

        plr = 100.0 - pdr;
    }

    QString status;

    if (!packetTimer->isActive())
    {
        status = "STOPPED";
    }
    else if (!receiverPower ||
             !devicesAvailable ||
             currentRSSI <= -95 ||
             channelQuality <= 20)
    {
        status = "LINK FAILURE";
    }
    else if (degraded ||
             currentRSSI < -65 ||
             channelQuality < 60)
    {
        status = "DEGRADED";
    }
    else
    {
        status = "NORMAL";
    }

    emit telemetryUpdated(
        receiverPower ? currentRSSI : -110,
        pdr,
        plr,
        packetsSent,
        packetsReceived,
        status
        );
}
