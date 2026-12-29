#ifndef CURRENTAPPLICATIONHELPER_H
#define CURRENTAPPLICATIONHELPER_H

#include <QObject>
#include<QtQml>

class CurrentApplicationHelper : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString website READ website WRITE setWebsite NOTIFY websiteChanged FINAL)
    Q_PROPERTY(bool hasChat READ hasChat WRITE setHasChat NOTIFY hasChatChanged FINAL)
    Q_PROPERTY(bool hasSignup READ hasSignup WRITE setHasSignup NOTIFY hasSignupChanged FINAL)
    Q_PROPERTY(QString googleClientId READ googleClientId WRITE setGoogleClientId NOTIFY googleClientIdChanged FINAL)
    Q_PROPERTY(QString googleClientSecret READ googleClientSecret WRITE setGoogleClientSecret NOTIFY googleClientSecretChanged FINAL)
    Q_PROPERTY(bool hasGoogleSigning READ hasGoogleSigning WRITE setHasGoogleSigning NOTIFY hasGoogleSigningChanged FINAL)
    Q_PROPERTY(bool hasAppIntro READ hasAppIntro WRITE setHasAppIntro NOTIFY hasAppIntroChanged FINAL)
    QML_ANONYMOUS
public:
    explicit CurrentApplicationHelper(QObject *parent = nullptr);

    const QString &name() const;
    void setName(const QString &newName);

    QString website() const;
    void setWebsite(const QString &newWebsite);

    bool hasChat() const;
    void setHasChat(bool newHasChat);

    bool hasSignup() const;
    void setHasSignup(bool newHasSignup);

    QString googleClientId() const;
    void setGoogleClientId(const QString &newGoogleClientId);

    QString googleClientSecret() const;
    void setGoogleClientSecret(const QString &newGoogleClientSecret);

    bool hasGoogleSigning() const;
    void setHasGoogleSigning(bool newHasGoogleSigning);

    bool hasAppIntro() const;
    void setHasAppIntro(bool newHasAppIntro);

signals:

    void nameChanged();
    void websiteChanged();
    void hasChatChanged();

    void hasSignupChanged();

    void googleClientIdChanged();

    void googleClientSecretChanged();

    void hasGoogleSigningChanged();

    void hasAppIntroChanged();

private:
    QString m_name;
    QString m_website;
    bool m_hasChat;
    bool m_hasSignup;
    QString m_googleClientId;
    QString m_googleClientSecret;
    bool m_hasGoogleSigning = false;
    bool m_hasAppIntro = true;
};

#endif // CURRENTAPPLICATIONHELPER_H
