#include "smslocalstore.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QDateTime>
#include <QVariant>

#include <applicationpath.h>

namespace {

qint64 nowMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

QString columnText(const QSqlQuery &q, const char *name)
{
    QVariant v = q.value(QString::fromLatin1(name));
    return v.isNull() ? QString() : v.toString();
}

} // namespace

SmsLocalStore::SmsLocalStore()
    : m_connectionName("sms_local")
{
}

SmsLocalStore::~SmsLocalStore()
{
    if (m_db.isOpen())
    {
        m_db.close();
    }
}

SmsLocalStore *SmsLocalStore::instance()
{
    static SmsLocalStore store;
    return &store;
}

//==============================[ open / schema ]====================================
bool SmsLocalStore::open()
{
    if (m_open && m_db.isOpen())
    {
        return true;
    }
    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
    {
        qWarning() << "SmsLocalStore: QSQLITE driver is not available";
        return false;
    }

    ApplicationPath pathHelper;
    QString folder = pathHelper.applicationDataPath();
    if (folder.isEmpty())
    {
        qWarning() << "SmsLocalStore: application data path is empty";
        return false;
    }
    QDir dir(folder);
    if (!dir.exists() && !dir.mkpath("."))
    {
        qWarning() << "SmsLocalStore: could not create data folder" << folder;
        return false;
    }
    QString dbPath = dir.filePath("sms_local.db");

    if (QSqlDatabase::contains(m_connectionName))
    {
        m_db = QSqlDatabase::database(m_connectionName);
    }
    else
    {
        m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    }
    m_db.setDatabaseName(dbPath);
    if (!m_db.open())
    {
        qWarning() << "SmsLocalStore: could not open" << dbPath << m_db.lastError().text();
        return false;
    }

    // the app and the android service are two processes on the same file:
    // WAL keeps readers from blocking the writer, busy_timeout makes a short
    // lock wait instead of failing the statement.
    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA journal_mode=WAL");
    pragma.exec("PRAGMA busy_timeout=5000");

    m_open = true;
    if (!ensureSchema())
    {
        m_open = false;
        return false;
    }
    qDebug() << "SmsLocalStore: opened" << dbPath;
    return true;
}

bool SmsLocalStore::isOpen() const
{
    return m_open && m_db.isOpen();
}

bool SmsLocalStore::ensureSchema()
{
    QSqlQuery q(m_db);
    const char *createTable =
        "CREATE TABLE IF NOT EXISTS sms_local ("
        "  bank_id           TEXT    NOT NULL,"
        "  content_hash      TEXT    NOT NULL,"
        "  server_id         TEXT,"
        "  sender_id         TEXT,"
        "  content           TEXT    NOT NULL,"
        "  amount            REAL    NOT NULL DEFAULT 0,"
        "  card4_last_number TEXT,"
        "  type              INTEGER NOT NULL DEFAULT 9999,"
        "  sms_date          INTEGER NOT NULL,"
        "  lottery_id        TEXT,"
        "  sync_state        INTEGER NOT NULL DEFAULT 0,"
        "  source            INTEGER NOT NULL DEFAULT 0,"
        "  last_checked_at   INTEGER,"
        "  created_at        INTEGER NOT NULL,"
        "  updated_at        INTEGER NOT NULL,"
        "  PRIMARY KEY (bank_id, content_hash)"
        ")";
    if (!q.exec(createTable))
    {
        qWarning() << "SmsLocalStore: create table failed" << q.lastError().text();
        return false;
    }
    if (!q.exec("CREATE INDEX IF NOT EXISTS ix_sms_local_state ON sms_local(sync_state)"))
    {
        qWarning() << "SmsLocalStore: create index failed" << q.lastError().text();
        return false;
    }
    // bank_cache: the bank list the java sms receiver reads to map a sender id
    // to a bank. keep this DDL identical to SmsReceiver.java's (it opens the
    // same file from the android side).
    const char *createBankCache =
        "CREATE TABLE IF NOT EXISTS bank_cache ("
        "  id          TEXT PRIMARY KEY,"
        "  name        TEXT NOT NULL,"
        "  sender_ids  TEXT NOT NULL,"
        "  sms_enabled INTEGER NOT NULL DEFAULT 0,"
        "  updated_at  INTEGER NOT NULL"
        ")";
    if (!q.exec(createBankCache))
    {
        qWarning() << "SmsLocalStore: create bank_cache failed" << q.lastError().text();
        return false;
    }
    // v3: bank_cache gained sms_enabled, so the receiver only captures the
    // banks the admin turned on. an existing table from v2 needs the column.
    if (!q.exec("ALTER TABLE bank_cache ADD COLUMN sms_enabled INTEGER NOT NULL DEFAULT 0"))
    {
        // "duplicate column name" is the normal case on a fresh or already
        // migrated database; anything else is worth a warning.
        QString err = q.lastError().text();
        if (!err.contains("duplicate column", Qt::CaseInsensitive))
        {
            qWarning() << "SmsLocalStore: bank_cache sms_enabled migration ->" << err;
        }
    }
    // user_version is the migration marker for later schema changes.
    q.exec("PRAGMA user_version = 3");
    return true;
}

