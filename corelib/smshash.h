#ifndef SMSHASH_H
#define SMSHASH_H

#include <QString>

///
/// \brief The SmsHash class
/// One place for the sms content hash, so the app, the android service and the
/// server all agree on it: sha256 of the UTF-8 text, lowercase hex, 64 chars.
/// The server computes the same value in SmsController.Post.
///
class SmsHash
{
public:
    static QString of(const QString &content);
};

#endif // SMSHASH_H
