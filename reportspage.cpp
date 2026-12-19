#include "reportspage.h"

#include <QAbstractItemView>
#include <QByteArray>
#include <QIODevice>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStringConverter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

ReportsPage::ReportsPage(QWidget *parent) : QWidget(parent)
{
    setupGUI();

    // Failure is visible, but never prevents the simulator from starting.
    if (database.open()) {
        dbLabel->setText("SQLite connected: " + database.path());
        dbLabel->setStyleSheet("color:#4ade80;");
        refreshSessions();
        refresh();
    } else {
        showError("Database initialization failed");
        refreshButton->setEnabled(false);
        csvButton->setEnabled(false);
        reportButton->setEnabled(false);
    }

    refreshTimer = new QTimer(this);
    refreshTimer->setInterval(2000);
    connect(refreshTimer, &QTimer::timeout, this, [this] {
        if (isVisible() && database.isOpen())
            refresh();
    });
    refreshTimer->start();
}

ReportsPage::~ReportsPage()
{
    if (activeSession && database.isOpen())
        database.endSession(activeSession);
}

void ReportsPage::setupGUI()
{
    auto *layout = new QVBoxLayout(this);
    auto *title = new QLabel("COMMUNICATION DATABASE & REPORTS");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:24px;font-weight:bold;color:#38bdf8;");
    layout->addWidget(title);

    auto *mode = new QLabel("SIMULATION DATA ONLY | Persistent SQLite history");
    mode->setStyleSheet("color:#fbbf24;");
    layout->addWidget(mode);

    dbLabel = new QLabel("Opening database...");
    dbLabel->setWordWrap(true);
    dbLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dbLabel->setTextFormat(Qt::PlainText);
    layout->addWidget(dbLabel);

    sessionLabel = new QLabel("No active recording session");
    layout->addWidget(sessionLabel);

    auto *filters = new QHBoxLayout;
    sessionBox = new QComboBox;
    sessionBox->addItem("All sessions", qint64(0));
    sessionBox->setMinimumWidth(200);
    tableBox = new QComboBox;
    tableBox->addItem("Telemetry");
    tableBox->addItem("Chat history");
    tableBox->addItem("Channel & link events");
    searchBox = new QLineEdit;
    searchBox->setPlaceholderText("Search status or event text");
    refreshButton = new QPushButton("Refresh");
    filters->addWidget(sessionBox, 2);
    filters->addWidget(tableBox, 1);
    filters->addWidget(searchBox, 2);
    filters->addWidget(refreshButton);
    layout->addLayout(filters);

    viewLabel = new QLabel("Most recent matching records (up to 500)");
    layout->addWidget(viewLabel);
    table = new QTableWidget;
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setDefaultSectionSize(130);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setMinimumHeight(180);
    table->setStyleSheet("QTableWidget{background:#0f172a;alternate-background-color:#172438;color:white;}"
                         "QHeaderView::section{background:#1e293b;color:#93c5fd;padding:5px;}");
    layout->addWidget(table, 3);

    layout->addWidget(new QLabel("Performance summary (selected sessions, ignoring text search)"));
    summaryBox = new QPlainTextEdit;
    summaryBox->setReadOnly(true);
    summaryBox->setMinimumHeight(130);
    layout->addWidget(summaryBox, 2);

    auto *buttons = new QHBoxLayout;
    csvButton = new QPushButton("Export selected table to CSV");
    reportButton = new QPushButton("Save performance report (.txt)");
    buttons->addWidget(csvButton);
    buttons->addWidget(reportButton);
    layout->addLayout(buttons);

    connect(refreshButton, &QPushButton::clicked, this, [this] {
        refreshSessions();
        refresh();
    });
    connect(sessionBox, &QComboBox::currentIndexChanged, this, [this](int) { refresh(); });
    connect(tableBox, &QComboBox::currentIndexChanged, this, [this](int) { refresh(); });
    connect(searchBox, &QLineEdit::returnPressed, this, &ReportsPage::refresh);
    connect(csvButton, &QPushButton::clicked, this, &ReportsPage::exportCsv);
    connect(reportButton, &QPushButton::clicked, this, &ReportsPage::exportReport);
}

