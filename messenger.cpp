
#include "messenger.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTimer>
#include <QDateTime>
#include <QRandomGenerator>
#include <QtMath>

Messenger::Messenger(QWidget *parent)
    : QWidget(parent)
{
    setupGUI();
    updateControls();
}

void Messenger::setupGUI()
{
    QVBoxLayout *mainLayout =
        new QVBoxLayout(this);

    QLabel *title = new QLabel(
        "BIDIRECTIONAL WIRELESS MESSENGER");

    title->setAlignment(Qt::AlignCenter);

    title->setStyleSheet(
        "font-size:22px;"
        "font-weight:bold;"
        "color:#38bdf8;");

    mainLayout->addWidget(title);

    QLabel *mode = new QLabel(
        "SIMULATION MODE - Virtual RF Link");

    mode->setAlignment(Qt::AlignCenter);
    mode->setStyleSheet("color:#fbbf24;");

    mainLayout->addWidget(mode);

    linkLabel = new QLabel("Link stopped");

    linkLabel->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(linkLabel);

    QHBoxLayout *deviceLayout =
        new QHBoxLayout();

    mainLayout->addLayout(deviceLayout, 1);

    // ESP32 Device 1

    QGroupBox *device1 =
        new QGroupBox("ESP32 Device 1");

    QVBoxLayout *layout1 =
        new QVBoxLayout(device1);

    chat1 = new QPlainTextEdit();

    chat1->setReadOnly(true);
    chat1->setMaximumBlockCount(1000);

    input1 = new QLineEdit();

    input1->setPlaceholderText(
        "Enter message for Device 2");

    send1 = new QPushButton("SEND TO DEVICE 2");

    layout1->addWidget(chat1, 1);
    layout1->addWidget(input1);
    layout1->addWidget(send1);

    deviceLayout->addWidget(device1);

    // ESP32 Device 2

    QGroupBox *device2 =
        new QGroupBox("ESP32 Device 2");

    QVBoxLayout *layout2 =
        new QVBoxLayout(device2);

    chat2 = new QPlainTextEdit();

    chat2->setReadOnly(true);
    chat2->setMaximumBlockCount(1000);

    input2 = new QLineEdit();

    input2->setPlaceholderText(
        "Enter message for Device 1");

    send2 = new QPushButton("SEND TO DEVICE 1");

    layout2->addWidget(chat2, 1);
    layout2->addWidget(input2);
    layout2->addWidget(send2);

    deviceLayout->addWidget(device2);

    // Packet log

    mainLayout->addWidget(
        new QLabel("Packet Communication Log"));

    packetLog = new QPlainTextEdit();

    packetLog->setReadOnly(true);
    packetLog->setMaximumBlockCount(500);
    packetLog->setMaximumHeight(200);

    mainLayout->addWidget(packetLog);

    // Button connections

    connect(send1, &QPushButton::clicked,
            this, [this]()
            {
                sendMessage(1);
            });

    connect(send2, &QPushButton::clicked,
            this, [this]()
            {
                sendMessage(2);
            });

    connect(input1, &QLineEdit::returnPressed,
            this, [this]()
            {
                sendMessage(1);
            });

    connect(input2, &QLineEdit::returnPressed,
            this, [this]()
            {
                sendMessage(2);
            });

    setStyleSheet(R"(
        QLineEdit {
            background-color:#1e293b;
            border:1px solid #475569;
            border-radius:5px;
            padding:10px;
            color:white;
        }

        QPushButton {
            background-color:#2563eb;
            color:white;
            padding:10px;
            border-radius:5px;
        }

        QPushButton:disabled {
            background-color:#475569;
            color:#94a3b8;
        }

        QPlainTextEdit {
            background-color:#020617;
            color:#4ade80;
            border:1px solid #334155;
        }
    )");
}

void Messenger::setLinkConditions(
    int meters,
    bool power,
    bool signalDegraded)
{
    distance = qBound(1, meters, 100);

    receiverPower = power;

    degraded = signalDegraded;

    updateControls();
}

