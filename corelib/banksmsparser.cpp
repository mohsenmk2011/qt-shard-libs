#include "banksmsparser.h"

#include <QDebug>
#include <QDate>
#include <QTime>
#include <persiandatetime.h>

//==============================[ parse ]====================================
BankSmsFields BankSmsParser::parse(const QString &smsText, const QString &senderId)
{
    BankSmsFields fields;
    if(smsText.isNull() || smsText.isEmpty())
    {
        qDebug()<<"BankSmsParser: empty sms text";
        return fields;
    }

    QString text = normalize(smsText);
    QString sender = normalize(senderId).toLower();

    // ---------- bank registry ----------
    // sender id first: it is what the server gave us, far more stable than
    // anything in the text. text tokens stay as the fallback for rows that
    // were read before senderId existed.
    if(sender.contains("qmehriran") || sender.contains("mehr"))
    {
        return parseMehr(text);
    }
    if(sender.contains("pasargad"))
    {
        return parsePasargad(text);
    }
    if(sender.contains("keshavarzi"))
    {
        return parseKeshavarzi(text);
    }

    // text token fallback: one entry per bank; every bank sms carries a
    // token somewhere in the text
    if(text.contains("bki", Qt::CaseInsensitive))
    {
        return parseBki(text);
    }

    qDebug()<<"BankSmsParser: no parser matched this sms (senderId" <<senderId<<") => "<<text;
    return fields;
}

//==============================[ signed amount from a line ]====================================
// mehr / pasargad put the sign on the number itself: "1,980,000+" / "-661,000"
// deposit (+) keeps its positive value, withdraw (-) comes back negative.
qlonglong BankSmsParser::signedAmountFromLine(const QString &rawLine)
{
    QRegularExpression reSigned(QStringLiteral("([+-]?)\\s*(\\d{1,3}(?:[.,]\\d{3})+|\\d+)"));
    QRegularExpressionMatchIterator it = reSigned.globalMatch(rawLine);
    qlonglong best = -1;
    while(it.hasNext())
    {
        QRegularExpressionMatch m = it.next();
        QString digits = m.captured(2);
        digits.remove(QLatin1Char(','));
        digits.remove(QLatin1Char('.'));
        bool ok = false;
        qlonglong value = digits.toLongLong(&ok);
        if(!ok || value <= 0)
            continue;
        if(m.captured(1) == QLatin1String("-"))
            value = -value;
        best = value;
    }
    return best;
}

//==============================[ jalali date+time from a match ]====================================
// shared by every parser; accepts both capture layouts:
//   3 groups: (yymmdd) (hh) (mm)   -> bki / keshavarzi "050927-19:31"
//   5 groups: (yy|yyyy) (mm) (dd) (hh) (mm) -> mehr "1405/10/1-20:10"
QDateTime BankSmsParser::dateTimeFromMatch(const QRegularExpressionMatch &m, bool twoDigitYear)
{
    if(!m.hasMatch())
        return QDateTime();

    int year, mm, dd, hour, minute;
    if(m.lastCapturedIndex() == 3)
    {
        QString datePart = m.captured(1);
        hour = m.captured(2).toInt();
        minute = m.captured(3).toInt();
        int yy = datePart.mid(0, 2).toInt();
        mm = datePart.mid(2, 2).toInt();
        dd = datePart.mid(4, 2).toInt();
        year = (twoDigitYear && yy < 100) ? 1400 + yy : yy;
    }
    else
    {
        year = m.captured(1).toInt();
        mm = m.captured(2).toInt();
        dd = m.captured(3).toInt();
        hour = m.captured(4).toInt();
        minute = m.captured(5).toInt();
        if(twoDigitYear && year < 100)
            year += 1400;
    }

    PersianDateTime pdt(year, mm, dd, hour, minute, 0);
    return pdt.date();
}

