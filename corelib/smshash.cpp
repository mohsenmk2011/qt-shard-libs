#include "smshash.h"

#include <QCryptographicHash>

QString SmsHash::of(const QString &content)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(content.toUtf8(), QCryptographicHash::Sha256).toHex());
}
