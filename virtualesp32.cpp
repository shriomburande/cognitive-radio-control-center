
#include "virtualesp32.h"

VirtualESP32::VirtualESP32(int deviceId)
    : id(deviceId)
{
    gpio.fill(false);

    updateGPIO();
}

void VirtualESP32::powerOn()
{
    if (powered)
        return;

    powered = true;

    successCount = 0;
    failureCount = 0;
    goodPackets = 0;

    rssi = -110;

    gpio.fill(false);

    // Virtual INPUT_PULLUP button.
    gpio[BUTTON_PIN] = true;

    uptimeTimer.start();

    bootTimer.start();

    lastSuccessTimer.invalidate();

    changeState(DeviceState::BOOTING);
}

void VirtualESP32::powerOff()
{
    powered = false;

    gpio.fill(false);

    uptimeTimer.invalidate();

    bootTimer.invalidate();

    lastSuccessTimer.invalidate();

    goodPackets = 0;

    rssi = -110;

    changeState(DeviceState::POWER_OFF);
}

void VirtualESP32::restart()
{
    powerOff();

    powerOn();
}

void VirtualESP32::tick(
    bool communicationRunning)
{
    if (!powered)
        return;

    // Firmware initialization.

    if (currentState == DeviceState::BOOTING)
    {
        if (bootTimer.elapsed() >= BOOT_TIME_MS)
        {
            changeState(DeviceState::IDLE);

            lastSuccessTimer.start();
        }

        return;
    }

    // Communication intentionally stopped.

    if (!communicationRunning)
    {
        goodPackets = 0;

        lastSuccessTimer.invalidate();

        changeState(DeviceState::IDLE);

        return;
    }

    if (!lastSuccessTimer.isValid())
    {
        lastSuccessTimer.start();
    }

    // Communication watchdog.

    if (lastSuccessTimer.elapsed() >= TIMEOUT_MS)
    {
        goodPackets = 0;

        changeState(DeviceState::LINK_FAILURE);
    }
}

void VirtualESP32::recordPacket(
    bool successful,
    int signalStrength,
    int quality)
{
    if (!isReady())
        return;

    rssi = signalStrength;

    if (!successful)
    {
        failureCount++;

        goodPackets = 0;

        if (currentState !=
            DeviceState::LINK_FAILURE)
        {
            changeState(DeviceState::DEGRADED);
        }

        return;
    }

    successCount++;

    lastSuccessTimer.start();

    bool healthy =
        signalStrength >= -65 &&
        quality >= 60;

    if (!healthy)
    {
        goodPackets = 0;

        if (currentState ==
                DeviceState::LINK_FAILURE ||
            currentState ==
                DeviceState::RECOVERY)
        {
            changeState(DeviceState::RECOVERY);
        }
        else
        {
            changeState(DeviceState::DEGRADED);
        }

        return;
    }

    if (currentState ==
            DeviceState::LINK_FAILURE ||
        currentState ==
            DeviceState::RECOVERY ||
        currentState ==
            DeviceState::DEGRADED)
    {
        goodPackets++;

        if (goodPackets >= RECOVERY_PACKETS)
        {
            goodPackets = 0;

            changeState(
                DeviceState::CONNECTED);
        }
        else
        {
            changeState(
                DeviceState::RECOVERY);
        }

        return;
    }

    goodPackets = 0;

    changeState(DeviceState::CONNECTED);
}

void VirtualESP32::setChannel(int value)
{
    channel = qBound(1, value, 13);
}

void VirtualESP32::digitalWrite(
    int pin,
    bool value)
{
    if (!powered)
        return;

    // Only the modeled output pins
    // are writable.

    if (pin == GREEN_LED ||
        pin == YELLOW_LED ||
        pin == RED_LED)
    {
        gpio[pin] = value;
    }
}

bool VirtualESP32::digitalRead(int pin) const
{
    if (pin < 0 ||
        pin >= int(gpio.size()))
    {
        return false;
    }

    return gpio[pin];
}

void VirtualESP32::changeState(
    DeviceState newState)
{
    currentState = newState;

    updateGPIO();
}

void VirtualESP32::updateGPIO()
{
    gpio[GREEN_LED] = false;
    gpio[YELLOW_LED] = false;
    gpio[RED_LED] = false;

    if (!powered)
        return;

    switch (currentState)
    {
    case DeviceState::CONNECTED:

        digitalWrite(GREEN_LED, true);
        break;

    case DeviceState::BOOTING:
    case DeviceState::IDLE:
    case DeviceState::DEGRADED:
    case DeviceState::RECOVERY:

        digitalWrite(YELLOW_LED, true);
        break;

    case DeviceState::LINK_FAILURE:

        digitalWrite(RED_LED, true);
        break;

    case DeviceState::POWER_OFF:

        break;
    }
}

bool VirtualESP32::isReady() const
{
    return powered &&
           currentState != DeviceState::BOOTING;
}

bool VirtualESP32::isPowered() const
{
    return powered;
}

int VirtualESP32::deviceId() const
{
    return id;
}

int VirtualESP32::currentChannel() const
{
    return channel;
}

int VirtualESP32::frequency() const
{
    return 2407 + 5 * channel;
}

int VirtualESP32::currentRSSI() const
{
    return rssi;
}

quint64 VirtualESP32::successfulPackets() const
{
    return successCount;
}

quint64 VirtualESP32::failedPackets() const
{
    return failureCount;
}

quint64 VirtualESP32::uptimeSeconds() const
{
    if (!powered || !uptimeTimer.isValid())
        return 0;

    return quint64(
        uptimeTimer.elapsed() / 1000);
}

DeviceState VirtualESP32::state() const
{
    return currentState;
}

QString VirtualESP32::stateName() const
{
    switch (currentState)
    {
    case DeviceState::POWER_OFF:
        return "POWER OFF";

    case DeviceState::BOOTING:
        return "BOOTING";

    case DeviceState::IDLE:
        return "IDLE";

    case DeviceState::CONNECTED:
        return "CONNECTED";

    case DeviceState::DEGRADED:
        return "DEGRADED";

    case DeviceState::LINK_FAILURE:
        return "LINK FAILURE";

    case DeviceState::RECOVERY:
        return "RECOVERY";
    }

    return "UNKNOWN";
}
