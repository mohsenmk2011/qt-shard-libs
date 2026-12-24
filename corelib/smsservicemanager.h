#ifndef SMSSERVICEMANAGER_H
#define SMSSERVICEMANAGER_H

#include <QObject>
#include <QtDebug>
#include <QtQml>

///
/// \brief The SmsServiceManager class
/// Starts and stops the android SmsService (:qt_service_sms), the foreground
/// service that keeps the sms uploader alive and shows the arrived / saved /
/// pending / failed counts in the status bar.
///
/// Same shape as AndroidServiceManager: one QML-instantiable object, the
/// start/stop calls are Q_INVOKABLE so a manager page can drive it, and the
/// running state is read back from the android side (the service lives in
/// another process, so a static flag in this process would lie).
///
class SmsServiceManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged FINAL)
    Q_PROPERTY(bool isProcessing READ isProcessing WRITE setIsProcessing NOTIFY isProcessingChanged FINAL)
public:
    explicit SmsServiceManager(QObject *parent = nullptr);

    /// starts the foreground sms service (no-op off android)
    Q_INVOKABLE void startService();
    /// stops the sms service; pending rows stay in sms_local and drain on the
    /// next start
    Q_INVOKABLE void stopService();
    /// reads the running state back from android and updates isRunning().
    /// call it on a timer: the service lives in its own process, so nobody
    /// here gets a notification when it starts or dies.
    Q_INVOKABLE void refresh();

    /// last known state; refresh() is what updates it
    bool isRunning() const;
    bool isProcessing() const;
    void setIsProcessing(bool newIsProcessing);

signals:
    void isRunningChanged();
    void isProcessingChanged();
    /// emitted after a start/stop attempt, with the state read back from android
    void serviceStateChanged(bool running);

private:
    bool readRunningFromAndroid() const;
    bool m_isRunning = false;
    bool m_isProcessing = false;
};

#endif // SMSSERVICEMANAGER_H
