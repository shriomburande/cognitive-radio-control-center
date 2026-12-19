#ifndef HARDWAREPAGE_H
#define HARDWAREPAGE_H

#include <QWidget>
#include <QElapsedTimer>
#include <QSerialPort>
#include "hardwareprotocol.h"

class QLabel;
class QComboBox;
class QPushButton;
class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QTimer;
class QGroupBox;

class HardwarePage : public QWidget {
    Q_OBJECT
public:
    explicit HardwarePage(QWidget *parent = nullptr);
    ~HardwarePage() override;
signals:
    void hardwareModeChanged(bool enabled);
private:
    struct Device {
        char role = 'A';
        QSerialPort *port = nullptr;
        QComboBox *ports = nullptr;
        QPushButton *connectButton = nullptr, *sendButton = nullptr;
        QLabel *state = nullptr, *macLabel = nullptr, *stats = nullptr;
        QLineEdit *message = nullptr;
        HardwareProtocol::Framer framer;
        QByteArray mac;
        bool identified = false, radioReady = false, paired = false;
        qint64 lastHello = -1, lastStat = -1, lastInfo = -1;
        quint32 pending = 0;
        qint64 pendingSince = -1;
        HardwareProtocol::Frame telemetry;
    };
    Device devices[2];
    QCheckBox *mode = nullptr;
    QPushButton *refresh = nullptr, *pair = nullptr;
    QPlainTextEdit *history = nullptr;
    QTimer *timer = nullptr;
    QElapsedTimer clock;
    quint32 nextId = 0;
    QGroupBox *makeDevice(int index);
    void refreshPorts();
    void togglePort(int index);
    void disconnectPort(int index);
    void clearDevice(int index);
    void receive(int index);
    void handleFrame(int index, const HardwareProtocol::Frame &frame);
    void sendMessage(int index);
    void pairDevices();
    bool write(int index, const QByteArray &bytes);
    void tick();
    void updateControls();
    bool ready(const Device &d) const;
    void log(const QString &entry);
};

#endif
