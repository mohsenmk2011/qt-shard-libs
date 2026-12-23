#ifndef SMSMANAGER_H
#define SMSMANAGER_H

#include <QObject>
#include <QtDebug>
#if defined(Q_OS_ANDROID)
#include<QJniObject>
#include<QJniEnvironment>
#include <QCoreApplication>
#include <QtCore/private/qandroidextras_p.h>
#include<packageinfomanager.h>
#endif

class SmsManager : public QObject
{
    Q_OBJECT
public:
    explicit SmsManager(QObject *parent = nullptr);

    static SmsManager *instance() { return m_instance; }
    void registerNativesMethod();

    /// reads one page of the phone sms inbox, newest first, keeping only the
    /// messages whose sender is in senderIdsCsv (comma separated, empty = all).
    /// returns a json array string of {address, body, date} rows,
    /// "[]" on desktop builds or when the inbox could not be read.
    /// static on purpose: creating an SmsManager here would overwrite m_instance,
    /// which the incoming sms JNI callback (newSmsReceived) depends on
    static QString readInbox(const QString &senderIdsCsv, int skip, int count);

signals:
    void newSmsReceived(const QString &message);
private:
    static SmsManager *m_instance;

};

#endif // SMSMANAGER_H
