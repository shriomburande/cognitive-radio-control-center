#include "hardwarepage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QGroupBox>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSerialPortInfo>
#include <QTimer>
#include <QVBoxLayout>

HardwarePage::HardwarePage(QWidget *parent) : QWidget(parent) {
    clock.start();
    nextId = QRandomGenerator::global()->generate();
    auto *layout = new QVBoxLayout(this);
    auto *heading = new QLabel("ESP32 hardware interface", this);
    QFont headingFont = heading->font();
    headingFont.setPointSize(16); headingFont.setBold(true);
    heading->setFont(headingFont);
    layout->addWidget(heading);
    mode = new QCheckBox("Enable hardware mode (stop simulation)", this);
    layout->addWidget(mode);
    auto *notice = new QLabel(
        "Simulation is the default. Connect two Step 9 ESP32 boards at 115200 baud. "
        "No hardware readings are generated when boards are disconnected.", this);
    notice->setWordWrap(true); layout->addWidget(notice);
    auto *bar = new QHBoxLayout;
    refresh = new QPushButton("Refresh COM ports", this);
    pair = new QPushButton("Pair A and B", this);
    auto *test = new QPushButton("Offline protocol self-test", this);
    bar->addWidget(refresh); bar->addWidget(pair); bar->addWidget(test);
    bar->addStretch(); layout->addLayout(bar);
    auto *panels = new QHBoxLayout;
    panels->addWidget(makeDevice(0), 1);
    panels->addWidget(makeDevice(1), 1);
    layout->addLayout(panels);
    layout->addWidget(new QLabel("Hardware communication log", this));
    history = new QPlainTextEdit(this);
    history->setReadOnly(true); history->setMaximumBlockCount(1000);
    layout->addWidget(history, 1);
    connect(refresh, &QPushButton::clicked, this, &HardwarePage::refreshPorts);
    connect(pair, &QPushButton::clicked, this, &HardwarePage::pairDevices);
    connect(test, &QPushButton::clicked, this, [this] {
        QString result;
        const bool ok = HardwareProtocol::selfTest(result);
        log(QString("OFFLINE TEST [%1] %2").arg(ok ? "PASS" : "FAIL", result));
    });
    connect(mode, &QCheckBox::toggled, this, [this](bool enabled) {
        if (enabled) {
            emit hardwareModeChanged(true);
            refreshPorts();
        } else {
            disconnectPort(0); disconnectPort(1);
            emit hardwareModeChanged(false);
        }
        log(enabled ? "Hardware mode enabled; simulation stopped."
                    : "Simulation mode enabled; USB ports closed.");
        updateControls();
    });
    timer = new QTimer(this);
    timer->setInterval(250);
    connect(timer, &QTimer::timeout, this, &HardwarePage::tick);
    timer->start();
    refreshPorts();
    updateControls();
}

HardwarePage::~HardwarePage() {
    if (timer) timer->stop();
    for (Device &d : devices) {
        if (d.port) {
            QObject::disconnect(d.port, nullptr, this, nullptr);
            if (d.port->isOpen()) d.port->close();
        }
    }
}

QGroupBox *HardwarePage::makeDevice(int index) {
    Device &d = devices[index];
    d.role = index == 0 ? 'A' : 'B';
    auto *group = new QGroupBox(index == 0 ? "Physical ESP32 A" : "Physical ESP32 B", this);
    auto *layout = new QVBoxLayout(group);
    auto *row = new QHBoxLayout;
    d.port = new QSerialPort(this);
    d.ports = new QComboBox(group);
    d.connectButton = new QPushButton("Connect", group);
    row->addWidget(d.ports, 1); row->addWidget(d.connectButton);
    layout->addLayout(row);
    d.state = new QLabel("USB disconnected", group);
    d.macLabel = new QLabel("Station MAC: --", group);
    d.stats = new QLabel("RSSI: --   PDR: --   PLR: --\nProbes: --   ACKs: --   RX: --", group);
    d.state->setWordWrap(true); d.stats->setWordWrap(true);
    layout->addWidget(d.state); layout->addWidget(d.macLabel); layout->addWidget(d.stats);
    d.message = new QLineEdit(group);
    d.message->setPlaceholderText("Message (max 200 UTF-8 bytes)");
    d.message->setMaxLength(200);
    d.sendButton = new QPushButton(index == 0 ? "Send A to B" : "Send B to A", group);
    layout->addWidget(d.message); layout->addWidget(d.sendButton);
    connect(d.connectButton, &QPushButton::clicked, this, [this,index] { togglePort(index); });
    connect(d.sendButton, &QPushButton::clicked, this, [this,index] { sendMessage(index); });
    connect(d.message, &QLineEdit::returnPressed, this, [this,index] { sendMessage(index); });
    connect(d.port, &QSerialPort::readyRead, this, [this,index] { receive(index); });
    connect(d.port, &QSerialPort::errorOccurred, this, [this,index](QSerialPort::SerialPortError e) {
        if (!devices[index].port->isOpen()) return;
        if (e == QSerialPort::ResourceError || e == QSerialPort::DeviceNotFoundError ||
            e == QSerialPort::ReadError || e == QSerialPort::WriteError ||
            e == QSerialPort::PermissionError) {
            log(QString("USB error %1: %2").arg(QChar(devices[index].role)).arg(devices[index].port->errorString()));
            disconnectPort(index);
        }
    });
    return group;
}

