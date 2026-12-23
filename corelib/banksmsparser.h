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
    qlonglong amount = -1;          /// transaction amount in the sms, -1 = not found
    QDateTime dateTime;             /// Jalali date+time of the sms converted to QDateTime, invalid = not found
    QString card4LastNumber;        /// last 4 digits of the card, empty = not found

    /// true when the two fields every bank sms carries were found -> caller may fill the receipt.
    /// card4LastNumber is NOT required here: bki deposit / subsidy / dividend sms
    /// ("واریز یارانه 3,000,000", "سود ... سهام عدالت ...") have no card line at all,
    /// only a reference number, so demanding 4 digits threw away a perfectly good amount.
    bool complete() const
    {
        return amount > 0 && dateTime.isValid();
    }

    /// true when the card line is there too, for callers that need it
    bool hasCard() const
    {
        return card4LastNumber.length() == 4;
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
    /// strips ZWNJ/LRM/RLM/tatweel, maps Persian/Arabic digits to Latin digits,
    /// folds Arabic ي/ك into Persian ی/ک and normalizes newlines to \n
    static QString normalize(const QString &smsText);

    /// words that mark a line as carrying the transaction amount (مانده is not one of them)
    static QStringList amountKeywords();

    /// the amount of a single sms line, -1 when the line holds no usable number
    static qlonglong amountFromLine(const QString &rawLine);

    /// last 4 card digits from کارت8184* / masked forms, empty when the sms has no card line
    static QString card4FromText(const QString &normalized);

    // ---------- per bank parsers (run on the normalized text) ----------
    /// Bank Melli Iran (bki.ir): برداشت40,000,000 / 050927-19:31 / کارت8184*
    static BankSmsFields parseBki(const QString &normalized);
};

#endif // BANKSMSPARSER_H
