// A dock (decisão 0008; .scratch/dock/issues/01): vem desligada e com os padrões do catálogo, os
// fixados iniciais saem dos apps padrão do sistema, a ordem guardada vale, o clique abre o app, a
// aparência segue as opções, o vidro cede sem o efeito Desfoque, e as telas em que ela aparece. E os
// apps abertos (issue 02): o ponto, os não fixados depois da linha, a janela casada com o .desktop, os
// cliques que trazem para a frente, minimizam e abrem outra janela, e só a área de trabalho atual.
// Com .desktop e mimeapps.list de mentira numa pasta temporária; abrir um app é só um registro do
// pedido: nada é aberto.
#include <QStandardPaths>
#include "aplicativo/dock_binding.h"
#include "aplicativo/recycle_binding.h"
#include "apoio/fake_system_sources.h"
#include "apoio/fake_window_blur.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "armazenamento/known_options.h"
#include "catalogo/options_catalog.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteDock : public QObject {
    Q_OBJECT

    static void escreve(const QString &arquivo, const QByteArray &texto)
    {
        QDir().mkpath(QFileInfo(arquivo).path());
        QFile f(arquivo);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(texto);
    }
    static LauncherApp app(const QString &id, const QString &nome = QString())
    {
        LauncherApp a;
        a.id = id;
        a.name = nome.isEmpty() ? id : nome;
        a.icon = QStringLiteral("icone-de-") + id;
        return a;
    }
    // Os ids na ordem; a linha separadora vem como "|".
    static QStringList ids(const DockModel &dock)
    {
        QStringList lista;
        for (const QVariant &item : dock.items())
            lista << (item.toMap().value(QStringLiteral("kind")) == QLatin1String("separator")
                          ? QStringLiteral("|") : item.toMap().value(QStringLiteral("id")).toString());
        return lista;
    }
    static QVariantMap item(const DockModel &dock, const QString &id)
    {
        for (const QVariant &i : dock.items())
            if (i.toMap().value(QStringLiteral("id")).toString() == id)
                return i.toMap();
        return {};
    }
    static AppWindow janela(const QString &id, const QString &app, const QString &classe = QString())
    {
        AppWindow j;
        j.id = id;
        j.appId = app;
        j.windowClass = classe.isEmpty() ? app : classe;
        j.title = QStringLiteral("Título de ") + id;
        return j;
    }

    // A dock ligada às opções guardadas e a uma pasta de aplicativos de mentira.
    struct Cena {
        QTemporaryDir pasta;
        SettingsStore opcoes{QString(), knownOptions()};
        DesktopApps fonte;
        FakeBlurEffect desfoque;
        FakePowerSource energia;
        FakeWindowState janelas;
        DockModel dock;
        QStringList abertos;

        Cena()
            : fonte([this] {
                DesktopApps::Options o;
                o.dirs = {pasta.filePath(QStringLiteral("apps"))};
                o.locale = QStringLiteral("pt_BR");
                o.findExecutable = [](const QString &) { return QStringLiteral("/bin/prog"); };
                return o;
            }())
        {
            for (const char *id : {"org.kde.dolphin", "firefox", "org.kde.konsole", "systemsettings", "outro"})
                escreve(pasta.filePath(QStringLiteral("apps/%1.desktop").arg(QLatin1String(id))),
                        QByteArray("[Desktop Entry]\nType=Application\nName=") + id + "\nExec=prog\nIcon=" + id + "\n");
            // Um app cujas janelas têm outra classe que o nome do .desktop.
            escreve(pasta.filePath(QStringLiteral("apps/com.exemplo.Editor.desktop")),
                    "[Desktop Entry]\nType=Application\nName=Editor\nExec=prog\nIcon=editor\nStartupWMClass=EditorJanela\n");
            escreve(pasta.filePath(QStringLiteral("mimeapps.list")),
                    "[Added Associations]\nx-scheme-handler/https=outro.desktop;\n"
                    "[Default Applications]\ninode/directory=org.kde.dolphin.desktop;outro.desktop;\n"
                    "x-scheme-handler/https=firefox.desktop;\n");
            opcoes.setValue(QStringLiteral("dockOn"), 0); // ligada por padrão; cada teste a liga em liga()
            // Sem o botão dos apps (ligado por padrão): os testes contam os ícones a partir dos fixados.
            opcoes.setValue(QStringLiteral("dockLauncher"), 0);
            bindDock(fonte, opcoes, dock, desfoque, energia,
                     [this](const LauncherApp &a) {
                         abertos << a.id;
                         return true;
                     },
                     {pasta.filePath(QStringLiteral("mimeapps.list"))});
            bindDockWindows(janelas, dock);
            // Gurim OS: trazer e minimizar janelas saíram do bindDockWindows para a dock de cada tela
            // (main.cpp, que antes passa ao KWin onde fica o ícone, para a animação de minimizar).
            QObject::connect(&dock, &DockModel::activateRequested, &janelas, &WindowStateSource::activate);
            QObject::connect(&dock, &DockModel::minimizeRequested, &janelas, &WindowStateSource::minimize);
        }
        void liga()
        {
            QSignalSpy lidos(&fonte, &DesktopApps::listed);
            opcoes.setValue(QStringLiteral("dockOn"), 1);
            QVERIFY(lidos.wait(5000));
        }
    };

