#ifndef BANKSMSPARSER_H
#define BANKSMSPARSER_H

#include <QString>
#include <QDateTime>
#include <QRegularExpression>

///
/// \brief BankSmsFields
/// The three fields a bank SMS can fill on a payment receipt.
/// amount <= 0 / invalid dateTime / empty card4LastNumber mean "not found in the sms".
///
struct BankSmsFields
{
    qlonglong amount = -1;          /// withdrawal amount in the sms, -1 = not found
    QDateTime dateTime;             /// Jalali date+time of the sms converted to QDateTime, invalid = not found
    QString card4LastNumber;        /// last 4 digits of the card, empty = not found

    /// true only when all three fields were found -> caller may fill the receipt
    bool complete() const
    {
        return amount > 0 && dateTime.isValid() && card4LastNumber.length() == 4;
    }
};

///
/// \brief The BankSmsParser class
/// Parses bank deposit/withdrawal sms texts into BankSmsFields.
/// Every bank formats its sms differently, so parsing is a registry:
/// one bank token + one parser function per bank.
/// Adding a new bank = add a parseXxx() private static + one entry in parse().
///
class BankSmsParser
{
public:
    /// picks the right bank parser by a token in the text (like "bki. ir");
    /// returns an all-invalid BankSmsFields on no match
    static BankSmsFields parse(const QString &smsText);

private:
    /// strips ZWNJ and maps Persian/Arabic digits (۰-۹ / ٠-٩) to Latin digits
    static QString normalize(const QString &smsText);

    // ---------- per bank parsers (run on the normalized text) ----------
    /// Bank Melli Iran (bki.ir): برداشت40,000,000 / 050927-19:31 / کارت8184*
    static BankSmsFields parseBki(const QString &normalized);
};

#endif // BANKSMSPARSER_H
