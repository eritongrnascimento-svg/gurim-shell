#include "weather_model.h"

#include <algorithm>
#include <cmath>

namespace {
const QString kMinute = QStringLiteral("yyyy-MM-ddTHH:mm");
const QString kDot = QStringLiteral("  •  ");
} // namespace

void WeatherModel::setOptions(bool on, bool cards, int unit, int icons)
{
    if (on && !m_on) {
        // Mod: UpdateWeatherWatch (102323): agora, se não há clima ou ele é velho; depois, a
        // cada 30 minutos.
        const bool fresh = m_data.valid && m_now.isValid() && m_fetchedAt.secsTo(m_now) < kRefreshSeconds;
        m_nextTry = fresh ? m_fetchedAt.addSecs(kRefreshSeconds) : QDateTime();
    }
    if (on == m_on && cards == m_cards && unit == m_unit && icons == m_icons)
        return;
    m_on = on;
    m_cards = cards;
    m_unit = unit;
    m_icons = icons;
    emit changed();
}

void WeatherModel::setSystemImperial(bool imperial)
{
    if (imperial == m_systemImperial)
        return;
    m_systemImperial = imperial;
    emit changed();
}

void WeatherModel::setLocale(const QLocale &locale)
{
    m_locale = locale;
    emit changed();
}

void WeatherModel::setNow(const QDateTime &now)
{
    m_now = now;
    if (m_on && now.isValid() && (!m_nextTry.isValid() || now >= m_nextTry))
        request();
    // Na virada do minuto da cidade, as horas que passaram saem (e, à meia-noite, o dia).
    const QString city = m_data.valid ? cityNow() : QString();
    if (m_data.valid && city != m_shownNow) {
        m_shownNow = city;
        emit changed();
    }
}

// Também com a opção desligada: o botão do clima da Central abre o painel mesmo assim (mod:
// OpenWeather, 73771); só a busca periódica (setNow) depende da opção.
void WeatherModel::request(const QString &search)
{
    // Sem resposta (sem lugar ainda), de novo só na próxima vez.
    m_nextTry = m_now.isValid() ? m_now.addSecs(kRefreshSeconds) : QDateTime();
    emit fetchRequested(search);
}

void WeatherModel::panelOpened()
{
    // Mod 73773: o clima velho (mais de 15 minutos) é medido de novo.
    if (!m_data.valid || !m_now.isValid() || m_fetchedAt.secsTo(m_now) > kRefreshSeconds / 2)
        request();
    m_day = 0;
    m_choosing = false;
    emit changed();
}

// Mod: Island::OnWeather (102411) e WeatherPanel::OnWeather (56944).
void WeatherModel::answer(const WeatherAnswer &answer)
{
    m_searching = false;
    if (answer.problem == 0) {
        m_data = answer.data;
        m_fetchedAt = m_now;
        m_cityFetched = QDateTime::fromString(m_data.now, kMinute);
        m_cityMinute = -1;
        m_shownNow = cityNow();
        m_retries = 0;
        m_nextTry = m_now.isValid() ? m_now.addSecs(kRefreshSeconds) : QDateTime();
        m_status.clear();
        m_choosing = false;
        m_day = std::min(m_day, int(shownDays().size()) - 1);
        m_day = std::max(m_day, 0);
    } else if (answer.problem == 1) {
        m_status = tr("Cidade não encontrada");
    } else {
        // Sem internet ainda: de novo em 15 s, e depois esperando mais a cada vez, até 5 minutos.
        // O último clima fica.
        m_status = tr("O serviço do clima não respondeu");
        if (m_on && m_now.isValid()) {
            const int last = int(std::size(kRetrySeconds)) - 1;
            m_nextTry = m_now.addSecs(kRetrySeconds[std::min(m_retries, last)]);
            ++m_retries;
        }
    }
    emit changed();
}

// Mod: WeatherPanel::Search (57144).
void WeatherModel::search(const QString &city)
{
    if (city.trimmed().isEmpty() || m_searching)
        return;
    m_searching = true;
    m_status = tr("Procurando…");
    emit changed();
    request(city.trimmed());
}

void WeatherModel::chooseDay(int day)
{
    if (day == m_day || day < 0 || day >= shownDays().size())
        return;
    m_day = day;
    emit changed();
}

void WeatherModel::toggleChoosing()
{
    m_choosing = !m_choosing || !m_data.valid;
    m_status.clear();
    emit changed();
}

void WeatherModel::stopChoosing()
{
    if (!m_choosing || !m_data.valid)
        return;
    m_choosing = false;
    emit changed();
}

// Mod: UsesFahrenheit (55562): o sistema de medidas, salvo uma unidade escolhida.
bool WeatherModel::fahrenheit() const
{
    return m_unit == 0 ? m_systemImperial : m_unit == 2;
}

