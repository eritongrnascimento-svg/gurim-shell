// O lançador de apps na ilha (mod: LauncherApp, LauncherListJob e LauncherPanel, 68588-69306, o ícone,
// 105892, e o clique, 118579): o ícone com a opção (desligada de saída), a lista lida ao abrir e de
// novo só passado um minuto, a busca (favoritos primeiro, depois os que começam pelo que se digitou),
// os favoritos guardados, a escolha pelas teclas, abrir fechando o painel (e o que falha deixando-o
// aberto) e o botão da pasta. Com .desktop de mentira numa pasta temporária; abrir um app é só um
// registro do pedido: nada é aberto.
#include "aplicativo/app_launcher_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteLancadorDeApps : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    static void escreve(const QString &pasta, const QString &id, const QString &nome, const QString &extra = QString())
    {
        QDir().mkpath(pasta);
        QFile f(pasta + u'/' + id + QStringLiteral(".desktop"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(("[Desktop Entry]\nType=Application\nName=" + nome + "\nExec=prog\n" + extra + "\n").toUtf8());
    }
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        DesktopApps fonte;
        QStringList abertos, mostrados;
        bool falha = false;
        Ilha(const QString &arquivo, const QString &apps, int ligada = 1)
            : opcoes(arquivo, padroesDoMod())
            , fonte([&apps] {
                DesktopApps::Options o;
                o.dirs = {apps};
                o.locale = QStringLiteral("pt_BR");
                o.findExecutable = [](const QString &n) { return n == QLatin1String("prog") ? QStringLiteral("/bin/prog") : QString(); };
                return o;
            }())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandLauncher"), ligada);
            bindOptions(opcoes, modelo);
            bindAppLauncher(fonte, opcoes, modelo,
                            [this](const LauncherApp &app) {
                                abertos << app.id;
                                return !falha;
                            },
                            [this](const LauncherApp &app) {
                                mostrados << app.file;
                                return true;
                            });
        }
        LauncherModel *l() { return modelo.launcher(); }
        void abre()
        {
            modelo.clickItem(QStringLiteral("launcher"), 10);
            QVERIFY(modelo.openPanel() == QStringLiteral("launcher"));
        }
        QStringList nomes() { return l()->shownNames(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    QString appsNovos(const QStringList &nomes)
    {
        static int n = 0;
        const QString pasta = m_pasta.filePath(QStringLiteral("apps%1").arg(++n));
        for (int i = 0; i < nomes.size(); ++i)
            escreve(pasta, QStringLiteral("app%1").arg(i), nomes[i]);
        return pasta;
    }

private slots:
    // Mod 120842: desligado de saída; ligado, o ícone fica mesmo sem nada lido.
    void oIconeVemComAOpcao()
    {
        Ilha desligada(arquivoNovo(), appsNovos({QStringLiteral("A")}), 0);
        QVERIFY(!desligada.modelo.items().contains(QStringLiteral("launcher")));
        QCOMPARE(desligada.opcoes.value(QStringLiteral("islandLauncher")).toInt(), 0);
        desligada.modelo.clickItem(QStringLiteral("launcher"), 10);
        QCOMPARE(desligada.modelo.openPanel(), QString());
        desligada.opcoes.setValue(QStringLiteral("islandLauncher"), 1);
        QVERIFY(desligada.modelo.items().contains(QStringLiteral("launcher")));
    }

    // Mod 68848 e 68964: ao abrir a lista é lida (a primeira vez, "carregando"), sem pulso nas
    // outras; a caixa abre vazia e a primeira linha escolhida.
    void aListaVemAoAbrirEEmOrdemDeNome()
    {
        Ilha ilha(arquivoNovo(), appsNovos({QStringLiteral("Zeta"), QStringLiteral("alfa"), QStringLiteral("Beta")}));
        QSignalSpy pulsos(ilha.l(), &LauncherModel::firstListed);
        ilha.abre();
        QVERIFY(ilha.l()->loading());
        QTRY_COMPARE(ilha.nomes(), (QStringList{QStringLiteral("alfa"), QStringLiteral("Beta"), QStringLiteral("Zeta")}));
        QVERIFY(!ilha.l()->loading());
        QCOMPARE(pulsos.size(), 1);
        QCOMPARE(ilha.l()->query(), QString());
        QCOMPARE(ilha.l()->selected(), 0);
    }

    // Mod 68607 e 69020: aberto de novo antes de um minuto, não lê; depois dele, lê, e a lista nova
    // vale (um app instalado no meio); a lista fica onde estava, sem pulso.
    void soLeDeNovoDepoisDeUmMinuto()
    {
        const QString apps = appsNovos({QStringLiteral("A")});
        Ilha ilha(arquivoNovo(), apps);
        qint64 agora = 1000000;
        ilha.l()->setClock([&agora] { return agora; });
        QSignalSpy leituras(ilha.l(), &LauncherModel::readRequested);
        QSignalSpy pulsos(ilha.l(), &LauncherModel::firstListed);
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 1);
        escreve(apps, QStringLiteral("novo"), QStringLiteral("B"));
        ilha.modelo.closePanel();
        agora += 59000;
        ilha.abre();
        QTest::qWait(100);
        QCOMPARE(leituras.size(), 1);
        QCOMPARE(ilha.nomes().size(), 1);
        ilha.modelo.closePanel();
        agora += 2000;
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 2);
        QCOMPARE(leituras.size(), 2);
        QCOMPARE(pulsos.size(), 1);
    }

    // Mod 68654: nada digitado, os favoritos e depois todos; digitado, as palavras no nome sem
    // maiúsculas nem acentos, favoritos primeiro, depois os que começam pelo que se digitou.
    void aBuscaPorPalavrasComOsFavoritosPrimeiro()
    {
        Ilha ilha(arquivoNovo(), appsNovos({QStringLiteral("Editor de Texto"), QStringLiteral("Texto Simples"),
                                           QStringLiteral("Calculadora"), QStringLiteral("Álbum de Fotos"), QStringLiteral("Navegador")}));
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 5);
        ilha.l()->setQuery(QStringLiteral("texto"));
        // "Texto Simples" começa pelo que se digitou, "Editor de Texto" não.
        QCOMPARE(ilha.nomes(), (QStringList{QStringLiteral("Texto Simples"), QStringLiteral("Editor de Texto")}));
        ilha.l()->setQuery(QStringLiteral("  EDITOR  texto "));
        QCOMPARE(ilha.nomes(), (QStringList{QStringLiteral("Editor de Texto")}));
        ilha.l()->setQuery(QStringLiteral("album"));
        QCOMPARE(ilha.nomes(), (QStringList{QStringLiteral("Álbum de Fotos")}));
        ilha.l()->setQuery(QStringLiteral("zzz"));
        QCOMPARE(ilha.nomes(), QStringList());
        // Favorito vence o que começa pelo texto.
        ilha.l()->setQuery(QString());
        ilha.l()->toggleFavorite(QStringLiteral("app0.desktop")); // Editor de Texto
        ilha.l()->setQuery(QStringLiteral("texto"));
        QCOMPARE(ilha.nomes(), (QStringList{QStringLiteral("Editor de Texto"), QStringLiteral("Texto Simples")}));
    }

    // Mod 69129: sem nada digitado, "Favoritos" (se há) e "Todos os apps" como títulos; digitado, sem
    // títulos. Os favoritos aparecem de novo em "Todos os apps".
    void osTitulosEOsFavoritosRepetidos()
    {
        Ilha ilha(arquivoNovo(), appsNovos({QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C")}));
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 3);
        auto forma = [&ilha] {
            QStringList f;
            for (const QVariant &v : ilha.l()->rows()) {
                const QVariantMap m = v.toMap();
                f << (m.value(QStringLiteral("header")).toBool() ? (m.value(QStringLiteral("favorites")).toBool() ? QStringLiteral("#fav") : QStringLiteral("#todos"))
                                                                 : m.value(QStringLiteral("name")).toString());
            }
            return f.join(u' ');
        };
        QCOMPARE(forma(), QStringLiteral("#todos A B C"));
        ilha.l()->toggleFavorite(QStringLiteral("app2.desktop"));
        QCOMPARE(forma(), QStringLiteral("#fav C #todos A B C"));
        ilha.l()->setQuery(QStringLiteral("b"));
        QCOMPARE(forma(), QStringLiteral("B"));
    }

    // Mod 69076, 68694 e 68601: a estrela guarda o id (um por linha, nas opções da ilha), a lista fica
    // onde estava, no máximo 64, e vale depois de reabrir, também em outra ilha.
    void osFavoritosFicamGuardados()
    {
        const QString apps = appsNovos({QStringLiteral("A"), QStringLiteral("B")});
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo, apps);
            ilha.abre();
            QTRY_COMPARE(ilha.nomes().size(), 2);
            ilha.l()->select(1);
            ilha.l()->toggleFavorite(QStringLiteral("app1.desktop"));
            QCOMPARE(ilha.opcoes.value(QStringLiteral("launcherFavorites")).toString(), QStringLiteral("app1.desktop\n"));
            QCOMPARE(ilha.l()->selected(), 1);
            ilha.l()->toggleFavorite(QStringLiteral("app1.desktop"));
            QCOMPARE(ilha.opcoes.value(QStringLiteral("launcherFavorites")).toString(), QString());
            ilha.l()->toggleFavorite(QStringLiteral("app1.desktop"));
        }
        Ilha outra(arquivo, apps);
        QCOMPARE(outra.l()->favorites(), (QStringList{QStringLiteral("app1.desktop")}));
        // Cada um uma vez e no máximo 64.
        QStringList muitos;
        for (int i = 0; i < 70; ++i)
            muitos << QStringLiteral("x%1").arg(i % 66);
        QCOMPARE(LauncherModel::parseFavorites(muitos.join(u'\n')).size(), 64);
        QCOMPARE(LauncherModel::parseFavorites(QStringLiteral("a\n\na\nb\n")), (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    }

    // Mod 68909-68943 e 68829: as setas escolhem dentro da lista; Page Up e Page Down uma página (as da
    // vista menos uma, uma ao menos); Home e End só com nada digitado, ou com Ctrl; Esc limpa antes.
    void asTeclasEscolhem()
    {
        QStringList nomes;
        for (int i = 0; i < 30; ++i)
            nomes << QStringLiteral("App %1").arg(i + 100);
        Ilha ilha(arquivoNovo(), appsNovos(nomes));
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 30);
        LauncherModel *l = ilha.l();
        l->move(-1);
        QCOMPARE(l->selected(), 0);
        l->move(1);
        l->move(1);
        QCOMPARE(l->selected(), 2);
        // 440 de vista com linhas de 40: 11 linhas, a página é 10.
        QCOMPARE(LauncherModel::pageRows(440, 40), 10);
        QCOMPARE(LauncherModel::pageRows(40, 40), 1);
        QCOMPARE(LauncherModel::pageRows(10, 0), 1);
        l->move(LauncherModel::pageRows(440, 40));
        QCOMPARE(l->selected(), 12);
        l->select(100);
        QCOMPARE(l->selected(), 29);
        QVERIFY(l->jumpAllowed(false));
        l->setQuery(QStringLiteral("app"));
        QVERIFY(!l->jumpAllowed(false));
        QVERIFY(l->jumpAllowed(true));
        // Esc limpa o que se digitou; vazio, deixa o painel fechar.
        QVERIFY(l->escape());
        QCOMPARE(l->query(), QString());
        QVERIFY(!l->escape());
        // Digitar volta à primeira.
        l->select(5);
        l->setQuery(QStringLiteral("10"));
        QCOMPARE(l->selected(), 0);
    }

    // Mod 69088: abrir pede o app e fecha o painel; se não abriu, o painel fica (e o app não some).
    void abrirFechaOPainelEUmaFalhaNao()
    {
        Ilha ilha(arquivoNovo(), appsNovos({QStringLiteral("A"), QStringLiteral("B")}));
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 2);
        ilha.falha = true;
        ilha.l()->select(1);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("não abriu")));
        ilha.l()->openSelected();
        QCOMPARE(ilha.abertos, (QStringList{QStringLiteral("app1.desktop")}));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("launcher"));
        ilha.falha = false;
        ilha.l()->openSelected();
        QCOMPARE(ilha.abertos.size(), 2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Fora da lista, nada.
        ilha.abre();
        ilha.l()->open(7);
        QCOMPARE(ilha.abertos.size(), 2);
    }

    // Mod 68810, 69173 e 68893: o botão da pasta só nos que têm programa no disco; mostra o programa e
    // fecha o painel.
    void aPastaMostraOProgramaEFechaOPainel()
    {
        const QString apps = appsNovos({});
        escreve(apps, QStringLiteral("com"), QStringLiteral("Com"));
        escreve(apps, QStringLiteral("sem"), QStringLiteral("Sem"), QStringLiteral("X-Flatpak=a.b"));
        Ilha ilha(arquivoNovo(), apps);
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 2);
        QCOMPARE(ilha.l()->rows().value(1).toMap().value(QStringLiteral("hasFile")).toBool(), true);
        QCOMPARE(ilha.l()->rows().value(2).toMap().value(QStringLiteral("hasFile")).toBool(), false);
        ilha.l()->showFile(1);
        QCOMPARE(ilha.mostrados, QStringList());
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("launcher"));
        ilha.l()->showFile(0);
        QCOMPARE(ilha.mostrados, (QStringList{QStringLiteral("/bin/prog")}));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 101676 e 68988: com a opção desligada o painel fecha e o que foi lido é esquecido; ligada de
    // novo, lê outra vez ao abrir.
    void desligarEsqueceOQueFoiLido()
    {
        Ilha ilha(arquivoNovo(), appsNovos({QStringLiteral("A")}));
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 1);
        ilha.opcoes.setValue(QStringLiteral("islandLauncher"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.nomes(), QStringList());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("launcher")));
        ilha.opcoes.setValue(QStringLiteral("islandLauncher"), 1);
        ilha.abre();
        QTRY_COMPARE(ilha.nomes().size(), 1);
    }
};

ILHA_TEST_MAIN(TesteLancadorDeApps)
#include "teste_lancador_de_apps.moc"
