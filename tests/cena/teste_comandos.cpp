// Os comandos do usuário na ilha (mod: UserCommand, CommandOpenJob e CommandsPanel, 52632-54047, o
// ícone e os botões, 105868, a dica, 110777, o soltar, 117465, e as teclas, 104381 e 118698): o
// ícone com a opção (desligada de saída), criar, editar, apagar e pôr na pílula; rodar pelo
// ProcessLauncher (um falso: nada é aberto, nenhum comando roda); as teclas gravadas, as que
// colidem, e as registradas na fonte de atalhos (falsa) só com a opção; o que é solto na pílula;
// o que fica guardado. Arquivos numa pasta temporária.
#include "aplicativo/commands_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_shortcuts.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "fontes/command_icons.h"
#include "modelo/command_keys.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

class TesteComandos : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    int m_n = 0;
    QString arquivoNovo() { return m_pasta.filePath(QStringLiteral("rc%1").arg(++m_n)); }
    QString cria(const QString &nome, bool executavel = false)
    {
        const QString caminho = m_pasta.filePath(nome);
        QFile f(caminho);
        if (f.open(QIODevice::WriteOnly))
            f.write("x");
        if (executavel)
            f.setPermissions(f.permissions() | QFileDevice::ExeOwner);
        return caminho;
    }

    struct Ilha {
        CommandKeysHub teclas; // antes dos modelos: eles ainda o usam ao sumir
        SettingsStore opcoes;
        IslandModel modelo;
        FakeShortcuts plasma;
        FakeProcessLauncher abertos;
        Ilha(const QString &arquivo, SettingsStore &listas, int ligada = 1, bool principal = true, CommandKeysHub *juntas = nullptr)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandCommands"), ligada);
            bindOptions(opcoes, modelo);
            bindCommands(listas, opcoes, plasma, modelo, abertos, principal, juntas ? *juntas : teclas);
        }
        CommandsModel *c() { return modelo.commands(); }
        // O formulário preenchido e guardado.
        bool cria(const QString &nome, const QString &alvo, const QString &args = {}, bool linha = false, bool naPilula = false)
        {
            c()->startTyping(0);
            c()->setName(nome);
            c()->setTarget(alvo);
            c()->setArguments(args);
            c()->setTerminal(linha);
            c()->setPinOnPill(naPilula);
            return c()->commit();
        }
        QString nomeDe(int i) { return c()->commands().at(i).toMap().value(QStringLiteral("name")).toString(); }
        double idDe(int i) { return c()->commands().at(i).toMap().value(QStringLiteral("id")).toDouble(); }
    };
    SettingsStore novaLista() { return SettingsStore(arquivoNovo(), listOptions()); }

