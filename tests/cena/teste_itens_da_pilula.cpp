// Os itens da pílula da issue 57, no modelo, com fontes simuladas: o botão do microfone
// (mod: PillGroup::Microphone, 105725), o de claro e escuro (Theme, 106135), o app em foco
// (FocusedApp, 105987) e o tempo até o próximo (Countdown, 105830). Cada um entra com a sua
// opção, no lugar do mod na ordem, e responde ao clique como no mod.
#include "aplicativo/options_binding.h"
#include "aplicativo/sound_binding.h"
#include "aplicativo/system_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_sound_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

class TesteItensDaPilula : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Os aplicativos instalados de mentira: um .desktop numa pasta temporária, nada do sistema.
    void initTestCase()
    {
        QVERIFY(QDir(m_pasta.path()).mkpath(QStringLiteral("dados/applications")));
        QFile desktop(m_pasta.filePath(QStringLiteral("dados/applications/org.exemplo.Navegador.desktop")));
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        desktop.write("[Desktop Entry]\nType=Application\nName=Navegador\nIcon=navegador-exemplo\nExec=true\n");
        desktop.close();
        qputenv("XDG_DATA_HOME", m_pasta.filePath(QStringLiteral("dados")).toUtf8());
        qputenv("XDG_DATA_DIRS", m_pasta.filePath(QStringLiteral("dados")).toUtf8());
    }

    // Mod 105725: sem microfone o ícone some; 118499 e 117701: o clique e o botão do meio
    // silenciam e reativam.
    void oMicrofoneEntraComAOpcaoESilenciaNoClique()
    {
        Ilha ilha(arquivoNovo());
        FakeSoundSource som;
        bindSoundSource(som, ilha.modelo);
        ilha.opcoes.setValue(QStringLiteral("islandMicrophone"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "microphone"}));
        QVERIFY(!ilha.modelo.sound()->microphoneMuted());

        ilha.modelo.clickItem(QStringLiteral("microphone"), 10);
        QCOMPARE(som.writes, (QStringList{"microfone mudo 1"}));
        QVERIFY(ilha.modelo.sound()->microphoneMuted());
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.modelo.sound()->toggleMicrophone();
        QCOMPARE(som.writes.last(), QStringLiteral("microfone mudo 0"));

        // Sem microfone, o item sai; a prévia ainda o mostra, ligado nas opções.
        SoundState semMicrofone = som.state();
        semMicrofone.microphone = false;
        som.set(semMicrofone);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        QVERIFY(ilha.modelo.orderStrip().first().toMap().value("items").toStringList().contains("microphone"));
        ilha.opcoes.setValue(QStringLiteral("islandMicrophone"), 0);
        QVERIFY(!ilha.modelo.orderStrip().first().toMap().value("items").toStringList().contains("microphone"));
    }

    // Mod 106135 e 118636: o botão troca entre claro e escuro (aqui, o atalho do modo escuro da
    // Central: o esquema escuro, ou o claro quando o escuro está em uso); sempre à mostra com a
    // opção, salvo sem o comando no sistema.
    void oBotaoDeClaroEEscuroTrocaOEsquema()
    {
        Ilha ilha(arquivoNovo());
        FakeLauncher lancador;
        bindLauncher(lancador, ilha.modelo);
        ilha.opcoes.setValue(QStringLiteral("islandThemeButton"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "theme"}));
        ilha.modelo.clickItem(QStringLiteral("theme"), 10);
        QCOMPARE(lancador.launched, (QStringList{"darkMode"}));
        ilha.modelo.controlCenter()->setDarkMode(true);
        ilha.modelo.clickItem(QStringLiteral("theme"), 10);
        QCOMPARE(lancador.launched, (QStringList{"darkMode", "lightMode"}));
        QCOMPARE(ilha.modelo.openPanel(), QString());

        // Sem o comando, o botão não vai à pílula.
        Ilha semComando(arquivoNovo());
        FakeLauncher semNada;
        semNada.missing = QStringList{"darkMode"};
        bindLauncher(semNada, semComando.modelo);
        semComando.opcoes.setValue(QStringLiteral("islandThemeButton"), 1);
        QCOMPARE(semComando.modelo.items(), (QStringList{"clock"}));
    }

    // Antes do microfone na ordem do mod (Theme 10, Microphone 11).
    void claroEEscuroVemAntesDoMicrofone()
    {
        Ilha ilha(arquivoNovo());
        FakeSoundSource som;
        bindSoundSource(som, ilha.modelo);
        FakeLauncher lancador;
        bindLauncher(lancador, ilha.modelo);
        ilha.opcoes.setValue(QStringLiteral("islandMicrophone"), 1);
        ilha.opcoes.setValue(QStringLiteral("islandThemeButton"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "theme", "microphone"}));
    }

    // Mod 102138 e NextTimedEvent (60442): o evento com hora mais perto, seu ou de uma agenda,
    // nas próximas 12 horas, contado em minutos (UntilText, 60479); sem ele, o item sai (101422).
    void oTempoAteOProximoContaAteOEventoMaisPerto()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0, 30)));
        ilha.modelo.calendar()->showDate(QDate(2026, 10, 3));
        ilha.modelo.calendar()->addEvent(QStringLiteral("Reunião"), 20 * 60 + 25, false);
        ilha.modelo.calendar()->showDate(QDate(2026, 10, 4));
        ilha.modelo.calendar()->addEvent(QStringLiteral("Café"), 9 * 60, false); // 13 h depois
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        // Só a opção do item: contar até os eventos já vem ligado (mod: islandCountdownEvents 1).
        ilha.opcoes.setValue(QStringLiteral("islandCountdown"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "countdown"}));
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Reunião"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 25 min"));

        // Uma agenda com um evento antes; os de dia inteiro não contam.
        CalendarEntry dentista;
        dentista.title = QStringLiteral("Dentista");
        dentista.start = QDateTime(QDate(2026, 10, 3), QTime(20, 10));
        dentista.end = dentista.start.addSecs(3600);
        CalendarEntry diaTodo;
        diaTodo.title = QStringLiteral("Feira");
        diaTodo.allDay = true;
        diaTodo.start = QDateTime(QDate(2026, 10, 3), QTime(0, 0));
        ilha.modelo.calendar()->setAgendaEntries({dentista, diaTodo});
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Dentista"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 10 min"));

        // A cada minuto.
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 10, 5)));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("começando agora"));
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 11, 0)));
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Reunião"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 14 min"));
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 26, 0)));
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"})); // o Café está a mais de 12 horas
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(21, 0, 0)));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 12 h"));
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(22, 55, 0)));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 10 h 5 min"));

        // Sem contar os eventos, nada a contar: o item sai, e a prévia ainda o mostra.
        ilha.opcoes.setValue(QStringLiteral("islandCountdownEvents"), 0);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        QVERIFY(ilha.modelo.orderStrip().first().toMap().value("items").toStringList().contains("countdown"));
    }

    // Mod 118560: o clique abre o calendário no dia do evento, saindo do entalhe do item (o da
    // esquerda, DefaultNotchSide 42762).
    void oCliqueNoTempoAteOProximoAbreOCalendarioNoDiaDoEvento()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(23, 0)));
        ilha.modelo.calendar()->showDate(QDate(2026, 10, 4));
        ilha.modelo.calendar()->addEvent(QStringLiteral("Voo"), 6 * 60, false);
        ilha.modelo.calendar()->showToday();
        ilha.opcoes.setValue(QStringLiteral("islandCountdown"), 1);
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 7 h"));
        ilha.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        ilha.modelo.clickItem(QStringLiteral("countdown"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(ilha.modelo.calendar()->selectedDay(), 4);
        QCOMPARE(ilha.modelo.panelPart(), ilha.modelo.notch(0));
        ilha.modelo.clickItem(QStringLiteral("countdown"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // O relógio abre no dia de hoje, do entalhe dele.
        ilha.modelo.clickItem(QStringLiteral("clock"), 10);
        QCOMPARE(ilha.modelo.calendar()->selectedDay(), 3);
        QCOMPARE(ilha.modelo.panelPart(), ilha.modelo.notch(1));
    }

    // Mod 105987, 111255 e FocusedText (111342): o ícone e o nome do app em foco neste monitor,
    // com o título da janela, sem o nome do app no fim (ReadFocusTitle, 111314), se escolhido.
    void oAppEmFocoMostraNomeEIconeETituloComAOpcao()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(QRect(0, 0, 1920, 1080), QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandFocusedApp"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"})); // nada em foco ainda

        ForegroundApp navegador;
        navegador.appId = QStringLiteral("org.exemplo.Navegador");
        navegador.title = QStringLiteral("Notícias — Navegador");
        navegador.geometry = QRect(100, 100, 800, 600);
        janelas.setForeground(navegador);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "focusedApp"}));
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Navegador"));
        QCOMPARE(ilha.modelo.focusedIcon(), QStringLiteral("navegador-exemplo"));
        ilha.opcoes.setValue(QStringLiteral("islandFocusedTitle"), 1);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Navegador · Notícias"));
        // O título igual ao nome não se repete.
        navegador.title = QStringLiteral("Navegador");
        janelas.setForeground(navegador);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Navegador"));

        // Sem .desktop, o próprio identificador, sem o domínio invertido.
        ForegroundApp terminal;
        terminal.appId = QStringLiteral("org.exemplo.terminal");
        terminal.title = QStringLiteral("~ - terminal");
        terminal.geometry = QRect(200, 200, 400, 300);
        janelas.setForeground(terminal);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("terminal · ~"));

        // Um menu ou painel do Plasma não troca o app em foco (mod: m_focusSkipped).
        ForegroundApp menu;
        menu.appId = QStringLiteral("org.kde.plasmashell");
        menu.normal = false;
        menu.geometry = QRect(0, 0, 400, 600);
        janelas.setForeground(menu);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("terminal · ~"));
        // A área de trabalho clicada neste monitor (111259).
        ForegroundApp areaDeTrabalho = menu;
        areaDeTrabalho.desktop = true;
        areaDeTrabalho.geometry = QRect(0, 0, 1920, 1080);
        janelas.setForeground(areaDeTrabalho);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Área de trabalho"));
        QCOMPARE(ilha.modelo.focusedIcon(), QString());

        // O foco em outro monitor, ou sem janela ativa, não tira o app daqui (mod: NoteFocusedApp só
        // anota janelas deste monitor, 111266).
        janelas.setForeground(areaDeTrabalho);
        terminal.geometry = QRect(2000, 100, 400, 300);
        janelas.setForeground(terminal);
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Área de trabalho"));
        janelas.setForeground({});
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Área de trabalho"));

        // O clique no app em foco ativa a janela dele (mod: ActivateApp, 118622): a que o script
        // informou com o id, e só se há uma.
        navegador.id = QStringLiteral("{janela-1}");
        janelas.setForeground(navegador);
        janelas.set({WindowInfo{navegador.geometry, false, false, navegador.id, QStringLiteral("Navegador")}});
        ilha.modelo.clickItem(QStringLiteral("focusedApp"), 10);
        QCOMPARE(janelas.activated, (QStringList{"{janela-1}"}));
        QCOMPARE(ilha.modelo.openPanel(), QString());

        // Em outro monitor o app fica, com o título que a janela tem agora, até a janela fechar,
        // minimizar ou sair do monitor (CheckFocusedApp, 111350): fora da lista, o item sai.
        ilha.opcoes.setValue(QStringLiteral("islandFocusedTitle"), 1);
        terminal.geometry = QRect(2000, 100, 400, 300);
        janelas.setForeground(terminal);
        janelas.set({WindowInfo{navegador.geometry, false, false, navegador.id, QStringLiteral("Outra página — Navegador")},
                     WindowInfo{terminal.geometry, false, false, QStringLiteral("{janela-2}"), QStringLiteral("t")}});
        QCOMPARE(ilha.modelo.focusedText(), QStringLiteral("Navegador · Outra página"));
        janelas.set({WindowInfo{navegador.geometry, false, false, QStringLiteral("{janela-2}")}});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        QVERIFY(ilha.modelo.orderStrip().first().toMap().value("items").toStringList().contains("focusedApp"));
        // Sem app em foco, o clique não pede nada.
        ilha.modelo.clickItem(QStringLiteral("focusedApp"), 10);
        QCOMPARE(janelas.activated.size(), 1);

        // A janela que vai para o outro monitor também sai.
        janelas.setForeground(navegador);
        janelas.set({WindowInfo{navegador.geometry, false, false, navegador.id}});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "focusedApp"}));
        navegador.geometry = QRect(2100, 100, 800, 600);
        janelas.setForeground(navegador);
        janelas.set({WindowInfo{navegador.geometry, false, false, navegador.id}});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        ilha.opcoes.setValue(QStringLiteral("islandFocusedApp"), 0);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
    }

    // Na ordem usual do mod (DecodePillOrder, 42523): o botão de mostrar a área de trabalho (44)
    // vai junto dos botões da Central, antes do 42, e leva consigo os que vêm depois dele; o tempo
    // até o próximo (47) fica antes do app em foco (43). Os dois no entalhe da esquerda
    // (DefaultNotchSide, 42760).
    void tempoAteOProximoVemAntesDoAppEmFocoNoEntalheDaEsquerda()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(QRect(0, 0, 1920, 1080), QRect(860, 6, 200, 30));
        ForegroundApp terminal;
        terminal.appId = QStringLiteral("terminal");
        terminal.geometry = QRect(200, 200, 400, 300);
        janelas.setForeground(terminal);
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha.modelo.calendar()->showToday();
        ilha.modelo.calendar()->addEvent(QStringLiteral("Reunião"), 21 * 60, false);
        ilha.opcoes.setValue(QStringLiteral("islandFocusedApp"), 1);
        ilha.opcoes.setValue(QStringLiteral("islandCountdown"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "countdown", "focusedApp"}));
        ilha.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        QCOMPARE(ilha.modelo.notch(0)->items(), (QStringList{"countdown", "focusedApp"}));
    }

    // O assistente liga os itens pelo nome da opção (kSetupItems, 43253): "Dia a dia" traz o
    // tempo até o próximo, "Tudo" também claro e escuro e o microfone.
    void osConjuntosDoAssistenteMostramOsItens()
    {
        Ilha ilha(arquivoNovo());
        FakeSoundSource som;
        bindSoundSource(som, ilha.modelo);
        FakeLauncher lancador;
        bindLauncher(lancador, ilha.modelo);
        ilha.modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha.modelo.calendar()->showToday();
        ilha.modelo.calendar()->addEvent(QStringLiteral("Reunião"), 21 * 60, false);
        OptionsCatalog catalogo(&ilha.opcoes);
        catalogo.startSetup();
        catalogo.setValue(QStringLiteral("choice:SetupItems"), 1); // Dia a dia
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("countdown")));
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("theme")));
        catalogo.setValue(QStringLiteral("choice:SetupItems"), 2); // Tudo
        for (const char *item : {"countdown", "theme", "microphone"})
            QVERIFY2(ilha.modelo.items().contains(QLatin1String(item)), item);
    }
};

ILHA_TEST_MAIN(TesteItensDaPilula)
#include "teste_itens_da_pilula.moc"
