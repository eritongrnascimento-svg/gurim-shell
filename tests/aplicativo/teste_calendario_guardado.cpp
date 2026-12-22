// O calendário ligado ao armazenamento e às agendas: os eventos e as agendas ficam no
// arquivo de configuração (em uma pasta temporária) e voltam quando a ilha reabre.
#include "aplicativo/calendar_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"

#include <QFile>
#include <QTimeZone>
#include <QTemporaryDir>

class TesteCalendarioGuardado : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    const QDateTime m_sabado{QDate(2026, 10, 3), QTime(20, 1, 50)};

    // Uma ilha com o seu armazenamento e as suas agendas.
    struct Ilha {
        SettingsStore opcoes;
        Agendas agendas{QTimeZone("America/Sao_Paulo")}; // as horas do teste não dependem do fuso da máquina
        IslandModel modelo;
        Ilha(const QString &arquivo, const QDateTime &agora)
            : opcoes(arquivo, padroesDoMod())
        {
            modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
            modelo.setNow(agora);
            bindCalendar(opcoes, agendas, modelo, [agora] { return agora; }, QStringLiteral("BR"),
                         QStringLiteral("pt_BR"));
        }
    };

    QString arquivo(const char *nome) const { return m_pasta.filePath(QLatin1String(nome)); }

