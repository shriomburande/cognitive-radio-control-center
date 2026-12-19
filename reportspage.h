#ifndef REPORTSPAGE_H
#define REPORTSPAGE_H

#include <QWidget>
#include <QtGlobal>
#include <QString>
#include "reportsdatabase.h"

class QLabel;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QTimer;

class ReportsPage : public QWidget
{
    Q_OBJECT
public:
    explicit ReportsPage(QWidget *parent = nullptr);
    ~ReportsPage() override;

    // Call once from updateDashboard(), on every telemetry update.
    void observeTelemetry(bool running, int rssi, quint64 sent, quint64 received,
                          bool signalValid, int channel, int quality,
                          int distance, bool degraded, const QString &status);

    // Call on channelChanged and on Messenger's new chatEvent signal.
    void recordChannel(int channel, int frequency, int quality);

public slots:
    void recordChat(int device, const QString &entry);

private:
    ReportsDatabase database;
    qint64 activeSession = 0;
    bool wasRunning = false;
    quint64 lastSent = 0;
    quint64 lastReceived = 0;
    qint64 recorded = 0;
    qint64 successful = 0;
    QString lastStatus;
    bool writeError = false;

    QLabel *dbLabel;
    QLabel *sessionLabel;
    QLabel *viewLabel;
    QComboBox *sessionBox;
    QComboBox *tableBox;
    QLineEdit *searchBox;
    QTableWidget *table;
    QPlainTextEdit *summaryBox;
    QPushButton *refreshButton;
    QPushButton *csvButton;
    QPushButton *reportButton;
    QTimer *refreshTimer;

    void setupGUI();
    void refreshSessions();
    void refresh();
    void startSession();
    void finishSession();
    void logEvent(const QString &kind, const QString &entry);
    void showError(const QString &context);
    void exportCsv();
    void exportReport();
    qint64 selectedSession() const;
    ReportsDatabase::Table selectedTable() const;
};

#endif
