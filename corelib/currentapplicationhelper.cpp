#include "currentapplicationhelper.h"

CurrentApplicationHelper::CurrentApplicationHelper(QObject *parent)
    : QObject{parent}
{

}

const QString &CurrentApplicationHelper::name() const
{
    return m_name;
}

void CurrentApplicationHelper::setName(const QString &newName)
{
    if (m_name == newName)
        return;
    m_name = newName;
    emit nameChanged();
}

QString CurrentApplicationHelper::website() const
{
    return m_website;
}

void CurrentApplicationHelper::setWebsite(const QString &newWebsite)
{
    if (m_website == newWebsite)
        return;
    m_website = newWebsite;
    emit websiteChanged();
}

bool CurrentApplicationHelper::hasChat() const
{
    return m_hasChat;
}

void CurrentApplicationHelper::setHasChat(bool newHasChat)
{
    if (m_hasChat == newHasChat)
        return;
    m_hasChat = newHasChat;
    emit hasChatChanged();
}

bool CurrentApplicationHelper::hasSignup() const
{
    return m_hasSignup;
}

void CurrentApplicationHelper::setHasSignup(bool newHasSignup)
{
    if (m_hasSignup == newHasSignup)
        return;
    m_hasSignup = newHasSignup;
    emit hasSignupChanged();
}

QString CurrentApplicationHelper::googleClientId() const
{
    return m_googleClientId;
}

void CurrentApplicationHelper::setGoogleClientId(const QString &newGoogleClientId)
{
    if (m_googleClientId == newGoogleClientId)
        return;
    m_googleClientId = newGoogleClientId;
    emit googleClientIdChanged();
}

QString CurrentApplicationHelper::googleClientSecret() const
{
    return m_googleClientSecret;
}

void CurrentApplicationHelper::setGoogleClientSecret(const QString &newGoogleClientSecret)
{
    if (m_googleClientSecret == newGoogleClientSecret)
        return;
    m_googleClientSecret = newGoogleClientSecret;
    emit googleClientSecretChanged();
}

bool CurrentApplicationHelper::hasGoogleSigning() const
{
    return m_hasGoogleSigning;
}

void CurrentApplicationHelper::setHasGoogleSigning(bool newHasGoogleSigning)
{
    if (m_hasGoogleSigning == newHasGoogleSigning)
        return;
    m_hasGoogleSigning = newHasGoogleSigning;
    emit hasGoogleSigningChanged();
}

bool CurrentApplicationHelper::hasAppIntro() const
{
    return m_hasAppIntro;
}

void CurrentApplicationHelper::setHasAppIntro(bool newHasAppIntro)
{
    if (m_hasAppIntro == newHasAppIntro)
        return;
    m_hasAppIntro = newHasAppIntro;
    emit hasAppIntroChanged();
}
