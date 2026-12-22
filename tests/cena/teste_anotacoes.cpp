// As anotações no modelo (mod: Note e NotesPanel, 51266-51901): o botão entra na pílula com a
// opção e abre o painel; a anotação escrita fica guardada no arquivo das listas, a mais nova
// primeiro, e se edita, se copia e se apaga como no mod.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QDateTime kAgora(QDate(2026, 10, 6), QTime(14, 50));
}

class TesteAnotacoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        NotesModel *notas = modelo.notes();
        Ilha(const QString &arquivo, SettingsStore &listas) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindLists(listas, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
            modelo.setNow(kAgora);
        }
        void escreve(const QString &texto)
        {
            notas->setDraft(texto);
            notas->commit();
        }
    };
    QString arquivoNovo(const char *nome = "ilharc")
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("%1%2").arg(QLatin1String(nome)).arg(++n));
    }
    static QStringList textos(const NotesModel *notas)
    {
        QStringList saida;
        for (const QVariant &v : notas->notes())
            saida << v.toMap().value(QStringLiteral("text")).toString();
        return saida;
    }
    static qint64 idDe(const NotesModel *notas, int i)
    {
        return notas->notes().at(i).toMap().value(QStringLiteral("id")).toLongLong();
    }

private slots:
    // Mod 101377 e 118503: o item sai com islandNotes e abre o painel das anotações.
    void oBotaoEntraComAOpcaoEAbreOPainel()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("notes")));
        ilha.opcoes.setValue(QStringLiteral("islandNotes"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("notes")));
        ilha.modelo.clickItem(QStringLiteral("notes"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("notes"));
        ilha.modelo.clickItem(QStringLiteral("notes"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Desligada, o item sai e o painel fecha.
        ilha.modelo.clickItem(QStringLiteral("notes"), 10);
        ilha.opcoes.setValue(QStringLiteral("islandNotes"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("notes")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 51505 e 51480: a nova vai para o topo, com a data; só espaços não vira anotação. Ficam
    // no arquivo das listas, que as outras ilhas e a próxima partida leem.
    void aAnotacaoFicaGuardadaEntrePartidas()
    {
        const QString arquivoDasListas = arquivoNovo("ilhalistasrc");
        {
            SettingsStore listas(arquivoDasListas, listOptions());
            Ilha ilha(arquivoNovo(), listas);
            Ilha outra(arquivoNovo(), listas);
            ilha.escreve(QStringLiteral("Comprar pão"));
            ilha.modelo.setNow(kAgora.addSecs(60));
            ilha.escreve(QStringLiteral("• leite\n• café\tforte \\ moído"));
            ilha.escreve(QStringLiteral("  \n\t "));
            QCOMPARE(textos(ilha.notas), (QStringList{"• leite\n• café\tforte \\ moído", "Comprar pão"}));
            QCOMPARE(ilha.notas->draft(), QStringLiteral("  \n\t ")); // nada guardado, o rascunho fica
            QCOMPARE(ilha.notas->notes().at(1).toMap().value(QStringLiteral("when")).toString(),
                     QStringLiteral("06/10/2026  14:50"));
            QCOMPARE(textos(outra.notas), textos(ilha.notas));
        }
        SettingsStore listas(arquivoDasListas, listOptions());
        Ilha depois(arquivoNovo(), listas);
        QCOMPARE(textos(depois.notas), (QStringList{"• leite\n• café\tforte \\ moído", "Comprar pão"}));
    }

    // Mod 51343 e 51510: o clique numa anotação a põe na caixa; Salvar troca o texto e a data,
    // Cancelar (ou Esc) larga. O "x" apaga (51336). O rascunho não se perde ao fechar o painel
    // (OnOpen, 51287).
    void editarCancelarEApagar()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        ilha.escreve(QStringLiteral("um"));
        ilha.escreve(QStringLiteral("dois"));
        const qint64 um = idDe(ilha.notas, 1);
        QVERIFY(um != idDe(ilha.notas, 0)); // no mesmo instante, ids diferentes

        ilha.notas->edit(um);
        QCOMPARE(ilha.notas->editing(), double(um));
        QCOMPARE(ilha.notas->draft(), QStringLiteral("um"));
        ilha.notas->setDraft(QStringLiteral("um, mudado"));
        ilha.modelo.setNow(kAgora.addSecs(3600));
        ilha.notas->commit();
        QCOMPARE(textos(ilha.notas), (QStringList{"dois", "um, mudado"}));
        QCOMPARE(ilha.notas->notes().at(1).toMap().value(QStringLiteral("when")).toString(),
                 QStringLiteral("06/10/2026  15:50"));
        QCOMPARE(ilha.notas->editing(), 0.0);
        QCOMPARE(ilha.notas->draft(), QString());

        ilha.notas->edit(um);
        ilha.notas->setDraft(QStringLiteral("descartado"));
        ilha.notas->stopEditing();
        QCOMPARE(ilha.notas->draft(), QString());
        QCOMPARE(textos(ilha.notas), (QStringList{"dois", "um, mudado"}));

        ilha.notas->setDraft(QStringLiteral("pela metade"));
        ilha.opcoes.setValue(QStringLiteral("islandNotes"), 1);
        ilha.modelo.clickItem(QStringLiteral("notes"), 10);
        ilha.modelo.closePanel();
        ilha.modelo.clickItem(QStringLiteral("notes"), 10);
        QCOMPARE(ilha.notas->draft(), QStringLiteral("pela metade"));

        ilha.notas->remove(um);
        QCOMPARE(textos(ilha.notas), QStringList{"dois"});
        QVERIFY(!listas.value(QStringLiteral("notes")).toString().contains(QStringLiteral("mudado")));
    }

    // Mod 51271 e 51272: até 100 anotações (a mais velha sai) de até 2000 caracteres.
    void limites()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        for (int i = 1; i <= 101; ++i)
            ilha.escreve(QString::number(i));
        QCOMPARE(ilha.notas->notes().size(), 100);
        QCOMPARE(textos(ilha.notas).first(), QStringLiteral("101"));
        QCOMPARE(textos(ilha.notas).last(), QStringLiteral("2"));
        ilha.notas->setDraft(QString(2100, u'a'));
        QCOMPARE(ilha.notas->draft().size(), 2000);
        QCOMPARE(ilha.notas->maxLength(), 2000);
    }

    // Mod 51328: o botão de copiar entrega o texto inteiro.
    void copiar()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        ilha.escreve(QStringLiteral("linha 1\nlinha 2"));
        QSignalSpy copiado(ilha.notas, &NotesModel::copyRequested);
        ilha.notas->copy(idDe(ilha.notas, 0));
        QCOMPARE(copiado.size(), 1);
        QCOMPARE(copiado.first().first().toString(), QStringLiteral("linha 1\nlinha 2"));
    }

    // Mod 51448 (Tópicos) e 51388 (Enter): a linha do cursor ganha ou perde o "• "; Enter numa
    // linha com tópico continua com outro, e numa vazia de tópico acaba com eles.
    void topicos()
    {
        QCOMPARE(NotesModel::toggleTopic(QStringLiteral("a\nbc"), 3), (QVariantList{"a\n• bc", 5}));
        QCOMPARE(NotesModel::toggleTopic(QStringLiteral("a\n• bc"), 6), (QVariantList{"a\nbc", 4}));
        QCOMPARE(NotesModel::toggleTopic(QStringLiteral("a\n• bc"), 3), (QVariantList{"a\nbc", 2}));
        QCOMPARE(NotesModel::newLine(QStringLiteral("• um"), 4), (QVariantList{"• um\n• ", 7}));
        QCOMPARE(NotesModel::newLine(QStringLiteral("• um\n• "), 7), (QVariantList{"• um\n", 5}));
        QCOMPARE(NotesModel::newLine(QStringLiteral("um"), 2), (QVariantList{"um\n", 3}));
    }
};

ILHA_TEST_MAIN(TesteAnotacoes)
#include "teste_anotacoes.moc"
