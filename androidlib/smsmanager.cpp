#include "smsmanager.h"

SmsManager *SmsManager::m_instance = nullptr;

#if defined(Q_OS_ANDROID)
static void newSmsReceivedFromQtActivity(JNIEnv *env, jobject /*thiz*/, jstring value)
{
    QString message=env->GetStringUTFChars(value, nullptr);
    qInfo()<<"***[ New SMS received from qt activity  => ]***"<<message;
    emit SmsManager::instance()->newSmsReceived(message);
}
#endif

SmsManager::SmsManager(QObject *parent) : QObject{parent}
{
    m_instance = this;
}

void SmsManager::registerNativesMethod()
{
#if defined(Q_OS_ANDROID)
    JNINativeMethod methods[] {
        {"sendToQtApp", "(Ljava/lang/String;)V", reinterpret_cast<void *>(newSmsReceivedFromQtActivity)},
    };
    QString className = PackageInfoManager::getPackageName()+"SmsManager";
    QJniObject javaClass(className.toUtf8());

    QJniEnvironment env;
    jclass objectClass = env->GetObjectClass(javaClass.object<jobject>());
    env->RegisterNatives(objectClass,
                         methods,
                         sizeof(methods) / sizeof(methods[0]));
    env->DeleteLocalRef(objectClass);
#endif
}

//==============================[ read inbox page ]====================================
QString SmsManager::readInbox(const QString &senderIdsCsv, int skip, int count)
{
#if defined(Q_OS_ANDROID)
    QJniEnvironment env;
    QString className = PackageInfoManager::getPackageName()+"SmsManager";
    QJniObject result = QJniObject::callStaticObjectMethod(
                className.toUtf8(),
                "readInbox",
                "(Landroid/content/Context;Ljava/lang/String;II)Ljava/lang/String;",
                QNativeInterface::QAndroidApplication::context().object(),
                QJniObject::fromString(senderIdsCsv).object<jstring>(),
                skip,
                count);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        qWarning()<<"readInbox: java side threw an exception";
        return "[]";
    }
    if (!result.isValid()) {
        qWarning()<<"readInbox: no result from java side";
        return "[]";
    }
    QString rows = result.toString();
    qDebug()<<"readInbox skip="<<skip<<"count="<<count<<"->"<<rows.length()<<" chars of json";
    return rows;
#else
    // desktop builds have no sms inbox
    qDebug()<<"readInbox is not available on this platform";
    return "[]";
#endif
}
