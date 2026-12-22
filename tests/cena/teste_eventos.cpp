// Os eventos do usuário no calendário: criar, editar e apagar, o lembrete na pílula e o
// lembrete perdido. 3 de outubro de 2026, um sábado, às 20:01:50.
#include "apoio/teste.h"
#include "modelo/calendar_model.h"
#include "modelo/island_model.h"

#include <QSignalSpy>

class TesteEventos : public QObject {
    Q_OBJECT

    const QDateTime m_sabado{QDate(2026, 10, 3), QTime(20, 1, 50)};

    static void preparar(IslandModel &modelo, const QDateTime &agora)
    {
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(agora);
    }
    static QVariantMap linha(const CalendarModel *calendario, int indice)
    {
        return calendario->dayEvents().value(indice).toMap();
    }
    static QStringList titulos(const CalendarModel *calendario)
    {
        QStringList titulos;
        for (const QVariant &linha : calendario->dayEvents())
            titulos << linha.toMap().value("title").toString();
        return titulos;
    }

    static CalendarEntry daAgenda(const QString &titulo, const QDateTime &inicio, int minutos = 60)
    {
        CalendarEntry evento;
        evento.title = titulo;
        evento.start = inicio;
        evento.end = inicio.addSecs(minutos * 60);
        evento.color = QColor(0xFF9F0A);
        evento.agenda = QStringLiteral("Trabalho");
        return evento;
    }
    static CalendarEntry feriado(const QString &nome, const QDate &dia)
    {
        CalendarEntry evento;
        evento.title = nome;
        evento.start = QDateTime(dia, QTime(0, 0));
        evento.end = QDateTime(dia.addDays(1), QTime(0, 0));
        evento.allDay = evento.holiday = true;
        return evento;
    }

private slots:
    void umEventoNovoApareceNoDiaEscolhido()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        QCOMPARE(calendario->dayTitle(), QStringLiteral("Eventos, 3 de outubro"));
        QVERIFY(calendario->dayEvents().isEmpty());
        calendario->addEvent(QStringLiteral("Jantar"), 21 * 60 + 30, true);
        QCOMPARE(titulos(calendario), QStringList{"Jantar"});
        QCOMPARE(linha(calendario, 0).value("time").toString(), QStringLiteral("21:30"));
        QCOMPARE(linha(calendario, 0).value("kind").toString(), QStringLiteral("user"));
        QVERIFY(linha(calendario, 0).value("remind").toBool());
        // O dia ganha o ponto de evento no mês (hoje é o índice 6 da grade).
        QVERIFY(calendario->days().at(6).toMap().value("hasEvents").toBool());
        QVERIFY(!calendario->days().at(7).toMap().value("hasEvents").toBool());
    }

    void outroDiaEscolhidoRecebeOEvento()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->selectDay(9); // terça, 6 de outubro
        QCOMPARE(calendario->dayTitle(), QStringLiteral("Eventos, 6 de outubro"));
        QVERIFY(calendario->days().at(9).toMap().value("selected").toBool());
        calendario->addEvent(QStringLiteral("Dentista"), -1, false);
        QCOMPARE(linha(calendario, 0).value("time").toString(), QStringLiteral("Dia todo"));
        calendario->selectDay(6);
        QVERIFY(calendario->dayEvents().isEmpty());
    }

    void umTituloVazioViraEvento()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->addEvent(QStringLiteral("  "), 22 * 60, true);
        QCOMPARE(titulos(modelo.calendar()), QStringList{"Evento"});
    }

    void editarEApagar()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        const QString jantar = calendario->addEvent(QStringLiteral("Jantar"), 21 * 60, true);
        calendario->addEvent(QStringLiteral("Filme"), 22 * 60, false);
        calendario->updateEvent(jantar, QStringLiteral("Jantar fora"), 23 * 60, false);
        // Em ordem de hora.
        QCOMPARE(titulos(calendario), QStringList({"Filme", "Jantar fora"}));
        QCOMPARE(linha(calendario, 1).value("time").toString(), QStringLiteral("23:00"));
        QVERIFY(!linha(calendario, 1).value("remind").toBool());
        calendario->removeEvent(jantar);
        QCOMPARE(titulos(calendario), QStringList{"Filme"});
    }

    void osEventosSaoGuardadosComoNoMod()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        QSignalSpy editados(calendario, &CalendarModel::eventsEdited);
        const QString id = calendario->addEvent(QStringLiteral("Jantar"), 21 * 60 + 30, true);
        QCOMPARE(editados.count(), 1);
        // id, ano, mês, dia, minuto do dia, lembrete, já tocou, título (mod: SaveEvents).
        QCOMPARE(calendario->eventsText(), id + QStringLiteral("\t2026\t10\t3\t1290\t1\t0\tJantar"));
        // Outra ilha lê o mesmo texto.
        IslandModel outra;
        preparar(outra, m_sabado);
        outra.calendar()->setEventsText(calendario->eventsText());
        QCOMPARE(titulos(outra.calendar()), QStringList{"Jantar"});
    }

    void oLembreteSaiDaPilulaNaHoraMarcada()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 29, 59)));
        QVERIFY(calendario->reminder().isEmpty());
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 30, 0)));
        QCOMPARE(calendario->reminder().value("title").toString(), QStringLiteral("Jantar"));
        QCOMPARE(calendario->reminder().value("text").toString(), QStringLiteral("20:30"));
        QVERIFY(modelo.reminderShown());
        // Fica até ser fechado; tocou uma vez só.
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 45, 0)));
        QVERIFY(modelo.reminderShown());
        modelo.dismissReminder();
        QVERIFY(!modelo.reminderShown());
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 46, 0)));
        QVERIFY(calendario->reminder().isEmpty());
        QVERIFY(calendario->eventsText().contains(QStringLiteral("\t1\t1\tJantar")));
    }

    void semOSinoNaoHaLembrete()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, false);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 30, 0)));
        QVERIFY(modelo.calendar()->reminder().isEmpty());
    }

    void oLembreteDoDiaTodoTocaAs9h()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->selectDay(7); // domingo, 4 de outubro
        modelo.calendar()->addEvent(QStringLiteral("Feira"), -1, true);
        modelo.setNow(QDateTime(QDate(2026, 10, 4), QTime(9, 0, 0)));
        QCOMPARE(modelo.calendar()->reminder().value("text").toString(), QStringLiteral("Dia todo"));
    }

    void comOComputadorSuspensoOLembreteApareceUmaVezComoPerdido()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        // Suspenso das 20:02 às 23:10: o relógio da ilha salta.
        modelo.setNow(QDateTime(m_sabado.date(), QTime(23, 10, 0)));
        QCOMPARE(calendario->reminder().value("text").toString(), QStringLiteral("20:30  ·  Perdido"));
        QVERIFY(calendario->reminder().value("missed").toBool());
        modelo.dismissReminder();
        modelo.setNow(QDateTime(m_sabado.date(), QTime(23, 10, 1)));
        QVERIFY(calendario->reminder().isEmpty());
        // Reaberta a ilha com os eventos guardados, não aparece de novo.
        IslandModel outra;
        preparar(outra, QDateTime(m_sabado.date(), QTime(23, 11, 0)));
        outra.calendar()->setEventsText(calendario->eventsText());
        outra.setNow(QDateTime(m_sabado.date(), QTime(23, 11, 1)));
        QVERIFY(outra.calendar()->reminder().isEmpty());
    }

    void ateDoisMinutosDeAtrasoAindaEstaNaHora()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 32, 0)));
        QVERIFY(!modelo.calendar()->reminder().value("missed").toBool());
        QVERIFY(!modelo.calendar()->reminder().isEmpty());
    }

    void maisDeDozeHorasDepoisOLembreteNaoAparece()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        modelo.setNow(QDateTime(QDate(2026, 10, 4), QTime(8, 31, 0)));
        QVERIFY(modelo.calendar()->reminder().isEmpty());
        QVERIFY(modelo.calendar()->eventsText().contains(QStringLiteral("\t1\t1\tJantar")));
    }

    void umEventoCriadoNoPassadoNaoTocaMasVoltaATocarSeForAdiado()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        const QString id = calendario->addEvent(QStringLiteral("Café"), 8 * 60, true);
        modelo.setNow(m_sabado.addSecs(1));
        QVERIFY(calendario->reminder().isEmpty());
        calendario->updateEvent(id, QStringLiteral("Café"), 20 * 60 + 10, true);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 10, 0)));
        QCOMPARE(calendario->reminder().value("title").toString(), QStringLiteral("Café"));
    }

    void oLembreteEsperaOPainelFechar()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        modelo.clickItem(QStringLiteral("clock"), 30);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 30, 0)));
        QVERIFY(!modelo.reminderShown());
        modelo.closePanel();
        QVERIFY(modelo.reminderShown());
    }

    void oLembreteTrazAPilulaDeVoltaDaLinhaEElaNaoEscondeEnquantoEleEstaLa()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        modelo.setAutoHide(true);
        modelo.advanceTime(5);
        QVERIFY(modelo.minimized());
        modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 30, 0)));
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(5);
        QVERIFY(!modelo.minimized());
        modelo.dismissReminder();
        modelo.advanceTime(5);
        QVERIFY(modelo.minimized());
    }

    void oCliqueNoLembreteAbreOCalendarioNoDiaDoEvento()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->selectDay(7);
        calendario->addEvent(QStringLiteral("Feira"), 8 * 60, true);
        modelo.setNow(QDateTime(QDate(2026, 10, 4), QTime(8, 0, 0)));
        modelo.openReminder();
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(calendario->dayTitle(), QStringLiteral("Eventos, 4 de outubro"));
        QVERIFY(calendario->reminder().isEmpty());
    }

    void apagarOsEventosPassados()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->selectDay(5); // sexta, 2 de outubro
        calendario->addEvent(QStringLiteral("Ontem"), 10 * 60, false);
        calendario->selectDay(6);
        calendario->addEvent(QStringLiteral("Hoje cedo"), 8 * 60, false);
        QCOMPARE(calendario->eventCount(), 2);
        QCOMPARE(calendario->pastEventCount(), 1);
        calendario->deletePastEvents();
        QCOMPARE(calendario->eventCount(), 1);
        QCOMPARE(titulos(calendario), QStringList{"Hoje cedo"});
    }

    void osEventosDasAgendasNaCorDeCadaUmaESoParaLeitura()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->setAgendaEntries({daAgenda("Plantão", QDateTime(m_sabado.date(), QTime(22, 0)))});
        calendario->addEvent(QStringLiteral("Jantar"), 21 * 60, true);
        // As agendas antes dos eventos do usuário (mod: DrawEvents).
        QCOMPARE(titulos(calendario), QStringList({"Plantão", "Jantar"}));
        QCOMPARE(linha(calendario, 0).value("kind").toString(), QStringLiteral("agenda"));
        QCOMPARE(linha(calendario, 0).value("color").value<QColor>(), QColor(0xFF9F0A));
        QCOMPARE(linha(calendario, 0).value("id").toString(), QString());
        QCOMPARE(calendario->days().at(6).toMap().value("color").value<QColor>(), QColor(0xFF9F0A));
    }

    void umEventoDeVariosDiasApareceEmCadaUm()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarEntry congresso = daAgenda("Congresso", QDateTime(QDate(2026, 10, 10), QTime(0, 0)));
        congresso.allDay = true;
        congresso.end = QDateTime(QDate(2026, 10, 13), QTime(0, 0)); // 10, 11 e 12
        modelo.calendar()->setAgendaEntries({congresso});
        // 10 de outubro é o índice 13 da grade.
        for (int indice = 12; indice <= 16; ++indice) {
            const bool noDia = indice >= 13 && indice <= 15;
            QCOMPARE(modelo.calendar()->days().at(indice).toMap().value("hasEvents").toBool(), noDia);
            modelo.calendar()->selectDay(indice);
            QCOMPARE(titulos(modelo.calendar()), noDia ? QStringList{"Congresso"} : QStringList());
        }
    }

    void depoisDeQuatroEventosDaAgendaOResto()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarEntries muitos;
        for (int hora = 8; hora < 14; ++hora)
            muitos << daAgenda(QStringLiteral("Aula %1").arg(hora), QDateTime(QDate(2026, 10, 5), QTime(hora, 0)));
        modelo.calendar()->setAgendaEntries(muitos);
        modelo.calendar()->selectDay(8);
        QCOMPARE(titulos(modelo.calendar()), QStringList({"Aula 8", "Aula 9", "Aula 10", "Aula 11", "+2 mais"}));
    }

    void osProximosEventosSaoOsDasAgendasDaquiParaFrente()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarEntries agenda{daAgenda("Antes", QDateTime(m_sabado.date(), QTime(19, 0))),
                               daAgenda("Plantão", QDateTime(m_sabado.date(), QTime(22, 0))),
                               daAgenda("Reunião", QDateTime(QDate(2026, 10, 5), QTime(10, 0))),
                               daAgenda("Aula", QDateTime(QDate(2026, 10, 6), QTime(8, 0))),
                               daAgenda("Prova", QDateTime(QDate(2026, 10, 7), QTime(8, 0))),
                               daAgenda("Ano novo", QDateTime(QDate(2027, 1, 1), QTime(0, 0)))};
        agenda[5].allDay = true;
        modelo.calendar()->setAgendaEntries(agenda);
        QStringList proximos;
        for (const QVariant &linha : modelo.calendar()->upcoming())
            proximos << linha.toMap().value("date").toString() + QLatin1Char('|') + linha.toMap().value("text").toString();
        QCOMPARE(proximos, QStringList({"3 out.|22:00 · Plantão", "5 out.|10:00 · Reunião", "6 out.|08:00 · Aula",
                                        "7 out.|08:00 · Prova"}));
        modelo.setNow(QDateTime(QDate(2026, 12, 31), QTime(12, 0)));
        // Outro ano: com o ano; do dia todo, só o título.
        QCOMPARE(modelo.calendar()->upcoming().value(0).toMap().value("date").toString(), QStringLiteral("1 jan. 2027"));
        QCOMPARE(modelo.calendar()->upcoming().value(0).toMap().value("text").toString(), QStringLiteral("Ano novo"));
    }

    void osPassadosSomemDepoisDoPrazoEscolhido()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->setAgendaEntries({daAgenda("Reunião", QDateTime(QDate(2026, 9, 28), QTime(10, 0)))});
        calendario->showDate(QDate(2026, 9, 28));
        calendario->addEvent(QStringLiteral("Médico"), 15 * 60, false);
        // Padrão: nunca.
        QCOMPARE(titulos(calendario), QStringList({"Reunião", "Médico"}));
        calendario->setHidePastAfter(1); // 1 dia: 28/9 já passou disso
        QVERIFY(calendario->dayEvents().isEmpty());
        QCOMPARE(calendario->hiddenCount(), 2);
        calendario->setHidePastAfter(2); // 7 dias: ainda não
        QCOMPARE(calendario->dayEvents().size(), 2);
        modelo.setNow(QDateTime(QDate(2026, 10, 5), QTime(15, 1)));
        QCOMPARE(calendario->hiddenCount(), 2);
        calendario->showHidden();
        QCOMPARE(titulos(calendario), QStringList({"Reunião", "Médico"}));
        calendario->setHidePastAfter(3); // 30 dias
        calendario->showDate(QDate(2026, 9, 29));
        calendario->showDate(QDate(2026, 9, 28));
        QCOMPARE(calendario->hiddenCount(), 0);
        // O ponto do dia no mês continua.
        calendario->setHidePastAfter(1);
        QVERIFY(calendario->days().at(29).toMap().value("hasEvents").toBool()); // 28/9
    }

    void osFeriadosNoMesNoDiaENosProximos()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->setHolidays({feriado("Nossa Senhora Aparecida", QDate(2026, 10, 12)),
                                 feriado("Finados", QDate(2026, 11, 2))});
        // 12 de outubro, segunda: índice 15 da grade.
        QVERIFY(calendario->days().at(15).toMap().value("holiday").toBool());
        QVERIFY(!calendario->days().at(14).toMap().value("holiday").toBool());
        calendario->selectDay(15);
        QCOMPARE(titulos(calendario), QStringList{"Nossa Senhora Aparecida"});
        QCOMPARE(linha(calendario, 0).value("kind").toString(), QStringLiteral("holiday"));
        QCOMPARE(calendario->selectedHoliday(), QStringLiteral("Nossa Senhora Aparecida"));
        QCOMPARE(calendario->upcomingHolidays().size(), 2);
        QCOMPARE(calendario->upcomingHolidays().value(1).toMap().value("date").toString(), QStringLiteral("2 nov."));
    }

    void oCartaoMostraODiaEscolhido()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        calendario->selectDay(9);
        QCOMPARE(calendario->selectedWeekday(), QStringLiteral("Terça-feira"));
        QCOMPARE(calendario->selectedMonth(), QStringLiteral("Outubro"));
        QCOMPARE(calendario->selectedDay(), 6);
        QCOMPARE(calendario->selectedWeek(), 41);
    }

    void aCorDeHoje()
    {
        IslandModel modelo;
        preparar(modelo, m_sabado);
        CalendarModel *calendario = modelo.calendar();
        QCOMPARE(calendario->todayColor(), QColor(0xFF453A));
        QCOMPARE(calendario->todayInk(), QColor(Qt::white));
        modelo.look()->setSystemColors(QColor(0x3DAEE9), true);
        calendario->setTodayColor(1, QColor(0xFF453A));
        QCOMPARE(calendario->todayColor(), QColor(0x3DAEE9));
        calendario->setTodayColor(2, QColor(0xFFD60A));
        QCOMPARE(calendario->todayColor(), QColor(0xFFD60A));
        // Amarelo é claro: o número fica escuro.
        QVERIFY(calendario->todayInk().lightness() < 30);
        QSignalSpy pedido(calendario, &CalendarModel::optionRequested);
        calendario->chooseCustomTodayColor(QColor(0x64D2FF));
        QCOMPARE(pedido.count(), 2);
        QCOMPARE(pedido.at(0).at(0).toString(), QStringLiteral("calendarTodayColor"));
        QCOMPARE(pedido.at(0).at(1).toInt(), 0x64D2FF);
    }
};

ILHA_TEST_MAIN(TesteEventos)
#include "teste_eventos.moc"
