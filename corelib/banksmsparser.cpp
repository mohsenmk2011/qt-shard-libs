#include "banksmsparser.h"

#include <QDebug>
#include <QDate>
#include <QTime>
#include <persiandatetime.h>

//==============================[ parse ]====================================
BankSmsFields BankSmsParser::parse(const QString &smsText)
{
    BankSmsFields fields;
    if(smsText.isNull() || smsText.isEmpty())
    {
        qDebug()<<"BankSmsParser: empty sms text";
        return fields;
    }

    QString text = normalize(smsText);

    // ---------- bank registry: token -> parser ----------
    // one entry per bank; every bank sms carries a token somewhere in the text
    if(text.contains("bki", Qt::CaseInsensitive))
    {
        return parseBki(text);
    }

    qDebug()<<"BankSmsParser: no parser matched this sms => "<<text;
    return fields;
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
            <<" card4 "<<fields.card4LastNumber;
    return fields;
}
