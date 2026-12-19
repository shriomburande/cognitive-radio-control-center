#ifndef HARDWAREPROTOCOL_H
#define HARDWAREPROTOCOL_H

#include <QByteArray>
#include <QString>
#include <QList>

namespace HardwareProtocol {
constexpr int MaxLine = 512;
constexpr int MaxMessage = 200;
struct Frame {
    QByteArray type, role, mac, status, payload;
    bool radioReady = false, paired = false, active = false;
    bool rssiValid = false;
    int rssi = 0;
    quint32 sent = 0, ack = 0, received = 0, id = 0;
};
// Parses only Step 9 frames; never interprets serial boot chatter as telemetry.
bool parse(const QByteArray &line, Frame &frame);
QByteArray sendCommand(quint32 id, const QByteArray &utf8);
bool validMac(const QByteArray &mac);

class Framer {
public:
    QList<QByteArray> feed(const QByteArray &data);
    void clear() { buffer.clear(); dropping = false; }
private:
    QByteArray buffer;
    bool dropping = false;
};
bool selfTest(QString &detail);
}
#endif