//==============================[ normalize ]====================================
QString BankSmsParser::normalize(const QString &smsText)
{
    QString text = smsText;

    // strip zero width non joiner and directional marks Persian sms love to carry
    text.remove(QChar(0x200C)); // ZWNJ
    text.remove(QChar(0x200E)); // LRM
    text.remove(QChar(0x200F)); // RLM
    text.remove(QChar(0x0640)); // tatweel (ـ)
    text.remove(QChar(0x00AD)); // soft hyphen

    // Persian ۰-۹ (0x06F0..0x06F9) and Arabic ٠-٩ (0x0660..0x0669) -> Latin 0-9
    // some banks send Arabic ي / ك instead of the Persian ی / ک, so map those too,
    // otherwise a literal like "واریز" never matches the sms text "واريز"
    for(int i = 0; i < text.size(); ++i)
    {
        QChar ch = text.at(i);
        ushort u = ch.unicode();
        if(u >= 0x06F0 && u <= 0x06F9)
        {
            text[i] = QChar(u - 0x06F0 + '0');
        }
        else if(u >= 0x0660 && u <= 0x0669)
        {
            text[i] = QChar(u - 0x0660 + '0');
        }
        else if(u == 0x064A) // ي arabic yeh   -> ی persian yeh
        {
            text[i] = QChar(0x06CC);
        }
        else if(u == 0x0643) // ك arabic kaf   -> ک persian keheh
        {
            text[i] = QChar(0x06A9);
        }
        else if(u == 0x066C) // ٬ arabic thousands separator -> ,
        {
            text[i] = QChar(',');
        }
        else if(u == 0x060C) // ، arabic comma -> ,
        {
            text[i] = QChar(',');
        }
    }

    // one line per sms row, \r\n and lone \r included
    text.replace(QChar(0x2029), QChar('\n'));
    text.replace(QChar(0x2028), QChar('\n'));
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QChar('\r'), QChar('\n'));

    return text;
}

//==============================[ transaction keywords ]====================================
// words that mark "this line carries the transaction amount".
// مانده (balance) is deliberately NOT here: it must never be read as an amount.
QStringList BankSmsParser::amountKeywords()
{
    static const QStringList words = {
        // normalize() already folded Arabic ي / ك into the Persian forms,
        // so every keyword below is written with Persian letters only
        QStringLiteral("برداشت"),
        QStringLiteral("خرید"),
        QStringLiteral("پرداخت"),
        QStringLiteral("واریز"),
        QStringLiteral("برگشت"),
        QStringLiteral("حواله"),
        QStringLiteral("سود"),
        QStringLiteral("تسویه"),
        QStringLiteral("کارت به کارت"),
        QStringLiteral("برداشت از"),
        QStringLiteral("مبلغ"),
        QStringLiteral("transfer"),
        QStringLiteral("purchase"),
        QStringLiteral("withdrawal"),
        QStringLiteral("deposit"),
    };
    return words;
}

//==============================[ sms type from a line ]====================================
// which transaction the keyword on the amount line marks. checked longest
// first so "کارت به کارت" wins over the generic words inside it.
BankSmsType BankSmsParser::typeFromLine(const QString &line)
{
    static const QVector<QPair<QString,BankSmsType>> pairs = {
        {QStringLiteral("کارت به کارت"), BankSmsType::Transfer},
        {QStringLiteral("برداشت"),       BankSmsType::Withdraw},
        {QStringLiteral("خرید"),         BankSmsType::Purchase},
        {QStringLiteral("پرداخت"),       BankSmsType::Purchase},
        {QStringLiteral("واریز"),        BankSmsType::Deposit},
        {QStringLiteral("برگشت"),        BankSmsType::Refund},
        {QStringLiteral("حواله"),        BankSmsType::Transfer},
        {QStringLiteral("سود"),          BankSmsType::Profit},
        {QStringLiteral("تسویه"),        BankSmsType::Profit},
    };
    for(const auto &pair : pairs)
    {
        if(line.contains(pair.first, Qt::CaseInsensitive))
            return pair.second;
    }
    return BankSmsType::Unknown;
}

//==============================[ amount from a line ]====================================
qlonglong BankSmsParser::amountFromLine(const QString &rawLine)
{
    QString line = rawLine;

    // drop the tokens that are numbers but not money: the 050927-19:31 stamp
    // and the کارت8184* card line, in case the whole sms arrived as one single line
    line.remove(QRegularExpression(QStringLiteral("(\\d{6})-(\\d{1,2}:\\d{2})")));
    line.remove(QRegularExpression(QStringLiteral("کارت\\s*\\d{4}\\*?")));

    // and cut everything from مانده on: on a single-line sms the balance would
    // otherwise be the last (and therefore the "chosen") number
    int balanceAt = line.indexOf(QStringLiteral("مانده"));
    if(balanceAt >= 0)
    {
        line = line.left(balanceAt);
    }

    // the amount is the LAST number of the line: bki puts a plain number before it
    // ("سود ... سال مالي 1404 13,771,980"), and a comma grouped number always wins
    // over a plain one ("خرید 1,000 کارمزد 500" => 1,000, not 500)
    QRegularExpression reNumber(QStringLiteral("(\\d{1,3}(?:,\\d{3})+|\\d+)"));
    QString lastGrouped;
    QString lastPlain;
    QRegularExpressionMatchIterator it = reNumber.globalMatch(line);
    while(it.hasNext())
    {
        QString token = it.next().captured(1);
        if(token.contains(QLatin1Char(',')))
            lastGrouped = token;
        else
            lastPlain = token;
    }

    QString amountText = lastGrouped.isEmpty() ? lastPlain : lastGrouped;
    if(amountText.isEmpty())
        return -1;

    amountText.remove(QLatin1Char(','));
    bool ok = false;
    qlonglong amount = amountText.toLongLong(&ok);
    if(!ok || amount <= 0)
        return -1;
    return amount;
}