//==============================[ read ]====================================
SmsLocalRow SmsLocalStore::rowFromQuery(const QSqlQuery &q)
{
    SmsLocalRow row;
    row.bankId = columnText(q, "bank_id");
    row.contentHash = columnText(q, "content_hash");
    row.serverId = columnText(q, "server_id");
    row.senderId = columnText(q, "sender_id");
    row.content = columnText(q, "content");
    row.amount = q.value("amount").toDouble();
    row.card4LastNumber = columnText(q, "card4_last_number");
    row.type = q.value("type").toInt();
    row.smsDate = q.value("sms_date").toLongLong();
    row.lotteryId = columnText(q, "lottery_id");
    row.syncState = q.value("sync_state").toInt();
    row.source = q.value("source").toInt();
    row.lastCheckedAt = q.value("last_checked_at").toLongLong();
    row.createdAt = q.value("created_at").toLongLong();
    row.updatedAt = q.value("updated_at").toLongLong();
    return row;
}

QHash<QString, SmsLocalRow> SmsLocalStore::findByHashes(const QString &bankId,
                                                        const QStringList &hashes)
{
    QHash<QString, SmsLocalRow> result;
    if (!open() || bankId.isEmpty() || hashes.isEmpty())
    {
        return result;
    }
    // one statement per chunk keeps us well under sqlite's variable limit.
    const int chunkSize = 100;
    for (int start = 0; start < hashes.size(); start += chunkSize)
    {
        QStringList chunk = hashes.mid(start, chunkSize);
        QStringList placeholders;
        for (int i = 0; i < chunk.size(); ++i)
        {
            placeholders << QStringLiteral("?");
        }
        QSqlQuery q(m_db);
        q.prepare(QStringLiteral(
            "SELECT bank_id, content_hash, server_id, sender_id, content, amount,"
            " card4_last_number, type, sms_date, lottery_id, sync_state, source,"
            " last_checked_at, created_at, updated_at"
            " FROM sms_local WHERE bank_id = ? AND content_hash IN (%1)")
                      .arg(placeholders.join(',')));
        q.addBindValue(bankId);
        for (const QString &h : chunk)
        {
            q.addBindValue(h);
        }
        if (!q.exec())
        {
            qWarning() << "SmsLocalStore: findByHashes failed" << q.lastError().text();
            continue;
        }
        while (q.next())
        {
            SmsLocalRow row = rowFromQuery(q);
            result.insert(row.contentHash, row);
        }
    }
    return result;
}

bool SmsLocalStore::find(const QString &bankId, const QString &contentHash, SmsLocalRow *out)
{
    if (!open() || bankId.isEmpty() || contentHash.isEmpty())
    {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("SELECT bank_id, content_hash, server_id, sender_id, content, amount,"
              " card4_last_number, type, sms_date, lottery_id, sync_state, source,"
              " last_checked_at, created_at, updated_at"
              " FROM sms_local WHERE bank_id = ? AND content_hash = ?");
    q.addBindValue(bankId);
    q.addBindValue(contentHash);
    if (!q.exec() || !q.next())
    {
        return false;
    }
    if (out != nullptr)
    {
        *out = rowFromQuery(q);
    }
    return true;
}

QList<SmsLocalRow> SmsLocalStore::pendingUpload(int limit)
{
    QList<SmsLocalRow> rows;
    if (!open() || limit <= 0)
    {
        return rows;
    }
    QSqlQuery q(m_db);
    q.prepare("SELECT bank_id, content_hash, server_id, sender_id, content, amount,"
              " card4_last_number, type, sms_date, lottery_id, sync_state, source,"
              " last_checked_at, created_at, updated_at"
              " FROM sms_local WHERE sync_state = ?"
              " ORDER BY created_at ASC LIMIT ?");
    q.addBindValue(SmsLocalRow::PendingUpload);
    q.addBindValue(limit);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: pendingUpload failed" << q.lastError().text();
        return rows;
    }
    while (q.next())
    {
        rows << rowFromQuery(q);
    }
    return rows;
}