void HardwarePage::refreshPorts() {
    const auto ports = QSerialPortInfo::availablePorts();
    for (Device &d : devices) {
        if (d.port->isOpen()) continue;
        const QString old = d.ports->currentData().toString();
        d.ports->clear();
        d.ports->addItem("Select port", QString());
        for (const auto &info : ports)
            d.ports->addItem(info.portName() + "  " + info.description(), info.portName());
        const int pos = d.ports->findData(old);
        if (pos >= 0) d.ports->setCurrentIndex(pos);
    }
    updateControls();
}

void HardwarePage::clearDevice(int index) {
    auto &d = devices[index];
    d.framer.clear(); d.mac.clear();
    d.identified = d.radioReady = d.paired = false;
    d.lastHello = d.lastStat = d.lastInfo = -1;
    d.pending = 0; d.pendingSince = -1; d.telemetry = {};
}
void HardwarePage::disconnectPort(int index) {
    auto &d = devices[index];
    if (d.pending) log(QString("%1 message #%2: outcome unknown (USB closed)").arg(QChar(d.role)).arg(d.pending));
    if (d.port->isOpen()) {
        d.port->close();
        log(QString("USB %1 disconnected.").arg(QChar(d.role)));
    }
    clearDevice(index);
    updateControls();
}
void HardwarePage::togglePort(int index) {
    Device &d = devices[index];
    if (d.port->isOpen()) { disconnectPort(index); return; }
    if (!mode->isChecked()) return;
    const QString name = d.ports->currentData().toString();
    if (name.isEmpty()) { log("Select a COM port first."); return; }
    const auto &other = devices[1-index];
    if (other.port->isOpen() && other.port->portName() == name) {
        log("A and B must use different USB serial ports."); return;
    }
    clearDevice(index);
    d.port->setPortName(name);
    if (!d.port->open(QIODevice::ReadWrite)) {
        log("Open failed: " + d.port->errorString()); return;
    }
    if (!d.port->setBaudRate(QSerialPort::Baud115200) ||
        !d.port->setDataBits(QSerialPort::Data8) ||
        !d.port->setParity(QSerialPort::NoParity) ||
        !d.port->setStopBits(QSerialPort::OneStop) ||
        !d.port->setFlowControl(QSerialPort::NoFlowControl)) {
        log("Serial configuration failed: " + d.port->errorString());
        disconnectPort(index); return;
    }
    log(QString("USB %1 open on %2; waiting for Step 9 firmware.").arg(QString(QChar(d.role)), name));
    write(index, "INFO\n");
    d.lastInfo = clock.elapsed();
    updateControls();
}

bool HardwarePage::write(int index, const QByteArray &bytes) {
    auto &d = devices[index];
    if (!mode->isChecked() || !d.port->isOpen() || bytes.isEmpty()) return false;
    // Avoid unbounded buffering and never claim an ESP-NOW ACK from a USB write.
    if (d.port->bytesToWrite() > 2048 || d.port->write(bytes) != bytes.size()) {
        log("Serial write failed or buffer busy.");
        disconnectPort(index);
        return false;
    }
    return true;
}

void HardwarePage::receive(int index) {
    auto &d = devices[index];
    const auto lines = d.framer.feed(d.port->readAll());
    for (const auto &line : lines) {
        HardwareProtocol::Frame f;
        if (!HardwareProtocol::parse(line, f)) continue;
        if (f.role.at(0) != d.role) {
            if (f.type == "HELLO") {
                log(QString("Wrong firmware role on panel %1. Swap ports or upload the correct role.").arg(QChar(d.role)));
                disconnectPort(index); return;
            }
            continue;
        }
        handleFrame(index, f);
    }
    updateControls();
}
void HardwarePage::handleFrame(int index, const HardwareProtocol::Frame &f) {
    Device &d = devices[index];
    if (f.type == "HELLO") {
        if (!d.identified || d.mac != f.mac || d.radioReady != f.radioReady) {
            if (d.pending) log("Previous message outcome unknown after device identification changed.");
            d.paired = false; d.lastStat = -1; d.pending = 0;
            log(QString("ESP32 %1 identified: %2").arg(QString(QChar(d.role)), QString::fromLatin1(f.mac)));
        }
        d.identified = true; d.mac = f.mac; d.radioReady = f.radioReady;
        d.lastHello = clock.elapsed();
        return;
    }
    if (!d.identified) return;
    if (f.type == "STAT") {
        d.telemetry = f; d.paired = f.paired;
        d.lastStat = clock.elapsed();
    } else if (f.type == "PAIR") {
        log(QString("ESP32 %1 pairing: %2").arg(QString(QChar(d.role)), QString::fromLatin1(f.status)));
        // Wait for STAT before presenting confirmed current state.
    } else if (f.type == "RX") {
        log(QString("Received at %1 [#%2]: %3").arg(QChar(d.role)).arg(f.id).arg(QString::fromUtf8(f.payload)));
    } else if (f.type == "TX") {
        if (d.pending == f.id) { d.pending = 0; d.pendingSince = -1; }
        log(QString("ESP32 %1 message #%2: %3").arg(QChar(d.role)).arg(f.id).arg(QString::fromLatin1(f.status)));
    } else if (f.type == "ERR") {
        log(QString("ESP32 %1: %2").arg(QString(QChar(d.role)), QString::fromLatin1(f.status)));
    }
}

