#include "reportsdatabase.h"

#include <QSqlQuery>
#include <QIODevice>
#include <QSqlError>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QUuid>
#include <QSaveFile>
#include <QTextStream>
#include <QStringConverter>
#include <QMetaType>

ReportsDatabase::ReportsDatabase()
    : connectionName("radio_reports_" + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

ReportsDatabase::~ReportsDatabase()
{
    if (db.isValid())
        db.close();
    db = QSqlDatabase();
    if (QSqlDatabase::contains(connectionName))
        QSqlDatabase::removeDatabase(connectionName);
}

QString ReportsDatabase::now()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

bool ReportsDatabase::open()
{
    if (isOpen())
        return true;

    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        lastError = "QSQLITE driver unavailable. Install Qt SQL for the selected MinGW kit.";
        return false;
    }

    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (root.isEmpty() || !QDir().mkpath(root)) {
        lastError = "Cannot create the application data directory.";
        return false;
    }

    databasePath = QDir(root).filePath("cognitive_radio_simulation.sqlite");

    db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(databasePath);
    db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=1000");
    if (!db.open()) {
        lastError = db.lastError().text();
        return false;
    }

    if (!execute("PRAGMA foreign_keys=ON"))
        return false;

    const QStringList schema = {
        "CREATE TABLE IF NOT EXISTS sessions ("
        "id INTEGER PRIMARY KEY, started_at TEXT NOT NULL, ended_at TEXT, "
        "source TEXT NOT NULL DEFAULT 'SIMULATION')",

        "CREATE TABLE IF NOT EXISTS telemetry ("
        "id INTEGER PRIMARY KEY, session_id INTEGER NOT NULL REFERENCES sessions(id), "
        "timestamp_utc TEXT NOT NULL, packet_no INTEGER NOT NULL, rssi_dbm INTEGER, "
        "success INTEGER NOT NULL CHECK(success IN (0,1)), "
        "channel INTEGER NOT NULL CHECK(channel BETWEEN 1 AND 13), "
        "quality INTEGER NOT NULL CHECK(quality BETWEEN 0 AND 100), "
        "distance_m INTEGER NOT NULL, simulated_degradation INTEGER NOT NULL, "
        "status TEXT NOT NULL, pdr REAL NOT NULL, plr REAL NOT NULL, UNIQUE(session_id, packet_no))",

        "CREATE TABLE IF NOT EXISTS messages ("
        "id INTEGER PRIMARY KEY, session_id INTEGER NOT NULL REFERENCES sessions(id), "
        "timestamp_utc TEXT NOT NULL, device INTEGER NOT NULL, entry TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS events ("
        "id INTEGER PRIMARY KEY, session_id INTEGER NOT NULL REFERENCES sessions(id), "
        "timestamp_utc TEXT NOT NULL, kind TEXT NOT NULL, entry TEXT NOT NULL)",

        "CREATE INDEX IF NOT EXISTS idx_telemetry_session ON telemetry(session_id,id)",
        "CREATE INDEX IF NOT EXISTS idx_messages_session ON messages(session_id,id)",
        "CREATE INDEX IF NOT EXISTS idx_events_session ON events(session_id,id)"
    };

    for (const QString &sql : schema) {
        if (!execute(sql))
            return false;
    }
    initialized = true;
    lastError.clear();
    return true;
}

