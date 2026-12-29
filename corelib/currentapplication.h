#ifndef CURRENTAPPLICATION_H
#define CURRENTAPPLICATION_H

#include <QObject>
#include<currentapplicationhelper.h>
#include<jooyaapplication.h>
#include<QtQml>

class CurrentApplication : public QObject
{
    Q_OBJECT
    QML_ATTACHED(CurrentApplicationHelper)
    QML_ELEMENT
    ///just for display intelisense
    Q_PROPERTY(QString name READ name CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(QString website READ website CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(bool hasChat READ hasChat CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(bool hasSignup READ hasSignup CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(QString googleClientId READ googleClientId CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(QString googleClientSecret READ googleClientSecret CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(bool hasGoogleSigning READ hasGoogleSigning CONSTANT)
    ///just for display intelisense
    Q_PROPERTY(bool hasAppIntro READ hasAppIntro CONSTANT)
public:
    static CurrentApplicationHelper *qmlAttachedProperties(QObject *object)
    {
        return JooyaApplication::m_CurrentApplicationHelper;
    }
    QString name() const;
    QString website() const;
    bool hasChat() const;
    bool hasSignup() const;

    QString googleClientId() const;

    QString googleClientSecret() const;

    bool hasGoogleSigning() const;

    bool hasAppIntro() const;

private:
};

inline bool CurrentApplication::hasAppIntro() const
{
    return false;
}

inline bool CurrentApplication::hasGoogleSigning() const
{
    return false;
}

inline QString CurrentApplication::googleClientSecret() const
{
    return "";
}

///just for display intelisense
inline QString CurrentApplication::googleClientId() const
{
    return "";
}

///just for display intelisense
inline bool CurrentApplication::hasSignup() const
{
    return false;
}
///just for display intelisense
inline bool CurrentApplication::hasChat() const
{
    return false;
}

///just for display intelisense
inline QString CurrentApplication::name() const
{
    return "";
}

///just for display intelisense
inline QString CurrentApplication::website() const
{
    return "";
}

#endif // CURRENTAPPLICATION_H
