// As agendas: os eventos do usuário gravados em um arquivo .ics de uma pasta temporária,
// as agendas .ics por arquivo e por link (um servidor HTTP local, nunca a internet) e os
// feriados do KHolidays. Tudo na hora de São Paulo.
#include "agendas/agenda_reader.h"
#include "agendas/agendas.h"
#include "agendas/holidays.h"
#include "apoio/fake_http_server.h"
#include "apoio/teste.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimeZone>

static const QTimeZone kSaoPaulo("America/Sao_Paulo");

static QByteArray ics(const QByteArray &events)
{
    return "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//teste//ilha//PT\r\n" + events + "END:VCALENDAR\r\n";
}

class TesteAgendas : public QObject {
    Q_OBJECT

    const QDateTime m_outubro{QDate(2026, 10, 1), QTime(0, 0), kSaoPaulo};
    const QDateTime m_novembro{QDate(2026, 11, 1), QTime(0, 0), kSaoPaulo};

    // Uma agenda e o seu estado depois da leitura.
    static Agendas::Row lida(Agendas &agendas, const QDateTime &agora, int linha = 0)
    {
        agendas.refresh(agora);
        QTest::qWaitFor([&agendas] { return !agendas.busy(); }, 5000);
        return agendas.rows().value(linha);
    }

    static QByteArray umEvento()
    {
        return ics("X-WR-CALNAME:Trabalho\r\nBEGIN:VEVENT\r\nUID:a\r\nSUMMARY:Reunião\r\n"
                   "DTSTART:20261005T130000Z\r\nDTEND:20261005T140000Z\r\nEND:VEVENT\r\n");
    }

private slots:
    void umEventoEmOutroFusoApareceNaHoraLocal()
    {
        const CalendarEntries eventos = readIcs(ics("BEGIN:VEVENT\r\nUID:a\r\nSUMMARY:Reunião\r\n"
                                                    "DTSTART;TZID=America/New_York:20261005T090000\r\n"
                                                    "DTEND;TZID=America/New_York:20261005T100000\r\n"
                                                    "END:VEVENT\r\n"),
                                                m_outubro, m_novembro, kSaoPaulo)->entries;
        QCOMPARE(eventos.size(), 1);
        QCOMPARE(eventos[0].title, QStringLiteral("Reunião"));
        // 9h em Nova York (UTC-4 em outubro) são 10h em São Paulo (UTC-3).
        QCOMPARE(eventos[0].start.timeZone(), kSaoPaulo);
        QCOMPARE(eventos[0].start.time(), QTime(10, 0));
        QCOMPARE(eventos[0].end.time(), QTime(11, 0));
        QVERIFY(eventos[0].readOnly());
    }

    void asRepeticoesViramUmaOcorrenciaCadaDentroDoPeriodo()
    {
        const CalendarEntries eventos = readIcs(ics("BEGIN:VEVENT\r\nUID:b\r\nSUMMARY:Aula\r\n"
                                                    "DTSTART:20260928T120000Z\r\nDTEND:20260928T130000Z\r\n"
                                                    "RRULE:FREQ=WEEKLY;COUNT=4\r\nEND:VEVENT\r\n"),
                                                m_outubro, m_novembro, kSaoPaulo)->entries;
        // 28/9 fica fora; 5, 12 e 19 de outubro, às 9h locais.
        QCOMPARE(eventos.size(), 3);
        QCOMPARE(eventos[0].start, QDateTime(QDate(2026, 10, 5), QTime(9, 0), kSaoPaulo));
        QCOMPARE(eventos[2].start.date(), QDate(2026, 10, 19));
    }

    void umEventoDoDiaInteiroFicaNoSeuDia()
    {
        const CalendarEntries eventos = readIcs(ics("BEGIN:VEVENT\r\nUID:c\r\nSUMMARY:Viagem\r\n"
                                                    "DTSTART;VALUE=DATE:20261010\r\n"
                                                    "DTEND;VALUE=DATE:20261011\r\nEND:VEVENT\r\n"),
                                                m_outubro, m_novembro, kSaoPaulo)->entries;
        QCOMPARE(eventos.size(), 1);
        QVERIFY(eventos[0].allDay);
        QCOMPARE(eventos[0].start.date(), QDate(2026, 10, 10));
    }

