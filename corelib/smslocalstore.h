#ifndef SMSLOCALSTORE_H
#define SMSLOCALSTORE_H

#include <QString>
#include <QList>
#include <QHash>
#include <QSqlDatabase>
#include <QSqlQuery>

///
/// \brief The SmsLocalRow struct
/// One row of sms_local: an sms we have seen on this phone, keyed by
/// (bankId, contentHash). It is a cache of what the server knows plus the
/// outbox the android service will drain in the next plan.
///
struct SmsLocalRow
{
    /// sync_state values. keep the numbers stable: they are stored on disk.
    enum SyncState {
        Absent = 0,        ///< asked the server, it is not saved there
        Synced = 1,        ///< saved on the server, serverId is set
        PendingUpload = 2, ///< the service has it, upload failed (network)
        Failed = 3         ///< the server rejected it permanently (400)
    };
    /// where the row came from
    enum Source {
        InboxRead = 0,
        Service = 1
    };

    QString bankId;
    QString contentHash;
    QString serverId;
    QString senderId;
    QString content;
    double amount = 0;
    QString card4LastNumber;
    int type = 9999;
    qint64 smsDate = 0;      ///< epoch ms
    QString lotteryId;
    int syncState = Absent;
    int source = InboxRead;
    qint64 lastCheckedAt = 0; ///< epoch ms, 0 = never
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
};

///
/// \brief The BankCacheRow struct
/// One bank as the sms receiver needs it: the id the server gave it, its name
/// and the comma separated sender ids its sms arrive from. Refreshed from
/// GET api2/Bank, read by the java receiver to map an incoming sms to a bank.
///
struct BankCacheRow
{
    QString id;
    QString name;
    QString senderIds; ///< comma separated, same format as Bank.SenderIds
    bool smsEnabled = false; ///< capture new sms of this bank automatically
    qint64 updatedAt = 0;
};

///
/// \brief The SmsCounts struct
/// The four numbers the status notification shows.
///
struct SmsCounts
{
    int arrived = 0; ///< every sms the service captured (source = service)
    int saved = 0;   ///< sync_state = 1
    int pending = 0; ///< sync_state = 2, waiting for the network
    int failed = 0;  ///< sync_state = 3, the server rejected it
};

///
/// \brief The SmsLocalStore class
/// The local SQLite cache of bank sms (sms_local.db in the app data folder).
/// Lives in corelib so the app and the android service use the same file,
/// schema and state machine. Every call logs and returns a failure value
/// instead of throwing: a broken cache must never break inbox reading.
///
class SmsLocalStore
{
public:
    static SmsLocalStore *instance();

    /// opens the database (creating the folder and schema when needed).
    /// safe to call repeatedly; returns false when sqlite is unavailable.
    bool open();
    bool isOpen() const;

    /// rows we already know about for these hashes of this bank.
    /// hashes with no local row are simply absent from the result.
    QHash<QString, SmsLocalRow> findByHashes(const QString &bankId,
                                             const QStringList &hashes);

    /// state 0: the server said this sms is not saved there.
    bool upsertAbsent(const SmsLocalRow &row);
    /// state 1: saved on the server; serverId is required.
    bool upsertSynced(const SmsLocalRow &row);
    /// state 2: the service received it and the upload failed (outbox).
    bool upsertPending(const SmsLocalRow &row);
    /// state 3: the server rejected it permanently.
    bool markFailed(const QString &bankId, const QString &contentHash);

    bool markSynced(const QString &bankId, const QString &contentHash,
                    const QString &serverId);
    bool remove(const QString &bankId, const QString &contentHash);

    /// the outbox: rows waiting for upload, oldest first. the service drains these.
    QList<SmsLocalRow> pendingUpload(int limit = 50);

    /// full row by its key, for the service and for debugging.
    bool find(const QString &bankId, const QString &contentHash, SmsLocalRow *out);

    //==============================[ bank cache ]====================================
    /// full refresh of bank_cache in one transaction (from GET api2/Bank).
    bool replaceBankCache(const QList<BankCacheRow> &rows);
    /// every cached bank, for the java receiver and for debugging.
    QList<BankCacheRow> bankCache();

    /// rows of one bank that are not in knownHashes, newest first: the dialog
    /// prepends these so a new sms shows up without reopening the page.
    QList<SmsLocalRow> rowsForBank(const QString &bankId,
                                   const QStringList &knownHashes,
                                   int limit = 50);

    /// arrived / saved / pending / failed for the status notification.
    SmsCounts counts();

private:
    SmsLocalStore();
    ~SmsLocalStore();

    bool ensureSchema();
    bool writeRow(const SmsLocalRow &row, int syncState);
    static SmsLocalRow rowFromQuery(const QSqlQuery &q);

    QSqlDatabase m_db;
    bool m_open = false;
    QString m_connectionName;
};

#endif // SMSLOCALSTORE_H
