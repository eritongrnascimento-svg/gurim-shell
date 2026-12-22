// As tarefas no modelo (mod: Task e TasksPanel, 51909-52629): o botão entra na pílula com a
// opção e abre o painel; a tarefa nova vai para o topo das em andamento; marcada, desce para o
// topo das concluídas (só as dez últimas ficam); desmarcada, volta ao fim das em andamento. Tudo
// guardado no arquivo das listas.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

namespace {
const QDateTime kAgora(QDate(2026, 10, 6), QTime(14, 50));
}

class TesteTarefas : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        TasksModel *tarefas = modelo.tasks();
        Ilha(const QString &arquivo, SettingsStore &listas) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindLists(listas, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
            modelo.setNow(kAgora);
        }
    };
    QString arquivoNovo(const char *nome = "ilharc")
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("%1%2").arg(QLatin1String(nome)).arg(++n));
    }
    // "título" das em andamento e "[título]" das concluídas, na ordem do painel.
    static QStringList lista(const TasksModel *tarefas)
    {
        QStringList saida;
        for (const QVariant &v : tarefas->tasks()) {
            const QVariantMap t = v.toMap();
            const QString titulo = t.value(QStringLiteral("title")).toString();
            saida << (t.value(QStringLiteral("done")).toBool() ? u'[' + titulo + u']' : titulo);
        }
        return saida;
    }
    static double id(const TasksModel *tarefas, const QString &titulo)
    {
        for (const QVariant &v : tarefas->tasks())
            if (v.toMap().value(QStringLiteral("title")).toString() == titulo)
                return v.toMap().value(QStringLiteral("id")).toDouble();
        return 0;
    }

private slots:
    // Mod 101377 e 118503: o item sai com islandTasks e abre o painel das tarefas.
    void oBotaoEntraComAOpcaoEAbreOPainel()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("tasks")));
        ilha.opcoes.setValue(QStringLiteral("islandTasks"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("tasks")));
        ilha.modelo.clickItem(QStringLiteral("tasks"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tasks"));
        ilha.opcoes.setValue(QStringLiteral("islandTasks"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("tasks")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 52209 (Commit), 52145 (MoveTask) e 52118 (Load).
    void criarMarcarDesmarcarEApagarFicaGuardado()
    {
        const QString arquivoDasListas = arquivoNovo("ilhalistasrc");
        {
            SettingsStore listas(arquivoDasListas, listOptions());
            Ilha ilha(arquivoNovo(), listas);
            Ilha outra(arquivoNovo(), listas);
            ilha.tarefas->add(QStringLiteral("um"));
            ilha.tarefas->add(QStringLiteral("  dois")); // os espaços do começo saem
            ilha.tarefas->add(QStringLiteral("três"));
            ilha.tarefas->add(QStringLiteral("   ")); // nada
            QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "dois", "um"}));
            QCOMPARE(ilha.tarefas->inProgress(), 3);

            ilha.tarefas->setDone(id(ilha.tarefas, QStringLiteral("dois")), true);
            ilha.tarefas->setDone(id(ilha.tarefas, QStringLiteral("um")), true);
            QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "[um]", "[dois]"}));
            QCOMPARE(ilha.tarefas->inProgress(), 1);
            QCOMPARE(ilha.tarefas->completed(), 2);
            // Desmarcada, volta ao fim das em andamento.
            ilha.tarefas->setDone(id(ilha.tarefas, QStringLiteral("dois")), false);
            QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "dois", "[um]"}));

            ilha.tarefas->rename(id(ilha.tarefas, QStringLiteral("três")), QStringLiteral(" 3\tcom\ttab"));
            ilha.tarefas->remove(id(ilha.tarefas, QStringLiteral("dois")));
            QCOMPARE(lista(ilha.tarefas), (QStringList{"3\tcom\ttab", "[um]"}));
            QCOMPARE(lista(outra.tarefas), lista(ilha.tarefas));
            QCOMPARE(ilha.tarefas->tasks().first().toMap().value(QStringLiteral("when")).toString(),
                     QStringLiteral("06/10/2026  14:50"));
        }
        SettingsStore listas(arquivoDasListas, listOptions());
        Ilha depois(arquivoNovo(), listas);
        QCOMPARE(lista(depois.tarefas), (QStringList{"3\tcom\ttab", "[um]"}));
    }

    // Mod 51920-51922 e Toggle (52163): o círculo marca a tarefa, que fica no lugar enquanto o
    // visto enche e desce depois de 0,6 s; clicada de novo antes, fica. Duas marcadas seguidas
    // descem as duas; o círculo de uma concluída a traz de volta na hora.
    void oCirculoEsperaAntesDeDescer()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        for (const char *t : {"um", "dois", "três"})
            ilha.tarefas->add(QString::fromUtf8(t));
        const double um = id(ilha.tarefas, QStringLiteral("um")), dois = id(ilha.tarefas, QStringLiteral("dois")),
                     tres = id(ilha.tarefas, QStringLiteral("três"));
        ilha.tarefas->check(um);
        ilha.modelo.setNow(kAgora.addMSecs(200));
        ilha.tarefas->check(dois);
        ilha.tarefas->check(tres);
        QCOMPARE(ilha.tarefas->completing(), (QVariantList{um, dois, tres}));
        QCOMPARE(ilha.tarefas->completed(), 0);
        ilha.modelo.setNow(kAgora.addMSecs(600));
        QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "dois", "[um]"}));
        ilha.tarefas->check(tres); // de novo antes de descer: fica
        ilha.modelo.setNow(kAgora.addMSecs(800));
        QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "[dois]", "[um]"}));
        QVERIFY(ilha.tarefas->completing().isEmpty());
        ilha.tarefas->check(um);
        QCOMPARE(lista(ilha.tarefas), (QStringList{"três", "um", "[dois]"}));
    }

    // Mod 51915-51918: até 200 tarefas de até 300 caracteres; só as 10 últimas concluídas.
    void limites()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        for (int i = 1; i <= 12; ++i) {
            ilha.tarefas->add(QString::number(i));
            ilha.tarefas->setDone(id(ilha.tarefas, QString::number(i)), true);
        }
        QCOMPARE(ilha.tarefas->completed(), 10);
        QCOMPARE(lista(ilha.tarefas).first(), QStringLiteral("[12]"));
        QCOMPARE(lista(ilha.tarefas).last(), QStringLiteral("[3]"));

        for (int i = 1; i <= 195; ++i)
            ilha.tarefas->add(QStringLiteral("t%1").arg(i));
        QCOMPARE(ilha.tarefas->tasks().size(), 200); // as concluídas mais velhas saíram primeiro
        QCOMPARE(ilha.tarefas->completed(), 5);
        ilha.tarefas->add(QString(400, u'a'));
        QCOMPARE(lista(ilha.tarefas).first().size(), 300);
        // Uma linha só.
        ilha.tarefas->add(QStringLiteral("a\nb"));
        QCOMPARE(lista(ilha.tarefas).first(), QStringLiteral("a b"));
    }
};

ILHA_TEST_MAIN(TesteTarefas)
#include "teste_tarefas.moc"
