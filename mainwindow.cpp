
#include "mainwindow.h"
#include "hardwarepage.h"
#include <QTabWidget>

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    engine = new SimulationEngine(this);

    setupGUI();
    setupConnections();

    engine->reset();
}

MainWindow::~MainWindow()
{
    engine->stop();
}

void MainWindow::setupGUI()
{
    setWindowTitle(
        "Cognitive Radio Control Center");

    resize(1100, 800);


    QTabWidget *tabs = new QTabWidget(this);

    setCentralWidget(tabs);

    QWidget *central = new QWidget();

    tabs->addTab(central, "Dashboard");

    graphs = new LiveGraphs(tabs);

    tabs->addTab(graphs, "Live Graphs");
    messenger = new Messenger(tabs);

    tabs->addTab(messenger, "Messenger");
    channelMonitor = new ChannelMonitor(tabs);

    tabs->addTab(
        channelMonitor,
        "Channel Monitor");

    deviceMonitor = new DeviceMonitor(tabs);

    tabs->addTab(
        deviceMonitor,
        "Embedded Devices");
    analysisPage = new AnalysisPage(tabs);

    tabs->addTab(
        analysisPage,
        "Intelligent Analysis");

    reportsPage = new ReportsPage(tabs);

    tabs->addTab(
        reportsPage,
        "Reports");
    auto *hardwarePage = new HardwarePage(tabs);

    const int hardwareIndex =
        tabs->addTab(hardwarePage, "Hardware");

    connect(
        hardwarePage,
        &HardwarePage::hardwareModeChanged,
        this,
        [this, tabs, hardwareIndex](bool enabled) {

            if (enabled) {
                engine->stop();
                tabs->setCurrentIndex(hardwareIndex);
            }

            for (int i = 0; i < tabs->count(); ++i) {

                if (i != hardwareIndex) {
                    tabs->setTabEnabled(i, !enabled);
                }
            }

            if (!enabled) {
                tabs->setCurrentIndex(0);
            }
        }
        );
    validationPage = new ValidationPage(tabs);

    const int validationIndex =
        tabs->addTab(validationPage, "Validation");

    connect(validationPage,
            &ValidationPage::runRequested,
            this, [this]() {

                if (engine->isRunning()) {

                    validationPage->startDenied(
                        "Stop the simulator on Dashboard "
                        "before running validation.");

                    return;
                }

                validationPage->begin(
                    distanceSlider->value(),
                    receiverPower->isChecked(),
                    degradation->isChecked(),
                    distanceSlider->minimum()
                    );
            });

    connect(validationPage,
            &ValidationPage::scenarioRequested,
            this, [this](int distance,
                   bool receiverOn,
                   bool degraded,
                   bool firstStage) {

                distanceSlider->setValue(distance);

                receiverPower->setChecked(receiverOn);

                degradation->setChecked(degraded);

                if (firstStage)
                    engine->start();
            });

    connect(validationPage,
            &ValidationPage::restoreRequested,
            this, [this](int distance,
                   bool receiverOn,
                   bool degraded) {

                engine->stop();

                distanceSlider->setValue(distance);

                receiverPower->setChecked(receiverOn);

                degradation->setChecked(degraded);
            });

    connect(validationPage,
            &ValidationPage::suiteRunningChanged,
            this, [tabs, validationIndex](bool active) {

                if (active)
                    tabs->setCurrentIndex(validationIndex);

                for (int i = 0; i < tabs->count(); ++i) {

                    if (i != validationIndex)
                        tabs->setTabEnabled(i, !active);
                }
            });


    QVBoxLayout *mainLayout =
        new QVBoxLayout(central);


    // Application title

    QLabel *title = new QLabel(
        "COGNITIVE RADIO CONTROL CENTER");

    title->setAlignment(Qt::AlignCenter);

    title->setStyleSheet(
        "font-size:26px;"
        "font-weight:bold;"
        "color:#38bdf8;");

    mainLayout->addWidget(title);

    QLabel *mode = new QLabel(
        "SIMULATION MODE - No Physical Hardware");

    mode->setAlignment(Qt::AlignCenter);
    mode->setStyleSheet("color:#fbbf24;");

    mainLayout->addWidget(mode);

    // Virtual ESP32 devices

    QHBoxLayout *deviceLayout =
        new QHBoxLayout();

    mainLayout->addLayout(deviceLayout);

    QGroupBox *device1 =
        new QGroupBox("ESP32 Device 1 - Transmitter");

    QGroupBox *device2 =
        new QGroupBox("ESP32 Device 2 - Receiver");

    QVBoxLayout *layout1 =
        new QVBoxLayout(device1);

    QVBoxLayout *layout2 =
        new QVBoxLayout(device2);

    oled1 = new QLabel("ESP32-1\nSTOPPED");
    oled2 = new QLabel("ESP32-2\nSTOPPED");

    QString oledStyle =
        "background-color:#020617;"
        "color:#38bdf8;"
        "font-family:Consolas;"
        "font-size:17px;"
        "padding:15px;"
        "border:1px solid #475569;"
        "border-radius:6px;";

    oled1->setStyleSheet(oledStyle);
    oled2->setStyleSheet(oledStyle);

    oled1->setMinimumHeight(145);
    oled2->setMinimumHeight(145);

    layout1->addWidget(oled1);
    layout2->addWidget(oled2);

    // Virtual LEDs

    green1 = new QLabel();
    yellow1 = new QLabel();
    red1 = new QLabel();

    green2 = new QLabel();
    yellow2 = new QLabel();
    red2 = new QLabel();

    QHBoxLayout *ledLayout1 =
        new QHBoxLayout();

    QHBoxLayout *ledLayout2 =
        new QHBoxLayout();

    ledLayout1->addStretch();
    ledLayout1->addWidget(green1);
    ledLayout1->addWidget(yellow1);
    ledLayout1->addWidget(red1);
    ledLayout1->addStretch();

    ledLayout2->addStretch();
    ledLayout2->addWidget(green2);
    ledLayout2->addWidget(yellow2);
    ledLayout2->addWidget(red2);
    ledLayout2->addStretch();

    layout1->addLayout(ledLayout1);
    layout2->addLayout(ledLayout2);

    deviceLayout->addWidget(device1);
    deviceLayout->addWidget(device2);

    // Telemetry dashboard

    QGroupBox *dashboard =
        new QGroupBox("Real-Time Telemetry");

    QGridLayout *grid =
        new QGridLayout(dashboard);

    rssiValue = new QLabel("N/A");
    pdrValue = new QLabel("N/A");
    plrValue = new QLabel("N/A");
    sentValue = new QLabel("0");
    receivedValue = new QLabel("0");
    statusLabel = new QLabel("STOPPED");

    QString valueStyle =
        "font-size:21px;"
        "font-weight:bold;"
        "color:#38bdf8;";

    rssiValue->setStyleSheet(valueStyle);
    pdrValue->setStyleSheet(valueStyle);
    plrValue->setStyleSheet(valueStyle);
    sentValue->setStyleSheet(valueStyle);
    receivedValue->setStyleSheet(valueStyle);

    grid->addWidget(new QLabel("RSSI"), 0, 0);
    grid->addWidget(new QLabel("PDR"), 0, 1);
    grid->addWidget(new QLabel("PLR"), 0, 2);

    grid->addWidget(rssiValue, 1, 0);
    grid->addWidget(pdrValue, 1, 1);
    grid->addWidget(plrValue, 1, 2);

    grid->addWidget(new QLabel("Packets Sent"), 2, 0);
    grid->addWidget(new QLabel("Received"), 2, 1);
    grid->addWidget(new QLabel("Link Status"), 2, 2);

    grid->addWidget(sentValue, 3, 0);
    grid->addWidget(receivedValue, 3, 1);
    grid->addWidget(statusLabel, 3, 2);

    mainLayout->addWidget(dashboard);

    // Simulation controls

    QGroupBox *controls =
        new QGroupBox("Simulation Controls");

    QVBoxLayout *controlLayout =
        new QVBoxLayout(controls);

    distanceLabel =
        new QLabel("Virtual Distance: 5 m");

    distanceSlider =
        new QSlider(Qt::Horizontal);

    distanceSlider->setRange(1, 100);
    distanceSlider->setValue(5);

    receiverPower =
        new QCheckBox("Receiver Power ON");

    receiverPower->setChecked(true);

    degradation =
        new QCheckBox(
            "Simulate Signal Degradation");

    controlLayout->addWidget(distanceLabel);
    controlLayout->addWidget(distanceSlider);
    controlLayout->addWidget(receiverPower);
    controlLayout->addWidget(degradation);

    // Start, Stop and Reset buttons

    QHBoxLayout *buttonLayout =
        new QHBoxLayout();

    startButton = new QPushButton("START");
    stopButton = new QPushButton("STOP");
    resetButton = new QPushButton("RESET");

    startButton->setStyleSheet(
        "background-color:#15803d;");

    stopButton->setStyleSheet(
        "background-color:#b91c1c;");

    resetButton->setStyleSheet(
        "background-color:#2563eb;");

    buttonLayout->addWidget(startButton);
    buttonLayout->addWidget(stopButton);
    buttonLayout->addWidget(resetButton);

    controlLayout->addLayout(buttonLayout);

    mainLayout->addWidget(controls);

    // Communication log

    QLabel *logTitle =
        new QLabel("Communication Log");

    mainLayout->addWidget(logTitle);

    logWindow = new QPlainTextEdit();

    logWindow->setReadOnly(true);
    logWindow->setMaximumBlockCount(500);

    mainLayout->addWidget(logWindow, 1);

    // Dark theme

    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #0b1220;
            color: #ffffff;
            font-size: 14px;
        }

        QGroupBox {
            border: 1px solid #334155;
            border-radius: 8px;
            margin-top: 18px;
            padding: 12px;
            font-weight: bold;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 5px;
            color: #38bdf8;
        }

        QPushButton {
            border: none;
            border-radius: 5px;
            padding: 10px;
            font-weight: bold;
        }

        QPushButton:disabled {
            background-color: #475569;
            color: #94a3b8;
        }

        QPlainTextEdit {
            background-color: #020617;
            color: #4ade80;
            font-family: Consolas;
            border: 1px solid #334155;
        }

        QSlider::groove:horizontal {
            height: 6px;
            background: #334155;
            border-radius: 3px;
        }

        QSlider::handle:horizontal {
            background: #38bdf8;
            width: 16px;
            margin: -5px 0;
            border-radius: 8px;
        }
    )");
}

