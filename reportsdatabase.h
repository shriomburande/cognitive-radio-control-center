#ifndef REPORTSDATABASE_H
#define REPORTSDATABASE_H

#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QList>

class QSqlQuery;
class QIODevice;

class ReportsDatabase
{
public:
    enum class Table { Telemetry, Messages, Events };
    using Row = QList<QVariant>;
    using Rows = QList<Row>;

    ReportsDatabase();
    ~ReportsDatabase();
    ReportsDatabase(const ReportsDatabase &) = delete;
    ReportsDatabase &operator=(const ReportsDatabase &) = delete;

    bool open();
    QString path() const { return databasePath; }
    QString error() const { return lastError; }
    bool isOpen() const { return db.isOpen() && initialized; }

    qint64 startSession();
    bool endSession(qint64 sessionId);

    bool addPacket(qint64 sessionId, qint64 packetNo,
                   const QVariant &rssi, bool successful,
                   int channel, int quality, int distance,
                   bool degraded, const QString &status, double pdr, double plr);

    bool addMessage(qint64 sessionId, int device, const QString &entry);
    bool addEvent(qint64 sessionId, const QString &kind, const QString &entry);

    bool listSessions(Rows &rows);
    bool summarize(qint64 sessionId, QString &summary);
    static QStringList headers(Table table);
    bool recentRows(Table table, qint64 sessionId, const QString &search,
                    Rows &rows);
    bool exportCsv(Table table, qint64 sessionId, const QString &search,
                   const QString &filename);

private:
    QString connectionName;
    QString databasePath;
    QString lastError;
    QSqlDatabase db;
    bool initialized = false;

    bool execute(const QString &sql, const Row &bindings = {});
    bool query(QSqlQuery &q, const QString &sql, const Row &bindings = {});
    bool selectTable(QSqlQuery &q, Table table, qint64 sessionId,
                     const QString &search, bool limited);
    static QString now();
    static QString csvCell(const QVariant &value);
};

#endif
