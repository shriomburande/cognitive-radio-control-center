
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QTabWidget>

#include "simulationengine.h"
#include "livegraphs.h"
#include "messenger.h"
#include "channelmonitor.h"
#include "devicemonitor.h"
#include "analysispage.h"
#include "reportspage.h"
#include "validationpage.h"


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    SimulationEngine *engine;
    LiveGraphs *graphs;
    Messenger *messenger;
    ChannelMonitor *channelMonitor;
    DeviceMonitor *deviceMonitor;
    AnalysisPage *analysisPage;
    ReportsPage *reportsPage;
    ValidationPage *validationPage = nullptr;


    QLabel *oled1;
    QLabel *oled2;

    QLabel *green1;
    QLabel *yellow1;
    QLabel *red1;

    QLabel *green2;
    QLabel *yellow2;
    QLabel *red2;

    QLabel *rssiValue;
    QLabel *pdrValue;
    QLabel *plrValue;

    QLabel *sentValue;
    QLabel *receivedValue;

    QLabel *statusLabel;
    QLabel *distanceLabel;

    QPushButton *startButton;
    QPushButton *stopButton;
    QPushButton *resetButton;

    QSlider *distanceSlider;

    QCheckBox *receiverPower;
    QCheckBox *degradation;

    QPlainTextEdit *logWindow;
    quint64 lastPlottedPacket = 0;

    void setupGUI();
    void setupConnections();

    void updateLEDs(
        QLabel *green,
        QLabel *yellow,
        QLabel *red,
        const QString &status
        );

private slots:
    void updateDashboard(
        int rssi,
        double pdr,
        double plr,
        quint64 sent,
        quint64 received,
        QString status
        );

    void appendLog(QString message);
};

#endif