// Mod: Degrees (55921), "19°".
QString WeatherModel::degrees(double celsius) const
{
    const double shown = fahrenheit() ? celsius * 9 / 5 + 32 : celsius;
    return QString::number(std::lround(shown)) + QStringLiteral("°");
}

QString WeatherModel::clock(const QString &time)
{
    const qsizetype t = time.indexOf(QLatin1Char('T'));
    return t < 0 ? QString() : time.mid(t + 1, 5);
}

QString WeatherModel::cityNow() const
{
    if (!m_data.valid || !m_cityFetched.isValid() || !m_fetchedAt.isValid() || !m_now.isValid())
        return m_data.now;
    const qint64 minute = std::max<qint64>(0, m_fetchedAt.secsTo(m_now)) / 60;
    if (minute != m_cityMinute) {
        m_cityMinute = minute;
        m_cityNow = m_cityFetched.addSecs(minute * 60).toString(kMinute);
    }
    return m_cityNow;
}

QList<WeatherDay> WeatherModel::shownDays() const
{
    const QString today = cityNow().left(10);
    QList<WeatherDay> days;
    for (const WeatherDay &day : m_data.days)
        if (day.date >= today)
            days.append(day);
    return days.mid(0, 7);
}

QString WeatherModel::temperatureText() const
{
    return m_data.valid ? degrees(m_data.temperature) : QString();
}

QString WeatherModel::skyIcon() const
{
    return m_data.valid ? iconOf(m_data.code, m_data.day) : QString();
}

QString WeatherModel::skyEmoji() const
{
    return m_data.valid ? emojiOf(m_data.code, m_data.day) : QString();
}

// "Campinas  19°C" (mod 57372).
QString WeatherModel::title() const
{
    if (!m_data.valid)
        return {};
    return m_data.city + QStringLiteral("  ") + degrees(m_data.temperature)
        + (fahrenheit() ? QStringLiteral("F") : QStringLiteral("C"));
}

// Mod 57389-57414: oito cartões, um nome sobre o valor.
QVariantList WeatherModel::details() const
{
    if (!m_data.valid)
        return {};
    const QString dash = QStringLiteral("–");
    auto card = [](const QString &name, const QString &value) {
        return QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("value"), value}};
    };
    const QString wind = QString::number(std::lround(m_data.wind))
        + (m_data.imperial ? QStringLiteral(" mph") : QStringLiteral(" km/h"));
    return {card(tr("Sensação de"), degrees(m_data.feelsLike)),
            card(tr("Umidade"), QString::number(m_data.humidity) + QLatin1Char('%')),
            card(tr("Vento"), wind),
            card(tr("Índice UV"), m_data.uv >= 0 ? m_locale.toString(m_data.uv, 'f', 1) : dash),
            card(tr("Chance de chuva"), m_data.rainChance >= 0 ? QString::number(m_data.rainChance) + QLatin1Char('%') : dash),
            card(tr("Pressão"), QString::number(std::lround(m_data.pressure)) + QStringLiteral(" hPa")),
            card(tr("Nuvens"), QString::number(m_data.clouds) + QLatin1Char('%')),
            card(tr("Céu"), wordsOf(m_data.code))};
}

// Mod 57448-57476: os detalhes em duas linhas, sem os cartões.
QStringList WeatherModel::detailLines() const
{
    if (!m_data.valid)
        return {};
    const QString first = tr("Sensação de") + QLatin1Char(' ') + degrees(m_data.feelsLike) + kDot
        + wordsOf(m_data.code) + kDot + tr("Umidade") + QLatin1Char(' ') + QString::number(m_data.humidity)
        + QLatin1Char('%') + kDot + tr("Pressão") + QLatin1Char(' ') + QString::number(std::lround(m_data.pressure))
        + QStringLiteral(" hPa");
    QString second = tr("Nuvens") + QLatin1Char(' ') + QString::number(m_data.clouds) + QLatin1Char('%');
    if (m_data.rainChance >= 0)
        second += kDot + tr("Chance de chuva") + QLatin1Char(' ') + QString::number(m_data.rainChance) + QLatin1Char('%');
    if (m_data.uv >= 0)
        second += kDot + tr("Índice UV") + QLatin1Char(' ') + m_locale.toString(m_data.uv, 'f', 1);
    return {first, second};
}