private slots:
    // Mod 120793: desligado de saída; ligado, o ícone fica mesmo sem nenhum comando, e abre o painel.
    void oIconeVemComAOpcao()
    {
        SettingsStore listas = novaLista();
        Ilha desligada(arquivoNovo(), listas, 0);
        QVERIFY(!desligada.modelo.items().contains(QStringLiteral("commands")));
        QCOMPARE(desligada.modelo.commands()->count(), 0);
        desligada.modelo.clickItem(QStringLiteral("commands"), 10);
        QCOMPARE(desligada.modelo.openPanel(), QString());
        desligada.opcoes.setValue(QStringLiteral("islandCommands"), 1);
        QVERIFY(desligada.modelo.items().contains(QStringLiteral("commands")));
        desligada.modelo.clickItem(QStringLiteral("commands"), 10);
        QCOMPARE(desligada.modelo.openPanel(), QStringLiteral("commands"));
        // Desligado de novo, o painel fecha.
        desligada.opcoes.setValue(QStringLiteral("islandCommands"), 0);
        QCOMPARE(desligada.modelo.openPanel(), QString());
    }

    // Mod 53466 (Commit): sem o que abre, nada (e o campo avisa); sem nome, o que abre o nomeia;
    // os espaços das pontas saem; os argumentos de uma linha de comando não ficam.
    void criarGuardaNomeEAlvo()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.c()->startTyping(0);
        QVERIFY(ilha.c()->typing());
        QVERIFY(!ilha.c()->commit());
        QCOMPARE(ilha.c()->status(), QStringLiteral("Digite o que ele abre."));
        ilha.c()->setTerminal(true);
        QVERIFY(!ilha.c()->commit());
        QCOMPARE(ilha.c()->status(), QStringLiteral("Digite a linha de comando."));
        ilha.c()->stopTyping();
        QVERIFY(ilha.cria(QStringLiteral("  Downloads "), QStringLiteral(" ~/Downloads "), QStringLiteral(" -x ")));
        QVERIFY(ilha.cria(QString(), QStringLiteral("echo oi"), QStringLiteral("nada"), true));
        QCOMPARE(ilha.c()->count(), 2);
        QCOMPARE(ilha.nomeDe(0), QStringLiteral("Downloads"));
        const QVariantMap primeiro = ilha.c()->commands().at(0).toMap();
        QCOMPARE(primeiro.value(QStringLiteral("target")).toString(), QStringLiteral("~/Downloads"));
        QCOMPARE(primeiro.value(QStringLiteral("what")).toString(), QStringLiteral("~/Downloads -x"));
        QCOMPARE(primeiro.value(QStringLiteral("glyph")).toString(), QStringLiteral("open-in-new-window"));
        QCOMPARE(ilha.nomeDe(1), QStringLiteral("echo oi"));
        QCOMPARE(ilha.c()->commands().at(1).toMap().value(QStringLiteral("arguments")).toString(), QString());
        QCOMPARE(ilha.c()->commands().at(1).toMap().value(QStringLiteral("glyph")).toString(), QStringLiteral("commands"));
        QVERIFY(!ilha.c()->typing());
    }

    // Mod 53424 e 53503: editar muda o comando no lugar (a ordem e o id ficam); apagar tira.
    void editarFicaNoLugarEApagarTira()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.cria(QStringLiteral("A"), QStringLiteral("a"));
        ilha.cria(QStringLiteral("B"), QStringLiteral("b"));
        const double id = ilha.idDe(0);
        ilha.c()->startTyping(id);
        QCOMPARE(ilha.c()->name(), QStringLiteral("A"));
        QCOMPARE(ilha.c()->editingId(), id);
        ilha.c()->setName(QStringLiteral("Z"));
        QVERIFY(ilha.c()->commit());
        QCOMPARE(ilha.nomeDe(0), QStringLiteral("Z"));
        QCOMPARE(ilha.idDe(0), id);
        QCOMPARE(ilha.nomeDe(1), QStringLiteral("B"));
        ilha.c()->remove(id);
        QCOMPARE(ilha.c()->count(), 1);
        QCOMPARE(ilha.nomeDe(0), QStringLiteral("B"));
        // Esc: fecha o formulário e, sem ele, segue (fecha o painel).
        QVERIFY(!ilha.c()->escape());
        ilha.c()->startTyping(0);
        QVERIFY(ilha.c()->escape());
        QVERIFY(!ilha.c()->typing());
    }

    // Mod 52866: guardado no arquivo das listas, um só para todas as ilhas, e lido de volta; o
    // formato do mod (id, linha, pílula, nome, alvo, argumentos, teclas só se tem).
    void ficaGuardadoParaTodasAsIlhas()
    {
        SettingsStore listas = novaLista();
        Ilha uma(arquivoNovo(), listas);
        Ilha outra(arquivoNovo(), listas, 1, false);
        uma.cria(QStringLiteral("Meu\tnome"), QStringLiteral("firefox"), QStringLiteral("--private-window"), false, true);
        QCOMPARE(outra.c()->count(), 1);
        QCOMPARE(outra.nomeDe(0), QStringLiteral("Meu\tnome"));
        const QStringList campos = listas.value(QStringLiteral("commands")).toString().trimmed().split(u'\t');
        QCOMPARE(campos.size(), 6);
        QCOMPARE(campos[1], QStringLiteral("0"));
        QCOMPARE(campos[2], QStringLiteral("1"));
        QCOMPARE(campos[5], QStringLiteral("--private-window"));
        // Uma entrada do mod com teclas (a sétima) e uma sem elas; outra com 5 campos é ignorada.
        listas.setValue(QStringLiteral("commands"),
                        QStringLiteral("11\t0\t1\tCalc\tcalc\t\t%1\n12\t1\t0\tLinha\tls\t\n13\t0\t0\tcurta\tx\n").arg(CommandKeys::comboOf(Qt::Key_K, Qt::ControlModifier)));
        QCOMPARE(uma.c()->count(), 2);
        QCOMPARE(uma.c()->commands().at(0).toMap().value(QStringLiteral("shortcutText")).toString(), QStringLiteral("Ctrl+K"));
        QVERIFY(uma.c()->commands().at(1).toMap().value(QStringLiteral("terminal")).toBool());
    }

    // Mod 52942 (RunUserCommand) e 52905: abrir um link, uma pasta, um arquivo, um .desktop, um
    // programa; uma linha de comando; tudo pela porta, nada de verdade. Falhar avisa; o visto vai e vem.
    void rodarAbreCadaTipoPelaPorta()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        const QString pasta = m_pasta.filePath(QStringLiteral("p"));
        QDir().mkpath(pasta);
        const QString texto = cria(QStringLiteral("nota.txt"));
        const QString programa = cria(QStringLiteral("prog.sh"), true);
        const QString desktop = cria(QStringLiteral("app.desktop"));
        ilha.cria(QStringLiteral("link"), QStringLiteral("https://kde.org/"));
        ilha.cria(QStringLiteral("pasta"), pasta);
        ilha.cria(QStringLiteral("arquivo"), QStringLiteral("\"") + texto + QStringLiteral("\""));
        ilha.cria(QStringLiteral("app"), desktop);
        ilha.cria(QStringLiteral("prog"), programa, QStringLiteral("a \"b c\" d"));
        ilha.cria(QStringLiteral("nome"), QStringLiteral("true"), QStringLiteral("-x"));
        ilha.cria(QStringLiteral("linha"), QStringLiteral("true um \"dois tres\""), QString(), true);
        ilha.cria(QStringLiteral("aspas"), QStringLiteral("\"true\" \"c d\""), QString(), true);
        ilha.cria(QStringLiteral("nada"), QStringLiteral("programa-que-nao-existe-84"));
        ilha.cria(QStringLiteral("disp"), QStringLiteral("/dev/null"));
        QSignalSpy viu(ilha.c(), &CommandsModel::ranChanged);
        for (int i = 0; i < 8; ++i)
            QVERIFY2(ilha.c()->run(ilha.idDe(i)), qPrintable(ilha.nomeDe(i)));
        QCOMPARE(ilha.abertos.urls, (QList<QUrl>{QUrl(QStringLiteral("https://kde.org/")), QUrl::fromLocalFile(pasta), QUrl::fromLocalFile(texto)}));
        QCOMPARE(ilha.abertos.apps, (QStringList{desktop}));
        QCOMPARE(ilha.abertos.commands.size(), 2);
        QCOMPARE(ilha.abertos.commands[0], programa + QStringLiteral(" a b c d"));
        QVERIFY(ilha.abertos.commands[1].endsWith(QStringLiteral("/true -x")));
        // Uma linha de comando vai ao shell como está (mod 52942: o cmd /c), nunca como programa e
        // argumentos: as aspas, o que o shell lê, tudo igual.
        QCOMPARE(ilha.abertos.lines.size(), 2);
        QCOMPARE(ilha.abertos.lines[0], CommandsModel::lineScript(QStringLiteral("true um \"dois tres\"")));
        QCOMPARE(ilha.abertos.lines[1], CommandsModel::lineScript(QStringLiteral("\"true\" \"c d\"")));
        // Falhar: o aviso, e nenhum visto.
        QVERIFY(!ilha.c()->run(ilha.idDe(8)));
        QCOMPARE(ilha.c()->status(), QStringLiteral("Não deu para começar."));
        QVERIFY(!ilha.c()->run(ilha.idDe(9)));
        QCOMPARE(ilha.abertos.commands.size(), 2);
        QCOMPARE(ilha.abertos.lines.size(), 2);
        // O visto vem com o rodar e vai em 1,5 s (mod 53236).
        QVERIFY(ilha.c()->run(ilha.idDe(0)));
        QCOMPARE(ilha.c()->ranId(), ilha.idDe(0));
        QCOMPARE(ilha.c()->status(), QString());
        QTRY_COMPARE_WITH_TIMEOUT(ilha.c()->ranId(), 0.0, 3000);
        QVERIFY(!ilha.c()->run(12345));
    }

    // Mod 52942 e 40870-40950: a linha passa por um shell, que a roda com o que ela imprime num
    // arquivo e, só se ela sai com erro, mostra esse arquivo num terminal que espera uma tecla. A
    // linha entra no script entre aspas simples, sem mudar (pipes, &&, ~ e $VAR ficam para o shell).
    void aLinhaPassaPeloShell()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        const QString linha = QStringLiteral("ls ~/x | wc -l && echo \"$HOME\" 'a'");
        ilha.cria(QStringLiteral("pipe"), linha, QString(), true);
        QVERIFY(ilha.c()->run(ilha.idDe(0)));
        QCOMPARE(ilha.abertos.lines.size(), 1);
        QVERIFY(ilha.abertos.commands.isEmpty());
        const QString script = ilha.abertos.lines[0];
        QCOMPARE(CommandsModel::shellQuoted(QStringLiteral("a'b")), QStringLiteral("'a'\\''b'"));
        QVERIFY(script.contains(CommandsModel::shellQuoted(linha)));
        // A saída vai ao arquivo, a de erro junto.
        QVERIFY(script.contains(QStringLiteral(">\"$f\" 2>&1")));
        // O terminal com o que saiu só quando ela falha (&&: com sucesso, o arquivo só se apaga).
        QVERIFY(script.contains(QStringLiteral("&& { rm -f \"$f\"; exit 0; }; konsole -e sh -c 'cat \"$1\"")));
        // Sem o arquivo, ela roda uma vez no terminal, que espera se falha (mod: || pause).
        QVERIFY(script.contains(QStringLiteral("|| exec konsole -e sh -c 'sh -c \"$1\" || {")));
        // Um comando de verdade nunca roda aqui: só o pedido anotado.
        QVERIFY(ilha.abertos.apps.isEmpty());
        // Dispositivo do kernel: recusado como o do mod (52958).
        ilha.cria(QStringLiteral("disp"), QStringLiteral("/dev/null"), QString(), true);
        QVERIFY(!ilha.c()->run(ilha.idDe(1)));
        QCOMPARE(ilha.abertos.lines.size(), 1);
    }

    // Mod 52958: ~ e $VAR valem no que abre (na linha de comando, quem os lê é o shell).
    void oQueSeEscreveVale()
    {
        qputenv("ILHA_TESTE_84", "/tmp/x");
        QCOMPARE(CommandsModel::expanded(QStringLiteral("$ILHA_TESTE_84/a ${ILHA_TESTE_84}b $ILHA_NAO_EXISTE_84")),
                 QStringLiteral("/tmp/x/a /tmp/xb $ILHA_NAO_EXISTE_84"));
        QCOMPARE(CommandsModel::expanded(QStringLiteral("~/Docs")), QDir::homePath() + QStringLiteral("/Docs"));
        QCOMPARE(CommandsModel::expanded(QStringLiteral("\"/a b\"")), QStringLiteral("/a b"));
        qunsetenv("ILHA_TESTE_84");
    }

    // Mod 105868 e 110777: o ícone do painel e, depois, um botão para cada comando escolhido, que
    // roda com o clique; a dica é o nome, com as teclas embaixo se tem.
    void osBotoesNaPilulaRodam()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.cria(QStringLiteral("Um"), QStringLiteral("true"));
        ilha.cria(QStringLiteral("Dois"), QStringLiteral("true"), QStringLiteral("2"), false, true);
        QCOMPARE(ilha.c()->pinnedButtons().size(), 1);
        QCOMPARE(ilha.c()->pinnedButtons().at(0).toMap().value(QStringLiteral("index")).toInt(), 1);
        QCOMPARE(ilha.c()->pinnedButtons().at(0).toMap().value(QStringLiteral("tip")).toString(), QStringLiteral("Dois"));
        ilha.c()->togglePin(ilha.idDe(0));
        QCOMPARE(ilha.c()->pinnedButtons().size(), 2);
        ilha.c()->togglePin(ilha.idDe(1));
        QCOMPARE(ilha.c()->pinnedButtons().size(), 1);
        QVERIFY(ilha.c()->runPinned(0));
        QVERIFY(ilha.abertos.commands.last().endsWith(QStringLiteral("/true")));
        QVERIFY(!ilha.c()->runPinned(5));
        // Com teclas, a dica as leva.
        ilha.c()->startTyping(ilha.idDe(0));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_K, Qt::ControlModifier | Qt::AltModifier);
        QVERIFY(ilha.c()->commit());
        QCOMPARE(ilha.c()->pinnedButtons().at(0).toMap().value(QStringLiteral("tip")).toString(), QStringLiteral("Um\nCtrl + Alt + K"));
    }

    // Mod 53375 (OnShortcutRecorded) e 52762 (CleanCommandShortcut): sem Meta, Ctrl ou Alt espera
    // por outras; Esc desiste; modificador sozinho espera; as que colidem avisam e não valem.
    void gravarAsTeclas()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.opcoes.setValue(QStringLiteral("islandWinN"), 1);
        ilha.cria(QStringLiteral("Outro"), QStringLiteral("true"));
        ilha.c()->startTyping(ilha.idDe(0));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_K, Qt::ControlModifier | Qt::AltModifier);
        ilha.c()->commit();
        ilha.c()->startTyping(0);
        QCOMPARE(ilha.c()->shortcutText(), QStringLiteral("Gravar atalho"));
        ilha.c()->toggleRecording();
        QVERIFY(ilha.c()->recording());
        QCOMPARE(ilha.c()->shortcutText(), QStringLiteral("Pressione as teclas"));
        // Modificador sozinho: espera.
        ilha.c()->recordKey(Qt::Key_Control, Qt::ControlModifier);
        QVERIFY(ilha.c()->recording());
        QCOMPARE(ilha.c()->status(), QString());
        // Sem Meta, Ctrl ou Alt: avisa e espera.
        ilha.c()->recordKey(Qt::Key_K, Qt::ShiftModifier);
        QVERIFY(ilha.c()->recording());
        QCOMPARE(ilha.c()->status(), QStringLiteral("use Meta, Ctrl ou Alt com uma tecla"));
        // Uma tecla sem código no mod (as de mídia) não grava, e segue esperando.
        ilha.c()->recordKey(Qt::Key_VolumeUp, Qt::ControlModifier);
        QVERIFY(ilha.c()->recording());
        QCOMPARE(ilha.c()->status(), QStringLiteral("essa tecla não dá para usar"));
        // Colisões.
        for (const auto &[tecla, mods, aviso] : {std::tuple{int(Qt::Key_L), int(Qt::MetaModifier), "Meta+L fica com o Plasma (ele bloqueia a tela)"},
                                                 std::tuple{int(Qt::Key_N), int(Qt::MetaModifier), "Meta + N já usado pelo Meta+N ou Meta+A da ilha"},
                                                 std::tuple{int(Qt::Key_K), int(Qt::ControlModifier | Qt::AltModifier), "Ctrl + Alt + K já usado por outro comando"}}) {
            ilha.c()->toggleRecording();
            if (!ilha.c()->recording())
                ilha.c()->toggleRecording();
            ilha.c()->recordKey(tecla, mods);
            QVERIFY(!ilha.c()->recording());
            QVERIFY(!ilha.c()->hasShortcut());
            QCOMPARE(ilha.c()->status(), QString::fromUtf8(aviso));
        }
        // As teclas da ilha: minimizar e deixar os cliques passarem, só ligadas.
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeShortcut"), CommandKeys::comboOf(Qt::Key_J, Qt::MetaModifier));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_J, Qt::MetaModifier);
        QVERIFY(ilha.c()->hasShortcut()); // a tecla de minimizar está desligada
        ilha.c()->clearShortcut();
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeKey"), 1);
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_J, Qt::MetaModifier);
        QVERIFY(!ilha.c()->hasShortcut());
        QCOMPARE(ilha.c()->status(), QStringLiteral("Meta + J já usado por outro atalho da ilha"));
        // Esc desiste de esperar; livre, a tecla fica no formulário.
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_Escape, Qt::NoModifier);
        QVERIFY(!ilha.c()->recording());
        QCOMPARE(ilha.c()->status(), QString());
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_F5, Qt::MetaModifier | Qt::ShiftModifier);
        QCOMPARE(ilha.c()->shortcutText(), QStringLiteral("Meta + Shift + F5"));
        ilha.c()->clearShortcut();
        QCOMPARE(ilha.c()->shortcutText(), QStringLiteral("Gravar atalho"));
    }

    // Mod 53375 (OnShortcutRecorded) e 104489 (ShortcutKeyProc): grava qualquer tecla que não seja
    // modificador, não só letras, números e F1 a F24; vai ao Plasma na tecla do Qt de volta.
    void gravaQualquerTecla()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        struct Caso {
            int tecla;
            int mods;
            const char *texto;
            QKeySequence plasma;
        };
        const int ctrl = Qt::ControlModifier;
        const QList<Caso> casos{
            {Qt::Key_Space, ctrl, "Ctrl + Espaço", QKeySequence(Qt::CTRL | Qt::Key_Space)},
            {Qt::Key_Left, Qt::MetaModifier, "Meta + ←", QKeySequence(Qt::META | Qt::Key_Left)},
            {Qt::Key_Tab, Qt::AltModifier, "Alt + Tab", QKeySequence(Qt::ALT | Qt::Key_Tab)},
            {Qt::Key_Return, ctrl, "Ctrl + Enter", QKeySequence(Qt::CTRL | Qt::Key_Return)},
            {Qt::Key_Delete, ctrl | Qt::AltModifier, "Ctrl + Alt + Delete", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Delete)},
            {Qt::Key_PageUp, ctrl, "Ctrl + Page Up", QKeySequence(Qt::CTRL | Qt::Key_PageUp)},
            {Qt::Key_Print, Qt::MetaModifier, "Meta + Print Screen", QKeySequence(Qt::META | Qt::Key_Print)},
            {Qt::Key_Semicolon, ctrl, "Ctrl + ;", QKeySequence(Qt::CTRL | Qt::Key_Semicolon)},
            // Com o Shift, o Qt diz a outra tecla (num teclado americano); vale a mesma do mod.
            {Qt::Key_Colon, ctrl | Qt::ShiftModifier, "Ctrl + Shift + ;", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Semicolon)},
            {Qt::Key_Exclam, ctrl | Qt::ShiftModifier, "Ctrl + Shift + 1", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_1)},
            {Qt::Key_BracketLeft, Qt::AltModifier, "Alt + [", QKeySequence(Qt::ALT | Qt::Key_BracketLeft)},
            {Qt::Key_5, ctrl | Qt::KeypadModifier, "Ctrl + Num 5", QKeySequence(QKeyCombination(Qt::ControlModifier | Qt::KeypadModifier, Qt::Key_5))},
        };
        for (const Caso &caso : casos) {
            ilha.c()->startTyping(0);
            ilha.c()->setTarget(QStringLiteral("true"));
            ilha.c()->toggleRecording();
            ilha.c()->recordKey(caso.tecla, caso.mods);
            QVERIFY2(ilha.c()->hasShortcut(), caso.texto);
            QCOMPARE(ilha.c()->shortcutText(), QString::fromUtf8(caso.texto));
            QVERIFY(ilha.c()->commit());
            QCOMPARE(ilha.plasma.commandKeys.last(), caso.plasma);
        }
        // Esc com Ctrl é uma tecla (mod 104586: só o Esc sozinho desiste).
        ilha.c()->startTyping(0);
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_Escape, ctrl);
        QCOMPARE(ilha.c()->shortcutText(), QStringLiteral("Ctrl + Esc"));
        // Guardado no formato do mod: a tecla virtual do Windows (Espaço 0x20, seta 0x25, ; 0xBA).
        QCOMPARE(CommandKeys::comboOf(Qt::Key_Space, Qt::ControlModifier), 0x20 | 2 << 8);
        QCOMPARE(CommandKeys::comboOf(Qt::Key_Left, Qt::MetaModifier), 0x25 | 1 << 8);
        QCOMPARE(CommandKeys::comboOf(Qt::Key_Semicolon, Qt::AltModifier), 0xBA | 4 << 8);
        QCOMPARE(CommandKeys::comboOf(Qt::Key_VolumeUp, Qt::AltModifier), 0);
    }

    // Mod 52808: só 16 comandos têm teclas; o décimo sétimo avisa.
    void soDezesseisTemTeclas()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        for (int i = 0; i < 16; ++i) {
            ilha.c()->startTyping(0);
            ilha.c()->setTarget(QStringLiteral("t%1").arg(i));
            ilha.c()->toggleRecording();
            ilha.c()->recordKey(Qt::Key_A + i, Qt::ControlModifier);
            QVERIFY(ilha.c()->commit());
        }
        ilha.c()->startTyping(0);
        ilha.c()->setTarget(QStringLiteral("mais"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(ilha.c()->status(), QStringLiteral("Só 16 comandos podem ter atalho."));
        QCOMPARE(ilha.c()->shortcuts().size(), 16);
    }

    // Mod 104580 (UpdateShortcutKeys) e 118698: as teclas dos comandos vão à fonte de atalhos só com
    // a opção e só pela ilha principal; a tecla roda o comando; as de outro programa ficam com ele.
    void asTeclasRodamOComando()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        Ilha outra(arquivoNovo(), listas, 1, false);
        ilha.c()->startTyping(0);
        ilha.c()->setName(QStringLiteral("Teclado"));
        ilha.c()->setTarget(QStringLiteral("true"));
        ilha.c()->setArguments(QStringLiteral("k"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_K, Qt::ControlModifier);
        QVERIFY(ilha.c()->commit());
        ilha.cria(QStringLiteral("Sem"), QStringLiteral("true"));
        ilha.c()->startTyping(0);
        ilha.c()->setTarget(QStringLiteral("true"));
        ilha.c()->setArguments(QStringLiteral("f"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_F2, Qt::MetaModifier);
        QVERIFY(ilha.c()->commit());
        QCOMPARE(ilha.plasma.commandKeys, (QList<QKeySequence>{QKeySequence(Qt::CTRL | Qt::Key_K), QKeySequence(Qt::META | Qt::Key_F2)}));
        QVERIFY(outra.plasma.commandKeys.isEmpty());
        ilha.plasma.pressCommand(0);
        QVERIFY(ilha.abertos.commands.last().endsWith(QStringLiteral("/true k")));
        ilha.plasma.pressCommand(1);
        QVERIFY(ilha.abertos.commands.last().endsWith(QStringLiteral("/true f")));
        const int antes = ilha.abertos.commands.size();
        ilha.plasma.pressCommand(7);
        QCOMPARE(ilha.abertos.commands.size(), antes);
        // Apagado, a tecla sai; a opção desligada tira todas.
        ilha.c()->remove(ilha.idDe(2));
        QCOMPARE(ilha.plasma.commandKeys.size(), 1);
        ilha.opcoes.setValue(QStringLiteral("islandCommands"), 0);
        QVERIFY(ilha.plasma.commandKeys.isEmpty());
        ilha.opcoes.setValue(QStringLiteral("islandCommands"), 1);
        QCOMPARE(ilha.plasma.commandKeys.size(), 1);
        // De outro programa: a ilha fica sem a tecla (e o aviso diz de quem é), a lista segue.
        ilha.plasma.taken.insert(QKeySequence(Qt::CTRL | Qt::Key_K).toString(), QStringLiteral("Dolphin: abrir"));
        ilha.opcoes.setValue(QStringLiteral("islandCommands"), 0);
        ilha.opcoes.setValue(QStringLiteral("islandCommands"), 1);
        QCOMPARE(ilha.plasma.commandKeys, (QList<QKeySequence>{QKeySequence()}));
        QCOMPARE(ilha.c()->shortcuts().size(), 1);
    }

    // Mod 104590: as teclas dos comandos são registradas enquanto qualquer ilha tem a opção ligada
    // (AnyIslandLook), não só a principal; sai quando a última desliga ou some.
    void qualquerIlhaLigaOsComandos()
    {
        SettingsStore listas = novaLista();
        Ilha principal(arquivoNovo(), listas, 0);
        {
            Ilha outra(arquivoNovo(), listas, 0, false, &principal.teclas);
            principal.c()->startTyping(0);
            principal.c()->setTarget(QStringLiteral("true"));
            principal.c()->toggleRecording();
            principal.c()->recordKey(Qt::Key_K, Qt::ControlModifier);
            QVERIFY(principal.c()->commit());
            // Nenhuma ilha com a opção: nada registrado.
            QVERIFY(principal.plasma.commandKeys.isEmpty());
            outra.opcoes.setValue(QStringLiteral("islandCommands"), 1);
            QCOMPARE(principal.plasma.commandKeys, (QList<QKeySequence>{QKeySequence(Qt::CTRL | Qt::Key_K)}));
            outra.opcoes.setValue(QStringLiteral("islandCommands"), 0);
            QVERIFY(principal.plasma.commandKeys.isEmpty());
            // Com a principal ligada e a outra não, também; as duas, uma vez só.
            principal.opcoes.setValue(QStringLiteral("islandCommands"), 1);
            QCOMPARE(principal.plasma.commandKeys.size(), 1);
            outra.opcoes.setValue(QStringLiteral("islandCommands"), 1);
            principal.opcoes.setValue(QStringLiteral("islandCommands"), 0);
            QCOMPARE(principal.plasma.commandKeys.size(), 1);
            principal.plasma.pressCommand(0);
            QVERIFY(principal.abertos.commands.last().endsWith(QStringLiteral("/true")));
        }
        // A outra ilha some (o perfil dela sai): sem opção ligada em ilha alguma, as teclas saem.
        QTRY_VERIFY(principal.plasma.commandKeys.isEmpty());
    }

    // Mod 104513 (ShortcutKeyProc) e 52808: a ilha vem antes dos comandos; uma tecla de comando igual
    // a uma da ilha que passa a valer fica sem registro (o comando segue na lista).
    void aIlhaTemPrecedenciaSobreOsComandos()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.c()->startTyping(0);
        ilha.c()->setTarget(QStringLiteral("true"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_J, Qt::MetaModifier);
        QVERIFY(ilha.c()->commit());
        ilha.c()->startTyping(0);
        ilha.c()->setTarget(QStringLiteral("true"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_F3, Qt::ControlModifier);
        QVERIFY(ilha.c()->commit());
        QCOMPARE(ilha.plasma.commandKeys.size(), 2);
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeShortcut"), CommandKeys::comboOf(Qt::Key_J, Qt::MetaModifier));
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeKey"), 1);
        QCOMPARE(ilha.plasma.commandKeys, (QList<QKeySequence>{QKeySequence(), QKeySequence(Qt::CTRL | Qt::Key_F3)}));
        const int antes = ilha.abertos.commands.size();
        ilha.plasma.pressCommand(0);
        QCOMPARE(ilha.abertos.commands.size(), antes);
        ilha.plasma.pressCommand(1);
        QCOMPARE(ilha.abertos.commands.size(), antes + 1);
        // A tecla da ilha desligada, a do comando volta.
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeKey"), 0);
        QCOMPARE(ilha.plasma.commandKeys.at(0), QKeySequence(Qt::META | Qt::Key_J));
        QCOMPARE(ilha.c()->shortcuts().size(), 2);
    }

    // Mod 104678 (SetIslandShortcut): uma tecla da ilha que um comando já usa é recusada, e a que
    // valia volta; uma livre vale.
    void aTeclaDaIlhaQueUmComandoUsaERecusada()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        ilha.c()->startTyping(0);
        ilha.c()->setTarget(QStringLiteral("true"));
        ilha.c()->toggleRecording();
        ilha.c()->recordKey(Qt::Key_K, Qt::ControlModifier | Qt::AltModifier);
        QVERIFY(ilha.c()->commit());
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeKey"), 1);
        ilha.opcoes.setValue(QStringLiteral("islandClickThroughKey"), 1);
        const int livre = CommandKeys::comboOf(Qt::Key_H, Qt::MetaModifier);
        const int doComando = CommandKeys::comboOf(Qt::Key_K, Qt::ControlModifier | Qt::AltModifier);
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeShortcut"), livre);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandMinimizeShortcut")).toInt(), livre);
        ilha.opcoes.setValue(QStringLiteral("islandMinimizeShortcut"), doComando);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandMinimizeShortcut")).toInt(), livre);
        // O de deixar os cliques passarem (islandShortcut1) também; 0 (sem teclas) sempre vale.
        ilha.opcoes.setValue(QStringLiteral("islandShortcut1"), doComando);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandShortcut1")).toInt(), 0);
        QVERIFY(ilha.plasma.clickThroughKeys.isEmpty());
        QCOMPARE(ilha.plasma.commandKeys, (QList<QKeySequence>{QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K)}));
        // A tecla do comando que sai da lista libera a da ilha.
        ilha.c()->remove(ilha.idDe(0));
        ilha.opcoes.setValue(QStringLiteral("islandShortcut1"), doComando);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandShortcut1")).toInt(), doComando);
    }

    // Mod 117465 (AddDroppedCommands) e 67941 (DroppedCommandName): cada arquivo, pasta ou link
    // vira um comando com botão na pílula, com o nome dele; um já listado só ganha o botão; no
    // máximo 8 por vez; links só da web.
    void oQueSeSoltaViraComando()
    {
        SettingsStore listas = novaLista();
        Ilha ilha(arquivoNovo(), listas);
        const QString foto = cria(QStringLiteral("foto.v2.png"));
        const QString pasta = m_pasta.filePath(QStringLiteral("minhas coisas"));
        QDir().mkpath(pasta);
        const QList<QUrl> soltos{QUrl::fromLocalFile(foto), QUrl::fromLocalFile(pasta + QStringLiteral("/")),
                                 QUrl(QStringLiteral("https://www.exemplo.org/a?b=1")), QUrl(QStringLiteral("ftp://nao.vale/x")),
                                 QUrl(QStringLiteral("mailto:a@b.c"))};
        QCOMPARE(ilha.c()->addDropped(soltos), 3);
        QCOMPARE(ilha.c()->count(), 3);
        QCOMPARE(ilha.nomeDe(0), QStringLiteral("foto.v2"));
        QCOMPARE(ilha.nomeDe(1), QStringLiteral("minhas coisas"));
        QCOMPARE(ilha.nomeDe(2), QStringLiteral("exemplo.org"));
        QCOMPARE(ilha.c()->pinnedButtons().size(), 3);
        QCOMPARE(ilha.c()->commands().at(2).toMap().value(QStringLiteral("target")).toString(), QStringLiteral("https://www.exemplo.org/a?b=1"));
        // De novo: nada novo. Um desafixado volta à pílula, sem outro comando.
        QCOMPARE(ilha.c()->addDropped(soltos), 0);
        ilha.c()->togglePin(ilha.idDe(0));
        QCOMPARE(ilha.c()->addDropped({QUrl::fromLocalFile(foto)}), 1);
        QCOMPARE(ilha.c()->count(), 3);
        QVERIFY(ilha.c()->commands().at(0).toMap().value(QStringLiteral("pinned")).toBool());
        // Com argumentos, é outro comando; ninguém entra com nada que não vale.
        ilha.cria(QStringLiteral("com args"), QStringLiteral("/x/y"), QStringLiteral("-z"));
        QCOMPARE(ilha.c()->addDropped({QUrl::fromLocalFile(QStringLiteral("/x/y"))}), 1);
        QCOMPARE(ilha.c()->addDropped({QUrl(QStringLiteral("ftp://nao.vale/x"))}), 0);
        // No máximo 8 numa vez (mod 117458).
        QList<QUrl> muitos;
        for (int i = 0; i < 12; ++i)
            muitos << QUrl::fromLocalFile(QStringLiteral("/m/%1").arg(i));
        QCOMPARE(ilha.c()->addDropped(muitos), 8);
        QCOMPARE(CommandsModel::droppedName(QStringLiteral("/")), QStringLiteral("/"));
        QCOMPARE(CommandsModel::droppedName(QStringLiteral("/a/b/")), QStringLiteral("b"));
        QCOMPARE(CommandsModel::droppedName(QStringLiteral("http://WWW.Site.com:8080/x")), QStringLiteral("Site.com"));
    }

    // Mod 52675 (CommandIconPath): o ícone é o do que ele abre; uma linha de comando fica com o
    // glifo. O tema da sessão não entra: um que diz ter o nome.
    void oIconeEODoQueAbre()
    {
        const auto tema = [](const QString &) { return true; };
        const QString texto = cria(QStringLiteral("a.txt"));
        const QString programa = cria(QStringLiteral("meuapp"), true);
        const QString desktop = m_pasta.filePath(QStringLiteral("x.desktop"));
        QFile f(desktop);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nType=Application\nName=X\nIcon=meu-icone\n");
        f.close();
        QCOMPARE(CommandIcons::of(m_pasta.path(), false, tema), QStringLiteral("inode-directory"));
        QCOMPARE(CommandIcons::of(texto, false, tema), QStringLiteral("text-plain"));
        QCOMPARE(CommandIcons::of(programa, false, tema), QStringLiteral("meuapp"));
        QCOMPARE(CommandIcons::of(desktop, false, tema), QStringLiteral("meu-icone"));
        QCOMPARE(CommandIcons::of(QStringLiteral("https://kde.org/"), false, tema), QStringLiteral("internet-web-browser"));
        QCOMPARE(CommandIcons::of(QStringLiteral("true"), false, tema), QStringLiteral("true"));
        QCOMPARE(CommandIcons::of(QStringLiteral("echo oi"), true, tema), QString());
        QCOMPARE(CommandIcons::of(m_pasta.filePath(QStringLiteral("nao-existe")), false, tema), QString());
        // Sem o ícone no tema, o glifo.
        QCOMPARE(CommandIcons::of(texto, false, [](const QString &) { return false; }), QString());
    }
};

ILHA_TEST_MAIN(TesteComandos)
#include "teste_comandos.moc"
