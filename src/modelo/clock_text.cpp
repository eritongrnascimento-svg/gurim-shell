#include "clock_text.h"

QString clockTimeText(const QTime &time, bool seconds, int format, const QLocale &locale)
{
    const bool twelve = format == 2
        || (format == 0 && locale.timeFormat(QLocale::ShortFormat).contains(QLatin1Char('A'), Qt::CaseInsensitive));
    // Com "AP" no formato o Qt conta as horas de 1 a 12.
    QString picture = twelve ? QStringLiteral("h:mm") : QStringLiteral("HH:mm");
    if (seconds)
        picture += QStringLiteral(":ss");
    if (twelve)
        picture += QStringLiteral(" AP");
    return locale.toString(time, picture);
}

QString clockText(const QDate &date, const QTime &time, const ClockOptions &o, const QLocale &locale)
{
    QStringList parts;
    if (date.isValid()) {
        // O mod mostra os nomes curtos sem ponto ("sáb 3 out"); o Qt os traz com ponto.
        auto name = [&](const char *picture) {
            return locale.toString(date, QLatin1String(picture)).remove(QLatin1Char('.'));
        };
        // Chinês, japonês e coreano vão do ano ao dia ("2026年10月9日"), o dia da semana depois, ou
        // na ordem escolhida (mod, 103626-103707).
        const QLocale::Language language = locale.language();
        const bool eastAsian = language == QLocale::Korean || language == QLocale::Chinese || language == QLocale::Japanese;
        const bool marked = !o.monthNumber && eastAsian && (o.dateOrder == 0 || o.dateOrder == 3);
        const bool korean = marked && language == QLocale::Korean;
        const bool yearFirst = o.dateOrder == 3 || (o.dateOrder == 0 && eastAsian);
        // A ordem da região, sem o dia da semana ("dddd, MMMM d, yyyy").
        const QString regional = locale.dateFormat(QLocale::LongFormat).remove(QLatin1String("dddd"));
        const bool dayFirst = o.dateOrder == 1
            || (o.dateOrder == 0 && regional.indexOf(QLatin1Char('d')) < regional.indexOf(QLatin1Char('M')));
        const QString day = QString::number(date.day());
        const QString month = o.monthNumber ? QString::number(date.month()) : name("MMM");
        const QString separator = o.monthNumber ? QStringLiteral("/") : QStringLiteral(" ");
        const QString monthDay = korean   ? QString::number(date.month()) + QStringLiteral("월 ") + day + QStringLiteral("일")
            : marked                      ? QString::number(date.month()) + QStringLiteral("月") + day + QStringLiteral("日")
            : dayFirst && !yearFirst      ? day + separator + month
                                          : month + separator + day;
        const QString year = QString::number(date.year()) + (korean ? QStringLiteral("년") : marked ? QStringLiteral("年") : QString());
        if (yearFirst) {
            QString text = o.year ? year : QString();
            if (o.date)
                text += (text.isEmpty() || (marked && !korean) ? QString() : separator) + monthDay;
            if (!text.isEmpty())
                parts << text;
            if (o.weekday)
                parts << name("ddd");
        } else {
            if (o.weekday)
                parts << name("ddd");
            if (o.date)
                parts << (o.year && o.monthNumber ? monthDay + QLatin1Char('/') + year : monthDay);
            if (o.year && !(o.monthNumber && o.date))
                parts << year;
        }
    }
    const QString dateText = parts.join(QLatin1Char(' '));
    const QString timeText = o.time ? clockTimeText(time, o.seconds, o.format, locale) : QString();
    return dateText.isEmpty() || timeText.isEmpty() ? dateText + timeText
                                                    : dateText + QStringLiteral("  ") + timeText;
}