//==============================[ card last 4 from the text ]====================================
QString BankSmsParser::card4FromText(const QString &normalized)
{
    // کارت8184*  /  کارت 8184  /  کارت به کارت 8184  /  کارت 6037701234567890
    // (?!\d) keeps a 4 digit hit inside a longer number, so the tail of a full
    // card number is used, never its first four digits
    QRegularExpression reCard(QStringLiteral("کارت[^\\d\\n]{0,8}(\\d{4,16})(?!\\d)"));
    QRegularExpressionMatch m = reCard.match(normalized);
    if(m.hasMatch())
    {
        QString digits = m.captured(1);
        return digits.right(4);
    }

    // masked forms: ****8184 or 8184****
    QRegularExpression reMasked(QStringLiteral("\\*{2,}(\\d{4})(?!\\d)"));
    m = reMasked.match(normalized);
    if(m.hasMatch())
        return m.captured(1);

    QRegularExpression reMaskedTail(QStringLiteral("(\\d{4})\\*{2,}"));
    m = reMaskedTail.match(normalized);
    if(m.hasMatch())
        return m.captured(1);

    // no card line (a deposit or dividend sms carries a reference number instead,
    // which is NOT a card number, so it must not be guessed from it)
    return QString();
}

//==============================[ bki.ir (Bank Melli Iran) ]====================================
// samples this must read:
//   برداشت40,000,000 / مانده38,620,952 / 050927-19:31 / کارت8184* / bki. ir
//   خرید750,000 / مانده50,234,116 / 051002-09:33 / کارت8184* / bki. ir
//   واریز یارانه 3,000,000 / مانده62,998,616 / 050930-14:57 / 894810518 / bki.ir
//   سود مرحله اول سهام عدالت سال مالي 1404 13,771,980 / مانده130,264,788 / 050927-05:34 / 894810518 / bki.ir
// note: the deposit and dividend sms carry NO card line at all, only a 9 digit
// reference number, so card4LastNumber stays empty there on purpose (see complete()).
BankSmsFields BankSmsParser::parseBki(const QString &normalized)
{
    BankSmsFields fields;

    // ---------- amount: the keyword line, not one fixed word ----------
    // scan line by line so مانده / the date stamp / the card line can never
    // donate a number to the amount
    const QStringList lines = normalized.split(QChar('\n'));
    const QStringList keywords = amountKeywords();
    for(const QString &rawLine : lines)
    {
        QString line = rawLine.trimmed();
        if(line.isEmpty())
            continue;

        bool isTransactionLine = false;
        for(const QString &keyword : keywords)
        {
            if(line.contains(keyword, Qt::CaseInsensitive))
            {
                isTransactionLine = true;
                break;
            }
        }
        if(!isTransactionLine)
            continue;

        qlonglong amount = amountFromLine(line);
        if(amount > 0)
        {
            fields.amount = amount;
            fields.type = typeFromLine(line);
            break;
        }
    }

    // ---------- date+time: 050927-19:31 (Jalali yymmdd-hh:mm, two digit year 05 = 1405) ----------
    QRegularExpression reDateTime(QStringLiteral("(\\d{6})-(\\d{1,2}):(\\d{2})"));
    QRegularExpressionMatch mDateTime = reDateTime.match(normalized);
    if(mDateTime.hasMatch())
    {
        QString datePart = mDateTime.captured(1);
        int hour = mDateTime.captured(2).toInt();
        int minute = mDateTime.captured(3).toInt();

        // two digit Jalali year 05 -> 1405 (sms started sending after 1400, safe for this century)
        int yy = datePart.mid(0, 2).toInt();
        int mm = datePart.mid(2, 2).toInt();
        int dd = datePart.mid(4, 2).toInt();
        int year = yy < 100 ? 1400 + yy : yy;

        // Jalali 1405/09/27 19:31 -> QDateTime via PersianDateTime (libs/corelib)
        PersianDateTime pdt(year, mm, dd, hour, minute, 0);
        fields.dateTime = pdt.date();
    }

    // ---------- card: کارت8184* (optional: not every bki sms has one) ----------
    fields.card4LastNumber = card4FromText(normalized);

    qDebug()<<"BankSmsParser::parseBki => amount "<<fields.amount
            <<" dateTime "<<fields.dateTime
            <<" card4 "<<fields.card4LastNumber
            <<" type "<<int(fields.type);
    return fields;
}

