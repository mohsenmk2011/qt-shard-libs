#ifndef BANKSMSPARSER_H
#define BANKSMSPARSER_H

#include <QString>
#include <QDateTime>
#include <QRegularExpression>

///
/// \brief BankSmsType
/// Which kind of transaction the sms carries. Mirrors SmsType::SmsTypeEnum
/// in currentapplib (corelib cannot include currentapplib, so it owns its
/// own copy of the values; Sms maps one onto the other 1:1).
///
enum class BankSmsType : unsigned int
{
    Unknown = 9999,
    Deposit = 0,     /// واریز
    Withdraw = 1,    /// برداشت
    Purchase = 2,    /// خرید
    Transfer = 3,    /// کارت به کارت
    Profit = 4,      /// سود
    Refund = 5,      /// برگشت وجه
};

///
/// \brief BankSmsFields
/// The three fields a bank SMS can fill on a payment receipt.
/// amount <= 0 means "not found" EXCEPT the negative transaction amounts mehr /
/// pasargad carry on the number itself (see complete());
///
struct BankSmsFields
{
    qlonglong amount = -1;          /// transaction amount in the sms, -1 = not found
    QDateTime dateTime;             /// Jalali date+time of the sms converted to QDateTime, invalid = not found
    QString card4LastNumber;        /// last 4 digits of the card, empty = not found
    BankSmsType type = BankSmsType::Unknown; /// which transaction the sms carries

    /// true when the two fields every bank sms carries were found -> caller may fill the receipt.
    /// amount may be NEGATIVE: mehr / pasargad withdrawals carry the sign on the
    /// number itself ("1,000,000-" -> -1000000), only the 0 / -1 sentinels mean
    /// "not found". card4LastNumber is NOT required: bki deposit / subsidy /
    /// dividend sms ("واریز یارانه 3,000,000", "سود ... سهام عدالت ...") have no
    /// card line at all, only a reference number, so demanding 4 digits threw
    /// away a perfectly good amount.
    bool complete() const
    {
        return amount != -1 && amount != 0 && dateTime.isValid();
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
    /// picks the right bank parser by senderId (B.QMEHRIRAN / KESHAVARZI /
    /// B.Pasargad) first, falling back to a token in the text (like "bki. ir");
    /// returns an all-invalid BankSmsFields on no match
    static BankSmsFields parse(const QString &smsText, const QString &senderId = QString());

private:
    /// strips ZWNJ/LRM/RLM/tatweel, maps Persian/Arabic digits to Latin digits,
    /// folds Arabic ي/ك into Persian ی/ک and normalizes newlines to \n
    static QString normalize(const QString &smsText);

    /// words that mark a line as carrying the transaction amount (مانده is not one of them)
    static QStringList amountKeywords();

    /// the amount of a single sms line, -1 when the line holds no usable number
    static qlonglong amountFromLine(const QString &rawLine);
    /// which transaction the keyword on the line marks, Unknown when none
    static BankSmsType typeFromLine(const QString &line);

    /// the SIGNED amount of a line where the sign rides on the number
    /// ("1,980,000+" deposit / "-661,000" withdraw); -1 when no number found
    static qlonglong signedAmountFromLine(const QString &rawLine);

    /// Jalali (yy|yyyy)-mm-dd hh:mm from a regex match; twoDigitYear=true
    /// expands yy<100 to 1400+yy (sms only exist after 1400)
    static QDateTime dateTimeFromMatch(const QRegularExpressionMatch &m, bool twoDigitYear);

    /// last 4 card digits from کارت8184* / masked forms, empty when the sms has no card line
    static QString card4FromText(const QString &normalized);

    // ---------- per bank parsers (run on the normalized text) ----------
    /// Bank Melli Iran (bki.ir): برداشت40,000,000 / 050927-19:31 / کارت8184*
    static BankSmsFields parseBki(const QString &normalized);

    /// Bank Mehr Iran (sender B.QMEHRIRAN):
    ///   ‪300328837965‬ / 1,980,000+ / 1405/10/1-20:10 / مانده:387,794,118
    ///   ‪300328837965‬ / 1,000,000- / 1405/10/2-11:56 / مانده:362,159,618
    /// amount carries the sign (+ deposit / - withdraw), date has the year
    static BankSmsFields parseMehr(const QString &normalized);

    /// Bank Pasargad (sender B.Pasargad):
    ///   777.888.22295844.1 / +1,980,000 / 10/01_11:14 / مانده: 99,537,695
    ///   777.888.22295844.1 / -661,000 / 10/02_13:25 / مانده: 98,876,695
    /// signed amount, date is mm/dd_hh:mm with NO year (dot separated account ref)
    static BankSmsFields parsePasargad(const QString &normalized);

    /// Bank Keshavarzi (sender KESHAVARZI): format to be confirmed from real
    /// samples; until then it reuses the generic keyword/amount/date logic
    static BankSmsFields parseKeshavarzi(const QString &normalized);
};

#endif // BANKSMSPARSER_H
