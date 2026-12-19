
#ifndef VIRTUALESP32_H
#define VIRTUALESP32_H

#include <QString>
#include <QElapsedTimer>
#include <QtGlobal>

#include <array>

enum class DeviceState
{
    POWER_OFF,
    BOOTING,
    IDLE,
    CONNECTED,
    DEGRADED,
    LINK_FAILURE,
    RECOVERY
};

class VirtualESP32
{
public:
    explicit VirtualESP32(int id);

    void powerOn();
    void powerOff();
    void restart();

    void tick(bool communicationRunning);

    void recordPacket(
        bool successful,
        int rssi,
        int quality);

    void setChannel(int channel);

    void digitalWrite(int pin, bool value);

    bool digitalRead(int pin) const;

    bool isReady() const;

    bool isPowered() const;

    int deviceId() const;

    int currentChannel() const;

    int frequency() const;

    int currentRSSI() const;

    quint64 successfulPackets() const;

    quint64 failedPackets() const;

    quint64 uptimeSeconds() const;

    DeviceState state() const;

    QString stateName() const;

private:
    static constexpr int GREEN_LED = 25;
    static constexpr int YELLOW_LED = 26;
    static constexpr int RED_LED = 27;
    static constexpr int BUTTON_PIN = 32;

    static constexpr int BOOT_TIME_MS = 1000;
    static constexpr int TIMEOUT_MS = 3000;
    static constexpr int RECOVERY_PACKETS = 3;

    int id;

    bool powered = false;

    DeviceState currentState =
        DeviceState::POWER_OFF;

    std::array<bool, 40> gpio{};

    QElapsedTimer uptimeTimer;
    QElapsedTimer bootTimer;
    QElapsedTimer lastSuccessTimer;

    quint64 successCount = 0;
    quint64 failureCount = 0;

    int goodPackets = 0;

    int channel = 1;

    int rssi = -110;

    void changeState(DeviceState newState);

    void updateGPIO();
};

#endif
