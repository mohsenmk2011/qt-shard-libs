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
    if(text.contains("bki", Qt::CaseInsensitive) || text.contains("bki. ir", Qt::CaseInsensitive))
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

    // Persian ۰-۹ (0x06F0..0x06F9) and Arabic ٠-٩ (0x0660..0x0669) -> Latin 0-9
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
    }

    return text;
}

//==============================[ bki.ir (Bank Melli Iran) ]====================================
// sample:
// برداشت40,000,000
// مانده38,620,952
// 050927-19:31
// کارت8184*
// bki. ir
BankSmsFields BankSmsParser::parseBki(const QString &normalized)
{
    BankSmsFields fields;

    // ---------- amount: برداشت40,000,000 (anchor on برداشت so مانده can never match) ----------
    QRegularExpression reAmount(QStringLiteral("برداشت\\s*([\\d,]+)"));
    QRegularExpressionMatch mAmount = reAmount.match(normalized);
    if(mAmount.hasMatch())
    {
        QString amountText = mAmount.captured(1);
        amountText.remove(QLatin1Char(','));
        bool ok = false;
        qlonglong amount = amountText.toLongLong(&ok);
        if(ok)
        {
            fields.amount = amount;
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

    // ---------- card: کارت8184* ----------
    QRegularExpression reCard(QStringLiteral("کارت\\s*(\\d{4})\\*?"));
    QRegularExpressionMatch mCard = reCard.match(normalized);
    if(mCard.hasMatch())
    {
        fields.card4LastNumber = mCard.captured(1);
    }

    qDebug()<<"BankSmsParser::parseBki => amount "<<fields.amount
            <<" dateTime "<<fields.dateTime
            <<" card4 "<<fields.card4LastNumber;
    return fields;
}