    void umEventoDeTresDiasTerminaNaMeiaNoiteDoTerceiro()
    {
        const CalendarEntries eventos = readIcs(ics("BEGIN:VEVENT\r\nUID:d\r\nSUMMARY:Congresso\r\n"
                                                    "DTSTART;VALUE=DATE:20261010\r\n"
                                                    "DTEND;VALUE=DATE:20261013\r\nEND:VEVENT\r\n"),
                                                m_outubro, m_novembro, kSaoPaulo)->entries;
        QCOMPARE(eventos.size(), 1);
        QCOMPARE(eventos[0].start, QDateTime(QDate(2026, 10, 10), QTime(0, 0), kSaoPaulo));
        QCOMPARE(eventos[0].end, QDateTime(QDate(2026, 10, 13), QTime(0, 0), kSaoPaulo));
    }

    void umArquivoQueNaoEIcsNaoTemEventos()
    {
        QVERIFY(!readIcs("<html>não encontrado</html>", m_outubro, m_novembro, kSaoPaulo));
        // Um calendário vazio é lido: zero eventos, não um erro.
        QVERIFY(readIcs(ics(""), m_outubro, m_novembro, kSaoPaulo)->entries.isEmpty());
    }

    void oNomeDaAgendaVemDoCalendario()
    {
        QCOMPARE(readIcs(ics("X-WR-CALNAME:Trabalho\r\n"), m_outubro, m_novembro, kSaoPaulo)->name,
                 QStringLiteral("Trabalho"));
    }

    void umLinkELidoNaCorDaAgenda()
    {
        FakeHttpServer servidor;
        servidor.body = umEvento();
        Agendas agendas(kSaoPaulo);
        agendas.setAgendas({{servidor.url(), QColor(0xFF9F0A)}});
        QCOMPARE(agendas.rows().value(0).status, Agendas::Reading);
        const Agendas::Row linha = lida(agendas, m_outubro);
        QCOMPARE(linha.status, Agendas::Read);
        QCOMPARE(linha.name, QStringLiteral("Trabalho"));
        QCOMPARE(linha.count, 1);
        QCOMPARE(agendas.entries().size(), 1);
        QCOMPARE(agendas.entries()[0].color, QColor(0xFF9F0A));
        QCOMPARE(agendas.entries()[0].agenda, QStringLiteral("Trabalho"));
        QCOMPARE(agendas.entries()[0].start, QDateTime(QDate(2026, 10, 5), QTime(10, 0), kSaoPaulo));
    }

    void umLinkEConsultadoNoMaximoACada15Minutos()
    {
        FakeHttpServer servidor;
        servidor.body = umEvento();
        Agendas agendas(kSaoPaulo);
        agendas.setAgendas({{servidor.url(), QColor(0xFF9F0A)}});
        lida(agendas, m_outubro);
        QCOMPARE(servidor.requests, 1);
        lida(agendas, m_outubro.addSecs(14 * 60 + 59));
        QCOMPARE(servidor.requests, 1);
        lida(agendas, m_outubro.addSecs(15 * 60));
        QCOMPARE(servidor.requests, 2);
    }

    void depoisDeUmaFalhaOLinkVoltaASerConsultadoEm10Minutos()
    {
        FakeHttpServer servidor;
        servidor.status = 500;
        Agendas agendas(kSaoPaulo);
        agendas.setAgendas({{servidor.url(), QColor(0xFF9F0A)}});
        QCOMPARE(lida(agendas, m_outubro).status, Agendas::Unreadable);
        lida(agendas, m_outubro.addSecs(9 * 60));
        QCOMPARE(servidor.requests, 1);
        servidor.status = 200;
        servidor.body = umEvento();
        QCOMPARE(lida(agendas, m_outubro.addSecs(10 * 60)).status, Agendas::Read);
        QCOMPARE(servidor.requests, 2);
    }

    void umaPaginaQueNaoEIcsEAvisada()
    {
        FakeHttpServer servidor;
        servidor.body = "<html>Entrar na sua conta</html>";
        Agendas agendas(kSaoPaulo);
        agendas.setAgendas({{servidor.url(), QColor(0xFF9F0A)}});
        QCOMPARE(lida(agendas, m_outubro).status, Agendas::NotIcs);
        QVERIFY(agendas.entries().isEmpty());
    }

    void umArquivoELidoDeNovoACadaVez()
    {
        QTemporaryDir pasta;
        const QString caminho = pasta.filePath(QStringLiteral("feriados da escola.ics"));
        QFile arquivo(caminho);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write(ics("BEGIN:VEVENT\r\nUID:a\r\nSUMMARY:Prova\r\n"
                          "DTSTART;VALUE=DATE:20261010\r\nEND:VEVENT\r\n"));
        arquivo.close();
        Agendas agendas(kSaoPaulo);
        agendas.setAgendas({{caminho, QColor(0xBF5AF2)}});
        Agendas::Row linha = lida(agendas, m_outubro);
        QCOMPARE(linha.status, Agendas::Read);
        // Sem nome no calendário: o nome do arquivo.
        QCOMPARE(linha.name, QStringLiteral("feriados da escola"));
        QCOMPARE(agendas.entries().value(0).title, QStringLiteral("Prova"));
        QVERIFY(QFile::remove(caminho));
        QCOMPARE(lida(agendas, m_outubro.addSecs(60)).status, Agendas::Unreadable);
    }