void MainWindow::setupConnections()
{

    connect(messenger,
            &Messenger::chatEvent,
            reportsPage,
            &ReportsPage::recordChat);

    connect(channelMonitor,
            &ChannelMonitor::channelChanged,
            reportsPage,
            &ReportsPage::recordChannel);


    connect(engine,
            &SimulationEngine::packetResult,
            deviceMonitor,
            &DeviceMonitor::recordPacket);

    connect(engine,
            &SimulationEngine::packetResult,
            analysisPage,
            &AnalysisPage::recordPacket);


    connect(deviceMonitor,
            &DeviceMonitor::availabilityChanged,
            this,
            [this](bool ready)
            {
                engine->setDevicesReady(ready);

                messenger->setDevicesReady(ready);

                analysisPage->setDevicesReady(ready);
            });
    analysisPage->setDevicesReady(
        deviceMonitor->devicesReady());


    engine->setDevicesReady(
        deviceMonitor->devicesReady());

    messenger->setDevicesReady(
        deviceMonitor->devicesReady());


    connect(channelMonitor,
            &ChannelMonitor::qualityChanged,
            this,
            [this](int quality)
            {
                engine->setChannelQuality(quality);

                messenger->setChannelQuality(quality);
            });


    connect(channelMonitor,
            &ChannelMonitor::channelChanged,
            this,
            [this](int channel,
                   int frequency,
                   int quality)
            {
                engine->setChannelQuality(quality);

                messenger->setChannelQuality(quality);

                deviceMonitor->setChannel(channel);

                appendLog(
                    QString("Active channel: %1 | %2 MHz")
                        .arg(channel)
                        .arg(frequency));
            });


    connect(startButton,
            &QPushButton::clicked,
            engine,
            &SimulationEngine::start);

    connect(stopButton,
            &QPushButton::clicked,
            engine,
            &SimulationEngine::stop);




    connect(resetButton,
            &QPushButton::clicked,
            this,
            [this]()
            {
                engine->stop();

                logWindow->clear();

                graphs->clearGraphs();

                messenger->resetMessenger();

                channelMonitor->resetMonitor();

                deviceMonitor->resetDevices();

                analysisPage->resetAnalysis();

                lastPlottedPacket = 0;

                engine->reset();
            });


    connect(distanceSlider,
            &QSlider::valueChanged,
            this,
            [this](int value)
            {
                distanceLabel->setText(
                    QString("Virtual Distance: %1 m")
                        .arg(value));

                engine->setDistance(value);
                messenger->setLinkConditions(
                    value,
                    receiverPower->isChecked(),
                    degradation->isChecked()
                    );
            });

    connect(receiverPower,
            &QCheckBox::toggled,
            engine,
            &SimulationEngine::setReceiverPower);

    connect(degradation,
            &QCheckBox::toggled,
            engine,
            &SimulationEngine::setDegradation);

    connect(engine,
            &SimulationEngine::telemetryUpdated,
            this,
            &MainWindow::updateDashboard);

    connect(engine,
            &SimulationEngine::logMessage,
            this,
            &MainWindow::appendLog);
}

