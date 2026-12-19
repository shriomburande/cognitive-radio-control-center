#include "validationpage.h"
#include "hardwareprotocol.h"

#include <QDateTime>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QStringList>
#include <QTimer>
#include <QUuid>
#include <QVariant>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QString utcNow() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs); }

bool sqliteCheck(QString &detail) {
    // An isolated database. Never open or alter Step 8's persisted database.
    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        detail = "QSQLITE driver is unavailable.";
        return false;
    }
    const QString connection = "validation_" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connection);
        db.setDatabaseName(":memory:");
        if (!db.open()) {
            detail = db.lastError().text();
        } else {
            {
                QSqlQuery q(db);
                const QString sample = "test, 'quoted' message";
                ok = q.exec("CREATE TABLE check_data (id INTEGER PRIMARY KEY, message TEXT NOT NULL)")
                     && q.prepare("INSERT INTO check_data (id, message) VALUES (?, ?)");
                if (ok) {
                    q.addBindValue(1);
                    q.addBindValue(sample);
                    ok = q.exec();
                }
                if (ok) ok = q.exec("SELECT id, message FROM check_data WHERE id=1")
                             && q.next() && q.value(0).toInt() == 1
                             && q.value(1).toString() == sample && !q.next();
                detail = ok ? QString("In-memory insert/read and bound parameters verified.")
                            : QString("Database test failed: ") + q.lastError().text();
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return ok;
}

QString csvCell(QString s) {
    // Protect spreadsheet programs against formula interpretation.
    const QString clean = s.trimmed();
    if (!clean.isEmpty() && QString("=+@-").contains(clean.at(0))) {
        bool numeric = false;
        clean.toDouble(&numeric);
        if (!numeric && clean != "--") s.prepend('\'');
    }
    s.replace('"', "\"\"");
    return "\"" + s + "\"";
}
}

ValidationPage::ValidationPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel("System validation — actual virtual ESP32 telemetry", this);
    intro->setStyleSheet("font-size: 16px; font-weight: bold;");
    layout->addWidget(intro);
    auto *description = new QLabel(
        "Four 15-second scenarios (5 s settling + 10 s measurement). "
        "Start with the simulator stopped. The suite restores the original controls and stops "
        "the simulator when finished. These are simulation results, not RF measurements.", this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *buttons = new QHBoxLayout;
    runBtn = new QPushButton("Run automated suite", this);
    cancelBtn = new QPushButton("Cancel suite", this);
    selfBtn = new QPushButton("Run offline self-tests", this);
    csvBtn = new QPushButton("Export results CSV", this);
    reportBtn = new QPushButton("Save validation report", this);
    buttons->addWidget(runBtn); buttons->addWidget(cancelBtn); buttons->addWidget(selfBtn);
    buttons->addWidget(csvBtn); buttons->addWidget(reportBtn); buttons->addStretch();
    layout->addLayout(buttons);
    summary = new QLabel("Ready. Physical ESP32 validation: NOT TESTED.", this);
    summary->setWordWrap(true); layout->addWidget(summary);
    progress = new QProgressBar(this);
    progress->setRange(0, 4 * StageMs); progress->setValue(0);
    progress->setFormat("%p%"); layout->addWidget(progress);
    detail = new QLabel("The automated suite does not measure real packet latency or range.", this);
    detail->setWordWrap(true); layout->addWidget(detail);

    table = new QTableWidget(4, columns().size(), this);
    table->setHorizontalHeaderLabels(columns());
    table->verticalHeader()->setVisible(false);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setMinimumHeight(220);
    layout->addWidget(table, 2);

    layout->addWidget(new QLabel("Validation log", this));
    logView = new QPlainTextEdit(this);
    logView->setReadOnly(true); logView->setMaximumBlockCount(500);
    layout->addWidget(logView, 1);
    cancelBtn->setEnabled(false);
    csvBtn->setEnabled(false);
    reportBtn->setEnabled(false);
    timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer, &QTimer::timeout, this, &ValidationPage::tick);
    connect(runBtn, &QPushButton::clicked, this, [this] { emit runRequested(); });
    connect(cancelBtn, &QPushButton::clicked, this, [this] { if (active) finish(true); });
    connect(selfBtn, &QPushButton::clicked, this, &ValidationPage::runSelfChecks);
    connect(csvBtn, &QPushButton::clicked, this, &ValidationPage::exportCsv);
    connect(reportBtn, &QPushButton::clicked, this, &ValidationPage::exportReport);
    refreshTable();
}

