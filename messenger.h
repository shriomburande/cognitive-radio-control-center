
#ifndef MESSENGER_H
#define MESSENGER_H

#include <QWidget>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QHash>
#include <QSet>

#include "packet.h"

class Messenger : public QWidget
{
    Q_OBJECT

public:
    explicit Messenger(QWidget *parent = nullptr);

    void setLinkConditions(
        int distance,
        bool receiverPower,
        bool degraded);

    void setRunning(bool running);
    void setChannelQuality(int quality);
    void setDevicesReady(bool ready);

    void resetMessenger();
signals:
    void chatEvent(
        int device,
        const QString &entry);

private:
    struct PendingMessage
    {
        RadioPacket packet;
        int attempts = 0;
    };

    QLineEdit *input1;
    QLineEdit *input2;

    QPlainTextEdit *chat1;
    QPlainTextEdit *chat2;

    QPlainTextEdit *packetLog;

    QPushButton *send1;
    QPushButton *send2;

    QLabel *linkLabel;

    quint32 nextMessageId = 1;

    int distance = 5;
    int channelQuality = 95;
    bool devicesAvailable = false;

    bool receiverPower = true;
    bool degraded = false;
    bool running = false;

    QHash<quint32, PendingMessage> pending;

    QSet<quint32> deliveredMessages;

    void setupGUI();

    void sendMessage(int source);

    void transmitPacket(quint32 id);

    void receivePacket(RadioPacket packet);

    void receiveACK(RadioPacket packet);

    void handleTimeout(
        quint32 id,
        int attempt);

    bool channelSuccessful() const;

    void appendChat(
        int device,
        const QString &message);

    void appendLog(const QString &message);

    void updateControls();
};

#endif
