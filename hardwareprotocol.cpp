#include "hardwareprotocol.h"

namespace HardwareProtocol {
static bool hexDigit(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}
bool validMac(const QByteArray &mac) {
    if (mac.size() != 12) return false;
    for (char c : mac) if (!hexDigit(c)) return false;
    const QByteArray bytes = QByteArray::fromHex(mac);
    return bytes != QByteArray(6, '\0') && !(quint8(bytes.at(0)) & 1);
}
static bool number(const QByteArray &s, quint32 &value) {
    if (s.isEmpty() || s.size() > 10) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    bool ok = false;
    value = s.toUInt(&ok);
    return ok;
}
static bool bit(const QByteArray &s, bool &v) {
    if (s != "0" && s != "1") return false;
    v = s == "1"; return true;
}
bool parse(const QByteArray &line, Frame &frame) {
    if (line.isEmpty() || line.size() > MaxLine) return false;
    const auto f = line.split(',');
    if (f.size() < 4 || f[1] != "1" || (f[2] != "A" && f[2] != "B")) return false;
    Frame p;
    p.type = f[0]; p.role = f[2];
    if (p.type == "HELLO") {
        if (f.size() != 5 || !validMac(f[3]) || !bit(f[4], p.radioReady)) return false;
        p.mac = f[3].toUpper();
    } else if (p.type == "STAT") {
        if (f.size() != 9 || !bit(f[3], p.paired) || !number(f[4], p.sent) ||
            !number(f[5], p.ack) || p.ack > p.sent ||
            !number(f[6], p.received) || !bit(f[8], p.active)) return false;
        if (f[7] != "NA") {
            bool ok = false;
            p.rssi = f[7].toInt(&ok);
            if (!ok || p.rssi < -127 || p.rssi > 0 || !p.active) return false;
            p.rssiValid = true;
        }
        if (p.active && !p.paired) return false;
    } else if (p.type == "RX") {
        if (f.size() != 5 || !number(f[3], p.id) || p.id == 0 ||
            f[4].isEmpty() || f[4].size() > 2 * MaxMessage || f[4].size() % 2) return false;
        for (char c : f[4]) if (!hexDigit(c)) return false;
        p.payload = QByteArray::fromHex(f[4]);
    } else if (p.type == "TX") {
        if (f.size() != 5 || !number(f[3], p.id) || p.id == 0) return false;
        p.status = f[4];
        if (p.status != "ACKED" && p.status != "TIMEOUT" && p.status != "ERROR" &&
            p.status != "BUSY" && p.status != "NOT_PAIRED") return false;
    } else if (p.type == "PAIR" || p.type == "ERR") {
        if (f.size() != 4 || f[3].isEmpty() || f[3].size() > 60) return false;
        p.status = f[3];
        if (p.type == "PAIR" && p.status != "OK" && p.status != "ERROR") return false;
    } else return false;
    frame = p;
    return true;
}
QByteArray sendCommand(quint32 id, const QByteArray &utf8) {
    if (!id || utf8.isEmpty() || utf8.size() > MaxMessage) return {};
    return QByteArray("SEND,") + QByteArray::number(id) + ',' + utf8.toHex() + '\n';
}
QList<QByteArray> Framer::feed(const QByteArray &data) {
    QList<QByteArray> result;
    for (char ch : data) {
        if (ch == '\n') {
            if (!dropping) {
                if (buffer.endsWith('\r')) buffer.chop(1);
                if (!buffer.isEmpty()) result.append(buffer);
            }
            clear();
        } else if (!dropping) {
            if (buffer.size() >= MaxLine) { buffer.clear(); dropping = true; }
            else buffer += ch;
        }
    }
    return result;
}
bool selfTest(QString &detail) {
    Frame f;
    Framer fr;
    const auto a = fr.feed("HELLO,1,A,");
    const auto b = fr.feed("020000000001,1\r\nSTAT,1,A,1,10,9,8,-65,1\n");
    if (!a.isEmpty() || b.size() != 2 || !parse(b[0], f) || f.mac != "020000000001" ||
        !f.radioReady || !parse(b[1], f) || f.ack != 9 || f.rssi != -65) {
        detail = "Failed framing/telemetry"; return false;
    }
    if (parse("STAT,1,A,1,3,4,0,-65,1", f) ||
        parse("STAT,1,A,0,0,0,0,-65,1", f) ||
        parse("RX,1,A,9,zz", f) ||
        parse("RX,1,A,9,abc", f) ||
        parse("METRIC,-70,90,10,0", f) ||
        parse("HELLO,1,A,FFFFFFFFFFFF,1", f)) {
        detail = "Failed invalid-frame rejection"; return false;
    }
    auto c = fr.feed(QByteArray(600, 'x') + "\nRX,1,B,9,48656c6c6f2c0a\n");
    if (c.size() != 1 || !parse(c[0], f) || f.payload != "Hello,\n" ||
        sendCommand(9, QByteArray("A,B\n")) != "SEND,9,412c420a\n" ||
        !sendCommand(9, QByteArray(201, 'x')).isEmpty() ||
        !parse("TX,1,A,9,ACKED", f) || f.status != "ACKED" ||
        !parse("STAT,1,A,0,0,0,0,NA,0", f) || f.rssiValid) {
        detail = "Failed encoding, message or resynchronization"; return false;
    }
    detail = "PASS: framing, telemetry, message encoding, size limit, malformed frames, ACK parsing.";
    return true;
}
}