QString ValidationPage::stageName(int index) {
    switch(index) {
        case 0: return "Normal / near";
        case 1: return "Simulated degradation";
        case 2: return "Receiver power OFF";
        case 3: return "Receiver recovery";
        default: return "--";
    }
}
QString ValidationPage::pct(double value) {
    return value < 0 ? QString("--") : QString::number(value, 'f', 1) + "%";
}
QStringList ValidationPage::columns() const {
    return {"Scenario", "Sent", "Delivered", "Lost", "PDR", "PLR", "Mean RSSI (dBm)",
            "Mean quality (%)", "Channels", "Recovery (ms)", "Gaps", "Mismatch", "Result", "Notes"};
}
QStringList ValidationPage::row(int index) const {
    const auto &s = stages[index];
    const bool started = s.verdict != "Not run";
    const double p = ValidationMetrics::pdr(s.sent, s.delivered);
    auto sorted = s.channels.values();
    std::sort(sorted.begin(), sorted.end());
    QStringList channelText;
    for (int value : sorted) channelText.append(QString::number(value));
    return {stageName(index),
            started ? QString::number(s.sent) : "--",
            started ? QString::number(s.delivered) : "--",
            started ? QString::number(s.sent-s.delivered) : "--",
            pct(p), pct(p < 0 ? -1 : 100-p),
            s.rssiCount ? QString::number(s.rssiSum / s.rssiCount, 'f', 1) : "--",
            s.qualityCount ? QString::number(s.qualitySum / s.qualityCount, 'f', 1) : "--",
            channelText.isEmpty() ? "--" : channelText.join(" / "),
            s.recoveryMs < 0 ? "--" : QString::number(s.recoveryMs),
            started ? QString::number(s.gaps) : "--",
            started ? QString::number(s.mismatches) : "--", s.verdict, s.note};
}
void ValidationPage::refreshTable() {
    for (int i=0; i<4; ++i) {
        const auto values = row(i);
        for (int col=0; col<values.size(); ++col) {
            auto *item = table->item(i,col);
            if (!item) { item = new QTableWidgetItem; table->setItem(i,col,item); }
            item->setText(values[col]);
            item->setToolTip(values[col]);
        }
    }
}
void ValidationPage::log(const QString &text) {
    logView->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + text);
}
void ValidationPage::startDenied(const QString &reason) {
    log(reason);
    summary->setText(reason);
}
void ValidationPage::begin(int originalDistance, bool originalPower, bool originalDegraded,
                           int nearDistance) {
    if (active) return;
    savedDistance = originalDistance; savedPower = originalPower; savedDegraded = originalDegraded;
    testDistance = nearDistance;
    for (auto &s : stages) s = Stage{};
    logView->clear(); runStarted = utcNow(); runEnded.clear(); runOutcome = "Running";
    progress->setValue(0);
    runSelfChecks();
    active = true;
    runBtn->setEnabled(false); selfBtn->setEnabled(false);
    cancelBtn->setEnabled(true); csvBtn->setEnabled(false); reportBtn->setEnabled(false);
    emit suiteRunningChanged(true);
    log(QString("Automated simulation suite started at distance slider value %1. "
                "Step 8 will record this as simulation telemetry.").arg(testDistance));
    startStage(0);
    timer->start();
}
void ValidationPage::startStage(int index) {
    stageIndex = index;
    auto &s = stages[index];
    s.verdict = "Running";
    s.note = "Settling";
    stageClock.start();
    refreshTable();
    log("Starting " + stageName(index));
    emit scenarioRequested(testDistance, index != 2, index == 1, index == 0);
}
void ValidationPage::observeTelemetry(bool running, bool receiverOn, bool degraded, int distance,
                                      bool devicesReady, int rssi, int channel, int quality,
                                      quint64 sent, quint64 received) {
    const bool known = haveCounters;
    const auto delta = known ? ValidationMetrics::packetDelta(previousSent,previousReceived,sent,received)
                             : ValidationMetrics::Delta::None;
    previousSent = sent; previousReceived = received; haveCounters = true;
    if (!active || stageIndex < 0 || !known || !running || delta == ValidationMetrics::Delta::None)
        return;
    const qint64 elapsed = stageClock.elapsed();
    if (elapsed < 0 || elapsed >= StageMs) return;
    auto &s = stages[stageIndex];
    const bool match = receiverOn == (stageIndex != 2) &&
                       degraded == (stageIndex == 1) && distance == testDistance;
    // Recovery delay is from restored power to first observed successful probe,
    // NOT the packet's one-way latency or round-trip time.
    if (stageIndex == 3 && s.recoveryMs < 0 && match && devicesReady &&
        delta == ValidationMetrics::Delta::Success) {
        s.recoveryMs = elapsed;
        log(QString("First successful probe after power restoration: %1 ms").arg(elapsed));
    }
    if (elapsed < SettleMs) return;
    if (!match) { ++s.mismatches; return; }
    if (delta == ValidationMetrics::Delta::Gap) { ++s.gaps; return; }
    ++s.sent;
    if (delta == ValidationMetrics::Delta::Success) ++s.delivered;
    // RSSI/quality are virtual model values. Suppress RSSI when receiver is unavailable.
    if (receiverOn && devicesReady && rssi >= -127 && rssi <= 0) {
        s.rssiSum += rssi; ++s.rssiCount;
    }
    if (quality >= 0 && quality <= 100) { s.qualitySum += quality; ++s.qualityCount; }
    if (channel >= 1 && channel <= 13) s.channels.insert(channel);
}
void ValidationPage::tick() {
    if (!active || stageIndex < 0) return;
    const qint64 elapsed = stageClock.elapsed();
    progress->setValue(stageIndex * StageMs + int(qMin<qint64>(elapsed, StageMs)));
    const bool settling = elapsed < SettleMs;
    summary->setText(QString("Scenario %1 of 4: %2 — %3")
                     .arg(stageIndex+1).arg(stageName(stageIndex)).arg(settling ? "settling" : "measuring"));
    detail->setText(QString("%1 s remaining in this scenario. Samples collected: %2.")
                    .arg(qMax<qint64>(0,(StageMs-elapsed+999)/1000)).arg(stages[stageIndex].sent));
    stages[stageIndex].note = settling ? "Settling" : "Collecting actual counter increments";
    refreshTable();
    if (elapsed < StageMs) return;
    evaluate(stageIndex);
    log(stageName(stageIndex) + ": " + stages[stageIndex].verdict + " — " + stages[stageIndex].note);
    if (stageIndex == 3) finish(false); else startStage(stageIndex+1);
}
void ValidationPage::evaluate(int index) {
    auto &s = stages[index];
    if (s.sent < 10 || s.gaps || s.mismatches) {
        s.verdict = "INCONCLUSIVE";
        s.note = "Need >=10 valid samples, no gaps or scenario mismatches.";
        return;
    }
    const double p = ValidationMetrics::pdr(s.sent,s.delivered);
    if (index == 0) {
        s.verdict = p >= 80.0 ? "PASS" : "REVIEW";
        s.note = "Example target: normal PDR >=80%.";
    } else if (index == 1) {
        s.verdict = "MEASURED";
        s.note = "Adaptive changes may offset degradation; no forced loss threshold.";
    } else if (index == 2) {
        s.verdict = s.delivered == 0 ? "PASS" : "REVIEW";
        s.note = "Target: no delivered probes with receiver off.";
    } else {
        s.verdict = s.recoveryMs >= 0 && s.delivered > 0 ? "PASS" : "REVIEW";
        s.note = "Target: a successful probe after power returns.";
    }
}
void ValidationPage::finish(bool canceled) {
    if (!active) return;
    timer->stop();
    if (canceled && stageIndex >= 0) {
        stages[stageIndex].verdict = "CANCELED";
        stages[stageIndex].note = "Partial measurement; not a completed test.";
    }
    active = false; runEnded = utcNow();
    runOutcome = canceled ? "Canceled" : "Completed";
    int passed=0, review=0, measured=0, incomplete=0;
    for (const auto &s : stages) {
        if (s.verdict=="PASS") ++passed;
        else if (s.verdict=="REVIEW") ++review;
        else if (s.verdict=="MEASURED") ++measured;
        else ++incomplete;
    }
    // Stop engine BEFORE restoring the configuration. No database reset.
    emit restoreRequested(savedDistance,savedPower,savedDegraded);
    emit suiteRunningChanged(false);
    runBtn->setEnabled(true); cancelBtn->setEnabled(false); selfBtn->setEnabled(true);
    csvBtn->setEnabled(true); reportBtn->setEnabled(true);
    if (!canceled) progress->setValue(4*StageMs);
    summary->setText(QString("%1: %2 pass, %3 review, %4 measured, %5 incomplete. Physical ESP32: NOT TESTED.")
                     .arg(runOutcome).arg(passed).arg(review).arg(measured).arg(incomplete));
    detail->setText("Original controls restored; simulation stopped. Export results or return to Dashboard.");
    refreshTable(); log(summary->text());
}
void ValidationPage::runSelfChecks() {
    using namespace ValidationMetrics;
    QString protocolDetail, sqlDetail;
    const bool metricsOk = packetDelta(4,3,5,4)==Delta::Success &&
        packetDelta(4,3,5,3)==Delta::Loss && packetDelta(4,3,4,3)==Delta::None &&
        packetDelta(4,3,7,5)==Delta::Gap && packetDelta(4,3,0,0)==Delta::Gap &&
        packetDelta(4,3,5,6)==Delta::Gap &&
        pdr(10,9)==90.0 && pdr(0,0)<0.0 && pdr(2,3)<0.0;
    const bool protocolOk = HardwareProtocol::selfTest(protocolDetail);
    const bool sqlOk = sqliteCheck(sqlDetail);
    localChecks = QString("Counter math: %1\nSerial parser: %2 — %3\nSQLite driver: %4 — %5")
                  .arg(metricsOk ? "PASS" : "FAIL")
                  .arg(protocolOk ? "PASS" : "FAIL").arg(protocolDetail)
                  .arg(sqlOk ? "PASS" : "FAIL").arg(sqlDetail);
    log(localChecks);
    if (!active && runStarted.isEmpty())
        summary->setText(metricsOk && protocolOk && sqlOk ? "Offline checks: PASS" : "Offline checks: REVIEW");
}
bool ValidationPage::writeFile(const QString &name, const QByteArray &data) {
    QSaveFile file(name);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        QMessageBox::warning(this,"Export failed",file.errorString());
        return false;
    }
    log("Saved: " + name);
    return true;
}
void ValidationPage::exportCsv() {
    const auto filename = QFileDialog::getSaveFileName(this,"Export validation results",
                          "cognitive_radio_validation.csv","CSV files (*.csv)");
    if (filename.isEmpty()) return;
    QStringList headers = {"Source", "Run started UTC", "Run ended UTC", "Run outcome",
                           "Distance slider", "Settling (ms)", "Measurement (ms)"};
    headers.append(columns());
    auto line = [](const QStringList &cells) {
        QStringList escaped;
        for (const auto &cell : cells) escaped.append(csvCell(cell));
        return escaped.join(",") + "\r\n";
    };
    QString csv = line(headers);
    for (int i=0; i<4; ++i) {
        QStringList prefix = {"Simulation", runStarted, runEnded, runOutcome,
                              QString::number(testDistance), QString::number(SettleMs),
                              QString::number(MeasureMs)};
        prefix.append(row(i));
        csv += line(prefix);
    }
    writeFile(filename,csv.toUtf8());
}
void ValidationPage::exportReport() {
    const auto filename = QFileDialog::getSaveFileName(this,"Save system validation report",
                          "cognitive_radio_validation.txt","Text files (*.txt)");
    if (filename.isEmpty()) return;
    QString report = "COGNITIVE RADIO — SYSTEM VALIDATION\n"
                     "Source: existing virtual ESP32 simulation. Physical ESP32: NOT TESTED.\n";
    report += "Started UTC: " + runStarted + "\nEnded UTC: " + runEnded + "\nRun: " + runOutcome + "\n";
    report += QString("Distance slider: %1; settle 5 s, measurement 10 s per scenario.\n").arg(testDistance);
    report += "\nOFFLINE CHECKS\n" + localChecks + "\n\nSCENARIOS\n";
    const auto names=columns();
    for (int i=0; i<4; ++i) {
        const auto values=row(i);
        for (int j=0; j<names.size(); ++j) report += names[j] + ": " + values[j] + "\n";
        report += "\n";
    }
    report += "PDR = delivered/sent x100. PLR = 100-PDR. Gaps are excluded; insufficient or inconsistent data are inconclusive.\n"
              "Recovery delay is time from restored-power command to first successful observed probe. "
              "No one-way latency, RTT, physical spectrum sensing, RF range, or physical channel hopping is measured by this test.\n"
              "Thresholds are illustrative engineering targets, not certified requirements.\n"
              "Manual checks still required: Messenger in both directions, Reports persistence/CSV, "
              "mode switching, clean Windows deployment, and physical ESP32 communication when available.\n";
    writeFile(filename,report.toUtf8());
}
