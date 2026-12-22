// O que o painel do calendário mostra: a hora grande, a data por extenso, o mês com hoje
// e a navegação. 3 de outubro de 2026 é um sábado; 1º de outubro, uma quinta-feira.
#include "apoio/teste.h"
#include "idioma/languages.h"
#include "modelo/calendar_model.h"
#include "modelo/island_model.h"

#include <QScopeGuard>
#include <QSignalSpy>

class TesteCalendario : public QObject {
    Q_OBJECT

    const QDateTime m_sabado{QDate(2026, 10, 3), QTime(20, 1, 50)};
    const QLocale m_portugues{QLocale::Portuguese, QLocale::Brazil};
    const QLocale m_ingles{QLocale::English, QLocale::UnitedStates};

    static QVariantMap dia(const CalendarModel *calendario, int indice)
    {
        return calendario->days().at(indice).toMap();
    }

private slots:
    void aHoraGrandeEADataPorExtenso()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        // No painel a hora tem sempre os segundos (mod: DrawCalendar, linha 38839).
        QCOMPARE(modelo.calendar()->timeText(), QStringLiteral("20:01:50"));
        QCOMPARE(modelo.calendar()->dateText(), QStringLiteral("Sábado, 3 de outubro de 2026"));
    }

    void aHoraGrandeSegueOFormatoDoRelogio()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        ClockOptions opcoes;
        opcoes.format = 2;
        modelo.setClockOptions(opcoes);
        QCOMPARE(modelo.calendar()->timeText(), QStringLiteral("8:01:50 PM"));
    }

    void oMesDeHojeComHojeDestacado()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        const CalendarModel *calendario = modelo.calendar();
        QCOMPARE(calendario->title(), QStringLiteral("Outubro de 2026"));
        // A semana começa no domingo no Brasil.
        QCOMPARE(calendario->weekdays(), QStringList({"D", "S", "T", "Q", "Q", "S", "S"}));
        // Seis semanas: os quatro últimos dias de setembro, outubro, e o começo de novembro.
        QCOMPARE(calendario->days().size(), 42);
        QCOMPARE(dia(calendario, 0).value("day").toInt(), 27);
        QVERIFY(!dia(calendario, 0).value("inMonth").toBool());
        QCOMPARE(dia(calendario, 4).value("day").toInt(), 1);
        QVERIFY(dia(calendario, 4).value("inMonth").toBool());
        QCOMPARE(dia(calendario, 34).value("day").toInt(), 31);
        QCOMPARE(dia(calendario, 35).value("day").toInt(), 1);
        QVERIFY(!dia(calendario, 35).value("inMonth").toBool());
        for (int i = 0; i < 42; ++i)
            QCOMPARE(dia(calendario, i).value("today").toBool(), i == 6);
    }

    void asSetasMudamOMes()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        CalendarModel *calendario = modelo.calendar();
        QSignalSpy mudou(calendario, &CalendarModel::monthChanged);
        calendario->nextMonth();
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(calendario->title(), QStringLiteral("Novembro de 2026"));
        // 1º de novembro de 2026 é um domingo; hoje não está nesse mês.
        QCOMPARE(dia(calendario, 0).value("day").toInt(), 1);
        for (int i = 0; i < 42; ++i)
            QVERIFY(!dia(calendario, i).value("today").toBool());
        calendario->previousMonth();
        calendario->previousMonth();
        QCOMPARE(calendario->title(), QStringLiteral("Setembro de 2026"));
        calendario->nextMonth();
        calendario->nextMonth();
        calendario->nextMonth();
        calendario->nextMonth();
        QCOMPARE(calendario->title(), QStringLiteral("Janeiro de 2027"));
    }

    void oMesMostradoNaoMudaComOPassarDosSegundos()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        modelo.calendar()->nextMonth();
        QSignalSpy mudou(modelo.calendar(), &CalendarModel::monthChanged);
        modelo.setNow(m_sabado.addSecs(1));
        QCOMPARE(modelo.calendar()->timeText(), QStringLiteral("20:01:51"));
        QCOMPARE(modelo.calendar()->title(), QStringLiteral("Novembro de 2026"));
        QCOMPARE(mudou.count(), 0);
    }

    void aMeiaNoiteODestaqueMudaDeDia()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        modelo.setNow(QDateTime(QDate(2026, 10, 4), QTime(0, 0, 0)));
        QVERIFY(dia(modelo.calendar(), 7).value("today").toBool());
        QVERIFY(!dia(modelo.calendar(), 6).value("today").toBool());
    }

    void abrirOPainelVoltaAoMesDeHoje()
    {
        IslandModel modelo;
        modelo.setLocale(m_portugues);
        modelo.setNow(m_sabado);
        modelo.clickItem(QStringLiteral("clock"), 30);
        modelo.calendar()->nextMonth();
        modelo.closePanel();
        modelo.clickItem(QStringLiteral("clock"), 30);
        QCOMPARE(modelo.calendar()->title(), QStringLiteral("Outubro de 2026"));
    }

    // Em inglês, com os textos em inglês: os formatos de data vêm com eles.
    void asDatasSeguemOIdiomaEscolhido()
    {
        Languages::install(QStringLiteral("en"));
        auto devolve = qScopeGuard([] { Languages::install(QStringLiteral("pt")); });
        IslandModel modelo;
        modelo.setLocale(m_ingles);
        modelo.setNow(m_sabado);
        const CalendarModel *calendario = modelo.calendar();
        QCOMPARE(calendario->dateText(), QStringLiteral("Saturday, October 3, 2026"));
        QCOMPARE(calendario->title(), QStringLiteral("October 2026"));
        QCOMPARE(calendario->weekdays(), QStringList({"S", "M", "T", "W", "T", "F", "S"}));
        QCOMPARE(calendario->timeText(), QStringLiteral("8:01:50 PM"));
        QCOMPARE(calendario->dayTitle(), QStringLiteral("Events, October 3"));
    }
};

ILHA_TEST_MAIN(TesteCalendario)
#include "teste_calendario.moc"
