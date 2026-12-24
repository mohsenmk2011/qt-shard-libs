#include "smsservicemanager.h"

#if defined(Q_OS_ANDROID)
#include <QJniObject>
#include <QJniEnvironment>
#include <QCoreApplication>
#include <QtCore/private/qandroidextras_p.h>
#endif

SmsServiceManager::SmsServiceManager(QObject *parent)
    : QObject{parent}
{
}

//==============================[ start / stop ]====================================
void SmsServiceManager::startService()
{
#if defined(Q_OS_ANDROID)
    setIsProcessing(true);
    // SmsService.start(Context) builds the intent with the extras the service
    // filters on (ServiceClassName / IsInService / MessageFromQt) and calls
    // startForegroundService on android 8+. going through the java helper keeps
    // that protocol in one place instead of duplicating the extra names here.
    QJniObject::callStaticMethod<void>(
                "org/jooya/alilottery/SmsService",
                "start",
                "(Landroid/content/Context;)V",
                QNativeInterface::QAndroidApplication::context().object());
    QJniEnvironment env;
    if (env->ExceptionCheck())
    {
        env->ExceptionClear();
        qWarning() << "SmsServiceManager: start threw on the java side";
    }
    qInfo() << "SmsServiceManager: start requested";
    setIsProcessing(false);
    refresh();
#else
    qWarning() << "SmsServiceManager: the sms service only exists on android";
#endif
}

void SmsServiceManager::stopService()
{
#if defined(Q_OS_ANDROID)
    setIsProcessing(true);
    // SmsService.stop(Context) stops the service from the app process; the
    // service's own stopQtAndroidService() only works from inside the service.
    QJniObject::callStaticMethod<void>(
                "org/jooya/alilottery/SmsService",
                "stop",
                "(Landroid/content/Context;)V",
                QNativeInterface::QAndroidApplication::context().object());
    QJniEnvironment env;
    if (env->ExceptionCheck())
    {
        env->ExceptionClear();
        qWarning() << "SmsServiceManager: stop threw on the java side";
    }
    qInfo() << "SmsServiceManager: stop requested";
    setIsProcessing(false);
    refresh();
#else
    qWarning() << "SmsServiceManager: the sms service only exists on android";
#endif
}

//==============================[ state ]====================================
void SmsServiceManager::refresh()
{
    const bool running = readRunningFromAndroid();
    if (m_isRunning == running)
    {
        return;
    }
    m_isRunning = running;
    emit isRunningChanged();
    emit serviceStateChanged(m_isRunning);
}

bool SmsServiceManager::readRunningFromAndroid() const
{
#if defined(Q_OS_ANDROID)
    // the service runs in its own process (:qt_service_sms), so a flag in this
    // process would lie. getRunningServices() is deprecated but still lists the
    // services of the calling app, which is exactly what we need here.
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid())
    {
        return false;
    }
    QJniObject activityManager = context.callObjectMethod(
                "getSystemService",
                "(Ljava/lang/String;)Ljava/lang/Object;",
                QJniObject::fromString("activity").object<jstring>());
    if (!activityManager.isValid())
    {
        return false;
    }
    QJniObject services = activityManager.callObjectMethod(
                "getRunningServices",
                "(I)Ljava/util/List;",
                1000);
    if (!services.isValid())
    {
        return false;
    }
    const jint size = services.callMethod<jint>("size", "()I");
    for (jint i = 0; i < size; ++i)
    {
        QJniObject info = services.callObjectMethod(
                    "get",
                    "(I)Ljava/lang/Object;",
                    i);
        if (!info.isValid())
        {
            continue;
        }
        QJniObject service = info.getObjectField(
                    "service",
                    "Landroid/content/ComponentName;");
        if (!service.isValid())
        {
            continue;
        }
        const QString className = service.callObjectMethod(
                    "getClassName",
                    "()Ljava/lang/String;").toString();
        if (className.endsWith("SmsService"))
        {
            return true;
        }
    }
    return false;
#else
    return false;
#endif
}

bool SmsServiceManager::isRunning() const
{
    return m_isRunning;
}

bool SmsServiceManager::isProcessing() const
{
    return m_isProcessing;
}

void SmsServiceManager::setIsProcessing(bool newIsProcessing)
{
    if (m_isProcessing == newIsProcessing)
        return;
    m_isProcessing = newIsProcessing;
    emit isProcessingChanged();
}
