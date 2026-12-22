// Os apps do lançador lidos dos .desktop (mod: LauncherListJob, 68726, que lê a pasta Apps do shell):
// cada app uma vez, o da pasta mais importante, o nome e o ícone na língua do usuário, NoDisplay,
// Hidden, OnlyShowIn, NotShowIn e TryExec, a ordem por nome e o comando que o Exec dá. Com .desktop de
// mentira numa pasta temporária: nenhuma pasta XDG de verdade é lida, e nada é aberto (só o `command`
// é conferido, `start` nunca é chamada).
#include "apoio/teste.h"
#include "apoio/fake_system_sources.h"
#include "fontes/desktop_apps.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteAppsDoDesktop : public QObject {
    Q_OBJECT

    QTemporaryDir m_raiz;
    QString m_usuario, m_sistema;

    void escreve(const QString &pasta, const QString &arquivo, const QString &texto)
    {
        const QString caminho = pasta + u'/' + arquivo;
        QDir().mkpath(QFileInfo(caminho).absolutePath());
        QFile f(caminho);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(texto.toUtf8());
    }
    static QString entrada(const QString &extra)
    {
        return QStringLiteral("[Desktop Entry]\nType=Application\n") + extra + u'\n';
    }
    DesktopApps::Options opcoes(const QString &lingua = QStringLiteral("pt_BR.UTF-8")) const
    {
        DesktopApps::Options o;
        o.dirs = {m_usuario, m_sistema};
        o.desktops = {QStringLiteral("KDE")};
        o.locale = lingua;
        // Só o que o teste põe no "PATH".
        o.findExecutable = [](const QString &nome) {
            return nome == QLatin1String("existe") || nome == QLatin1String("prog") ? QStringLiteral("/bin/") + nome : QString();
        };
        return o;
    }
    static QStringList ids(const QList<LauncherApp> &apps)
    {
        QStringList out;
        for (const LauncherApp &a : apps)
            out << a.id;
        return out;
    }
    static LauncherApp app(const QList<LauncherApp> &apps, const QString &id)
    {
        for (const LauncherApp &a : apps)
            if (a.id == id)
                return a;
        return {};
    }

