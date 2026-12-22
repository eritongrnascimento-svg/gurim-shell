// Os relógios de outras cidades (mod: WorldClock, ReadWorldClocks e WorldClocksTipText, 60305-60438;
// o item na pílula, 105813; as dicas, 15152 e 110746; o clique, 118545; UpdateExtraItems, 102138):
// a hora certa em cada fuso (também na mudança de horário de verão) e o dia à frente ou atrás, a
// ordem e o limite, o item só com as opções, a dica do relógio com "dentro do relógio", o clique que
// abre o editor, e os fusos que vêm do relógio do Plasma (um arquivo só lido e vigiado). A hora é a que o teste
// dá à ilha, e o fuso daqui é fixo (TZ): nada depende da hora nem do fuso da máquina.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"
#include "modelo/world_clocks_model.h"

#include <QSaveFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <ctime>

class TesteRelogiosMundiais : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    // Dia 14 de janeiro de 2026, 20:00 em Greenwich: 05:00 do dia 15 em Tóquio (o fuso daqui).
    static QDateTime aqui(int mes, int dia, int hora, int minuto = 0)
    {
        return QDateTime(QDate(2026, mes, dia), QTime(hora, minuto)); // hora local, a de Tóquio
    }
    static QDateTime utc(int mes, int dia, int hora, int minuto = 0)
    {
        return QDateTime(QDate(2026, mes, dia), QTime(hora, minuto), QTimeZone::utc());
    }
    struct Modelo {
        WorldClocksModel relogios;
        Modelo(const QString &fusos, bool ligado = true, bool dentro = false)
        {
            relogios.setClockFormat(1, QLocale::c());
            relogios.setOptions(ligado, dentro);
            relogios.setStored(fusos);
        }
        QStringList linhas()
        {
            QStringList l;
            for (const QVariant &c : relogios.clocks())
                l << c.toMap().value(QStringLiteral("name")).toString() + QLatin1Char(' ')
                        + c.toMap().value(QStringLiteral("text")).toString();
            return l;
        }
    };
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        Ilha(const QString &arquivo, int ligado = 1, int dentro = 0) : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandClockFormat"), 1);
            opcoes.setValue(QStringLiteral("islandWorldClocks"), ligado);
            opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), dentro);
            bindOptions(opcoes, modelo);
            modelo.setNow(aqui(1, 15, 5));
        }
        bool temItem() { return modelo.items().contains(QStringLiteral("worldClocks")); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    void initTestCase()
    {
        // O fuso daqui, fixo: Tóquio não tem horário de verão.
        qputenv("TZ", "Asia/Tokyo");
        tzset();
    }

    // Mod 60404-60411: o nome e a hora de cada fuso, na ordem em que foram adicionados.
    void aHoraCertaEmCadaFusoNaOrdemDoMod()
    {
        Modelo m(QStringLiteral("America/New_York\nEurope/London"));
        m.relogios.setNow(aqui(1, 15, 5));
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("New York 15:00 −1"), QStringLiteral("London 20:00 −1")}));
        const QVariantMap nova = m.relogios.clocks().first().toMap();
        QCOMPARE(nova.value(QStringLiteral("time")).toString(), QStringLiteral("15:00"));
        QCOMPARE(nova.value(QStringLiteral("days")).toInt(), -1);
    }

    // Mod 60412-60416: os dias à frente ou atrás daqui, de -1 a 1 (nunca mais que um).
    void oDiaAFrenteOuAtrasFicaEntreMenosUmEUm()
    {
        Modelo m(QStringLiteral("Pacific/Auckland\nAmerica/Los_Angeles"));
        // 20:00 em Greenwich do dia 14: Auckland (+13) é 09:00 do dia 15, o mesmo dia de Tóquio (05:00 do 15).
        m.relogios.setNow(utc(1, 14, 20));
        QCOMPARE(m.relogios.clocks().at(0).toMap().value(QStringLiteral("days")).toInt(), 0);
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("days")).toInt(), -1);
        // 12:00 em Greenwich: Tóquio 21:00 do 14, Auckland 01:00 do 15 (um dia à frente).
        m.relogios.setNow(utc(1, 14, 12));
        QCOMPARE(m.linhas().first(), QStringLiteral("Auckland 01:00 +1"));
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("days")).toInt(), 0);
        // O Havaí, bem atrás de Tóquio, nunca passa de -1.
        Modelo longe(QStringLiteral("Pacific/Honolulu"));
        longe.relogios.setNow(utc(1, 14, 12));
        QCOMPARE(longe.relogios.clocks().first().toMap().value(QStringLiteral("days")).toInt(), 0);
        longe.relogios.setNow(utc(1, 14, 18));
        QCOMPARE(longe.relogios.clocks().first().toMap().value(QStringLiteral("days")).toInt(), -1);
    }

    // A mudança de horário de verão: Nova York pulou de 02:00 para 03:00 em 8 de março de 2026
    // (07:00 em Greenwich), e Londres em 29 de março (01:00).
    void aHoraCertaNaMudancaDoHorarioDeVerao()
    {
        Modelo m(QStringLiteral("America/New_York\nEurope/London"));
        m.relogios.setNow(utc(3, 8, 6, 30));
        QCOMPARE(m.relogios.clocks().at(0).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("01:30"));
        m.relogios.setNow(utc(3, 8, 7, 30));
        QCOMPARE(m.relogios.clocks().at(0).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("03:30"));
        m.relogios.setNow(utc(3, 29, 0, 30));
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("00:30"));
        m.relogios.setNow(utc(3, 29, 1, 30));
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("02:30"));
        // O mesmo fuso em janeiro e em julho: a hora de Londres muda com a estação, a de Tóquio não.
        m.relogios.setNow(utc(7, 1, 12));
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("13:00"));
        m.relogios.setNow(utc(1, 1, 12));
        QCOMPARE(m.relogios.clocks().at(1).toMap().value(QStringLiteral("time")).toString(), QStringLiteral("12:00"));
    }

    // Mod 102132: só a mudança da hora de algum relógio avisa; no mesmo minuto, nada.
    void soAvisaQuandoAHoraDeAlgumMuda()
    {
        Modelo m(QStringLiteral("America/New_York"));
        m.relogios.setNow(aqui(1, 15, 5, 0));
        QSignalSpy mudou(&m.relogios, &WorldClocksModel::changed);
        m.relogios.setNow(aqui(1, 15, 5, 0).addSecs(30));
        QCOMPARE(mudou.size(), 0);
        m.relogios.setNow(aqui(1, 15, 5, 1));
        QCOMPARE(mudou.size(), 1);
    }

    // Mod 60408 e 60410: o nome escolhido, ou o do fuso (aqui, a cidade); o que não se acha fica de fora.
    void oNomeEscolhidoOuADoFusoEOFusoDesconhecidoFicaDeFora()
    {
        Modelo m(QStringLiteral("America/Sao_Paulo\tCasa\nAmerica/Sao_Paulo2\nAsia/Kolkata"));
        m.relogios.setNow(aqui(1, 15, 5));
        // O limite é de dois: o terceiro nem entra na lista.
        QCOMPARE(m.relogios.zones().size(), 2);
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("Casa 17:00 −1")}));
        Modelo n(QStringLiteral("America/Argentina/Buenos_Aires\nAsia/Kolkata"));
        n.relogios.setNow(aqui(1, 15, 5));
        QCOMPARE(n.linhas(), (QStringList{QStringLiteral("Buenos Aires 17:00 −1"), QStringLiteral("Kolkata 01:30")}));
    }

    // Mod 60384: até dois relógios; sem repetir; um fuso que não existe não entra; tirar guarda a ordem.
    void adicionarETirarNaOrdemELimite()
    {
        Modelo m{QString()};
        m.relogios.setNow(aqui(1, 15, 5));
        QSignalSpy guardou(&m.relogios, &WorldClocksModel::storedChanged);
        QVERIFY(!m.relogios.add(QStringLiteral("Nao/Existe")));
        QVERIFY(m.relogios.add(QStringLiteral("Europe/Paris"), QStringLiteral("  Paris  ")));
        QVERIFY(!m.relogios.add(QStringLiteral("Europe/Paris")));
        QVERIFY(m.relogios.add(QStringLiteral("Asia/Tokyo")));
        QVERIFY(!m.relogios.canAdd());
        QVERIFY(!m.relogios.add(QStringLiteral("America/New_York")));
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("Paris 21:00 −1"), QStringLiteral("Tokyo 05:00")}));
        QCOMPARE(guardou.size(), 2);
        QCOMPARE(guardou.last().first().toString(), QStringLiteral("Europe/Paris\tParis\nAsia/Tokyo"));
        m.relogios.remove(0);
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("Tokyo 05:00")}));
        QVERIFY(m.relogios.canAdd());
        QCOMPARE(guardou.last().first().toString(), QStringLiteral("Asia/Tokyo"));
        m.relogios.remove(7); // fora da lista: nada
        QCOMPARE(guardou.size(), 3);
    }

    // Mod 60425-60438: a dica do relógio lista os relógios (um dia à frente ou atrás marcado) ou diz onde
    // adicionar; só com as duas opções (15152); a do item (110751) não marca o dia.
    void aDicaDoRelogioEADoItem()
    {
        Modelo m(QStringLiteral("America/New_York\nAsia/Kolkata"), true, true);
        m.relogios.setNow(aqui(1, 15, 5));
        QCOMPARE(m.relogios.clockTip(), QStringLiteral("New York  15:00 −1\nKolkata  01:30"));
        QCOMPARE(m.relogios.itemTip(), QStringLiteral("New York  15:00\nKolkata  01:30"));
        m.relogios.setOptions(true, false);
        QCOMPARE(m.relogios.clockTip(), QString());
        m.relogios.setOptions(false, true);
        QCOMPARE(m.relogios.clockTip(), QString());
        Modelo vazio{QString(), true, true};
        vazio.relogios.setNow(aqui(1, 15, 5));
        QVERIFY(vazio.relogios.clockTip().contains(QStringLiteral("Relógios mundiais")));
        QCOMPARE(vazio.relogios.itemTip(), vazio.relogios.clockTip());
    }

    // O formato da hora é o do relógio da ilha: 12 horas com AM e PM.
    void aHoraSegueOFormatoDoRelogio()
    {
        Modelo m(QStringLiteral("America/New_York"));
        m.relogios.setClockFormat(2, QLocale::c());
        m.relogios.setNow(aqui(1, 15, 5));
        QCOMPARE(m.relogios.clocks().first().toMap().value(QStringLiteral("time")).toString(), QStringLiteral("3:00 PM"));
    }

    // Mod 60341-60420: os relógios são os do sistema (aqui o relógio digital do Plasma), relidos quando mudam.
    // O arquivo é só lido; "Local", repetidos e desconhecidos ficam de fora; cabem dois (60384); o nome é a
    // cidade (60410); valem no lugar da lista da ilha, que volta quando o Plasma fica sem fusos.
    void osFusosDoRelogioDoPlasmaValemSaoRelidosESoLidos()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("plasma-appletsrc"));
        auto grava = [&](const QByteArray &texto) {
            QSaveFile f(arquivo); // troca o arquivo por outro, como o KConfig
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(texto);
            QVERIFY(f.commit());
        };
        const QByteArray texto = "[Containments][2][Applets][5][Configuration][General]\n"
                                 "selectedTimeZones=Local,Europe/Paris,Asia/Tokyo,Nao/Existe,Europe/Paris\n"
                                 "[Containments][3][Applets][1][Configuration][General]\n"
                                 "selectedTimeZones=Local,America/New_York\n";
        grava(texto);
        Modelo m(QStringLiteral("Asia/Kolkata\tMeu nome"));
        m.relogios.setNow(aqui(1, 15, 5));
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("Meu nome 01:30")}));
        QSignalSpy mudou(&m.relogios, &WorldClocksModel::changed);
        m.relogios.setPlasmaFile(arquivo);
        QCOMPARE(m.relogios.plasmaZones(), (QStringList{QStringLiteral("Europe/Paris"), QStringLiteral("Asia/Tokyo")}));
        QVERIFY(m.relogios.fromPlasma());
        QVERIFY(!m.relogios.canAdd());
        QVERIFY(mudou.size() >= 1);
        QCOMPARE(m.linhas(), (QStringList{QStringLiteral("Paris 21:00 −1"), QStringLiteral("Tokyo 05:00")}));
        QSignalSpy guardou(&m.relogios, &WorldClocksModel::storedChanged);
        QVERIFY(!m.relogios.add(QStringLiteral("Asia/Kolkata")));
        m.relogios.remove(0); // o editor só mostra
        QCOMPARE(m.linhas().size(), 2);
        QCOMPARE(guardou.size(), 0);
        QCOMPARE(m.relogios.stored(), QStringLiteral("Asia/Kolkata\tMeu nome")); // a da ilha, intacta
        // O Plasma troca os fusos: relidos sem ninguém pedir.
        grava("[Containments][3][Applets][1][Configuration][General]\nselectedTimeZones=Local,America/New_York\n");
        QTRY_COMPARE(m.linhas(), (QStringList{QStringLiteral("New York 15:00 −1")}));
        grava("[Containments][3][Applets][1][Configuration][General]\nselectedTimeZones=Local,Asia/Tokyo\n");
        QTRY_COMPARE(m.linhas(), (QStringList{QStringLiteral("Tokyo 05:00")}));
        // Sem fusos escolhidos, volta a lista da ilha.
        grava("[Containments][3][Applets][1][Configuration][General]\nselectedTimeZones=Local\n");
        QTRY_COMPARE(m.linhas(), (QStringList{QStringLiteral("Meu nome 01:30")}));
        QVERIFY(!m.relogios.fromPlasma());
        QVERIFY(m.relogios.canAdd());
        // O arquivo apaga e volta: ainda vigiado.
        QVERIFY(QFile::remove(arquivo));
        grava(texto);
        QTRY_COMPARE(m.relogios.plasmaZones().size(), 2);
        QFile de(arquivo);
        QVERIFY(de.open(QIODevice::ReadOnly));
        QCOMPARE(de.readAll(), texto);
        // Sem o arquivo, a lista da ilha.
        Modelo sem{QString()};
        sem.relogios.setPlasmaFile(m_pasta.filePath(QStringLiteral("nao-existe")));
        QCOMPARE(sem.relogios.plasmaZones(), QStringList());
        QVERIFY(sem.relogios.canAdd());
    }

    // A busca acha a cidade ou o lugar na base de dados do sistema, sem rede.
    void aBuscaAchaACidadeNosFusosDoSistema()
    {
        WorldClocksModel m;
        QCOMPARE(m.search(QString()), QVariantList());
        const QVariantList achados = m.search(QStringLiteral("sao paulo"));
        QVERIFY(!achados.isEmpty());
        QCOMPARE(achados.first().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("America/Sao_Paulo"));
        QVERIFY(achados.first().toMap().value(QStringLiteral("text")).toString().startsWith(QStringLiteral("Sao Paulo")));
        QVERIFY(m.search(QStringLiteral("zzzz")).isEmpty());
        QVERIFY(m.search(QStringLiteral("a"), 3).size() <= 3);
    }

    // Mod 101417 e 105813: o item na pílula só com a opção e sem "dentro do relógio"; com ele, só a dica do relógio.
    void oItemSoApareceComAOpcaoESemDentroDoRelogio()
    {
        Ilha ilha(arquivoNovo(), 0);
        QVERIFY(!ilha.temItem());
        ilha.opcoes.setValue(QStringLiteral("islandWorldClocks"), 1);
        QVERIFY(ilha.temItem()); // o globo, até se adicionar algum (105821)
        ilha.opcoes.setValue(QStringLiteral("worldClockZones"), QStringLiteral("America/New_York\nEurope/London"));
        QCOMPARE(ilha.modelo.worldClocks()->count(), 2);
        QVERIFY(ilha.temItem());
        ilha.opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), 1);
        QVERIFY(!ilha.temItem());
        QCOMPARE(ilha.modelo.worldClocks()->clockTip(), QStringLiteral("New York  15:00 −1\nLondon  20:00 −1"));
        ilha.opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), 0);
        QVERIFY(ilha.temItem());
        QCOMPARE(ilha.modelo.worldClocks()->clockTip(), QString());
        ilha.opcoes.setValue(QStringLiteral("islandWorldClocks"), 0);
        QVERIFY(!ilha.temItem());
        QCOMPARE(ilha.modelo.worldClocks()->count(), 0);
    }

    // A hora que a ilha recebe move os relógios: um minuto depois, a hora deles também.
    void aHoraDaIlhaMoveOsRelogios()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("worldClockZones"), QStringLiteral("America/New_York"));
        QCOMPARE(ilha.modelo.worldClocks()->clocks().first().toMap().value(QStringLiteral("time")).toString(), QStringLiteral("15:00"));
        ilha.modelo.setNow(aqui(1, 15, 5, 1));
        QCOMPARE(ilha.modelo.worldClocks()->clocks().first().toMap().value(QStringLiteral("time")).toString(), QStringLiteral("15:01"));
        // Mudar o formato do relógio muda a deles.
        ilha.opcoes.setValue(QStringLiteral("islandClockFormat"), 2);
        QVERIFY(ilha.modelo.worldClocks()->clocks().first().toMap().value(QStringLiteral("time")).toString().startsWith(QStringLiteral("3:01 ")));
    }

    // Mod 118545: o clique no item leva a onde se adicionam (aqui, o editor no painel do calendário); o
    // mouse parado não o abre (fora do HoverPanel, 118043).
    void oCliqueNoItemAbreOEditorENaoOMouseParado()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setHoverOpens(true);
        ilha.modelo.hoverItem(QStringLiteral("worldClocks"), 100);
        ilha.modelo.advanceTime(2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.modelo.clickItem(QStringLiteral("worldClocks"), 100);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(ilha.modelo.worldClocks()->editing());
        // Tocar o painel (o aberto pelo mouse parado passa a ficar aberto) não fecha o editor.
        ilha.modelo.pressPanel();
        QVERIFY(ilha.modelo.worldClocks()->editing());
        ilha.modelo.closePanel();
        QVERIFY(!ilha.modelo.worldClocks()->editing());
        // O relógio abre o calendário sem o editor.
        ilha.modelo.clickItem(QStringLiteral("clock"), 100);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!ilha.modelo.worldClocks()->editing());
        // A opção desligada com o editor aberto fecha o painel.
        ilha.modelo.closePanel();
        ilha.modelo.clickItem(QStringLiteral("worldClocks"), 100);
        ilha.opcoes.setValue(QStringLiteral("islandWorldClocks"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // O botão da Central (mod: ControlId::WorldClocks, 40534 e ControlItem, 41163) abre o mesmo editor.
    void oBotaoDaCentralAbreOEditor()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.openFromControlCenter(QStringLiteral("worldClocks"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(ilha.modelo.worldClocks()->editing());
    }

    // O que se adiciona no painel vai ao arquivo de opções e chega a outra ilha que o lê.
    void aListaFicaGravadaECheagaAOutraIlha()
    {
        const QString arquivo = arquivoNovo();
        Ilha uma(arquivo);
        Ilha outra(arquivo);
        QVERIFY(uma.modelo.worldClocks()->add(QStringLiteral("Asia/Kolkata")));
        QCOMPARE(uma.opcoes.value(QStringLiteral("worldClockZones")).toString(), QStringLiteral("Asia/Kolkata"));
        QTRY_COMPARE(outra.modelo.worldClocks()->count(), 1);
        QCOMPARE(outra.modelo.worldClocks()->clocks().first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Kolkata"));
        uma.modelo.worldClocks()->remove(0);
        QTRY_COMPARE(outra.modelo.worldClocks()->count(), 0);
    }
};

ILHA_TEST_MAIN(TesteRelogiosMundiais)
#include "teste_relogios_mundiais.moc"