void ReportsPage::showError(const QString &context)
{
    writeError = true;
    dbLabel->setText(context + ": " + database.error() + "\nSome records may not have been saved.");
    dbLabel->setStyleSheet("color:#f87171;");
}

qint64 ReportsPage::selectedSession() const
{
    return sessionBox->currentData().toLongLong();
}

ReportsDatabase::Table ReportsPage::selectedTable() const
{
    switch (tableBox->currentIndex()) {
    case 1: return ReportsDatabase::Table::Messages;
    case 2: return ReportsDatabase::Table::Events;
    default: return ReportsDatabase::Table::Telemetry;
    }
}

void ReportsPage::refreshSessions()
{
    if (!database.isOpen())
        return;
    ReportsDatabase::Rows sessions;
    if (!database.listSessions(sessions)) {
        showError("Cannot list sessions");
        return;
    }
    const qint64 old = selectedSession();
    QSignalBlocker blocker(sessionBox);
    sessionBox->clear();
    sessionBox->addItem("All sessions", qint64(0));
    for (const auto &row : sessions) {
        const qint64 id = row[0].toLongLong();
        QString label = QString("Session %1 | %2").arg(id).arg(row[1].toString());
        if (id == activeSession)
            label += " (recording)";
        else if (row[2].isNull())
            label += " (not closed)";
        sessionBox->addItem(label, id);
    }
    const int index = sessionBox->findData(old);
    sessionBox->setCurrentIndex(index < 0 ? 0 : index);
}

void ReportsPage::refresh()
{
    if (!database.isOpen())
        return;

    ReportsDatabase::Rows rows;
    const auto kind = selectedTable();
    const QString search = searchBox->text().trimmed();
    if (!database.recentRows(kind, selectedSession(), search, rows)) {
        showError("Cannot load records");
        return;
    }

    const QStringList headings = ReportsDatabase::headers(kind);
    table->setUpdatesEnabled(false);
    table->clear();
    table->setColumnCount(headings.size());
    table->setHorizontalHeaderLabels(headings);
    table->setRowCount(rows.size());

    for (int r = 0; r < rows.size(); ++r) {
        for (int c = 0; c < rows[r].size(); ++c) {
            const QVariant &value = rows[r][c];
            auto *item = new QTableWidgetItem(value.isNull() ? "N/A" : value.toString());
            item->setToolTip(item->text().toHtmlEscaped());
            table->setItem(r, c, item);
        }
    }
    table->setUpdatesEnabled(true);

    viewLabel->setText(QString("Showing %1 recent matching rows (max. 500). CSV exports all matches.")
                       .arg(rows.size()));

    QString summary;
    if (database.summarize(selectedSession(), summary))
        summaryBox->setPlainText(summary);
    else
        showError("Cannot calculate summary");
}

void ReportsPage::startSession()
{
    if (!database.isOpen())
        return;
    recorded = 0;
    successful = 0;
    lastStatus.clear();
    activeSession = database.startSession();
    if (!activeSession) {
        showError("Cannot start recording session");
        return;
    }
    sessionLabel->setText(QString("Recording simulation session #%1").arg(activeSession));
    logEvent("SESSION", "Simulation started");
    refreshSessions();
}

void ReportsPage::finishSession()
{
    if (!activeSession)
        return;
    logEvent("SESSION", "Simulation stopped");
    if (!database.endSession(activeSession))
        showError("Cannot close session");
    activeSession = 0;
    lastStatus.clear();
    sessionLabel->setText("No active recording session (history retained)");
    refreshSessions();
    refresh();
}

void ReportsPage::logEvent(const QString &kind, const QString &entry)
{
    if (activeSession && !database.addEvent(activeSession, kind, entry))
        showError("Cannot save event");
}