void MainWindow::updateLEDs(
    QLabel *green,
    QLabel *yellow,
    QLabel *red,
    const QString &status)
{
    green->setFixedSize(24, 24);
    yellow->setFixedSize(24, 24);
    red->setFixedSize(24, 24);

    QString greenColor =
        status == "NORMAL" ? "#22c55e" : "#26382c";

    QString yellowColor =
        status == "DEGRADED" ? "#eab308" : "#39351e";

    QString redColor =
        status == "LINK FAILURE" ? "#ef4444" : "#3b2424";

    green->setStyleSheet(
        "border-radius:12px;background-color:"
        + greenColor + ";");

    yellow->setStyleSheet(
        "border-radius:12px;background-color:"
        + yellowColor + ";");

    red->setStyleSheet(
        "border-radius:12px;background-color:"
        + redColor + ";");

    green->setToolTip("Normal communication");
    yellow->setToolTip("Degraded communication");
    red->setToolTip("Link failure");
}

void MainWindow::updateDashboard(
    int rssi,
    double pdr,
    double plr,
    quint64 sent,
    quint64 received,
    QString status)



{

    messenger->setLinkConditions(
        distanceSlider->value(),
        receiverPower->isChecked(),
        degradation->isChecked()
        );

    messenger->setRunning(
        engine->isRunning()
        );
    channelMonitor->setRunning(
        engine->isRunning()
        );
    deviceMonitor->setReceiverPower(
        receiverPower->isChecked());

    deviceMonitor->setRunning(
        engine->isRunning());

    deviceMonitor->setChannel(
        channelMonitor->currentChannel());
    analysisPage->setRunning(
        engine->isRunning());

    if (sent > lastPlottedPacket)
    {
        graphs->addData(
            rssi,
            pdr,
            plr,
            receiverPower->isChecked()
            );

        lastPlottedPacket = sent;
    }

    QString rssiText =
        (receiverPower->isChecked() && sent > 0)
            ? QString::number(rssi) + " dBm"
            : "N/A";

    QString pdrText =
        sent > 0
            ? QString::number(pdr, 'f', 1) + "%"
            : "N/A";

    QString plrText =
        sent > 0
            ? QString::number(plr, 'f', 1) + "%"
            : "N/A";

    rssiValue->setText(rssiText);
    pdrValue->setText(pdrText);
    plrValue->setText(plrText);

    sentValue->setText(QString::number(sent));

    receivedValue->setText(
        QString::number(received));

    statusLabel->setText(status);

    QString color = "#94a3b8";

    if (status == "NORMAL")
        color = "#22c55e";
    else if (status == "DEGRADED")
        color = "#eab308";
    else if (status == "LINK FAILURE")
        color = "#ef4444";

    statusLabel->setStyleSheet(
        "font-weight:bold;color:" + color + ";");


    oled1->setText(
        QString(
            "ESP32-1 | VIRTUAL TX\n"
            "RSSI: %1\n"
            "PDR: %2\n"
            "CHANNEL: %3\n"
            "FREQ: %4 MHz\n"
            "STATUS: %5")
            .arg(rssiText)
            .arg(pdrText)
            .arg(channelMonitor->currentChannel())
            .arg(channelMonitor->currentFrequency())
            .arg(status));



    if (receiverPower->isChecked())
    {
        oled2->setText(
            QString(
                "ESP32-2 | VIRTUAL RX\n"
                "RSSI: %1\n"
                "RECEIVED: %2\n"
                "CHANNEL: %3\n"
                "FREQ: %4 MHz\n"
                "STATUS: %5")
                .arg(rssiText)
                .arg(received)
                .arg(channelMonitor->currentChannel())
                .arg(channelMonitor->currentFrequency())
                .arg(status));
    }
    else
    {
        oled2->setText(
            "ESP32-2\nPOWER OFF");
    }


    updateLEDs(
        green1, yellow1, red1, status);

    updateLEDs(
        green2, yellow2, red2,
        receiverPower->isChecked()
            ? status : "STOPPED");

    startButton->setEnabled(
        !engine->isRunning());

    stopButton->setEnabled(
        engine->isRunning());

    reportsPage->observeTelemetry(
        engine->isRunning(),
        rssi,
        sent,
        received,
        receiverPower->isChecked()
            && deviceMonitor->devicesReady(),
        channelMonitor->currentChannel(),
        channelMonitor->currentQuality(),
        distanceSlider->value(),
        degradation->isChecked(),
        status
        );
    if (validationPage) {

        validationPage->observeTelemetry(
            engine->isRunning(),
            receiverPower->isChecked(),
            degradation->isChecked(),
            distanceSlider->value(),
            deviceMonitor->devicesReady(),
            rssi,
            channelMonitor->currentChannel(),
            channelMonitor->currentQuality(),
            sent,
            received
            );
    }

}

void MainWindow::appendLog(QString message)
{
    QString time =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss");

    logWindow->appendPlainText(
        "[" + time + "] " + message);
}