QList<SmsLocalRow> SmsLocalStore::rowsForBank(const QString &bankId,
                                               const QStringList &knownHashes,
                                               int limit)
{
    QList<SmsLocalRow> rows;
    if (!open() || bankId.isEmpty() || limit <= 0)
    {
        return rows;
    }
    // the rows of this bank that are not already in the model, newest first
    QStringList placeholders;
    for (int i = 0; i < knownHashes.size(); ++i)
    {
        placeholders << QStringLiteral("?");
    }
    QString sql = "SELECT bank_id, content_hash, server_id, sender_id, content, amount,"
                  " card4_last_number, type, sms_date, lottery_id, sync_state, source,"
                  " last_checked_at, created_at, updated_at"
                  " FROM sms_local WHERE bank_id = ?";
    if (!knownHashes.isEmpty())
    {
        sql += QStringLiteral(" AND content_hash NOT IN (%1)").arg(placeholders.join(','));
    }
    sql += " ORDER BY sms_date DESC, created_at DESC LIMIT ?";

    QSqlQuery q(m_db);
    q.prepare(sql);
    q.addBindValue(bankId);
    for (const QString &h : knownHashes)
    {
        q.addBindValue(h);
    }
    q.addBindValue(limit);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: rowsForBank failed" << q.lastError().text();
        return rows;
    }
    while (q.next())
    {
        rows << rowFromQuery(q);
    }
    return rows;
}

SmsCounts SmsLocalStore::counts()
{
    SmsCounts c;
    if (!open())
    {
        return c;
    }
    QSqlQuery q(m_db);
    // only the rows the service captured count as "arrived"; the inbox-read
    // cache rows are the dialog's own bookkeeping, not new sms.
    q.prepare("SELECT sync_state, COUNT(*) FROM sms_local WHERE source = ? GROUP BY sync_state");
    q.addBindValue(SmsLocalRow::Service);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: counts failed" << q.lastError().text();
        return c;
    }
    while (q.next())
    {
        int state = q.value(0).toInt();
        int n = q.value(1).toInt();
        c.arrived += n;
        switch (state)
        {
            case SmsLocalRow::Synced: c.saved += n; break;
            case SmsLocalRow::PendingUpload: c.pending += n; break;
            case SmsLocalRow::Failed: c.failed += n; break;
            default: break;
        }
    }
    return c;
}