    void soLinksHttpsOuCaminhosDeArquivos()
    {
        const QList<Agendas::Agenda> uma{{QStringLiteral("https://exemplo.org/a.ics"), QColor(0x0A84FF)}};
        QCOMPARE(Agendas::addError(QStringLiteral("ftp://exemplo.org/a.ics"), {}), Agendas::NotHttps);
        QCOMPARE(Agendas::addError(QStringLiteral("http://exemplo.org/a.ics"), {}), Agendas::NotHttps);
        QCOMPARE(Agendas::addError(QStringLiteral("webcal://exemplo.org/b.ics"), uma), Agendas::NoError);
        QCOMPARE(Agendas::addError(QStringLiteral("/home/eu/a.ics"), uma), Agendas::NoError);
        QCOMPARE(Agendas::addError(QStringLiteral("https://exemplo.org/a.ics"), uma), Agendas::AlreadyAdded);
        QList<Agendas::Agenda> doze;
        for (int i = 0; i < 12; ++i)
            doze << Agendas::Agenda{QStringLiteral("/agenda%1.ics").arg(i), QColor()};
        QCOMPARE(Agendas::addError(QStringLiteral("/outra.ics"), doze), Agendas::TooMany);
    }

    void aListaDeAgendasGuardadaComoNoMod()
    {
        // Uma por linha: "u", a cor em RRGGBB e o endereço (mod: o valor "agendas").
        const QList<Agendas::Agenda> lista{{QStringLiteral("https://exemplo.org/a.ics"), QColor(0x0A84FF)},
                                           {QStringLiteral("/home/eu/b c.ics"), QColor(0xFF9F0A)}};
        const QString texto = Agendas::format(lista);
        QCOMPARE(texto, QStringLiteral("u\t0A84FF\thttps://exemplo.org/a.ics\nu\tFF9F0A\t/home/eu/b c.ics"));
        QCOMPARE(Agendas::parse(texto), lista);
        // A cor de uma agenda nova: a seguinte da paleta do mod.
        QCOMPARE(Agendas::nextColor(lista), QColor(0xBF5AF2));
    }

    void osFeriadosOficiaisDoPaisSemInternet()
    {
        const CalendarEntries feriados = holidays(QStringLiteral("BR"), QStringLiteral("pt_BR"),
                                                  QDate(2026, 9, 1), QDate(2026, 11, 30));
        QStringList nomes;
        for (const CalendarEntry &feriado : feriados) {
            QVERIFY(feriado.holiday && feriado.allDay && feriado.readOnly());
            nomes << feriado.start.date().toString(Qt::ISODate) + QLatin1Char(' ') + feriado.title;
        }
        // Sem os comemorativos (Dia das Bruxas, Dia da Criança...).
        QCOMPARE(nomes, QStringList({"2026-09-07 Independência do Brasil", "2026-10-12 Nossa Senhora Aparecida",
                                     "2026-11-02 Finados", "2026-11-15 Proclamação da República",
                                     "2026-11-20 Dia da Consciência Negra"}));
        // O KHolidays dá o 9 de julho (Revolução Constitucionalista, só de São Paulo) como oficial.
        for (const CalendarEntry &feriado :
             holidays(QStringLiteral("BR"), QStringLiteral("pt_BR"), QDate(2026, 7, 1), QDate(2026, 7, 31)))
            QVERIFY2(feriado.start.date() != QDate(2026, 7, 9), qPrintable(feriado.title));
        // O KHolidays ainda dá o 20 de novembro como comemorativo; feriado nacional desde 2024.
        for (const CalendarEntry &feriado :
             holidays(QStringLiteral("BR"), QStringLiteral("pt_BR"), QDate(2023, 11, 1), QDate(2023, 11, 30)))
            QVERIFY(feriado.start.date() != QDate(2023, 11, 20));
        QVERIFY(holidays(QStringLiteral("AQ"), QString(), QDate(2026, 1, 1), QDate(2026, 12, 31)).isEmpty());
    }
};

ILHA_TEST_MAIN(TesteAgendas)
#include "teste_agendas.moc"
