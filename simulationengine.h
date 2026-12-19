
#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

#include <QObject>
#include <QTimer>
#include <QString>
#include <QtGlobal>

class SimulationEngine : public QObject
{
    Q_OBJECT

public:
    explicit SimulationEngine(QObject *parent = nullptr);

    void start();
    void stop();
    void reset();

    void setDistance(int meters);
    void setReceiverPower(bool enabled);
    void setDegradation(bool enabled);
    void setChannelQuality(int quality);
    void setDevicesReady(bool ready);

    bool isRunning() const;

signals:
    void telemetryUpdated(
        int rssi,
        double pdr,
        double plr,
        quint64 sent,
        quint64 received,
        QString status
        );

    void logMessage(QString message);
    void packetResult(
        bool successful,
        int rssi,
        int quality);

private slots:
    void processPacket();

private:
    QTimer *packetTimer;

    int distance;
    bool receiverPower;
    bool degraded;

    quint64 packetsSent;
    quint64 packetsReceived;

    int currentRSSI;
    int channelQuality = 95;
    bool devicesAvailable = false;

    void publishTelemetry();
};

#endif