private slots:
    void osEventosVoltamQuandoAIlhaReabre()
    {
        {
            Ilha ilha(arquivo("eventos"), m_sabado);
            ilha.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 21 * 60, true);
            ilha.modelo.calendar()->addEvent(QStringLiteral("Filme: \"o retorno\" = 2"), 22 * 60, false);
            QVERIFY(ilha.opcoes.value(QStringLiteral("events")).toString().contains(QStringLiteral("\tJantar\n")));
        }
        Ilha reaberta(arquivo("eventos"), m_sabado);
        const QVariantList linhas = reaberta.modelo.calendar()->dayEvents();
        QCOMPARE(linhas.size(), 2);
        QCOMPARE(linhas.value(0).toMap().value("title").toString(), QStringLiteral("Jantar"));
        QCOMPARE(linhas.value(1).toMap().value("title").toString(), QStringLiteral("Filme: \"o retorno\" = 2"));
    }

    void oLembreteQueTocouFicaGuardado()
    {
        {
            Ilha ilha(arquivo("lembrete"), m_sabado);
            ilha.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
            ilha.modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 30)));
            QVERIFY(ilha.modelo.reminderShown());
        }
        Ilha reaberta(arquivo("lembrete"), QDateTime(m_sabado.date(), QTime(20, 31)));
        reaberta.modelo.setNow(QDateTime(m_sabado.date(), QTime(20, 31)));
        QVERIFY(!reaberta.modelo.reminderShown());
    }

    // O backup importado numa ilha aberta: os eventos aparecem no calendário dela na hora.
    void osEventosDoBackupAparecemNaIlhaAberta()
    {
        Ilha velha(arquivo("backup-de"), m_sabado);
        velha.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 21 * 60, true);
        const Profiles perfisDaVelha(&velha.opcoes, profileKeys(), resetKeys());
        Ilha nova(arquivo("backup-para"), m_sabado);
        Profiles perfisDaNova(&nova.opcoes, profileKeys(), resetKeys());
        QVERIFY(nova.modelo.calendar()->dayEvents().isEmpty());
        QVERIFY(perfisDaNova.restoreBackup(perfisDaVelha.backupText()));
        QCOMPARE(nova.modelo.calendar()->dayEvents().value(0).toMap().value("title").toString(),
                 QStringLiteral("Jantar"));
        // Redefinir mantém os eventos.
        perfisDaNova.resetSettings();
        QCOMPARE(nova.modelo.calendar()->dayEvents().size(), 1);
    }

    void umaAgendaPorArquivoEntraNaPrimeiraCorEAparece()
    {
        const QString ics = m_pasta.filePath(QStringLiteral("aulas.ics"));
        QFile arquivoIcs(ics);
        QVERIFY(arquivoIcs.open(QIODevice::WriteOnly));
        arquivoIcs.write("BEGIN:VCALENDAR\r\nVERSION:2.0\r\nBEGIN:VEVENT\r\nUID:a\r\nSUMMARY:Aula\r\n"
                         "DTSTART:20261005T110000Z\r\nDTEND:20261005T120000Z\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n");
        arquivoIcs.close();
        Ilha ilha(arquivo("agendas"), m_sabado);
        CalendarModel *calendario = ilha.modelo.calendar();
        calendario->addAgenda(QStringLiteral("http://exemplo.org/a.ics"));
        QCOMPARE(calendario->agendaError(), QStringLiteral("Só links https ou caminhos de arquivos"));
        calendario->addAgenda(ics);
        QCOMPARE(calendario->agendaError(), QString());
        QCOMPARE(ilha.opcoes.value(QStringLiteral("agendas")).toString(), QStringLiteral("u\t0A84FF\t") + ics);
        QCOMPARE(calendario->agendaRows().value(0).toMap().value("name").toString(), QStringLiteral("aulas"));
        QCOMPARE(calendario->agendaRows().value(0).toMap().value("count").toInt(), 1);
        QCOMPARE(calendario->upcoming().value(0).toMap().value("text").toString(), QStringLiteral("08:00 · Aula"));
        calendario->addAgenda(QUrl::fromLocalFile(ics).toString());
        QCOMPARE(calendario->agendaError(), QStringLiteral("Já adicionada"));
        calendario->recolorAgenda(0, QColor(0xFF375F));
        QCOMPARE(calendario->upcoming().value(0).toMap().value("color").value<QColor>(), QColor(0xFF375F));
        calendario->removeAgenda(0);
        QVERIFY(calendario->upcoming().isEmpty());
        QCOMPARE(ilha.opcoes.value(QStringLiteral("agendas")).toString(), QString());
    }

    void duasAgendasVoltamQuandoAIlhaReabre()
    {
        {
            Ilha ilha(arquivo("duas"), m_sabado);
            ilha.modelo.calendar()->addAgenda(QStringLiteral("https://exemplo.org/a.ics"));
            ilha.modelo.calendar()->addAgenda(QStringLiteral("/tmp/inexistente/b c.ics"));
        }
        Ilha reaberta(arquivo("duas"), m_sabado);
        const QVariantList linhas = reaberta.modelo.calendar()->agendaRows();
        QCOMPARE(linhas.size(), 2);
        QCOMPARE(linhas.value(0).toMap().value("name").toString(), QStringLiteral("exemplo.org"));
        QCOMPARE(linhas.value(1).toMap().value("color").value<QColor>(), QColor(0xFF9F0A));
        QCOMPARE(linhas.value(1).toMap().value("name").toString(), QStringLiteral("b c"));
    }

    void osFeriadosSoComAOpcaoLigada()
    {
        Ilha ilha(arquivo("feriados"), m_sabado);
        QVERIFY(ilha.modelo.calendar()->upcomingHolidays().isEmpty());
        ilha.opcoes.setValue(QStringLiteral("calendarHolidays"), 1);
        QCOMPARE(ilha.modelo.calendar()->upcomingHolidays().value(0).toMap().value("text").toString(),
                 QStringLiteral("Nossa Senhora Aparecida"));
        ilha.opcoes.setValue(QStringLiteral("calendarHolidays"), 0);
        QVERIFY(ilha.modelo.calendar()->upcomingHolidays().isEmpty());
    }

    void aCorDeHojeEscolhidaNoPainelEGuardada()
    {
        Ilha ilha(arquivo("hoje"), m_sabado);
        ilha.modelo.calendar()->chooseCustomTodayColor(QColor(0xFFD60A));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("calendarToday")).toInt(), 2);
        QCOMPARE(ilha.modelo.calendar()->todayColor(), QColor(0xFFD60A));
        ilha.modelo.calendar()->chooseHidePastAfter(3);
        QCOMPARE(ilha.modelo.calendar()->hidePastAfter(), 3);
    }
};

ILHA_TEST_MAIN(TesteCalendarioGuardado)
#include "teste_calendario_guardado.moc"
