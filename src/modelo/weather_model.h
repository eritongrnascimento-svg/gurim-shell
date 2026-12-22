// O clima (islandWeather, desligado por padrão porque acessa a internet): o céu e a
// temperatura na pílula e o painel com o agora, os próximos dias e as horas do dia escolhido
// (mod: 55476-55926 e WeatherPanel, 56940-57698). Não fala com a rede: pede (fetchRequested)
// e recebe (answer); quem liga à fonte é o aplicativo. Só pede com a opção ligada.
#pragma once

#include "weather_state.h"

#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QVariantList>

class WeatherModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool wanted READ wanted NOTIFY changed)
    Q_PROPERTY(bool valid READ valid NOTIFY changed)
    // Os detalhes em cartões (islandWeatherCards) e o desenho do céu (islandWeatherIcons: 0
    // emoji, 1 o pacote de ícones, 2 Meteocons, 3 Weather Icons).
    Q_PROPERTY(bool cards READ cards NOTIFY changed)
    Q_PROPERTY(int icons READ icons NOTIFY changed)
    // A pílula: "19°" e o céu de agora (o nome do ícone e o emoji); vazios antes do clima vir.
    Q_PROPERTY(QString temperatureText READ temperatureText NOTIFY changed)
    Q_PROPERTY(QString skyIcon READ skyIcon NOTIFY changed)
    Q_PROPERTY(QString skyEmoji READ skyEmoji NOTIFY changed)
    // O painel.
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString sunrise READ sunrise NOTIFY changed)
    Q_PROPERTY(QString sunset READ sunset NOTIFY changed)
    Q_PROPERTY(QVariantList details READ details NOTIFY changed)
    Q_PROPERTY(QStringList detailLines READ detailLines NOTIFY changed)
    Q_PROPERTY(QVariantList days READ days NOTIFY changed)
    Q_PROPERTY(int chosenDay READ chosenDay NOTIFY changed)
    Q_PROPERTY(QVariantList hours READ hours NOTIFY changed)
    Q_PROPERTY(bool choosing READ choosing NOTIFY changed)
    Q_PROPERTY(bool searching READ searching NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    using QObject::QObject;

    // Mod: kWeatherRefreshSeconds (55533) e as esperas depois de uma falha (102417).
    static constexpr int kRefreshSeconds = 30 * 60;
    static constexpr int kRetrySeconds[] = {15, 30, 60, 120, 300};

    void setOptions(bool on, bool cards, int unit, int icons);
    // O sistema de medidas do sistema: o vento em mph e, com a unidade "do sistema", °F.
    void setSystemImperial(bool imperial);
    void setLocale(const QLocale &locale);
    // O relógio da ilha: as horas de pedir de novo e o "agora" da cidade.
    void setNow(const QDateTime &now);
    // O painel do clima abriu (mod: OpenWeather, 73771, e WeatherPanel::OnOpen, 56997).
    void panelOpened();
    // O que a fonte respondeu.
    void answer(const WeatherAnswer &answer);

    Q_INVOKABLE void search(const QString &city);
    Q_INVOKABLE void chooseDay(int day);
    // O botão do lugar: mostra ou esconde a busca (mod: Part::Change, 57059); Esc a esconde.
    Q_INVOKABLE void toggleChoosing();
    Q_INVOKABLE void stopChoosing();

    bool wanted() const { return m_on; }
    bool valid() const { return m_data.valid; }
    bool cards() const { return m_cards; }
    int icons() const { return m_icons; }
    QString temperatureText() const;
    QString skyIcon() const;
    QString skyEmoji() const;
    QString title() const;
    QString sunrise() const { return clock(m_data.sunrise); }
    QString sunset() const { return clock(m_data.sunset); }
    QVariantList details() const;
    QStringList detailLines() const;
    QVariantList days() const;
    int chosenDay() const { return m_day; }
    QVariantList hours() const;
    bool choosing() const { return m_choosing || !m_data.valid; }
    bool searching() const { return m_searching; }
    QString status() const { return m_status; }

    // O céu de um código WMO: o nome do ícone (mod: WeatherConceptOf, 33352, e os nomes
    // de kIcons, 32796), o emoji (WeatherEmoji, 55820) e as palavras (WeatherWords, 55869).
    static QString iconOf(int code, bool day);
    static QString emojiOf(int code, bool day);
    static QString wordsOf(int code);

signals:
    void changed();
    // Pede o clima: de uma cidade digitada, ou (vazio) do lugar guardado.
    void fetchRequested(const QString &search);

private:
    void request(const QString &search = QString());
    bool fahrenheit() const;
    QString degrees(double celsius) const;
    static QString clock(const QString &time);
    // A hora da cidade agora: a da busca mais o tempo desde ela (mod: GetWeather, 55784).
    QString cityNow() const;
    QList<WeatherDay> shownDays() const;

    bool m_on = false;
    bool m_cards = false;
    int m_unit = 0;
    int m_icons = 0;
    bool m_systemImperial = false;
    QLocale m_locale;
    QDateTime m_now;
    WeatherData m_data;
    QDateTime m_fetchedAt;
    QDateTime m_cityFetched; // interpreta a hora da fonte uma vez por resposta
    mutable qint64 m_cityMinute = -1;
    mutable QString m_cityNow;
    QDateTime m_nextTry; // inválido: pedir no próximo passo do relógio
    int m_retries = 0;
    QString m_shownNow; // o minuto da cidade da última vez que avisou
    int m_day = 0;
    bool m_choosing = false;
    bool m_searching = false;
    QString m_status;
};