void Messenger::setRunning(bool enabled)
{
    if (running == enabled)
        return;

    running = enabled;

    if (!running)
    {
        for (const auto &message : pending)
        {
            appendChat(
                message.packet.source,
                QString("Message #%1 cancelled: link stopped.")
                    .arg(message.packet.messageId));
        }

        pending.clear();
    }

    updateControls();
}


void Messenger::updateControls()
{
    send1->setEnabled(running);

    send2->setEnabled(
        running &&
        receiverPower &&
        devicesAvailable);

    input1->setEnabled(running);

    input2->setEnabled(
        running &&
        receiverPower &&
        devicesAvailable);

    if (!running)
    {
        linkLabel->setText("LINK STOPPED");

        linkLabel->setStyleSheet(
            "color:#94a3b8;");
    }
    else if (!receiverPower)
    {
        linkLabel->setText(
            "DEVICE 2 POWER OFF");

        linkLabel->setStyleSheet(
            "color:#ef4444;");
    }
    else if (!devicesAvailable)
    {
        linkLabel->setText(
            "VIRTUAL DEVICE BOOTING");

        linkLabel->setStyleSheet(
            "color:#eab308;");
    }
    else if (degraded || channelQuality < 60)
    {
        linkLabel->setText(
            "DEGRADED SIGNAL");

        linkLabel->setStyleSheet(
            "color:#eab308;");
    }
    else
    {
        linkLabel->setText(
            "VIRTUAL LINK ACTIVE");

        linkLabel->setStyleSheet(
            "color:#22c55e;");
    }
}


void Messenger::sendMessage(int source)
{
    if (!running)
        return;

    if (source == 2 && !receiverPower)
        return;

    QLineEdit *input =
        source == 1 ? input1 : input2;

    QString text = input->text().trimmed();

    if (text.isEmpty())
        return;

    QByteArray payload = text.toUtf8();

    if (payload.size() > 200)
    {
        appendChat(
            source,
            "Error: Maximum message size is 200 bytes.");

        return;
    }

    if (pending.size() >= 20)
    {
        appendChat(
            source,
            "Message queue full. Please wait.");

        return;
    }

    RadioPacket packet;

    packet.messageId = nextMessageId++;
    packet.source = quint8(source);
    packet.destination = source == 1 ? 2 : 1;

    packet.type = PacketType::DATA;
    packet.payload = payload;

    packet.seal();

    PendingMessage message;

    message.packet = packet;

    pending.insert(packet.messageId, message);

    appendChat(
        source,
        QString("You [#%1]: %2")
            .arg(packet.messageId)
            .arg(text));

    input->clear();

    transmitPacket(packet.messageId);
}
void Messenger::setChannelQuality(int quality)
{
    channelQuality = qBound(0, quality, 100);

    updateControls();
}
void Messenger::setDevicesReady(bool ready)
{
    devicesAvailable = ready;

    updateControls();
}
bool Messenger::channelSuccessful() const
{
    if (!running ||
        !receiverPower ||
        !devicesAvailable)
    {
        return false;
    }

    double pathLoss =
        20.0 * qLn(double(distance)) / qLn(10.0);

    int rssi = qRound(-35.0 - pathLoss);

    if (degraded)
        rssi -= 20;

    double probability = 1.0;

    if (rssi < -65)
    {
        probability =
            1.0 - (-rssi - 65) * 0.03;
    }

    probability = qBound(0.0, probability, 1.0);
    probability *= double(channelQuality) / 100.0;

    return QRandomGenerator::global()
               ->generateDouble() < probability;
}

void Messenger::transmitPacket(quint32 id)
{
    if (!running || !pending.contains(id))
        return;

    pending[id].attempts++;

    int attempt = pending[id].attempts;

    RadioPacket packet = pending[id].packet;

    appendLog(
        QString("TX: Device %1 -> Device %2 | "
                "DATA #%3 | Attempt %4")
            .arg(packet.source)
            .arg(packet.destination)
            .arg(id)
            .arg(attempt));

    // Simulate transmission delay.

    QTimer::singleShot(
        100, this,
        [this, packet]()
        {
            if (!pending.contains(packet.messageId))
                return;

            if (!channelSuccessful())
            {
                appendLog(
                    QString("DATA #%1 lost in virtual channel")
                        .arg(packet.messageId));

                return;
            }

            RadioPacket received = packet;

            // Occasionally simulate corrupted payload
            // when signal degradation is enabled.

            if (degraded &&
                !received.payload.isEmpty() &&
                QRandomGenerator::global()
                        ->bounded(100) < 10)
            {
                received.payload[0] =
                    char(received.payload.at(0) ^ 0x01);
            }

            receivePacket(received);
        });

    // Wait for acknowledgement.

    QTimer::singleShot(
        1000, this,
        [this, id, attempt]()
        {
            handleTimeout(id, attempt);
        });
}