void ReportsPage::observeTelemetry(bool running, int rssi, quint64 sent, quint64 received,
                                  bool signalValid, int channel, int quality,
                                  int distance, bool degraded, const QString &status)
{
    if (!running) {
        if (wasRunning)
            finishSession();
        wasRunning = false;
        lastSent = sent;
        lastReceived = received;
        return;
    }

    if (!wasRunning) {
        wasRunning = true;
        lastSent = sent;
        lastReceived = received;
        startSession();
    }

    if (!activeSession)
        return;

    if (status != lastStatus) {
        logEvent("STATUS", status);
        lastStatus = status;
    }

    // Controls can emit telemetry without transmitting a packet.
    if (sent == lastSent)
        return;

    // The existing simulator transmits exactly one test per tick.
    // Do not invent individual packet outcomes if that assumption is broken.
    if (sent < lastSent || received < lastReceived ||
        sent - lastSent != 1 || received - lastReceived > 1) {
        logEvent("DATA_GAP", "Counter jump/reset; packet outcome unavailable, sample skipped.");
        lastSent = sent;
        lastReceived = received;
        return;
    }

    const bool ok = received > lastReceived;
    lastSent = sent;
    lastReceived = received;

    const QVariant modeledRSSI = signalValid ? QVariant(rssi) : QVariant();
    const qint64 nextRecorded = recorded + 1;
    const qint64 nextSuccessful = successful + (ok ? 1 : 0);
    const double pdr = 100.0 * nextSuccessful / nextRecorded;

    if (!database.addPacket(activeSession, qint64(sent), modeledRSSI, ok,
                            channel, quality, distance, degraded, status,
                            pdr, 100.0-pdr)) {
        showError("Cannot save packet");
        return;
    }

    recorded = nextRecorded;
    successful = nextSuccessful;
}

void ReportsPage::recordChannel(int channel, int frequency, int quality)
{
    logEvent("CHANNEL", QString("Selected CH %1 (%2 MHz), synthetic quality %3%")
                     .arg(channel).arg(frequency).arg(quality));
}

void ReportsPage::recordChat(int device, const QString &entry)
{
    if (activeSession && !database.addMessage(activeSession, device, entry))
        showError("Cannot save chat history");
}

void ReportsPage::exportCsv()
{
    if (!database.isOpen())
        return;
    const auto type = selectedTable();
    const qint64 session = selectedSession();
    const QString search = searchBox->text().trimmed();
    const QString defaultName = type == ReportsDatabase::Table::Telemetry ? "simulation_telemetry.csv" :
                                type == ReportsDatabase::Table::Messages ? "simulation_chat.csv" : "simulation_events.csv";
    QString path = QFileDialog::getSaveFileName(this, "Export filtered history", defaultName, "CSV (*.csv)");
    if (path.isEmpty())
        return;
    if (!path.endsWith(".csv", Qt::CaseInsensitive))
        path += ".csv";
    if (!database.exportCsv(type, session, search, path)) {
        QMessageBox::warning(this, "Export failed", database.error());
        return;
    }
    QMessageBox::information(this, "CSV saved", path);
}

void ReportsPage::exportReport()
{
    if (!database.isOpen())
        return;
    const qint64 session = selectedSession();
    QString path = QFileDialog::getSaveFileName(this, "Save performance summary",
                                              "simulation_performance.txt", "Text report (*.txt)");
    if (path.isEmpty())
        return;
    if (!path.endsWith(".txt", Qt::CaseInsensitive))
        path += ".txt";
    QString summary;
    if (!database.summarize(session, summary)) {
        QMessageBox::warning(this, "Report failed", database.error());
        return;
    }
    if (writeError)
        summary += "\nWarning: a storage error occurred while this application was running. Records may be incomplete.\n";
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Report failed", file.errorString());
        return;
    }
    const QByteArray data = summary.toUtf8();
    if (file.write(data) != data.size()) {
        const QString error = file.errorString();
        file.cancelWriting();
        QMessageBox::warning(this, "Report failed", error);
        return;
    }
    if (!file.commit()) {
        QMessageBox::warning(this, "Report failed", file.errorString());
        return;
    }
    QMessageBox::information(this, "Report saved", path);
}
