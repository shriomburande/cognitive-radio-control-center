
#include "devicemonitor.h"

#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>

DeviceMonitor::DeviceMonitor(QWidget *parent)
    : QWidget(parent)
{
    setupGUI();

    deviceTimer = new QTimer(this);

    deviceTimer->setInterval(100);

    connect(deviceTimer,
            &QTimer::timeout,
            this,
            &DeviceMonitor::refreshDevices);

    device1.powerOn();

    device2.powerOn();

    deviceTimer->start();

    refreshDevices();
}

void DeviceMonitor::setupGUI()
{
    QVBoxLayout *mainLayout =
        new QVBoxLayout(this);

    QLabel *title = new QLabel(
        "EMBEDDED DEVICE MONITOR");

    title->setAlignment(Qt::AlignCenter);

    title->setStyleSheet(
        "font-size:24px;"
        "font-weight:bold;"
        "color:#38bdf8;");

    mainLayout->addWidget(title);

    QLabel *mode = new QLabel(
        "SIMULATION MODE - Virtual ESP32 Firmware");

    mode->setAlignment(Qt::AlignCenter);

    mode->setStyleSheet("color:#fbbf24;");

    mainLayout->addWidget(mode);

    QHBoxLayout *devices =
        new QHBoxLayout();

    devices->addWidget(
        createDevicePanel(1, panel1));

    devices->addWidget(
        createDevicePanel(2, panel2));

    mainLayout->addLayout(devices, 1);

    mainLayout->addWidget(
        new QLabel("Embedded System Event Log"));

    eventLog = new QPlainTextEdit();

    eventLog->setReadOnly(true);

    eventLog->setMaximumBlockCount(500);

    eventLog->setMinimumHeight(120);

    mainLayout->addWidget(eventLog);

    connect(panel1.restartButton,
            &QPushButton::clicked,
            this,
            [this]()
            {
                restartDevice(1);
            });

    connect(panel2.restartButton,
            &QPushButton::clicked,
            this,
            [this]()
            {
                restartDevice(2);
            });
}

QWidget *DeviceMonitor::createDevicePanel(
    int id,
    DevicePanel &panel)
{
    QGroupBox *group = new QGroupBox(
        QString("ESP32 Device %1").arg(id));

    QVBoxLayout *layout =
        new QVBoxLayout(group);

    panel.stateLabel = new QLabel();

    panel.stateLabel->setAlignment(
        Qt::AlignCenter);

    layout->addWidget(panel.stateLabel);

    panel.oled = new QLabel();

    panel.oled->setMinimumHeight(170);

    panel.oled->setAlignment(
        Qt::AlignCenter);

    panel.oled->setStyleSheet(
        "background:#020617;"
        "color:#38bdf8;"
        "font-family:Consolas;"
        "font-size:17px;"
        "border:1px solid #334155;"
        "border-radius:8px;");

    layout->addWidget(panel.oled);

    QHBoxLayout *ledLayout =
        new QHBoxLayout();

    panel.greenLED = new QLabel();
    panel.yellowLED = new QLabel();
    panel.redLED = new QLabel();

    QLabel *leds[] = {
        panel.greenLED,
        panel.yellowLED,
        panel.redLED
    };

    int pins[] = {25, 26, 27};

    for (int i = 0; i < 3; i++)
    {
        QVBoxLayout *column =
            new QVBoxLayout();

        leds[i]->setFixedSize(28, 28);

        column->addWidget(
            leds[i], 0, Qt::AlignCenter);

        QLabel *pinLabel = new QLabel(
            QString("GPIO %1").arg(pins[i]));

        pinLabel->setAlignment(
            Qt::AlignCenter);

        column->addWidget(pinLabel);

        ledLayout->addLayout(column);
    }

    layout->addLayout(ledLayout);

    QGroupBox *gpioGroup =
        new QGroupBox("Virtual GPIO Registers");

    QVBoxLayout *gpioLayout =
        new QVBoxLayout(gpioGroup);

    panel.gpioLabel = new QLabel();

    panel.gpioLabel->setStyleSheet(
        "font-family:Consolas;"
        "font-size:14px;");

    gpioLayout->addWidget(panel.gpioLabel);

    layout->addWidget(gpioGroup);

    QGroupBox *counterGroup =
        new QGroupBox("Link Test Counters");

    QVBoxLayout *counterLayout =
        new QVBoxLayout(counterGroup);

    panel.counterLabel = new QLabel();

    counterLayout->addWidget(
        panel.counterLabel);

    layout->addWidget(counterGroup);

    panel.restartButton = new QPushButton(
        QString("RESTART DEVICE %1").arg(id));

    panel.restartButton->setStyleSheet(
        "background:#2563eb;"
        "color:white;"
        "padding:10px;"
        "border-radius:5px;");

    layout->addWidget(panel.restartButton);

    layout->addStretch();

    return group;
}

void DeviceMonitor::setRunning(bool enabled)
{
    running = enabled;

    refreshDevices();
}

void DeviceMonitor::setReceiverPower(
    bool powered)
{
    if (powered)
    {
        device2.powerOn();
    }
    else
    {
        device2.powerOff();
    }

    refreshDevices();
}

void DeviceMonitor::setChannel(int channel)
{
    device1.setChannel(channel);

    device2.setChannel(channel);

    refreshDevices();
}