private slots:
    void vemDesligadaEComOsPadroesDoCatalogo()
    {
        Cena c;
        QVERIFY(!c.dock.on());
        QVERIFY(c.dock.items().isEmpty());
        // O que o modelo traz sem ninguém ligá-lo é o que o catálogo guarda.
        QCOMPARE(dockLookOf(c.opcoes), DockLook());
        QCOMPARE(c.opcoes.value(QStringLiteral("dockPinned")).toString(), DockModel::kInitialPins);
    }

    void ligadaMostraOsQuatroAppsPadraoDoSistema()
    {
        Cena c;
        c.liga();
        QVERIFY(c.dock.on());
        QCOMPARE(ids(c.dock), QStringList({QStringLiteral("org.kde.dolphin.desktop"), QStringLiteral("firefox.desktop"),
                                           QStringLiteral("org.kde.konsole.desktop"), QStringLiteral("systemsettings.desktop")}));
        const QVariantMap primeiro = c.dock.items().first().toMap();
        QCOMPARE(primeiro.value(QStringLiteral("name")).toString(), QStringLiteral("org.kde.dolphin"));
        QCOMPARE(primeiro.value(QStringLiteral("icon")).toString(), QStringLiteral("org.kde.dolphin"));
    }

    void oAppPadraoEAPrimeiraEntradaDeDefaultApplications()
    {
        QTemporaryDir pasta;
        const QString usuario = pasta.filePath(QStringLiteral("a/mimeapps.list")), sistema = pasta.filePath(QStringLiteral("b/mimeapps.list"));
        escreve(usuario, "[Default Applications]\ntext/plain=kate.desktop;\n");
        escreve(sistema, "[Default Applications]\ntext/plain=vim.desktop;\ninode/directory=nautilus.desktop\n");
        QCOMPARE(defaultAppFor({usuario, sistema}, QStringLiteral("text/plain")), QStringLiteral("kate.desktop"));
        QCOMPARE(defaultAppFor({usuario, sistema}, QStringLiteral("inode/directory")), QStringLiteral("nautilus.desktop"));
        QCOMPARE(defaultAppFor({usuario, sistema}, QStringLiteral("image/png")), QString());
        QCOMPARE(defaultAppFor({pasta.filePath(QStringLiteral("nao-existe"))}, QStringLiteral("text/plain")), QString());
    }

    void fixadoInicialQueNaoEstaInstaladoFicaDeFora()
    {
        // Sem mimeapps.list: o Dolphin e, sem navegador padrão, nenhum navegador.
        const QList<LauncherApp> apps{app(QStringLiteral("systemsettings.desktop")), app(QStringLiteral("org.kde.dolphin.desktop"))};
        QCOMPARE(initialDockPins(apps, {}),
                 QStringList({QStringLiteral("org.kde.dolphin.desktop"), QStringLiteral("systemsettings.desktop")}));
        QCOMPARE(initialDockPins({}, {}), QStringList());
    }

    void osFixadosGuardadosValemNaOrdemESemOQueFoiDesinstalado()
    {
        Cena c;
        c.liga();
        QSignalSpy mudou(&c.dock, &DockModel::itemsChanged);
        c.opcoes.setValue(QStringLiteral("dockPinned"), QStringLiteral("outro.desktop\nsumiu.desktop\nfirefox.desktop\noutro.desktop\n"));
        QCOMPARE(ids(c.dock), QStringList({QStringLiteral("outro.desktop"), QStringLiteral("firefox.desktop")}));
        QCOMPARE(mudou.size(), 1);
        // Vazio de propósito: nenhum fixado, e não os iniciais de volta.
        c.opcoes.setValue(QStringLiteral("dockPinned"), QString());
        QVERIFY(c.dock.items().isEmpty());
    }

    void oCliqueAbreOAppFechadoDaquelaPosicao()
    {
        Cena c;
        c.liga();
        c.dock.click(1);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("firefox.desktop")});
        c.dock.click(-1);
        c.dock.click(4);
        QCOMPARE(c.abertos.size(), 1);
        QVERIFY(c.janelas.activated.isEmpty() && c.janelas.minimized.isEmpty());
    }

    // --- Apps abertos (issue 02) ---

    void oAppFixadoAbertoGanhaOPontoEOsOutrosVemDepoisDaLinha()
    {
        Cena c;
        c.liga();
        QCOMPARE(item(c.dock, QStringLiteral("firefox.desktop")).value(QStringLiteral("open")).toBool(), false);
        QSignalSpy mudou(&c.dock, &DockModel::itemsChanged);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro")), janela(QStringLiteral("{2}"), QStringLiteral("firefox")),
                                 janela(QStringLiteral("{3}"), QStringLiteral("outro"))},
                                QStringLiteral("{2}"));
        QCOMPARE(mudou.size(), 1);
        QCOMPARE(ids(c.dock), QStringList({QStringLiteral("org.kde.dolphin.desktop"), QStringLiteral("firefox.desktop"),
                                           QStringLiteral("org.kde.konsole.desktop"), QStringLiteral("systemsettings.desktop"),
                                           QStringLiteral("|"), QStringLiteral("outro.desktop")}));
        const QVariantMap firefox = item(c.dock, QStringLiteral("firefox.desktop"));
        QVERIFY(firefox.value(QStringLiteral("open")).toBool());
        QVERIFY(firefox.value(QStringLiteral("active")).toBool());
        const QVariantMap outro = item(c.dock, QStringLiteral("outro.desktop"));
        QVERIFY(outro.value(QStringLiteral("open")).toBool());
        QVERIFY(!outro.value(QStringLiteral("active")).toBool());
        QVERIFY(!item(c.dock, QStringLiteral("org.kde.dolphin.desktop")).value(QStringLiteral("open")).toBool());
        // O mesmo relato de novo não redesenha nada.
        c.janelas.setAppWindows(c.janelas.appWindows(), QStringLiteral("{2}"));
        QCOMPARE(mudou.size(), 1);
        // Fechadas as janelas, o não fixado sai com a linha.
        c.janelas.setAppWindows({});
        QVERIFY(!ids(c.dock).contains(QStringLiteral("|")));
        QCOMPARE(c.dock.items().size(), 4);
    }

    void semALinhaOsAbertosVemLogoDepoisDosFixados()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        QVERIFY(ids(c.dock).contains(QStringLiteral("|")));
        c.opcoes.setValue(QStringLiteral("dockSeparator"), 0);
        QVERIFY(!ids(c.dock).contains(QStringLiteral("|")));
        QCOMPARE(ids(c.dock).last(), QStringLiteral("outro.desktop"));
        // Sem fixados não há o que separar.
        c.opcoes.setValue(QStringLiteral("dockSeparator"), 1);
        c.opcoes.setValue(QStringLiteral("dockPinned"), QString());
        QCOMPARE(ids(c.dock), QStringList{QStringLiteral("outro.desktop")});
    }

    void oPontoSegueAOpcao()
    {
        Cena c;
        QVERIFY(c.dock.dots());
        c.opcoes.setValue(QStringLiteral("dockDots"), 0);
        QVERIFY(!c.dock.dots());
    }

    void aJanelaCasaComOAppPeloNomePelaClasseDeclaradaOuPelaClasse()
    {
        Cena c;
        c.liga();
        c.opcoes.setValue(QStringLiteral("dockPinned"), QString());
        // O nome que a janela declara, sem contar maiúsculas.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("Org.KDE.Dolphin"), QStringLiteral("dolphin"))});
        QCOMPARE(ids(c.dock), QStringList{QStringLiteral("org.kde.dolphin.desktop")});
        // A classe que o .desktop diz ter (StartupWMClass).
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QString(), QStringLiteral("editorjanela"))});
        QCOMPARE(ids(c.dock), QStringList{QStringLiteral("com.exemplo.Editor.desktop")});
        // Sem nome declarado: o .desktop com o nome da classe.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QString(), QStringLiteral("Firefox"))});
        QCOMPARE(ids(c.dock), QStringList{QStringLiteral("firefox.desktop")});
    }

    void aJanelaSemDesktopApareceComONomeDaClasseEUmaSoVezPorApp()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QString(), QStringLiteral("XTerm")),
                                 janela(QStringLiteral("{2}"), QString(), QStringLiteral("xterm"))});
        QCOMPARE(c.dock.items().size(), 6); // os quatro fixados, a linha e um xterm
        const QVariantMap solta = c.dock.items().last().toMap();
        QCOMPARE(solta.value(QStringLiteral("id")).toString(), QStringLiteral("window:xterm"));
        QCOMPARE(solta.value(QStringLiteral("name")).toString(), QStringLiteral("XTerm"));
        QCOMPARE(solta.value(QStringLiteral("icon")).toString(), QStringLiteral("XTerm"));
        QVERIFY(solta.value(QStringLiteral("open")).toBool());
        // O botão do meio não tem o que abrir de novo; o clique traz a janela.
        c.dock.newWindow(5);
        QVERIFY(c.abertos.isEmpty());
        c.dock.click(5);
        QCOMPARE(c.janelas.activated, QStringList{QStringLiteral("{1}")});
    }

    void oCliqueNoAppAbertoTrazAJanelaENoAppEmFocoMinimiza()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))}, QStringLiteral("{outra}"));
        c.dock.click(1);
        QCOMPARE(c.janelas.activated, QStringList{QStringLiteral("{1}")});
        QVERIFY(c.abertos.isEmpty() && c.janelas.minimized.isEmpty());
        // Agora em foco: o clique minimiza.
        c.janelas.setAppWindows(c.janelas.appWindows(), QStringLiteral("{1}"));
        c.dock.click(1);
        QCOMPARE(c.janelas.minimized, QStringList{QStringLiteral("{1}")});
        QCOMPARE(c.janelas.activated.size(), 1);
    }

    void entreVariasJanelasVemAQueEstaAMostraNestaArea()
    {
        Cena c;
        c.liga();
        AppWindow minimizada = janela(QStringLiteral("{1}"), QStringLiteral("firefox"));
        minimizada.minimized = true;
        AppWindow longe = janela(QStringLiteral("{2}"), QStringLiteral("firefox"));
        longe.onCurrentDesktop = false;
        c.janelas.setAppWindows({minimizada, longe, janela(QStringLiteral("{3}"), QStringLiteral("firefox"))});
        c.dock.click(1);
        QCOMPARE(c.janelas.activated, QStringList{QStringLiteral("{3}")});
        // Só minimizadas ou em outra área: a primeira (o KWin a restaura e vai até a área dela).
        c.janelas.setAppWindows({minimizada, longe});
        c.dock.click(1);
        QCOMPARE(c.janelas.activated.last(), QStringLiteral("{1}"));
        c.janelas.setAppWindows({longe});
        c.dock.click(1);
        QCOMPARE(c.janelas.activated.last(), QStringLiteral("{2}"));
    }

    void oBotaoDoMeioAbreOutraJanela()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))}, QStringLiteral("{1}"));
        c.dock.newWindow(1);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("firefox.desktop")});
        QVERIFY(c.janelas.activated.isEmpty() && c.janelas.minimized.isEmpty());
    }

    void soOsAppsDaAreaDeTrabalhoAtualComAOpcao()
    {
        Cena c;
        c.liga();
        AppWindow longe = janela(QStringLiteral("{1}"), QStringLiteral("outro"));
        longe.onCurrentDesktop = false;
        AppWindow firefoxLonge = janela(QStringLiteral("{2}"), QStringLiteral("firefox"));
        firefoxLonge.onCurrentDesktop = false;
        c.janelas.setAppWindows({longe, firefoxLonge});
        QVERIFY(ids(c.dock).contains(QStringLiteral("outro.desktop")));
        QVERIFY(item(c.dock, QStringLiteral("firefox.desktop")).value(QStringLiteral("open")).toBool());
        c.opcoes.setValue(QStringLiteral("dockCurrentDesktop"), 1);
        QVERIFY(!ids(c.dock).contains(QStringLiteral("outro.desktop")));
        // O fixado continua lá, sem o ponto, e o clique abre uma janela aqui.
        QVERIFY(!item(c.dock, QStringLiteral("firefox.desktop")).value(QStringLiteral("open")).toBool());
        c.dock.click(1);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("firefox.desktop")});
    }

    void oPainelDoPlasmaSaiComADockAMostraESoVoltaPorEscolha()
    {
        QCOMPARE(dockPanelSwitch(true, true, true), PanelSwitch::Hide);
        QCOMPARE(dockPanelSwitch(false, true, true), PanelSwitch::Restore);
        QCOMPARE(dockPanelSwitch(true, false, true), PanelSwitch::Restore);
        // A dock ligada mas sem tela agora (a tela sumiu, a ilha foi para baixo): fica como está.
        QCOMPARE(dockPanelSwitch(true, true, false), PanelSwitch::Leave);
    }

    // --- Menus e lista de janelas (issue 06) ---

    static QStringList linhas(const QVariantList &menu, const char *campo = "id")
    {
        QStringList lista;
        for (const QVariant &linha : menu)
            lista << linha.toMap().value(QLatin1String(campo)).toString();
        return lista;
    }

    void asAcoesDoAppVemDoDesktop()
    {
        QTemporaryDir pasta;
        escreve(pasta.filePath(QStringLiteral("apps/nav.desktop")),
                "[Desktop Entry]\nType=Application\nName=Nav\nExec=nav\nActions=nova;privada;semnome;\n\n"
                "[Desktop Action nova]\nName=New Window\nName[pt_BR]=Nova janela do Nav\nExec=nav --new\n\n"
                "[Desktop Action privada]\nName=Private Window\nExec=nav --private\n\n"
                "[Desktop Action semnome]\nExec=nav --x\n");
        DesktopApps::Options o;
        o.dirs = {pasta.filePath(QStringLiteral("apps"))};
        o.locale = QStringLiteral("pt_BR");
        o.findExecutable = [](const QString &) { return QStringLiteral("/bin/nav"); };
        const QList<LauncherApp> apps = DesktopApps::read(o);
        QCOMPARE(apps.size(), 1);
        QCOMPARE(apps.first().actions, (QList<LauncherAction>{{QStringLiteral("nova"), QStringLiteral("Nova janela do Nav")},
                                                               {QStringLiteral("privada"), QStringLiteral("Private Window")}}));
        FakeProcessLauncher lancador;
        QVERIFY(DesktopApps::startAction(apps.first(), QStringLiteral("privada"), lancador));
        QCOMPARE(lancador.apps, QStringList{pasta.filePath(QStringLiteral("apps/nav.desktop")) + QStringLiteral("#privada")});
    }

    void oMenuDoAppTemNovaJanelaAcoesFixarEFechar()
    {
        Cena c;
        escreve(c.pasta.filePath(QStringLiteral("apps/outro.desktop")),
                "[Desktop Entry]\nType=Application\nName=outro\nExec=prog\nIcon=outro\nActions=priv;\n\n[Desktop Action priv]\nName=Privada\n");
        c.liga();
        QStringList acoes;
        c.dock.setActionStarter([&acoes](const LauncherApp &a, const QString &acao) {
            acoes << a.id + QLatin1Char('#') + acao;
            return true;
        });
        // Fixado e fechado: nova janela, linha, desafixar.
        // Gurim OS: depois de fixar, o que mais se faz com o atalho, e por último o Desinstalar.
        // "Editar o atalho" só aparece com o kmenuedit instalado.
        QStringList extras{QStringLiteral("desktop"), QStringLiteral("folder"), QStringLiteral("shortcut")};
        if (!QStandardPaths::findExecutable(QStringLiteral("kmenuedit")).isEmpty())
            extras << QStringLiteral("edit");
        extras << QStringLiteral("properties") << QStringLiteral("tofolder") << QString() << QStringLiteral("uninstall");
        QCOMPARE(linhas(c.dock.menu(QStringLiteral("firefox.desktop"))), (QStringList{QStringLiteral("new"), QString(), QStringLiteral("unpin")} + extras));
        // Aberto e não fixado, com uma ação: também a ação, fixar e fechar.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro")), janela(QStringLiteral("{2}"), QStringLiteral("outro"))});
        QCOMPARE(linhas(c.dock.menu(QStringLiteral("outro.desktop"))),
                 (QStringList{QStringLiteral("new"), QStringLiteral("action:priv"), QString(), QStringLiteral("pin")} + extras
                  + QStringList{QStringLiteral("close")}));
        QCOMPARE(linhas(c.dock.menu(QStringLiteral("outro.desktop")), "text").at(1), QStringLiteral("Privada"));
        c.dock.runMenu(QStringLiteral("outro.desktop"), QStringLiteral("new"));
        QCOMPARE(c.abertos, QStringList{QStringLiteral("outro.desktop")});
        c.dock.runMenu(QStringLiteral("outro.desktop"), QStringLiteral("action:priv"));
        QCOMPARE(acoes, QStringList{QStringLiteral("outro.desktop#priv")});
        // Fechar fecha todas as janelas do app, pelo script do KWin.
        c.dock.runMenu(QStringLiteral("outro.desktop"), QStringLiteral("close"));
        QCOMPARE(c.janelas.closed, (QStringList{QStringLiteral("{1}"), QStringLiteral("{2}")}));
        // Uma janela sem .desktop só pode ser fechada; um item que não existe não tem menu.
        AppWindow solta;
        solta.id = QStringLiteral("{9}");
        solta.windowClass = QStringLiteral("solta");
        c.janelas.setAppWindows({solta});
        QCOMPARE(linhas(c.dock.menu(QStringLiteral("window:solta"))), QStringList{QStringLiteral("close")});
        QVERIFY(c.dock.menu(QStringLiteral("nada.desktop")).isEmpty());
    }

    void fixarEDesafixarFicamGuardadosAPartirDosIniciais()
    {
        Cena c;
        c.liga();
        const QStringList iniciais = c.dock.pinned();
        QCOMPARE(c.opcoes.value(QStringLiteral("dockPinned")).toString(), DockModel::kInitialPins);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        c.dock.runMenu(QStringLiteral("outro.desktop"), QStringLiteral("pin"));
        // A primeira mudança grava a lista inteira: os iniciais e o novo, no fim.
        QCOMPARE(c.opcoes.value(QStringLiteral("dockPinned")).toString().split(QLatin1Char('\n')), iniciais + QStringList{QStringLiteral("outro.desktop")});
        QCOMPARE(c.dock.pinned().last(), QStringLiteral("outro.desktop"));
        // Fixado, não há mais linha entre ele e os outros.
        QVERIFY(!ids(c.dock).contains(QStringLiteral("|")));
        c.dock.runMenu(QStringLiteral("firefox.desktop"), QStringLiteral("unpin"));
        QVERIFY(!c.dock.pinned().contains(QStringLiteral("firefox.desktop")));
        QVERIFY(!c.opcoes.value(QStringLiteral("dockPinned")).toString().contains(QStringLiteral("firefox")));
        // Desafixar todos deixa a lista vazia, não os iniciais de volta.
        for (const QString &id : c.dock.pinned())
            c.dock.unpin(id);
        QVERIFY(c.dock.pinned().isEmpty());
        QCOMPARE(c.opcoes.value(QStringLiteral("dockPinned")).toString(), QString());
    }

    void oAppComVariasJanelasAsListaPeloTitulo()
    {
        Cena c;
        c.liga();
        AppWindow a = janela(QStringLiteral("{1}"), QStringLiteral("firefox")), b = janela(QStringLiteral("{2}"), QStringLiteral("firefox"));
        a.title = QStringLiteral("Página A");
        b.title.clear();
        c.janelas.setAppWindows({a, b});
        QCOMPARE(item(c.dock, QStringLiteral("firefox.desktop")).value(QStringLiteral("windows")).toInt(), 2);
        const QVariantList lista = c.dock.windowMenu(QStringLiteral("firefox.desktop"));
        QCOMPARE(linhas(lista), (QStringList{QStringLiteral("window:{1}"), QStringLiteral("window:{2}")}));
        // A janela sem título aparece com o nome do app.
        QCOMPARE(linhas(lista, "text"), (QStringList{QStringLiteral("Página A"), QStringLiteral("firefox")}));
        c.dock.runMenu(QStringLiteral("firefox.desktop"), QStringLiteral("window:{2}"));
        QCOMPARE(c.janelas.activated, QStringList{QStringLiteral("{2}")});
        // Uma janela que já fechou não é trazida.
        c.dock.runMenu(QStringLiteral("firefox.desktop"), QStringLiteral("window:{7}"));
        QCOMPARE(c.janelas.activated.size(), 1);
    }

    // --- Grade de apps (issue 08) ---

    void oBotaoDosAppsVemDaOpcaoEFicaAntesDeTudo()
    {
        Cena c;
        c.liga();
        QVERIFY(!ids(c.dock).contains(DockModel::kLauncher));
        c.opcoes.setValue(QStringLiteral("dockLauncher"), 1);
        const QStringList ordem = ids(c.dock);
        QCOMPARE(ordem.mid(0, 2), (QStringList{DockModel::kLauncher, QStringLiteral("|")}));
        QCOMPARE(item(c.dock, DockModel::kLauncher).value(QStringLiteral("kind")).toString(), QStringLiteral("launcher"));
        QVERIFY(!item(c.dock, DockModel::kLauncher).value(QStringLiteral("pinned")).toBool());
        // O clique no modelo não abre nada (a grade é do desenho), e ele não tem menu.
        c.dock.click(0);
        QVERIFY(c.abertos.isEmpty());
        QVERIFY(c.dock.menu(DockModel::kLauncher).isEmpty());
        // Arrastar um fixado continua contando só os fixados.
        const QStringList fixados = c.dock.pinned();
        c.dock.movePin(fixados.at(0), 1);
        QCOMPARE(c.dock.pinned().mid(0, 2), (QStringList{fixados.at(1), fixados.at(0)}));
    }

    void aGradeTemTodosOsAppsEmOrdemEABuscaIgnoraMaiusculasEAcentos()
    {
        Cena c;
        escreve(c.pasta.filePath(QStringLiteral("apps/acao.desktop")), "[Desktop Entry]\nType=Application\nName=Ação Rápida\nExec=prog\n");
        c.liga();
        const auto nomes = [&c](const QString &busca) {
            QStringList lista;
            for (const QVariant &app : c.dock.appsMatching(busca))
                lista << app.toMap().value(QStringLiteral("name")).toString();
            return lista;
        };
        const QStringList todos = nomes(QString());
        QCOMPARE(todos.size(), 7); // os instalados, fixados ou não
        QCOMPARE(todos.first(), QStringLiteral("Ação Rápida"));
        QCOMPARE(nomes(QStringLiteral("acao rap")), QStringList{QStringLiteral("Ação Rápida")});
        QCOMPARE(nomes(QStringLiteral("KONSOLE")), QStringList{QStringLiteral("org.kde.konsole")});
        QVERIFY(nomes(QStringLiteral("nada disso")).isEmpty());
        c.dock.startApp(QStringLiteral("acao.desktop"));
        QCOMPARE(c.abertos, QStringList{QStringLiteral("acao.desktop")});
        c.dock.startApp(QStringLiteral("sumiu.desktop"));
        QCOMPARE(c.abertos.size(), 1);
    }

    // --- Arrastar (issue 07) ---

    void arrastarUmFixadoMudaAOrdemEAOrdemFicaGuardada()
    {
        Cena c;
        c.liga();
        const QStringList antes = c.dock.pinned(); // dolphin, firefox, konsole, systemsettings
        QCOMPARE(antes.size(), 4);
        QVERIFY(item(c.dock, antes.first()).value(QStringLiteral("pinned")).toBool());
        c.dock.movePin(antes.at(0), 2);
        QCOMPARE(c.dock.pinned(), (QStringList{antes.at(1), antes.at(2), antes.at(0), antes.at(3)}));
        QCOMPARE(ids(c.dock).mid(0, 4), c.dock.pinned());
        QCOMPARE(c.opcoes.value(QStringLiteral("dockPinned")).toString().split(QLatin1Char('\n')), c.dock.pinned());
        // Além do fim cai no fim; para o próprio lugar, nada muda; quem não é fixado não se move.
        c.dock.movePin(antes.at(1), 99);
        QCOMPARE(c.dock.pinned().last(), antes.at(1));
        QSignalSpy mudou(&c.dock, &DockModel::pinsChanged);
        c.dock.movePin(antes.at(1), 3);
        c.dock.movePin(QStringLiteral("outro.desktop"), 0);
        QCOMPARE(mudou.size(), 0);
        // Um fixado guardado que não está instalado não atrapalha a conta e continua guardado.
        c.opcoes.setValue(QStringLiteral("dockPinned"), QStringLiteral("sumiu.desktop\nfirefox.desktop\noutro.desktop"));
        c.dock.movePin(QStringLiteral("outro.desktop"), 0);
        QCOMPARE(c.dock.pinned(), (QStringList{QStringLiteral("outro.desktop"), QStringLiteral("firefox.desktop"), QStringLiteral("sumiu.desktop")}));
        // Um app aberto e não fixado não é "pinned".
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("org.kde.konsole"))});
        QVERIFY(!item(c.dock, QStringLiteral("org.kde.konsole.desktop")).value(QStringLiteral("pinned")).toBool());
    }

    void osArquivosSoltosNaLixeiraVaoParaQuemOsMandaParaLa()
    {
        Cena c;
        c.liga();
        RecycleBinModel lixeira;
        QList<QUrl> mandados;
        bindDockTrash(c.opcoes, c.dock, lixeira, [] {}, [&mandados](const QList<QUrl> &arquivos) { mandados << arquivos; });
        // Só arquivos locais, cada um uma vez; um endereço da web não é apagado.
        c.dock.dropOnTrash({QUrl::fromLocalFile(QStringLiteral("/tmp/a.txt")), QUrl(QStringLiteral("https://exemplo.org/b")),
                            QUrl::fromLocalFile(QStringLiteral("/tmp/a.txt")), QUrl::fromLocalFile(QStringLiteral("/tmp/c d.txt"))});
        QCOMPARE(mandados, (QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/tmp/a.txt")), QUrl::fromLocalFile(QStringLiteral("/tmp/c d.txt"))}));
        c.dock.dropOnTrash({QUrl(QStringLiteral("https://exemplo.org/b"))});
        QCOMPARE(mandados.size(), 2);
        // Sem a lixeira na dock, nada vai.
        c.opcoes.setValue(QStringLiteral("dockTrash"), 0);
        c.dock.dropOnTrash({QUrl::fromLocalFile(QStringLiteral("/tmp/a.txt"))});
        QCOMPARE(mandados.size(), 2);
    }

    // --- Lixeira (issue 05) ---

    void aLixeiraFicaNoFimDepoisDeUmaLinhaComOIconeDeCheiaOuVazia()
    {
        Cena c;
        c.liga();
        RecycleBinModel lixeira;
        int abertas = 0;
        bindDockTrash(c.opcoes, c.dock, lixeira, [&abertas] { ++abertas; });
        const QVariantList itens = c.dock.items();
        QCOMPARE(itens.at(itens.size() - 2).toMap().value(QStringLiteral("kind")).toString(), QStringLiteral("separator"));
        const QVariantMap ultimo = itens.last().toMap();
        QCOMPARE(ultimo.value(QStringLiteral("kind")).toString(), QStringLiteral("trash"));
        QCOMPARE(ultimo.value(QStringLiteral("id")).toString(), DockModel::kTrash);
        QCOMPARE(ultimo.value(QStringLiteral("icon")).toString(), QStringLiteral("user-trash"));
        QVERIFY(!ultimo.value(QStringLiteral("open")).toBool());
        lixeira.setContents(3, 10);
        QCOMPARE(c.dock.items().last().toMap().value(QStringLiteral("icon")).toString(), QStringLiteral("user-trash-full"));
        // O clique abre a lixeira no gerenciador de arquivos; o botão do meio não faz nada.
        c.dock.click(c.dock.items().size() - 1);
        QCOMPARE(abertas, 1);
        c.dock.newWindow(c.dock.items().size() - 1);
        QVERIFY(c.abertos.isEmpty());
        // Os apps abertos não fixados ficam antes dela.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        const QStringList ordem = ids(c.dock);
        QCOMPARE(ordem.last(), DockModel::kTrash);
        QVERIFY(ordem.indexOf(QStringLiteral("outro.desktop")) < ordem.size() - 2);
        // Com a opção desligada ela sai.
        c.opcoes.setValue(QStringLiteral("dockTrash"), 0);
        QVERIFY(!ids(c.dock).contains(DockModel::kTrash));
        QVERIFY(c.dock.menu(DockModel::kTrash).isEmpty());
    }

    void esvaziarPeloMenuPerguntaAntesComoNaPilula()
    {
        Cena c;
        c.liga();
        RecycleBinModel lixeira;
        lixeira.setDelays(60000, 60000);
        QSignalSpy esvazia(&lixeira, &RecycleBinModel::emptyRequested), menu(&c.dock, &DockModel::menuChanged);
        int abertas = 0;
        bindDockTrash(c.opcoes, c.dock, lixeira, [&abertas] { ++abertas; });
        const auto linha = [&c](int i) { return c.dock.menu(DockModel::kTrash).at(i).toMap(); };
        QCOMPARE(c.dock.menu(DockModel::kTrash).size(), 2);
        QCOMPARE(linha(0).value(QStringLiteral("id")).toString(), QStringLiteral("open"));
        // Vazia (ou ainda não contada): nada a esvaziar.
        lixeira.setContents(0, 0);
        QVERIFY(!linha(1).value(QStringLiteral("enabled")).toBool());
        c.dock.runMenu(DockModel::kTrash, QStringLiteral("empty"));
        QCOMPARE(esvazia.size(), 0);
        lixeira.setContents(2, 5);
        QVERIFY(linha(1).value(QStringLiteral("enabled")).toBool());
        QVERIFY(linha(1).value(QStringLiteral("stays")).toBool()); // o menu fica para o segundo clique
        const QString antes = linha(1).value(QStringLiteral("text")).toString();
        // O primeiro clique pergunta; o segundo esvazia.
        menu.clear();
        c.dock.runMenu(DockModel::kTrash, QStringLiteral("empty"));
        QCOMPARE(esvazia.size(), 0);
        QVERIFY(lixeira.asking());
        QVERIFY(menu.size() >= 1);
        QVERIFY(linha(1).value(QStringLiteral("text")).toString() != antes);
        QVERIFY(!linha(1).value(QStringLiteral("stays")).toBool());
        c.dock.runMenu(DockModel::kTrash, QStringLiteral("empty"));
        QCOMPARE(esvazia.size(), 1);
        // "Abrir" abre.
        c.dock.runMenu(DockModel::kTrash, QStringLiteral("open"));
        QCOMPARE(abertas, 1);
    }

    void aLixeiraESoVigiadaComAIlhaOuADockAMostrando()
    {
        Cena c;
        QTemporaryDir pasta;
        QVERIFY(QDir(pasta.path()).mkpath(QStringLiteral("files")));
        escreve(pasta.filePath(QStringLiteral("files/a.txt")), "abc");
        TrashSource fonte({pasta.path()});
        QSignalSpy contada(&fonte, &TrashSource::counted);
        c.opcoes.setValue(QStringLiteral("islandRecycleBin"), 0);
        bindRecycleWatch(c.opcoes, fonte);
        QTest::qWait(150);
        QCOMPARE(contada.size(), 0);
        // A dock ligada, com a lixeira (padrão): conta.
        c.opcoes.setValue(QStringLiteral("dockOn"), 1);
        QTRY_VERIFY(contada.size() >= 1);
        QCOMPARE(contada.last().at(0).toLongLong(), 1);
    }

    void oMenuAbertoSeguraADockQueSeEsconde()
    {
        DockHiding e;
        e.setWindows(false, true, false);
        e.setHeld(true);
        e.advance(5);
        QVERIFY(e.shown());
        e.setHeld(false);
        e.advance(0.5);
        QVERIFY(!e.shown());
    }

    // --- Esconder (issue 04) ---

    static DockHideOptions modo(int quando)
    {
        DockHideOptions o;
        o.when = quando;
        return o;
    }

    void porPadraoADockSeEscondeComJanelaPorCimaEVoltaSemEla()
    {
        DockHiding e;
        QVERIFY(e.shown() && e.hides() && !e.reserves());
        QSignalSpy mudou(&e, &DockHiding::shownChanged);
        e.setWindows(false, true, false);
        // Espera 400 ms antes de sair.
        QVERIFY(e.shown() && e.waiting());
        e.advance(0.3);
        QVERIFY(e.shown());
        e.advance(0.2);
        QVERIFY(!e.shown() && !e.waiting());
        // A janela saiu de cima: volta na hora.
        e.setWindows(false, false, false);
        QVERIFY(e.shown());
        QCOMPARE(mudou.size(), 2);
        // Uma janela que passa por cima e sai antes da espera não a esconde.
        e.setWindows(false, true, false);
        e.advance(0.2);
        e.setWindows(false, false, false);
        e.advance(1);
        QVERIFY(e.shown());
        // Maximizada sem estar por cima não conta neste modo.
        e.setWindows(true, false, false);
        e.advance(1);
        QVERIFY(e.shown());
    }

    void cadaModoOlhaOSeuMotivo()
    {
        DockHiding nunca, mouse, maximizada;
        nunca.setOptions(modo(DockHideOptions::Never));
        mouse.setOptions(modo(DockHideOptions::MouseLeaves));
        maximizada.setOptions(modo(DockHideOptions::Maximized));
        QVERIFY(nunca.reserves() && !nunca.hides());
        for (DockHiding *e : {&nunca, &mouse, &maximizada}) {
            e->setWindows(false, true, false);
            e->advance(1);
        }
        QVERIFY(nunca.shown());
        QVERIFY(!mouse.shown());     // sem o mouse, sempre escondida
        QVERIFY(maximizada.shown()); // por cima, mas não maximizada
        maximizada.setWindows(true, true, false);
        nunca.setWindows(true, true, false);
        maximizada.advance(1);
        nunca.advance(1);
        QVERIFY(!maximizada.shown());
        QVERIFY(nunca.shown());
    }

    void oMouseNaBordaTrazDeVoltaDepoisDaEsperaEAoSairElaVai()
    {
        DockHiding e;
        DockHideOptions o;
        o.showDelay = 300;
        o.revealHeight = 6;
        e.setOptions(o);
        QCOMPARE(e.revealHeight(), 6);
        e.setWindows(false, true, false);
        e.advance(1);
        QVERIFY(!e.shown());
        e.setHovered(true);
        QVERIFY(!e.shown() && e.waiting());
        e.advance(0.2);
        // O mouse saiu antes da espera: não vem.
        e.setHovered(false);
        e.advance(1);
        QVERIFY(!e.shown());
        e.setHovered(true);
        e.advance(0.35);
        QVERIFY(e.shown());
        // Com o mouse em cima ela fica; ao sair, espera e vai.
        e.advance(5);
        QVERIFY(e.shown());
        e.setHovered(false);
        e.advance(0.3);
        QVERIFY(e.shown());
        e.advance(0.2);
        QVERIFY(!e.shown());
        // Automática: as duas últimas linhas.
        e.setOptions(DockHideOptions());
        QCOMPARE(e.revealHeight(), 2);
    }

    void aTelaCheiaEscondeNaHoraENadaATrazAMenosQueAGuardaEstejaDesligada()
    {
        DockHiding e;
        e.setWindows(true, true, true);
        QVERIFY(!e.shown() && !e.aboveFullscreen());
        e.setHovered(true);
        e.setLaunching(true);
        e.advance(1);
        QVERIFY(!e.shown());
        QCOMPARE(e.attention(), int(DockHiding::Ignore));
        // Até no modo "nunca".
        DockHiding nunca;
        nunca.setOptions(modo(DockHideOptions::Never));
        nunca.setWindows(false, false, true);
        QVERIFY(!nunca.shown());
        // Sem a guarda, a tela cheia é uma janela por cima como outra, e a dock sobe sobre ela.
        QSignalSpy acima(&e, &DockHiding::aboveFullscreenChanged);
        DockHideOptions semGuarda;
        semGuarda.fullscreenGuard = false;
        e.setOptions(semGuarda);
        QCOMPARE(acima.size(), 1);
        QVERIFY(e.aboveFullscreen());
        QVERIFY(e.shown()); // o mouse está na borda
    }

    void aDockEsperaOAppQueAbreEMaisUmPouco()
    {
        DockHiding e;
        e.setOptions(modo(DockHideOptions::MouseLeaves));
        e.setHovered(true);
        QVERIFY(e.shown());
        e.setLaunching(true); // clicou num app
        e.setHovered(false);
        e.advance(10);
        QVERIFY(e.shown());
        // Abriu: fica mais 1,5 s, e então a espera comum de esconder (400 ms).
        e.setLaunching(false);
        e.advance(1.4);
        QVERIFY(e.shown());
        e.advance(0.2);
        QVERIFY(e.shown());
        e.advance(0.5);
        QVERIFY(!e.shown());
        // Com a opção desligada, só a espera comum de esconder.
        DockHideOptions sem = modo(DockHideOptions::MouseLeaves);
        sem.keepOpen = false;
        e.setOptions(sem);
        e.setHovered(true);
        e.setLaunching(true);
        e.setHovered(false);
        e.advance(0.5);
        QVERIFY(!e.shown());
    }

    void oPedidoDeAtencaoComADockEscondidaSegueAOpcao()
    {
        DockHiding e;
        QCOMPARE(e.attention(), int(DockHiding::Bounce)); // à mostra: o ícone pula nela
        e.setWindows(false, true, false);
        e.advance(1);
        QCOMPARE(e.attention(), int(DockHiding::Peek));
        QVERIFY(!e.shown());
        DockHideOptions o;
        o.attention = DockHideOptions::Nothing;
        e.setOptions(o);
        QCOMPARE(e.attention(), int(DockHiding::Ignore));
        // "A dock aparece": por um instante, não enquanto o app pedir.
        o.attention = DockHideOptions::DockShows;
        e.setOptions(o);
        QCOMPARE(e.attention(), int(DockHiding::Bounce));
        QVERIFY(e.shown());
        e.advance(2);
        QVERIFY(e.shown());
        e.advance(1);
        e.advance(0.5);
        QVERIFY(!e.shown());
    }

    void asJanelasDaTelaDizemSeHaUmaSobreOLugarDaDock()
    {
        FakeWindowState janelas;
        const QRect tela(0, 0, 1920, 1080), outra(1920, 0, 1920, 1080);
        // Um painel do Plasma de 40 px embaixo: a prateleira (200x64, a 2 px) fica logo acima dele.
        janelas.setScreens({{tela, QRect(0, 0, 1920, 1040), QStringLiteral("DP-1")}, {outra, outra, QStringLiteral("DP-2")}});
        const QSize prateleira(200, 64);
        const auto fatos = [&] { return dockWindowFacts(janelas, tela, prateleira, 2); };
        WindowInfo j;
        j.geometry = QRect(100, 100, 800, 800); // acaba em 900: acima da prateleira (974 a 1038)
        janelas.set({j});
        QCOMPARE(fatos(), DockWindowFacts());
        j.geometry = QRect(100, 100, 800, 880); // acaba em 980: encosta nela
        janelas.set({j});
        QVERIFY(fatos().over && !fatos().maximized);
        j.geometry = QRect(100, 100, 700, 900); // ao lado: a prateleira vai de 860 a 1060
        janelas.set({j});
        QVERIFY(!fatos().over);
        j.geometry = QRect(0, 0, 1920, 1040);
        j.maximized = true;
        janelas.set({j});
        QVERIFY(fatos().over && fatos().maximized && !fatos().fullScreen);
        // A janela da outra tela não conta nesta.
        j.geometry = outra;
        j.fullScreen = true;
        janelas.set({j});
        QCOMPARE(fatos(), DockWindowFacts());
        QVERIFY(dockWindowFacts(janelas, outra, prateleira, 2).fullScreen);
    }

    void asOpcoesDeEsconderVemDaAbaDock()
    {
        Cena c;
        QCOMPARE(dockHideOptionsOf(c.opcoes), DockHideOptions());
        c.opcoes.setValue(QStringLiteral("dockHideWhen"), 0);
        c.opcoes.setValue(QStringLiteral("dockHideDelay"), 1000);
        c.opcoes.setValue(QStringLiteral("dockAttention"), 2);
        c.opcoes.setValue(QStringLiteral("dockFullscreenGuard"), 0);
        const DockHideOptions o = dockHideOptionsOf(c.opcoes);
        QCOMPARE(o.when, int(DockHideOptions::Never));
        QCOMPARE(o.hideDelay, 1000);
        QCOMPARE(o.attention, int(DockHideOptions::Nothing));
        QVERIFY(!o.fullscreenGuard);
    }

    void barraPreservaAEscolhaDaBandeja()
    {
        DockModel dock;
        dock.setBarItemsText(QStringLiteral("cpu,bandeja,desconhecido"));
        QCOMPARE(dock.barItems(), QStringList({QStringLiteral("cpu"), QStringLiteral("bandeja")}));
    }

    void visaoGeralNaoSeguraADock()
    {
        DockModel dock;
        LauncherApp atalho;
        atalho.id = QStringLiteral("gurim-visao-geral.desktop");
        atalho.desktopPath = QStringLiteral("/teste/gurim-visao-geral.desktop");
        dock.setApps({atalho});
        dock.setPinnedText(atalho.id + QLatin1Char('\n'));
        dock.setOn(true);
        QStringList chamados;
        dock.setStarter([&](const LauncherApp &app) {
            chamados << app.id;
            return true;
        });
        QSignalSpy abrindo(&dock, &DockModel::launchingChanged);
        QSignalSpy pula(&dock, &DockModel::bounceRequested);
        dock.click(0);
        dock.click(0);
        QCOMPARE(chamados, QStringList({atalho.id, atalho.id}));
        QVERIFY(!dock.launching());
        QCOMPARE(abrindo.size(), 0);
        QCOMPARE(pula.size(), 0);
    }

    void oAppClicadoQueNaoAbreEEsquecido()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({});
        QSignalSpy abrindo(&c.dock, &DockModel::launchingChanged);
        QVERIFY(!c.dock.launching());
        c.dock.click(1);
        QVERIFY(c.dock.launching());
        c.dock.expireLaunches(); // o tempo dos pulos de espera passou
        QVERIFY(!c.dock.launching());
        QCOMPARE(abrindo.size(), 2);
        // Aberto depois por fora, pula como qualquer outro.
        QSignalSpy pula(&c.dock, &DockModel::bounceRequested);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))});
        QCOMPARE(pula.size(), 1);
        // E o que abre a tempo deixa de estar abrindo.
        c.janelas.setAppWindows({});
        c.dock.click(1);
        c.janelas.setAppWindows({janela(QStringLiteral("{2}"), QStringLiteral("firefox"))});
        QVERIFY(!c.dock.launching());
    }

    // --- Pulos (issue 03) ---

    void oAppClicadoPulaAteAbrir()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({}); // o script já respondeu: nada aberto
        QSignalSpy pula(&c.dock, &DockModel::bounceRequested), abriu(&c.dock, &DockModel::bounceSettled);
        c.dock.click(1);
        QCOMPARE(pula.size(), 1);
        QCOMPARE(pula.at(0).at(0).toString(), QStringLiteral("firefox.desktop"));
        QVERIFY(pula.at(0).at(1).toInt() > 10); // muitos grupos: até abrir
        // A janela apareceu: o grupo em curso é o último, sem pulo novo.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))});
        QCOMPARE(abriu.size(), 1);
        QCOMPARE(abriu.at(0).at(0).toString(), QStringLiteral("firefox.desktop"));
        QCOMPARE(pula.size(), 1);
    }

    void oAppAbertoPorForaDaDockPulaUmGrupo()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({});
        QSignalSpy pula(&c.dock, &DockModel::bounceRequested);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        QCOMPARE(pula.size(), 1);
        QCOMPARE(pula.at(0).at(0).toString(), QStringLiteral("outro.desktop"));
        QCOMPARE(pula.at(0).at(1).toInt(), 1);
        // Outra janela do mesmo app não é o app abrindo.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro")), janela(QStringLiteral("{2}"), QStringLiteral("outro"))});
        QCOMPARE(pula.size(), 1);
    }

    void osAppsQueJaEstavamAbertosNaoPulamNemAoTrocarOIcone()
    {
        Cena c;
        QSignalSpy pula(&c.dock, &DockModel::bounceRequested);
        // As janelas chegam antes da lista de apps: o ícone é feito da janela, e depois vira o do app.
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        c.liga();
        QVERIFY(ids(c.dock).contains(QStringLiteral("outro.desktop")));
        // Trocar de área de trabalho com "só a área atual" também não é um app abrindo.
        AppWindow longe = janela(QStringLiteral("{1}"), QStringLiteral("outro"));
        longe.onCurrentDesktop = false;
        c.opcoes.setValue(QStringLiteral("dockCurrentDesktop"), 1);
        c.janelas.setAppWindows({longe});
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("outro"))});
        QCOMPARE(pula.size(), 0);
    }

    void comAOpcaoDesligadaSoOPedidoDeAtencaoPula()
    {
        Cena c;
        c.liga();
        c.janelas.setAppWindows({});
        c.opcoes.setValue(QStringLiteral("dockBounce"), 0);
        QSignalSpy pula(&c.dock, &DockModel::bounceRequested), pede(&c.dock, &DockModel::attentionRequested);
        c.dock.click(1);
        QCOMPARE(c.abertos.size(), 1);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))});
        AppWindow pedindo = janela(QStringLiteral("{1}"), QStringLiteral("firefox"));
        pedindo.attention = true;
        c.janelas.setAppWindows({pedindo});
        QCOMPARE(pede.size(), 1);
        QCOMPARE(pede.at(0).at(0).toString(), QStringLiteral("firefox.desktop"));
        // Continua pedindo: não avisa de novo; para e volta a pedir: avisa.
        c.janelas.setAppWindows({pedindo}, QStringLiteral("{outra}"));
        QCOMPARE(pede.size(), 1);
        c.janelas.setAppWindows({janela(QStringLiteral("{1}"), QStringLiteral("firefox"))});
        c.janelas.setAppWindows({pedindo});
        QCOMPARE(pede.size(), 2);
        QCOMPARE(pula.size(), 0);
    }

    void aAmpliacaoSegueAsOpcoes()
    {
        Cena c;
        QCOMPARE(c.dock.magnification(), 1.7);
        QCOMPARE(c.dock.magnificationRange(), 150);
        c.opcoes.setValue(QStringLiteral("dockMagnification"), 100);
        c.opcoes.setValue(QStringLiteral("dockMagnificationRange"), 80);
        QCOMPARE(c.dock.magnification(), 1.0);
        QCOMPARE(c.dock.magnificationRange(), 80);
    }

    void aJanelaPedindoAtencaoMarcaOApp()
    {
        Cena c;
        c.liga();
        AppWindow pede = janela(QStringLiteral("{1}"), QStringLiteral("firefox"));
        pede.attention = true;
        c.janelas.setAppWindows({pede});
        QVERIFY(item(c.dock, QStringLiteral("firefox.desktop")).value(QStringLiteral("attention")).toBool());
    }

    void aAparenciaSegueAsOpcoesDaAba()
    {
        Cena c;
        QSignalSpy mudou(&c.dock, &DockModel::lookChanged);
        c.opcoes.setValue(QStringLiteral("dockIconSize"), 64);
        c.opcoes.setValue(QStringLiteral("dockIconGap"), 12);
        c.opcoes.setValue(QStringLiteral("dockBackgroundOpacity"), 80);
        c.opcoes.setValue(QStringLiteral("dockCorner"), 10);
        c.opcoes.setValue(QStringLiteral("dockBottomGap"), 6);
        c.opcoes.setValue(QStringLiteral("dockMaxWidth"), 60);
        QCOMPARE(mudou.size(), 6);
        QCOMPARE(c.dock.iconSize(), 64);
        QCOMPARE(c.dock.iconGap(), 12);
        QCOMPARE(c.dock.backgroundOpacity(), 0.8);
        QCOMPARE(c.dock.corner(), 10);
        QCOMPARE(c.dock.bottomGap(), 6);
        QCOMPARE(c.dock.maxWidthShare(), 0.6);
    }

    void oDesfoqueCedeSemOEfeitoENaEconomiaDeEnergia()
    {
        Cena c;
        QVERIFY(c.dock.glassShown());
        c.desfoque.set(false);
        QVERIFY(!c.dock.glassShown());
        c.desfoque.set(true);
        PowerState economia = c.energia.state();
        economia.profile = QStringLiteral("power-saver");
        c.energia.set(economia);
        QVERIFY(!c.dock.glassShown());
        economia.profile = QStringLiteral("balanced");
        c.energia.set(economia);
        QVERIFY(c.dock.glassShown());
        // O vidro não se desliga (issue 11): as chaves antigas, se ficaram guardadas, não mudam nada.
        c.opcoes.setValue(QStringLiteral("dockGlass"), 0);
        c.opcoes.setValue(QStringLiteral("dockBackground"), 0);
        QVERIFY(c.dock.glassShown());
    }

    void ficaNasTelasDasIlhasOuSoNaPrincipal()
    {
        const QList<IslandSpot> ilhas{{QStringLiteral("DP-1"), true}, {QStringLiteral("HDMI-1")}};
        const auto nenhuma = [](const QString &) { return false; };
        QCOMPARE(dockScreens(ilhas, false, false, QStringLiteral("HDMI-1"), nenhuma).shown,
                 QStringList({QStringLiteral("DP-1"), QStringLiteral("HDMI-1")}));
        QCOMPARE(dockScreens(ilhas, true, false, QStringLiteral("HDMI-1"), nenhuma).shown, QStringList{QStringLiteral("HDMI-1")});
        // Com a ilha seguindo o mouse, a dock fica parada na principal do sistema.
        QCOMPARE(dockScreens({{QStringLiteral("DP-1"), true}}, false, true, QStringLiteral("HDMI-1"), nenhuma).shown,
                 QStringList{QStringLiteral("HDMI-1")});
    }

    // Com os monitores de verdade e as opções de saída: a tela da ilha principal tem nome, e é nela a dock.
    void comUmaTelaEAsOpcoesDeSaidaADockFicaNaTelaDaIlha()
    {
        SettingsStore opcoes(QString(), knownOptions());
        Monitors monitores(&opcoes);
        monitores.setScreens({{QStringLiteral("eDP-1"), QRect(0, 0, 1920, 1080)}}, QStringLiteral("eDP-1"));
        const DockScreens telas = dockScreens(monitores.islands(), false, monitores.mode() == Monitors::FollowMouse,
                                              QStringLiteral("eDP-1"), [](const QString &) { return false; });
        QCOMPARE(telas.shown, QStringList{QStringLiteral("eDP-1")});
    }

    void naoApareceOndeAIlhaEstaNaBordaDeBaixo()
    {
        const QList<IslandSpot> ilhas{{QStringLiteral("DP-1"), true}, {QStringLiteral("HDMI-1")}};
        const auto embaixoNaDP = [](const QString &tela) { return tela == QLatin1String("DP-1"); };
        const DockScreens duas = dockScreens(ilhas, false, false, QStringLiteral("DP-1"), embaixoNaDP);
        QCOMPARE(duas.shown, QStringList{QStringLiteral("HDMI-1")});
        QVERIFY(!duas.noRoom());
        // Em nenhuma das telas da dock há lugar: a opção de ligar esmaece.
        const DockScreens uma = dockScreens(ilhas, true, false, QStringLiteral("DP-1"), embaixoNaDP);
        QVERIFY(uma.shown.isEmpty());
        QVERIFY(uma.noRoom());
        QVERIFY(!dockScreens({}, false, false, QString(), embaixoNaDP).noRoom());
    }

    void painelDoPlasmaNaBordaDeBaixoDaTela()
    {
        const QRect tela(1920, 0, 1920, 1080);
        QVERIFY(panelAtBottom(tela, {QRect(1920, 1036, 1920, 44)}));
        QVERIFY(panelAtBottom(tela, {QRect(2400, 1010, 900, 58)})); // flutuante, no meio
        QVERIFY(!panelAtBottom(tela, {QRect(1920, 0, 1920, 28)}));  // em cima
        QVERIFY(!panelAtBottom(tela, {QRect(1920, 0, 48, 1080)}));  // de lado
        QVERIFY(!panelAtBottom(tela, {QRect(0, 1036, 1920, 44)}));  // em outra tela
        QVERIFY(!panelAtBottom(tela, {}));
    }

    void naAbaTudoDependeDeLigarADockEAIlhaEmbaixoEsmaeceALigar()
    {
        SettingsStore opcoes(QString(), knownOptions());
        OptionsCatalog catalogo(&opcoes);
        const auto esmaecida = [&catalogo](const char *id) { return catalogo.state(QLatin1String(id)).value(QStringLiteral("dimmed")).toBool(); };
        QVERIFY(!esmaecida("pref:DockOn"));
        catalogo.setValue(QStringLiteral("pref:DockOn"), false);
        QVERIFY(esmaecida("slider:DockIconSize"));
        QVERIFY(catalogo.state(QStringLiteral("slider:DockIconSize")).value(QStringLiteral("reason")).toString().contains(QStringLiteral("Mostrar a dock")));
        catalogo.setValue(QStringLiteral("pref:DockOn"), true);
        QCOMPARE(opcoes.value(QStringLiteral("dockOn")).toInt(), 1);
        QVERIFY(!esmaecida("slider:DockIconSize"));
        QVERIFY(!esmaecida("pref:DockPrimaryOnly"));
        // As dos apps abertos (issue 02) já respondem.
        for (const char *id : {"pref:DockCurrentDesktop", "pref:DockDots", "pref:DockSeparator", "slider:DockMagnification",
                               "slider:DockMagnificationRange", "pref:DockBounce", "choice:DockHideWhen", "slider:DockShowDelay",
                               "slider:DockHideDelay", "slider:DockShowDuration", "slider:DockHideDuration", "slider:DockRevealHeight",
                               "pref:DockFullscreenGuard", "pref:DockKeepOpen", "slider:DockKeepOpenDuration", "choice:DockAttention",
                               "pref:DockTrash", "pref:DockLauncher"})
            QVERIFY2(!esmaecida(id), id);
        // O vidro é sempre ligado (issue 11): não há mais "Fundo" nem "Vidro", e a tinta e os cantos não dependem de nada.
        QVERIFY(!esmaecida("slider:DockBackgroundOpacity"));
        QVERIFY(!esmaecida("slider:DockCorner"));
        catalogo.setFact(QStringLiteral("dockNoRoom"), true);
        QVERIFY(esmaecida("pref:DockOn"));
        QVERIFY(catalogo.state(QStringLiteral("pref:DockOn")).value(QStringLiteral("reason")).toString().contains(QStringLiteral("borda de baixo")));
    }

    void osFixadosFicamForaDosPerfisEDoRedefinir()
    {
        QVERIFY(!resetKeys().contains(QStringLiteral("dockPinned")));
        QVERIFY(!profileKeys().contains(QStringLiteral("dockPinned")));
        // As opções da aba entram nos dois, como as outras.
        for (const char *chave : {"dockOn", "dockIconSize", "dockBackgroundOpacity", "dockHideWhen"}) {
            QVERIFY2(resetKeys().contains(QLatin1String(chave)), chave);
            QVERIFY2(profileKeys().contains(QLatin1String(chave)), chave);
        }
    }
};

ILHA_TEST_MAIN(TesteDock)
#include "teste_dock.moc"