//==============================[ bank cache ]====================================
bool SmsLocalStore::replaceBankCache(const QList<BankCacheRow> &rows)
{
    if (!open())
    {
        return false;
    }
    if (!m_db.transaction())
    {
        qWarning() << "SmsLocalStore: replaceBankCache could not start a transaction"
                   << m_db.lastError().text();
        return false;
    }
    QSqlQuery del(m_db);
    if (!del.exec("DELETE FROM bank_cache"))
    {
        qWarning() << "SmsLocalStore: replaceBankCache delete failed" << del.lastError().text();
        m_db.rollback();
        return false;
    }
    qint64 now = nowMs();
    QSqlQuery ins(m_db);
    ins.prepare("INSERT INTO bank_cache (id, name, sender_ids, sms_enabled, updated_at)"
                " VALUES (?,?,?,?,?)");
    for (const BankCacheRow &row : rows)
    {
        ins.addBindValue(row.id);
        ins.addBindValue(row.name);
        ins.addBindValue(row.senderIds);
        ins.addBindValue(row.smsEnabled ? 1 : 0);
        ins.addBindValue(row.updatedAt > 0 ? row.updatedAt : now);
        if (!ins.exec())
        {
            qWarning() << "SmsLocalStore: replaceBankCache insert failed" << ins.lastError().text();
            m_db.rollback();
            return false;
        }
    }
    if (!m_db.commit())
    {
        qWarning() << "SmsLocalStore: replaceBankCache commit failed" << m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

QList<BankCacheRow> SmsLocalStore::bankCache()
{
    QList<BankCacheRow> rows;
    if (!open())
    {
        return rows;
    }
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, name, sender_ids, sms_enabled, updated_at FROM bank_cache ORDER BY id"))
    {
        qWarning() << "SmsLocalStore: bankCache failed" << q.lastError().text();
        return rows;
    }
    while (q.next())
    {
        BankCacheRow row;
        row.id = columnText(q, "id");
        row.name = columnText(q, "name");
        row.senderIds = columnText(q, "sender_ids");
        row.smsEnabled = q.value("sms_enabled").toInt() != 0;
        row.updatedAt = q.value("updated_at").toLongLong();
        rows << row;
    }
    return rows;
}

//==============================[ write ]====================================
bool SmsLocalStore::writeRow(const SmsLocalRow &row, int syncState)
{
    if (!open() || row.bankId.isEmpty() || row.contentHash.isEmpty())
    {
        return false;
    }
    qint64 now = nowMs();
    QSqlQuery q(m_db);
    // created_at is kept from the first insert; every other field is refreshed.
    q.prepare("INSERT INTO sms_local ("
              " bank_id, content_hash, server_id, sender_id, content, amount,"
              " card4_last_number, type, sms_date, lottery_id, sync_state, source,"
              " last_checked_at, created_at, updated_at)"
              " VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)"
              " ON CONFLICT(bank_id, content_hash) DO UPDATE SET"
              " server_id = excluded.server_id,"
              " sender_id = excluded.sender_id,"
              " content = excluded.content,"
              " amount = excluded.amount,"
              " card4_last_number = excluded.card4_last_number,"
              " type = excluded.type,"
              " sms_date = excluded.sms_date,"
              " lottery_id = excluded.lottery_id,"
              " sync_state = excluded.sync_state,"
              " source = excluded.source,"
              " last_checked_at = excluded.last_checked_at,"
              " updated_at = excluded.updated_at");
    q.addBindValue(row.bankId);
    q.addBindValue(row.contentHash);
    q.addBindValue(row.serverId.isEmpty() ? QVariant(QVariant::String) : QVariant(row.serverId));
    q.addBindValue(row.senderId);
    q.addBindValue(row.content);
    q.addBindValue(row.amount);
    q.addBindValue(row.card4LastNumber);
    q.addBindValue(row.type);
    q.addBindValue(row.smsDate);
    q.addBindValue(row.lotteryId.isEmpty() ? QVariant(QVariant::String) : QVariant(row.lotteryId));
    q.addBindValue(syncState);
    q.addBindValue(row.source);
    q.addBindValue(row.lastCheckedAt > 0 ? QVariant(row.lastCheckedAt) : QVariant(QVariant::LongLong));
    q.addBindValue(row.createdAt > 0 ? row.createdAt : now);
    q.addBindValue(now);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: writeRow failed" << q.lastError().text();
        return false;
    }
    return true;
}

bool SmsLocalStore::upsertAbsent(const SmsLocalRow &row)
{
    SmsLocalRow copy = row;
    copy.serverId.clear();
    copy.lastCheckedAt = nowMs();
    return writeRow(copy, SmsLocalRow::Absent);
}

bool SmsLocalStore::upsertSynced(const SmsLocalRow &row)
{
    if (row.serverId.isEmpty())
    {
        qWarning() << "SmsLocalStore: upsertSynced called without a serverId";
        return false;
    }
    SmsLocalRow copy = row;
    copy.lastCheckedAt = nowMs();
    return writeRow(copy, SmsLocalRow::Synced);
}

bool SmsLocalStore::upsertPending(const SmsLocalRow &row)
{
    SmsLocalRow copy = row;
    copy.serverId.clear();
    return writeRow(copy, SmsLocalRow::PendingUpload);
}

bool SmsLocalStore::markSynced(const QString &bankId, const QString &contentHash,
                               const QString &serverId)
{
    if (!open() || bankId.isEmpty() || contentHash.isEmpty() || serverId.isEmpty())
    {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("UPDATE sms_local SET sync_state = ?, server_id = ?, updated_at = ?"
              " WHERE bank_id = ? AND content_hash = ?");
    q.addBindValue(SmsLocalRow::Synced);
    q.addBindValue(serverId);
    q.addBindValue(nowMs());
    q.addBindValue(bankId);
    q.addBindValue(contentHash);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: markSynced failed" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool SmsLocalStore::markFailed(const QString &bankId, const QString &contentHash)
{
    if (!open() || bankId.isEmpty() || contentHash.isEmpty())
    {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("UPDATE sms_local SET sync_state = ?, updated_at = ?"
              " WHERE bank_id = ? AND content_hash = ?");
    q.addBindValue(SmsLocalRow::Failed);
    q.addBindValue(nowMs());
    q.addBindValue(bankId);
    q.addBindValue(contentHash);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: markFailed failed" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool SmsLocalStore::remove(const QString &bankId, const QString &contentHash)
{
    if (!open() || bankId.isEmpty() || contentHash.isEmpty())
    {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM sms_local WHERE bank_id = ? AND content_hash = ?");
    q.addBindValue(bankId);
    q.addBindValue(contentHash);
    if (!q.exec())
    {
        qWarning() << "SmsLocalStore: remove failed" << q.lastError().text();
        return false;
    }
    return true;
}