bool DeviceMonitor::devicesReady() const
{
    return device1.isReady() &&
           device2.isReady();
}

void DeviceMonitor::recordPacket(
    bool successful,
    int rssi,
    int quality)
{
    if (!running)
        return;

    // Device 1 observes the simulated
    // DATA/ACK transaction result.

    device1.recordPacket(
        successful, rssi, quality);

    // Device 2 observes the same
    // simplified link test result.

    device2.recordPacket(
        successful, rssi, quality);

    refreshDevices();
}

void DeviceMonitor::refreshDevices()
{
    device1.tick(running);

    device2.tick(running);

    if (device1.state() != previousState1)
    {
        appendLog(
            "ESP32-01: " +
            device1.stateName());

        previousState1 = device1.state();
    }

    if (device2.state() != previousState2)
    {
        appendLog(
            "ESP32-02: " +
            device2.stateName());

        previousState2 = device2.state();
    }

    updatePanel(device1, panel1);

    updatePanel(device2, panel2);

    bool ready = devicesReady();

    if (ready != previousReady)
    {
        previousReady = ready;

        emit availabilityChanged(ready);
    }
}

void DeviceMonitor::updatePanel(
    VirtualESP32 &device,
    DevicePanel &panel)
{
    QString state = device.stateName();

    QString color = "#eab308";

    if (device.state() ==
        DeviceState::CONNECTED)
    {
        color = "#22c55e";
    }
    else if (device.state() ==
             DeviceState::LINK_FAILURE)
    {
        color = "#ef4444";
    }
    else if (device.state() ==
             DeviceState::POWER_OFF)
    {
        color = "#94a3b8";
    }

    panel.stateLabel->setText(state);

    panel.stateLabel->setStyleSheet(
        "font-size:18px;"
        "font-weight:bold;"
        "color:" + color + ";");

    if (!device.isPowered())
    {
        panel.oled->setText("POWER OFF");
    }
    else
    {
        quint64 seconds =
            device.uptimeSeconds();

        QString uptime =
            QString("%1:%2:%3")
                .arg(seconds / 3600,
                     2, 10, QChar('0'))
                .arg((seconds / 60) % 60,
                     2, 10, QChar('0'))
                .arg(seconds % 60,
                     2, 10, QChar('0'));

        panel.oled->setText(
            QString(
                "ESP32-0%1\n"
                "STATE: %2\n"
                "CHANNEL: %3\n"
                "FREQ: %4 MHz\n"
                "UPTIME: %5")
                .arg(device.deviceId())
                .arg(state)
                .arg(device.currentChannel())
                .arg(device.frequency())
                .arg(uptime));
    }

    updateLED(
        panel.greenLED,
        device.digitalRead(25),
        "#22c55e");

    updateLED(
        panel.yellowLED,
        device.digitalRead(26),
        "#eab308");

    updateLED(
        panel.redLED,
        device.digitalRead(27),
        "#ef4444");

    QString gpioText;

    if (device.isPowered())
    {
        gpioText = QString(
                       "GPIO 25 GREEN  : %1\n"
                       "GPIO 26 YELLOW : %2\n"
                       "GPIO 27 RED    : %3\n"
                       "GPIO 32 BUTTON : %4\n"
                       "GPIO 21        : I2C SDA\n"
                       "GPIO 22        : I2C SCL")
                       .arg(device.digitalRead(25)
                                ? "HIGH" : "LOW")
                       .arg(device.digitalRead(26)
                                ? "HIGH" : "LOW")
                       .arg(device.digitalRead(27)
                                ? "HIGH" : "LOW")
                       .arg(device.digitalRead(32)
                                ? "HIGH" : "LOW");
    }
    else
    {
        gpioText = "Device unpowered.\n"
                   "GPIO readings unavailable.";
    }

    panel.gpioLabel->setText(gpioText);

    panel.counterLabel->setText(
        QString(
            "Successful tests: %1\n"
            "Failed tests: %2")
            .arg(device.successfulPackets())
            .arg(device.failedPackets()));

    panel.restartButton->setEnabled(
        device.isPowered());
}

void DeviceMonitor::updateLED(
    QLabel *label,
    bool enabled,
    const QString &color)
{
    label->setStyleSheet(
        QString(
            "background-color:%1;"
            "border-radius:14px;"
            "border:1px solid #475569;")
            .arg(enabled
                     ? color
                     : "#1e293b"));
}

void DeviceMonitor::appendLog(
    const QString &message)
{
    QString time =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss");

    eventLog->appendPlainText(
        "[" + time + "] " + message);
}

void DeviceMonitor::restartDevice(int id)
{
    if (id == 1)
    {
        device1.restart();
    }
    else if (id == 2 &&
             device2.isPowered())
    {
        device2.restart();
    }

    appendLog(
        QString("Restart requested: ESP32-%1")
            .arg(id));

    refreshDevices();
}

void DeviceMonitor::resetDevices()
{
    running = false;

    eventLog->clear();

    device1.restart();

    if (device2.isPowered())
    {
        device2.restart();
    }
    else
    {
        // Clear its counters while
        // preserving the OFF condition.

        device2.powerOn();
        device2.powerOff();
    }

    device1.setChannel(1);
    device2.setChannel(1);

    previousState1 = DeviceState::POWER_OFF;
    previousState2 = DeviceState::POWER_OFF;

    appendLog("Virtual devices reset.");

    refreshDevices();
}