bool ReportsDatabase::query(QSqlQuery &q, const QString &sql, const Row &bindings)
{
    if (!db.isOpen()) {
        lastError = "Database is not open.";
        return false;
    }
    if (!q.prepare(sql)) {
        lastError = q.lastError().text();
        return false;
    }
    for (const QVariant &value : bindings)
        q.addBindValue(value);
    if (!q.exec()) {
        lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool ReportsDatabase::execute(const QString &sql, const Row &bindings)
{
    QSqlQuery q(db);
    return query(q, sql, bindings);
}

qint64 ReportsDatabase::startSession()
{
    QSqlQuery q(db);
    if (!query(q, "INSERT INTO sessions(started_at,source) VALUES(?, 'SIMULATION')", {now()}))
        return 0;
    return q.lastInsertId().toLongLong();
}

bool ReportsDatabase::endSession(qint64 sessionId)
{
    return execute("UPDATE sessions SET ended_at=? WHERE id=? AND ended_at IS NULL",
                   {now(), sessionId});
}

bool ReportsDatabase::addPacket(qint64 sessionId, qint64 packetNo,
                                const QVariant &rssi, bool successful,
                                int channel, int quality, int distance,
                                bool degraded, const QString &status, double pdr, double plr)
{
    return execute("INSERT INTO telemetry(session_id,timestamp_utc,packet_no,rssi_dbm,"
                   "success,channel,quality,distance_m,simulated_degradation,status,pdr,plr) "
                   "VALUES(?,?,?,?,?,?,?,?,?,?,?,?)",
                   {sessionId, now(), packetNo, rssi, int(successful),
                    channel, quality, distance, int(degraded), status, pdr, plr});
}

bool ReportsDatabase::addMessage(qint64 sessionId, int device, const QString &entry)
{
    return execute("INSERT INTO messages(session_id,timestamp_utc,device,entry) VALUES(?,?,?,?)",
                   {sessionId, now(), device, entry});
}

bool ReportsDatabase::addEvent(qint64 sessionId, const QString &kind, const QString &entry)
{
    return execute("INSERT INTO events(session_id,timestamp_utc,kind,entry) VALUES(?,?,?,?)",
                   {sessionId, now(), kind, entry});
}

bool ReportsDatabase::listSessions(Rows &rows)
{
    rows.clear();
    QSqlQuery q(db);
    if (!query(q, "SELECT id,started_at,ended_at FROM sessions ORDER BY id DESC"))
        return false;
    while (q.next())
        rows.append(Row{q.value(0),q.value(1),q.value(2)});
    return true;
}

QStringList ReportsDatabase::headers(Table table)
{
    switch (table) {
    case Table::Telemetry:
        return {"Source","Session","UTC time","Packet","RSSI (dBm)","Success",
                "Channel","Frequency (MHz)","Quality (%)","Distance (m)",
                "Simulated degradation","Link status","Session PDR (%)","Session PLR (%)"};
    case Table::Messages:
        return {"Source","Session","UTC time","Device","Chat event"};
    case Table::Events:
        return {"Source","Session","UTC time","Type","Event"};
    }
    return {};
}

bool ReportsDatabase::selectTable(QSqlQuery &q, Table table, qint64 sessionId,
                                   const QString &search, bool limited)
{
    QString sql;
    QString searchColumn;
    switch (table) {
    case Table::Telemetry:
        sql = "SELECT 'SIMULATION',session_id,timestamp_utc,packet_no,rssi_dbm,success,channel,"
              "2407+5*channel,quality,distance_m,simulated_degradation,status,pdr,plr FROM telemetry";
        searchColumn = "status";
        break;
    case Table::Messages:
        sql = "SELECT 'SIMULATION',session_id,timestamp_utc,device,entry FROM messages";
        searchColumn = "entry";
        break;
    case Table::Events:
        sql = "SELECT 'SIMULATION',session_id,timestamp_utc,kind,entry FROM events";
        searchColumn = "kind || ' ' || entry";
        break;
    }

    sql += " WHERE 1=1";
    Row bindings;
    if (sessionId > 0) {
        sql += " AND session_id=?";
        bindings.append(sessionId);
    }
    if (!search.isEmpty()) {
        // Literal, case-insensitive substring; no user text inserted into SQL.
        sql += " AND instr(lower(" + searchColumn + "),lower(?))>0";
        bindings.append(search);
    }
    sql += limited ? " ORDER BY id DESC LIMIT 500" : " ORDER BY id ASC";
    return query(q, sql, bindings);
}

bool ReportsDatabase::recentRows(Table table, qint64 sessionId, const QString &search, Rows &rows)
{
    rows.clear();
    QSqlQuery q(db);
    if (!selectTable(q, table, sessionId, search, true))
        return false;
    const int columns = q.record().count();
    while (q.next()) {
        Row row;
        for (int c = 0; c < columns; ++c)
            row.append(q.value(c));
        rows.append(row);
    }
    return true;
}

bool ReportsDatabase::summarize(qint64 sessionId, QString &summary)
{
    const QString where = sessionId > 0 ? " WHERE session_id=?" : "";
    const Row bindings = sessionId > 0 ? Row{sessionId} : Row{};
    QSqlQuery q(db);
    if (!query(q, "SELECT COUNT(*),COALESCE(SUM(success),0),AVG(rssi_dbm),"
                  "MIN(rssi_dbm),MAX(rssi_dbm) FROM telemetry" + where, bindings)
        || !q.next())
        return false;

    const qint64 total = q.value(0).toLongLong();
    const qint64 success = q.value(1).toLongLong();
    const QString average = q.value(2).isNull() ? "N/A" : QString::number(q.value(2).toDouble(),'f',1) + " dBm";
    const QString minimum = q.value(3).isNull() ? "N/A" : q.value(3).toString() + " dBm";
    const QString maximum = q.value(4).isNull() ? "N/A" : q.value(4).toString() + " dBm";
    q.finish();

    const QString pdr = total ? QString::number(100.0*success/total,'f',1)+"%" : "N/A";
    const QString plr = total ? QString::number(100.0*(total-success)/total,'f',1)+"%" : "N/A";

    if (!query(q,"SELECT COUNT(*) FROM messages"+where,bindings) || !q.next())
        return false;
    const qint64 messages = q.value(0).toLongLong();
    q.finish();

    if (!query(q,"SELECT "
                 "COALESCE(SUM(CASE WHEN kind='CHANNEL' THEN 1 ELSE 0 END),0),"
                 "COALESCE(SUM(CASE WHEN kind='STATUS' AND entry='LINK FAILURE' THEN 1 ELSE 0 END),0) "
                 "FROM events"+where,bindings) || !q.next())
        return false;
    const qint64 switches = q.value(0).toLongLong();
    const qint64 failures = q.value(1).toLongLong();

    summary = "COGNITIVE RADIO - SIMULATION PERFORMANCE REPORT\n";
    summary += "Generated UTC: " + now() + "\n";
    summary += sessionId > 0 ? QString("Session: %1\n").arg(sessionId) : QString("Scope: All saved sessions\n");
    summary += QString("Periodic test packets: %1\nSuccessful tests: %2\nFailed tests: %3\n")
                   .arg(total).arg(success).arg(total-success);
    summary += "PDR: "+pdr+"\nPLR: "+plr+"\n";
    summary += "Mean modeled RSSI: "+average+"\nMinimum modeled RSSI: "+minimum+
               "\nMaximum modeled RSSI: "+maximum+"\n";
    summary += QString("Channel switches: %1\nLink failure transitions: %2\nChat log entries: %3\n")
                  .arg(switches).arg(failures).arg(messages);
    summary += "\nSource: synthetic software simulation, not physical RF measurements.\n"
               "PDR = successful recorded periodic tests / recorded periodic tests.\n"
               "Unavailable RSSI is excluded from averages. Chat entries are not unique message counts.\n"
               "Summary includes all records in the selected session scope, regardless of text search.\n";
    return true;
}

QString ReportsDatabase::csvCell(const QVariant &value)
{
    if (value.isNull())
        return "\"\"";
    QString text = value.toString();
    // Neutralize spreadsheet formula execution for user-supplied text.
    if (value.metaType().id() == QMetaType::QString) {
        const QString trimmed = text.trimmed();
        if (!trimmed.isEmpty() && QString("=+-@").contains(trimmed.at(0)))
            text.prepend('\'');
        else if (text.startsWith('\t') || text.startsWith('\r') || text.startsWith('\n'))
            text.prepend('\'');
    }
    text.replace("\"", "\"\"");
    return "\"" + text + "\"";
}

bool ReportsDatabase::exportCsv(Table table, qint64 sessionId, const QString &search,
                                 const QString &filename)
{
    QSqlQuery q(db);
    if (!selectTable(q, table, sessionId, search, false))
        return false;
    QSaveFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        lastError = file.errorString();
        return false;
    }
    {
        QTextStream stream(&file);
        stream.setEncoding(QStringConverter::Utf8);
        stream.setGenerateByteOrderMark(true);
        QStringList row;
        for (const QString &heading : headers(table))
            row.append(csvCell(heading));
        stream << row.join(',') << "\r\n";
        while (q.next()) {
            row.clear();
            for (int c = 0; c < q.record().count(); ++c)
                row.append(csvCell(q.value(c)));
            stream << row.join(',') << "\r\n";
        }
        stream.flush();
        if (stream.status() != QTextStream::Ok) {
            lastError = "CSV write failed.";
            file.cancelWriting();
            return false;
        }
    }
    if (!file.commit()) {
        lastError = file.errorString();
        return false;
    }
    return true;
}