// Mod 57479-57543: um cartão por dia, "Hoje", "Amanhã" e o dia da semana.
QVariantList WeatherModel::days() const
{
    QVariantList list;
    const QList<WeatherDay> days = shownDays();
    for (qsizetype i = 0; i < days.size(); ++i) {
        const WeatherDay &day = days[i];
        QString name = i == 0 ? tr("Hoje") : i == 1 ? tr("Amanhã") : QString();
        if (i > 1) {
            // "segunda-feira": "Segunda".
            name = m_locale.dayName(QDate::fromString(day.date, Qt::ISODate).dayOfWeek()).section(QLatin1Char('-'), 0, 0);
            if (!name.isEmpty())
                name[0] = name[0].toUpper();
        }
        list.append(QVariantMap{{QStringLiteral("name"), name},
                                {QStringLiteral("icon"), iconOf(day.code, true)},
                                {QStringLiteral("emoji"), emojiOf(day.code, true)},
                                {QStringLiteral("high"), degrees(day.high)},
                                {QStringLiteral("low"), degrees(day.low)}});
    }
    return list;
}

// Mod: DayHours (57124) e DrawHoursStrip (57622): as horas do dia escolhido, as de hoje a
// partir de agora.
QVariantList WeatherModel::hours() const
{
    QVariantList list;
    const QList<WeatherDay> days = shownDays();
    if (m_day < 0 || m_day >= days.size())
        return list;
    const QString date = days[m_day].date;
    const QString nowHour = cityNow().left(13);
    for (const WeatherHour &hour : m_data.hours) {
        if (!hour.time.startsWith(date) || (m_day == 0 && !nowHour.isEmpty() && hour.time.left(13) < nowHour))
            continue;
        list.append(QVariantMap{
            {QStringLiteral("temperature"), hour.temperature},
            {QStringLiteral("text"), degrees(hour.temperature)},
            {QStringLiteral("icon"), iconOf(hour.code, hour.day)},
            {QStringLiteral("emoji"), emojiOf(hour.code, hour.day)},
            {QStringLiteral("wind"), QString::number(std::lround(hour.wind))
                                         + (m_data.imperial ? QStringLiteral(" mph") : QStringLiteral(" km/h"))},
            {QStringLiteral("when"), list.isEmpty() && m_day == 0 ? tr("Agora") : clock(hour.time)}});
    }
    return list;
}

// Mod: WeatherConceptOf (33352), com os nomes dos ícones de kIcons (32796-32837).
QString WeatherModel::iconOf(int code, bool day)
{
    switch (code) {
    case 0: return day ? QStringLiteral("weather-clear-day") : QStringLiteral("weather-clear-night");
    case 1: return day ? QStringLiteral("weather-partly-day") : QStringLiteral("weather-clear-night");
    case 2: return day ? QStringLiteral("weather-partly-day") : QStringLiteral("weather-partly-night");
    case 3: return QStringLiteral("weather-cloud");
    case 45: case 48: return QStringLiteral("weather-fog");
    case 51: case 53: case 55: return QStringLiteral("weather-drizzle");
    case 56: case 57: case 66: case 67: return QStringLiteral("weather-sleet");
    case 71: case 73: case 75: case 77: case 85: case 86: return QStringLiteral("weather-snow");
    case 95: case 96: case 99: return QStringLiteral("weather-thunderstorm");
    default: return QStringLiteral("weather-rain"); // a chuva, as pancadas e o que não se conhece
    }
}

// Mod: WeatherEmoji (55820).
QString WeatherModel::emojiOf(int code, bool day)
{
    switch (code) {
    case 0: return day ? QStringLiteral("☀️") : QStringLiteral("\U0001F319");
    case 1: return day ? QStringLiteral("\U0001F324️") : QStringLiteral("\U0001F319");
    case 2: return QStringLiteral("⛅");
    case 3: case 45: case 48: return QStringLiteral("☁️");
    case 51: case 53: case 55: case 80: case 81: case 82: return QStringLiteral("\U0001F326️");
    case 71: case 73: case 75: case 85: case 86: return QStringLiteral("\U0001F328️");
    case 77: return QStringLiteral("❄️");
    case 95: case 96: case 99: return QStringLiteral("⛈️");
    default: return QStringLiteral("\U0001F327️");
    }
}

// Mod: WeatherWords (55869).
QString WeatherModel::wordsOf(int code)
{
    switch (code) {
    case 0: return tr("Céu limpo");
    case 1: return tr("Poucas nuvens");
    case 2: return tr("Parcialmente nublado");
    case 3: return tr("Nublado");
    case 45: case 48: return tr("Neblina");
    case 51: case 53: case 55: return tr("Garoa");
    case 56: case 57: return tr("Garoa congelante");
    case 61: return tr("Chuva fraca");
    case 63: return tr("Chuva");
    case 65: return tr("Chuva forte");
    case 66: case 67: return tr("Chuva congelante");
    case 71: case 73: case 75: case 77: return tr("Neve");
    case 80: case 81: case 82: return tr("Pancadas de chuva");
    case 85: case 86: return tr("Pancadas de neve");
    case 95: return tr("Trovoadas");
    case 96: case 99: return tr("Trovoadas com granizo");
    default: return {};
    }
}