void Messenger::receivePacket(RadioPacket packet)
{
    if (!running || !receiverPower)
        return;

    if (!packet.isValid())
    {
        appendLog(
            QString("RX: CRC FAILED for DATA #%1")
                .arg(packet.messageId));

        return;
    }

    if (packet.type != PacketType::DATA)
        return;

    appendLog(
        QString("RX: CRC PASSED for DATA #%1")
            .arg(packet.messageId));

    // Prevent duplicate message delivery.

    if (!deliveredMessages.contains(
            packet.messageId))
    {
        deliveredMessages.insert(
            packet.messageId);

        appendChat(
            packet.destination,
            QString("Device %1 [#%2]: %3")
                .arg(packet.source)
                .arg(packet.messageId)
                .arg(QString::fromUtf8(
                    packet.payload)));
    }
    else
    {
        appendLog(
            QString("Duplicate DATA #%1 ignored")
                .arg(packet.messageId));
    }

    // Generate acknowledgement packet.

    RadioPacket ack;

    ack.messageId = packet.messageId;
    ack.source = packet.destination;
    ack.destination = packet.source;

    ack.type = PacketType::ACK;

    ack.seal();

    QTimer::singleShot(
        100, this,
        [this, ack]()
        {
            if (!pending.contains(ack.messageId))
                return;

            if (channelSuccessful())
            {
                receiveACK(ack);
            }
            else
            {
                appendLog(
                    QString("ACK #%1 lost")
                        .arg(ack.messageId));
            }
        });
}

void Messenger::receiveACK(RadioPacket packet)
{
    if (!packet.isValid())
        return;

    if (packet.type != PacketType::ACK)
        return;

    if (!pending.contains(packet.messageId))
        return;

    RadioPacket original =
        pending.value(packet.messageId).packet;

    if (packet.source != original.destination ||
        packet.destination != original.source)
        return;

    appendLog(
        QString("ACK #%1 received successfully")
            .arg(packet.messageId));

    appendChat(
        original.source,
        QString("Message #%1: DELIVERED")
            .arg(packet.messageId));

    pending.remove(packet.messageId);
}

void Messenger::handleTimeout(
    quint32 id,
    int attempt)
{
    if (!pending.contains(id))
        return;

    if (pending.value(id).attempts != attempt)
        return;

    appendLog(
        QString("ACK timeout for message #%1")
            .arg(id));

    // Maximum 3 attempts:
    // Initial transmission + 2 retries.

    if (attempt < 3 && running)
    {
        appendLog(
            QString("Retrying message #%1")
                .arg(id));

        transmitPacket(id);
    }
    else
    {
        int source =
            pending.value(id).packet.source;

        appendChat(
            source,
            QString("Message #%1: DELIVERY UNCONFIRMED")
                .arg(id));

        pending.remove(id);
    }
}


void Messenger::appendChat(
    int device,
    const QString &message)
{
    QPlainTextEdit *chat =
        device == 1 ? chat1 : chat2;

    QString time =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss");

    chat->appendPlainText(
        "[" + time + "] " + message);

    emit chatEvent(device, message);
}


void Messenger::appendLog(
    const QString &message)
{
    QString time =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss");

    packetLog->appendPlainText(
        "[" + time + "] " + message);
}

void Messenger::resetMessenger()
{
    pending.clear();
    deliveredMessages.clear();

    chat1->clear();
    chat2->clear();
    packetLog->clear();

    input1->clear();
    input2->clear();

    // Do not reuse message IDs because
    // previous timer callbacks may still exist.

    running = false;

    updateControls();

    appendLog("Messenger reset.");
}