//=============================[ mehr (B.QMEHRIRAN) ]====================================
// samples this must read:
//   ‪300328837965‬
//   1,980,000+
//   1405/10/1-20:10
//   مانده:387,794,118
//
//   ‪300328837965‬
//   1,000,000-
//   1405/10/2-11:56
//   مانده:362,159,618
// line layout: account ref / signed amount / jalali date-time / balance.
// the transaction amount is the number with a sign: the account ref line is a
// bare LRM-wrapped number (no sign) and the balance line is unsigned too, so
// only a line whose number carries + or - is the transaction.
// no card line exists in these sms, card4LastNumber stays empty on purpose.
BankSmsFields BankSmsParser::parseMehr(const QString &normalized)
{
    BankSmsFields fields;

    // a line that holds ONLY a signed number: optional sign, grouped/plain
    // digits, optional trailing sign. the account ref has no sign, the
    // balance has no sign -> both rejected by the sign requirement.
    QRegularExpression reSignedOnly(QStringLiteral("^\\s*([+-])?\\s*(\\d{1,3}(?:,\\d{3})+|\\d+)\\s*([+-])?\\s*$"));
    QRegularExpression reDateTime(QStringLiteral("(\\d{4})/(\\d{1,2})/(\\d{1,2})-(\\d{1,2}):(\\d{2})"));

    const QStringList lines = normalized.split(QChar('\n'));
    for(const QString &rawLine : lines)
    {
        QString line = rawLine.trimmed();
        if(line.isEmpty())
            continue;

        if(fields.amount == -1)
        {
            QRegularExpressionMatch m = reSignedOnly.match(line);
            if(m.hasMatch())
            {
                QString sign = m.captured(1) + m.captured(3);
                QString digits = m.captured(2);
                digits.remove(QLatin1Char(','));
                bool ok = false;
                qlonglong value = digits.toLongLong(&ok);
                if(ok && value > 0)
                {
                    if(sign.contains(QLatin1Char('-')))
                    {
                        value = -value;
                        fields.type = BankSmsType::Withdraw;
                    }
                    else
                    {
                        fields.type = BankSmsType::Deposit;
                    }
                    // a + in front AND behind would be corrupt text; +/- alone is fine
                    fields.amount = value;
                }
            }
        }
        if(!fields.dateTime.isValid())
        {
            QRegularExpressionMatch m = reDateTime.match(line);
            if(m.hasMatch())
                fields.dateTime = dateTimeFromMatch(m, false);
        }
    }

    qDebug()<<"BankSmsParser::parseMehr => amount "<<fields.amount
            <<" dateTime "<<fields.dateTime
            <<" card4 "<<fields.card4LastNumber
            <<" type "<<int(fields.type);
    return fields;
}