bool HardwarePage::ready(const Device &d) const {
    return mode->isChecked() && d.port->isOpen() && d.identified && d.radioReady &&
           d.lastHello >= 0 && clock.elapsed() - d.lastHello < 4500;
}
void HardwarePage::pairDevices() {
    if (!ready(devices[0]) || !ready(devices[1]) || devices[0].mac == devices[1].mac) return;
    if (devices[0].pending || devices[1].pending) return;
    // These are actual station MACs reported by the respective boards.
    const bool a = write(0, QByteArray("PAIR,") + devices[1].mac + '\n');
    const bool b = write(1, QByteArray("PAIR,") + devices[0].mac + '\n');
    if (a && b) log("Pair commands sent; wait for confirmed telemetry.");
}
void HardwarePage::sendMessage(int index) {
    Device &d = devices[index];
    if (!d.sendButton->isEnabled()) return;
    const QByteArray utf8 = d.message->text().toUtf8();
    if (utf8.isEmpty() || utf8.size() > HardwareProtocol::MaxMessage) {
        log("Message must contain 1–200 UTF-8 bytes."); return;
    }
    if (++nextId == 0) ++nextId;
    const quint32 id = nextId;
    if (write(index, HardwareProtocol::sendCommand(id, utf8))) {
        d.pending = id; d.pendingSince = clock.elapsed();
        log(QString("Submitted to ESP32 %1 [#%2]: %3").arg(QChar(d.role)).arg(id).arg(d.message->text()));
        d.message->clear();
    }
    updateControls();
}
void HardwarePage::tick() {
    for (int i = 0; i < 2; ++i) {
        Device &d = devices[i];
        const auto now = clock.elapsed();
        if (!d.port->isOpen()) continue;
        if (d.lastInfo < 0 || now - d.lastInfo >= 1500) {
            d.lastInfo = now;
            write(i, "INFO\n");
        }
        if (d.pending && now - d.pendingSince >= 3500) {
            log(QString("ESP32 %1 message #%2: no result from firmware; outcome unknown.")
                .arg(QChar(d.role)).arg(d.pending));
            d.pending = 0; d.pendingSince = -1;
        }
    }
    updateControls();
}
void HardwarePage::updateControls() {
    if (!mode) return;
    const bool enabled = mode->isChecked();
    for (Device &d : devices) {
        if (!d.port || !d.state) continue;
        const bool open = d.port->isOpen();
        const bool fresh = ready(d) && d.lastStat >= 0 && clock.elapsed() - d.lastStat < 3500;
        d.ports->setEnabled(enabled && !open);
        d.connectButton->setEnabled(enabled);
        d.connectButton->setText(open ? "Disconnect" : "Connect");
        d.macLabel->setText(d.identified ? "Station MAC: " + QString::fromLatin1(d.mac) : "Station MAC: --");
        if (!open) d.state->setText("USB disconnected");
        else if (!d.identified) d.state->setText("USB open — waiting for firmware");
        else if (!d.radioReady) d.state->setText("USB open — radio initialization failed");
        else if (!fresh) d.state->setText("USB open — telemetry unavailable / stale");
        else if (!d.paired) d.state->setText("USB open — not paired");
        else d.state->setText(d.telemetry.active ? "USB open — RF link active" : "USB open — RF link inactive");
        if (!fresh) d.stats->setText("RSSI: --   PDR: --   PLR: --\nProbes: --   ACKs: --   RX: --");
        else {
            const auto &f = d.telemetry;
            const QString rssi = f.rssiValid ? QString::number(f.rssi) + " dBm" : "--";
            const double pdr = f.sent ? 100.0 * f.ack / f.sent : 0.0;
            d.stats->setText(QString("RSSI: %1   PDR: %2   PLR: %3\nProbes: %4   ACKs: %5   RX probes: %6")
                .arg(rssi, f.sent ? QString::number(pdr,'f',1) + "%" : "--",
                     f.sent ? QString::number(100.0-pdr,'f',1) + "%" : "--")
                .arg(f.sent).arg(f.ack).arg(f.received));
        }
        d.sendButton->setEnabled(fresh && d.paired && !d.pending);
        d.message->setEnabled(enabled);
    }
    refresh->setEnabled(enabled);
    pair->setEnabled(ready(devices[0]) && ready(devices[1]) &&
                     devices[0].mac != devices[1].mac && !devices[0].pending && !devices[1].pending);
}
void HardwarePage::log(const QString &entry) {
    history->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + entry);
}