private slots:
    void initTestCase() { qRegisterMetaType<QList<LauncherApp>>("QList<LauncherApp>"); }
    void init()
    {
        QDir(m_raiz.path()).removeRecursively();
        m_usuario = m_raiz.filePath(QStringLiteral("usuario"));
        m_sistema = m_raiz.filePath(QStringLiteral("sistema"));
        QDir().mkpath(m_usuario);
        QDir().mkpath(m_sistema);
    }

    // Cada app uma vez, o da pasta mais importante; um Hidden=true do usuário apaga o do sistema; um
    // subdiretório vira "-" no id (Desktop Entry, "Desktop File ID").
    void cadaAppUmaVezEAPastaDoUsuarioVenceu()
    {
        escreve(m_sistema, QStringLiteral("a.desktop"), entrada(QStringLiteral("Name=Antigo\nExec=prog")));
        escreve(m_usuario, QStringLiteral("a.desktop"), entrada(QStringLiteral("Name=Novo\nExec=prog")));
        escreve(m_sistema, QStringLiteral("b.desktop"), entrada(QStringLiteral("Name=Apagado\nExec=prog")));
        escreve(m_usuario, QStringLiteral("b.desktop"), entrada(QStringLiteral("Hidden=true\nName=b\nExec=prog")));
        escreve(m_sistema, QStringLiteral("sub/c.desktop"), entrada(QStringLiteral("Name=Dentro\nExec=prog")));
        const QList<LauncherApp> apps = DesktopApps::read(opcoes());
        QCOMPARE(apps.size(), 2);
        QCOMPARE(app(apps, QStringLiteral("a.desktop")).name, QStringLiteral("Novo"));
        QCOMPARE(app(apps, QStringLiteral("sub-c.desktop")).name, QStringLiteral("Dentro"));
        QVERIFY(app(apps, QStringLiteral("b.desktop")).id.isEmpty());
    }

    // NoDisplay, Hidden, Type, OnlyShowIn, NotShowIn e TryExec (pelo PATH e por caminho).
    void quemNaoApareceFicaDeFora()
    {
        const QString programa = m_raiz.filePath(QStringLiteral("programa"));
        QFile f(programa);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\n");
        f.close();
        f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        const QStringList bons{QStringLiteral("Name=Bom"), QStringLiteral("Name=NoKde\nOnlyShowIn=GNOME;KDE;"),
                               QStringLiteral("Name=SemXfce\nNotShowIn=XFCE;"), QStringLiteral("Name=Existe\nTryExec=existe"),
                               QStringLiteral("Name=Caminho\nTryExec=") + programa};
        const QStringList ruins{QStringLiteral("Name=Oculto\nNoDisplay=true"), QStringLiteral("Name=Apagado\nHidden=true"),
                                QStringLiteral("Name=SoGnome\nOnlyShowIn=GNOME;"),
                                QStringLiteral("Name=NaoKde\nNotShowIn=KDE;"), QStringLiteral("Name=Falta\nTryExec=nao-existe"),
                                QStringLiteral("Name=CaminhoFalta\nTryExec=/nao/existe/mesmo"), QStringLiteral("Exec=prog")};
        for (int i = 0; i < bons.size(); ++i)
            escreve(m_sistema, QStringLiteral("bom%1.desktop").arg(i), entrada(bons[i] + QStringLiteral("\nExec=prog")));
        for (int i = 0; i < ruins.size(); ++i)
            escreve(m_sistema, QStringLiteral("ruim%1.desktop").arg(i), entrada(ruins[i] + (ruins[i].contains(QLatin1String("Exec")) ? QString() : QStringLiteral("\nExec=prog"))));
        // Do tipo Link, sem nome e sem Exec.
        escreve(m_sistema, QStringLiteral("link.desktop"), QStringLiteral("[Desktop Entry]\nType=Link\nName=Link\nExec=prog\n"));
        escreve(m_sistema, QStringLiteral("semnome.desktop"), entrada(QStringLiteral("Exec=prog")));
        escreve(m_sistema, QStringLiteral("semexec.desktop"), entrada(QStringLiteral("Name=SemExec")));
        QStringList nomes;
        for (const LauncherApp &a : DesktopApps::read(opcoes()))
            nomes << a.name;
        QCOMPARE(nomes, (QStringList{QStringLiteral("Bom"), QStringLiteral("Caminho"), QStringLiteral("Existe"), QStringLiteral("NoKde"),
                                     QStringLiteral("SemXfce")}));
    }

    // Name[pt_BR], depois Name[pt], depois Name; o ícone igual (Icon[pt_BR]).
    void oNomeEOIconeNaLinguaDoUsuario()
    {
        escreve(m_sistema, QStringLiteral("f.desktop"),
                entrada(QStringLiteral("Name=Files\nName[pt]=Arquivos\nName[pt_BR]=Arquivos do Brasil\nIcon=folder\nIcon[pt_BR]=folder-br\nExec=prog")));
        escreve(m_sistema, QStringLiteral("g.desktop"), entrada(QStringLiteral("Name=Game\nName[pt]=Jogo\nName[de]=Spiel\nExec=prog")));
        QCOMPARE(app(DesktopApps::read(opcoes()), QStringLiteral("f.desktop")).name, QStringLiteral("Arquivos do Brasil"));
        QCOMPARE(app(DesktopApps::read(opcoes()), QStringLiteral("f.desktop")).icon, QStringLiteral("folder-br"));
        QCOMPARE(app(DesktopApps::read(opcoes()), QStringLiteral("g.desktop")).name, QStringLiteral("Jogo"));
        QCOMPARE(app(DesktopApps::read(opcoes(QStringLiteral("pt_PT"))), QStringLiteral("f.desktop")).name, QStringLiteral("Arquivos"));
        QCOMPARE(app(DesktopApps::read(opcoes(QStringLiteral("de_DE@euro"))), QStringLiteral("g.desktop")).name, QStringLiteral("Spiel"));
        const QList<LauncherApp> ingles = DesktopApps::read(opcoes(QStringLiteral("en_US.UTF-8")));
        QCOMPARE(app(ingles, QStringLiteral("f.desktop")).name, QStringLiteral("Files"));
        QCOMPARE(app(ingles, QStringLiteral("f.desktop")).icon, QStringLiteral("folder"));
    }

    // Mod 68627: sem maiúsculas, e os números pelo valor.
    void emOrdemDeNome()
    {
        const QStringList nomes{QStringLiteral("zeta"), QStringLiteral("Beta"), QStringLiteral("app 10"), QStringLiteral("app 2"), QStringLiteral("Alfa")};
        for (int i = 0; i < nomes.size(); ++i)
            escreve(m_sistema, QStringLiteral("x%1.desktop").arg(i), entrada(QStringLiteral("Name=") + nomes[i] + QStringLiteral("\nExec=prog")));
        QStringList lidos;
        for (const LauncherApp &a : DesktopApps::read(opcoes()))
            lidos << a.name;
        QCOMPARE(lidos, (QStringList{QStringLiteral("Alfa"), QStringLiteral("app 2"), QStringLiteral("app 10"), QStringLiteral("Beta"), QStringLiteral("zeta")}));
    }

    // O botão da pasta (mod 68810): o programa do Exec no disco; sem ele, o que não tem programa
    // (o Flatpak, como os apps da Store no mod).
    void oProgramaDoExecEhOArquivoDaPasta()
    {
        escreve(m_sistema, QStringLiteral("p.desktop"), entrada(QStringLiteral("Name=P\nExec=env X=1 prog")));
        escreve(m_sistema, QStringLiteral("q.desktop"), entrada(QStringLiteral("Name=Q\nExec=prog %U")));
        escreve(m_sistema, QStringLiteral("r.desktop"), entrada(QStringLiteral("Name=R\nExec=prog\nX-Flatpak=org.r.R")));
        escreve(m_sistema, QStringLiteral("s.desktop"), entrada(QStringLiteral("Name=S\nExec=nao-existe")));
        const QList<LauncherApp> apps = DesktopApps::read(opcoes());
        QCOMPARE(app(apps, QStringLiteral("q.desktop")).file, QStringLiteral("/bin/prog"));
        QCOMPARE(app(apps, QStringLiteral("r.desktop")).file, QString());
        QCOMPARE(app(apps, QStringLiteral("s.desktop")).file, QString());
        QCOMPARE(app(apps, QStringLiteral("p.desktop")).file, QString()); // `env` não está no PATH do teste
    }

    void manifestosSteamGeramAtalhosParaJogosInstalados()
    {
        const QString steam = m_raiz.filePath(QStringLiteral("steam"));
        const QString library = m_raiz.filePath(QStringLiteral("biblioteca steam"));
        QDir().mkpath(steam + QStringLiteral("/config"));
        const QString icon = steam + QStringLiteral("/appcache/librarycache/227300/adc18a4fc9adc0330144b76d61cbda68bb2394a0.jpg");
        QDir().mkpath(QFileInfo(icon).absolutePath());
        QFile imagem(icon);
        QVERIFY(imagem.open(QIODevice::WriteOnly));
        imagem.write("icon");
        imagem.close();
        QDir().mkpath(library + QStringLiteral("/steamapps/common/Euro Truck Simulator 2"));
        escreve(steam + QStringLiteral("/config"), QStringLiteral("libraryfolders.vdf"),
                QStringLiteral("\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\"%1\"\n\t}\n}\n").arg(library));
        escreve(library + QStringLiteral("/steamapps"), QStringLiteral("appmanifest_227300.acf"),
                QStringLiteral("\"AppState\"\n{\n\t\"appid\"\t\"227300\"\n\t\"name\"\t\"Euro Truck Simulator 2\"\n\t\"StateFlags\"\t\"4\"\n}\n"));
        escreve(library + QStringLiteral("/steamapps"), QStringLiteral("appmanifest_100.acf"),
                QStringLiteral("\"AppState\"\n{\n\t\"appid\"\t\"100\"\n\t\"name\"\t\"Downloading game\"\n\t\"StateFlags\"\t\"1026\"\n}\n"));
        escreve(library + QStringLiteral("/steamapps"), QStringLiteral("appmanifest_4183110.acf"),
                QStringLiteral("\"AppState\"\n{\n\t\"appid\"\t\"4183110\"\n\t\"name\"\t\"Steam Linux Runtime 4.0\"\n\t\"StateFlags\"\t\"4\"\n\t\"installdir\"\t\"SteamLinuxRuntime_4\"\n}\n"));
        escreve(library + QStringLiteral("/steamapps"), QStringLiteral("appmanifest_4628710.acf"),
                QStringLiteral("\"AppState\"\n{\n\t\"appid\"\t\"4628710\"\n\t\"name\"\t\"Proton 11.0\"\n\t\"StateFlags\"\t\"4\"\n\t\"installdir\"\t\"Proton 11.0\"\n}\n"));

        DesktopApps::Options options = opcoes();
        options.steamRoots = {steam};
        options.steamShortcutDir = m_usuario + QStringLiteral("/steam");
        escreve(options.steamShortcutDir, QStringLiteral("steam-4183110.desktop"),
                entrada(QStringLiteral("Name=Steam Linux Runtime 4.0\nIcon=steam\nExec=steam steam://rungameid/4183110\nCategories=Game;\nX-Gurim-AutoGenerated=steam-manifest")));
        escreve(options.steamShortcutDir, QStringLiteral("steam-4628710.desktop"),
                entrada(QStringLiteral("Name=Proton 11.0\nIcon=steam\nExec=steam steam://rungameid/4628710\nCategories=Game;\nX-Gurim-AutoGenerated=steam-manifest")));
        const QList<LauncherApp> apps = DesktopApps::read(options);
        const LauncherApp ets = app(apps, QStringLiteral("steam-steam-227300.desktop"));
        QCOMPARE(ets.name, QStringLiteral("Euro Truck Simulator 2"));
        QCOMPARE(ets.exec, QStringLiteral("steam steam://rungameid/227300"));
        QCOMPARE(ets.categories, QStringLiteral("Game;"));
        QCOMPARE(ets.icon, icon);
        QVERIFY(QFileInfo(ets.desktopPath).isFile());
        QVERIFY(app(apps, QStringLiteral("steam-steam-100.desktop")).id.isEmpty());
        QVERIFY(app(apps, QStringLiteral("steam-steam-4183110.desktop")).id.isEmpty());
        QVERIFY(app(apps, QStringLiteral("steam-steam-4628710.desktop")).id.isEmpty());
        QVERIFY(!QFileInfo(options.steamShortcutDir + QStringLiteral("/steam-4183110.desktop")).exists());
        QVERIFY(!QFileInfo(options.steamShortcutDir + QStringLiteral("/steam-4628710.desktop")).exists());

        escreve(options.steamShortcutDir, QStringLiteral("steam-227300.desktop"),
                entrada(QStringLiteral("Name=Euro Truck Simulator 2\nIcon=steam\nExec=steam steam://rungameid/227300\nCategories=Game;\nX-Gurim-AutoGenerated=steam-manifest")));
        const QList<LauncherApp> atualizados = DesktopApps::read(options);
        QCOMPARE(app(atualizados, QStringLiteral("steam-steam-227300.desktop")).icon, icon);
        QFile atalho(options.steamShortcutDir + QStringLiteral("/steam-227300.desktop"));
        QVERIFY(atalho.open(QIODevice::ReadOnly));
        QVERIFY(atalho.readAll().contains(QByteArray("Icon=") + icon.toUtf8()));
        QCOMPARE(app(DesktopApps::read(options), QStringLiteral("steam-steam-227300.desktop")).name,
                 QStringLiteral("Euro Truck Simulator 2")); // uma entrada persistente, sem duplicatas
    }

    // O Exec sem os códigos de campo, com aspas e %%; Terminal=true dentro do terminal.
    void oComandoSaiDoExec()
    {
        LauncherApp a;
        a.name = QStringLiteral("Meu App");
        a.icon = QStringLiteral("meu-icone");
        a.desktopPath = QStringLiteral("/x/a.desktop");
        a.exec = QStringLiteral("\"/opt/meu app/run\" --nome=%c %U %f \"%u\" %i 100%% %k");
        QCOMPARE(DesktopApps::command(a, QStringLiteral("konsole")),
                 (QStringList{QStringLiteral("/opt/meu app/run"), QStringLiteral("--nome=Meu App"), QStringLiteral("--icon"),
                              QStringLiteral("meu-icone"), QStringLiteral("100%"), QStringLiteral("/x/a.desktop")}));
        a.exec = QStringLiteral("htop");
        a.terminal = true;
        QCOMPARE(DesktopApps::command(a, QStringLiteral("konsole")), (QStringList{QStringLiteral("konsole"), QStringLiteral("-e"), QStringLiteral("htop")}));
    }

    // Sem Exec, só o DBusActivatable=true entra (o KIO ativa pelo D-Bus); sem os dois, não é app.
    void semExecEntraSoSeAtivavelPeloDBus()
    {
        escreve(m_sistema, QStringLiteral("d.desktop"), entrada(QStringLiteral("Name=Dbus\nDBusActivatable=true")));
        escreve(m_sistema, QStringLiteral("e.desktop"), entrada(QStringLiteral("Name=Vazio")));
        const QList<LauncherApp> apps = DesktopApps::read(opcoes());
        QCOMPARE(ids(apps), (QStringList{QStringLiteral("d.desktop")}));
        QCOMPARE(apps.first().file, QString());
    }

    // Abrir é entregar o .desktop ao lançador (o do KIO, que o põe no seu escopo; aqui um falso).
    void abrirEntregaOArquivoDesktopAoLancador()
    {
        FakeProcessLauncher lancador;
        LauncherApp a;
        a.desktopPath = QStringLiteral("/x/a.desktop");
        QVERIFY(DesktopApps::start(a, lancador));
        QCOMPARE(lancador.apps, (QStringList{QStringLiteral("/x/a.desktop")}));
        a.desktopPath.clear();
        QVERIFY(!DesktopApps::start(a, lancador)); // sem arquivo: não abriu
    }

    // Fora da thread da ilha: a lista chega pela fila.
    void aLeituraAssincronaAvisa()
    {
        escreve(m_sistema, QStringLiteral("a.desktop"), entrada(QStringLiteral("Name=A\nExec=prog")));
        DesktopApps fonte(opcoes());
        QSignalSpy avisos(&fonte, &DesktopApps::listed);
        fonte.readAsync();
        QTRY_COMPARE(avisos.size(), 1);
        QCOMPARE(ids(avisos.first().first().value<QList<LauncherApp>>()), (QStringList{QStringLiteral("a.desktop")}));
    }

    // Um app instalado ou removido com a ilha aberta: a lista é lida de novo sozinha, uma vez por
    // leva de mudanças (o apt troca vários arquivos seguidos).
    void observarAsPastasReleSozinho()
    {
        escreve(m_sistema, QStringLiteral("a.desktop"), entrada(QStringLiteral("Name=A\nExec=prog")));
        escreve(m_sistema, QStringLiteral("velho.desktop"), entrada(QStringLiteral("Name=Velho\nExec=prog")));
        DesktopApps fonte(opcoes());
        QSignalSpy avisos(&fonte, &DesktopApps::listed);
        fonte.watch();
        QTest::qWait(100);
        escreve(m_sistema, QStringLiteral("novo.desktop"), entrada(QStringLiteral("Name=Novo\nExec=prog")));
        QVERIFY(QFile::remove(m_sistema + QStringLiteral("/velho.desktop")));
        QTRY_COMPARE_WITH_TIMEOUT(avisos.size(), 1, 8000);
        QCOMPARE(ids(avisos.first().first().value<QList<LauncherApp>>()),
                 (QStringList{QStringLiteral("a.desktop"), QStringLiteral("novo.desktop")}));
        QTest::qWait(2500);
        QCOMPARE(avisos.size(), 1);
    }
};

ILHA_TEST_MAIN(TesteAppsDoDesktop)
#include "teste_apps_do_desktop.moc"