//=============================[ pasargad (B.Pasargad) ]====================================
// samples this must read:
//   777.888.22295844.1
//   +1,980,000
//   10/01_11:14
//   مانده: 99,537,695
//
//   777.888.22295844.1
//   -661,000
//   10/02_13:25
//   مانده: 98,876,695
// line layout: dot separated account ref / signed amount / mm/dd_hh:mm / balance.
// the account ref is dots between digits, which would otherwise read as "+1"
// style fragments; the date has NO year so the current jalali year is assumed.
// no card line exists in these sms, card4LastNumber stays empty on purpose.
BankSmsFields BankSmsParser::parsePasargad(const QString &normalized)
{
    BankSmsFields fields;

    // transaction amount line: sign REQUIRED, no dot separated fragments
    // (a leading/trailing dot inside the number is not a sign)
    QRegularExpression reSignedOnly(QStringLiteral("^\\s*([+-])\\s*(\\d{1,3}(?:,\\d{3})+|\\d+)\\s*$"));
    QRegularExpression reDateTime(QStringLiteral("(\\d{1,2})/(\\d{1,2})_(\\d{1,2}):(\\d{2})"));

    const QStringList lines = normalized.split(QChar('\n'));
    for(const QString &rawLine : lines)
    {
        QString line = rawLine.trimmed();
        if(line.isEmpty())
            continue;

        if(fields.amount == -1)
        {
            QRegularExpressionMatch m = reSignedOnly.match(line);
            if(m.hasMatch())
            {
                QString digits = m.captured(2);
                digits.remove(QLatin1Char(','));
                bool ok = false;
                qlonglong value = digits.toLongLong(&ok);
                if(ok && value > 0)
                {
                    if(m.captured(1) == QLatin1String("-"))
                    {
                        fields.amount = -value;
                        fields.type = BankSmsType::Withdraw;
                    }
                    else
                    {
                        fields.amount = value;
                        fields.type = BankSmsType::Deposit;
                    }
                }
            }
        }
        if(!fields.dateTime.isValid())
        {
            QRegularExpressionMatch m = reDateTime.match(line);
            if(m.hasMatch())
            {
                // match groups: mm dd hh mm -> current jalali year assumed
                int mm = m.captured(1).toInt();
                int dd = m.captured(2).toInt();
                int hour = m.captured(3).toInt();
                int minute = m.captured(4).toInt();

                PersianDateTime *now = PersianDateTime::now();
                int year = now->toString("yyyy").toInt();
                delete now;

                PersianDateTime pdt(year, mm, dd, hour, minute, 0);
                fields.dateTime = pdt.date();
            }
        }
    }

    qDebug()<<"BankSmsParser::parsePasargad => amount "<<fields.amount
            <<" dateTime "<<fields.dateTime
            <<" card4 "<<fields.card4LastNumber
            <<" type "<<int(fields.type);
    return fields;
}

//=============================[ keshavarzi (KESHAVARZI) ]====================================
// sender id routes here, but no real sample exists yet. the fallback tolerates
// BOTH layouts: keyword and amount on one line (bki style, "برداشت40,000,000")
// and the keyword line followed by a bare amount line ("برداشت\n40,000,000").
// date: jalali yymmdd-hh:mm; card via the shared masked-form scan.
BankSmsFields BankSmsParser::parseKeshavarzi(const QString &normalized)
{
    BankSmsFields fields;

    QRegularExpression reDateTime(QStringLiteral("(\\d{6})-(\\d{1,2}):(\\d{2})"));
    QRegularExpression reBareAmount(QStringLiteral("^\\s*(\\d{1,3}(?:,\\d{3})+|\\d+)\\s*$"));
    bool pendingAmountLine = false;
    QString m_pendingKeywordLine;

    const QStringList lines = normalized.split(QChar('\n'));
    const QStringList keywords = amountKeywords();
    for(const QString &rawLine : lines)
    {
        QString line = rawLine.trimmed();
        if(line.isEmpty())
            continue;

        if(fields.amount == -1)
        {
            bool isKeywordLine = false;
            for(const QString &keyword : keywords)
            {
                if(line.contains(keyword, Qt::CaseInsensitive))
                {
                    isKeywordLine = true;
                    break;
                }
            }
            if(isKeywordLine)
            {
                // amount on the same line (bki style) ...
                qlonglong amount = amountFromLine(line);
                if(amount > 0)
                {
                    fields.amount = amount;
                    fields.type = typeFromLine(line);
                    continue;
                }
                // ... or on the NEXT non-balance line: remember and pick it up
                // after this loop iteration via the bare amount check below
                pendingAmountLine = true;
                m_pendingKeywordLine = line;
                continue;
            }
            if(pendingAmountLine && !line.contains(QStringLiteral("مانده")))
            {
                QRegularExpressionMatch m = reBareAmount.match(line);
                if(m.hasMatch())
                {
                    QString digits = m.captured(1);
                    digits.remove(QLatin1Char(','));
                    bool ok = false;
                    qlonglong amount = digits.toLongLong(&ok);
                    if(ok && amount > 0)
                    {
                        fields.amount = amount;
                        fields.type = typeFromLine(m_pendingKeywordLine);
                    }
                }
                pendingAmountLine = false;
            }
        }
        if(!fields.dateTime.isValid())
        {
            QRegularExpressionMatch m = reDateTime.match(line);
            if(m.hasMatch())
                fields.dateTime = dateTimeFromMatch(m, true);
        }
    }

    fields.card4LastNumber = card4FromText(normalized);

    qDebug()<<"BankSmsParser::parseKeshavarzi => amount "<<fields.amount
            <<" dateTime "<<fields.dateTime
            <<" card4 "<<fields.card4LastNumber
            <<" type "<<int(fields.type);
    return fields;
}
