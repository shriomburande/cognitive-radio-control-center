
#ifndef DEVICEMONITOR_H
#define DEVICEMONITOR_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include "virtualesp32.h"

class DeviceMonitor : public QWidget
{
    Q_OBJECT

public:
    explicit DeviceMonitor(
        QWidget *parent = nullptr);

    void setRunning(bool running);

    void setReceiverPower(bool powered);

    void setChannel(int channel);

    void recordPacket(
        bool successful,
        int rssi,
        int quality);

    void resetDevices();

    bool devicesReady() const;

signals:
    void availabilityChanged(bool ready);

private:
    struct DevicePanel
    {
        QLabel *oled;
        QLabel *stateLabel;

        QLabel *greenLED;
        QLabel *yellowLED;
        QLabel *redLED;

        QLabel *gpioLabel;
        QLabel *counterLabel;

        QPushButton *restartButton;
    };

    VirtualESP32 device1{1};
    VirtualESP32 device2{2};

    DevicePanel panel1{};
    DevicePanel panel2{};

    DeviceState previousState1 =
        DeviceState::POWER_OFF;

    DeviceState previousState2 =
        DeviceState::POWER_OFF;

    QTimer *deviceTimer;

    QPlainTextEdit *eventLog;

    bool running = false;

    bool previousReady = false;

    void setupGUI();

    QWidget *createDevicePanel(
        int id,
        DevicePanel &panel);

    void refreshDevices();

    void updatePanel(
        VirtualESP32 &device,
        DevicePanel &panel);

    void updateLED(
        QLabel *label,
        bool enabled,
        const QString &color);

    void appendLog(const QString &message);

    void restartDevice(int id);
};

#endif
