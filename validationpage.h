#ifndef VALIDATIONPAGE_H
#define VALIDATIONPAGE_H

#include <QWidget>
#include <QElapsedTimer>
#include <QStringList>
#include <QSet>
#include "validationmetrics.h"

class QLabel;
class QPushButton;
class QProgressBar;
class QTableWidget;
class QPlainTextEdit;
class QTimer;

class ValidationPage : public QWidget {
    Q_OBJECT
public:
    explicit ValidationPage(QWidget *parent = nullptr);

    // Called by MainWindow at the END of updateDashboard(), even on settings changes.
    void observeTelemetry(bool running, bool receiverOn, bool degraded, int distance,
                          bool devicesReady, int rssi, int channel, int quality,
                          quint64 sent, quint64 received);
    void begin(int originalDistance, bool originalPower, bool originalDegraded, int nearDistance);
    void startDenied(const QString &reason);

signals:
    void runRequested();
    void scenarioRequested(int distance, bool receiverOn, bool degraded, bool firstStage);
    void restoreRequested(int distance, bool receiverOn, bool degraded);
    void suiteRunningChanged(bool active);

private:
    struct Stage {
        quint64 sent = 0, delivered = 0, gaps = 0, mismatches = 0;
        quint64 rssiCount = 0, qualityCount = 0;
        double rssiSum = 0, qualitySum = 0;
        QSet<int> channels;
        qint64 recoveryMs = -1;
        QString verdict = "Not run";
        QString note;
    };
    Stage stages[4];
    bool active = false, haveCounters = false;
    quint64 previousSent = 0, previousReceived = 0;
    int stageIndex = -1, savedDistance = 0, testDistance = 0;
    bool savedPower = true, savedDegraded = false;
    QElapsedTimer stageClock;
    QString runStarted, runEnded, localChecks;
    QString runOutcome = "Not started";
    QLabel *summary = nullptr, *detail = nullptr;
    QProgressBar *progress = nullptr;
    QTableWidget *table = nullptr;
    QPlainTextEdit *logView = nullptr;
    QPushButton *runBtn = nullptr, *cancelBtn = nullptr, *selfBtn = nullptr;
    QPushButton *csvBtn = nullptr, *reportBtn = nullptr;
    QTimer *timer = nullptr;
    static constexpr int SettleMs = 5000;
    static constexpr int MeasureMs = 10000;
    static constexpr int StageMs = SettleMs + MeasureMs;
    static QString stageName(int index);
    static QString pct(double value);
    QStringList row(int index) const;
    QStringList columns() const;
    void startStage(int index);
    void tick();
    void finish(bool canceled);
    void evaluate(int index);
    void refreshTable();
    void log(const QString &text);
    void runSelfChecks();
    void exportCsv();
    void exportReport();
    bool writeFile(const QString &name, const QByteArray &data);
};
#endif
