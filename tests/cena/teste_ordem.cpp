// A ordem dos itens na cena: os itens de cada parte da ilha, na ordem guardada em
// islandOrder (mod: EncodePillOrder e DecodePillOrder, 42489-42564), as linhas
// separadoras, e as mudanças feitas pela prévia ou pela própria ilha, gravadas no
// armazenamento. As opções entram e saem pelo armazenamento, como no aplicativo.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QTemporaryDir>

class TesteOrdem : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            // O volume e o que está tocando à mostra, além do relógio.
            modelo.sound()->setState(SoundState{true, 0.5});
            opcao("islandMediaAlways", 1);
            // A Central de controle e a bandeja saem: sem as fontes delas, só a prévia as mostraria
            // (a bandeja na ordem: teste_bandeja).
            opcao("islandNetwork", 0);
            opcao("islandTray", 0);
            // O sino e os aplicativos com notificações também (ver aPreviaTemOSinoEOsAplicativos).
            opcao("islandBell", 0);
            opcao("islandApps", 0);
        }
        void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
        QString guardado(const char *chave) const { return opcoes.value(QLatin1String(chave)).toString(); }
        IslandPart *entalhe(int lugar) { return modelo.notch(lugar); }
        QStringList itens(int lugar) const { return lugar < 0 ? modelo.items() : modelo.notch(lugar)->items(); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    // Sem nada guardado, a ordem dos grupos do mod: volume (3), relógio (5), mídia (7).
    void semNadaGuardadoAOrdemEADoMod()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "clock", "media"}));
    }

    // Mod, DecodePillOrder: os grupos lidos vêm primeiro; o sino (6), que falta, vai depois
    // do relógio, e o volume fica onde foi guardado.
    void aOrdemGuardadaValeComOsQueFaltamEmSeusLugares()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandOrder", QStringLiteral("7-53"));
        QCOMPARE(ilha.itens(-1), (QStringList{"media", "line:0", "clock", "volume"}));
        // Um caractere desconhecido ou repetido é ignorado.
        ilha.opcao("islandOrder", QStringLiteral("5!57"));
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "clock", "media"}));
    }

    // Mod, PillSeparatorAmounts: só entre dois itens à mostra, e uma de várias seguidas.
    void aLinhaSoApareceEntreDoisItensAMostra()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandOrder", QStringLiteral("-3-5--7-"));
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "line:1", "clock", "line:2", "media"}));
        ilha.opcao("islandVolume", 0);
        QCOMPARE(ilha.itens(-1), (QStringList{"clock", "line:2", "media"}));
    }

    // Mod, NotchOfGroup e PillEntryNotch: cada entalhe com os seus itens na ordem da
    // pílula; a linha fica no entalhe do grupo antes dela.
    void cadaEntalheTemOsSeusItensNaOrdem()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QCOMPARE(ilha.itens(0), QStringList());
        QCOMPARE(ilha.itens(1), (QStringList{"clock", "media"}));
        QCOMPARE(ilha.itens(2), QStringList{"volume"});
        ilha.opcao("islandOrder", QStringLiteral("75-3"));
        QCOMPARE(ilha.itens(1), (QStringList{"media", "clock"}));
        ilha.opcao("islandOrder", completa("7-53"));
        QCOMPARE(ilha.itens(1), (QStringList{"media", "line:0", "clock"}));
        // O volume à esquerda; com dois entalhes, o do meio vai para a esquerda junto.
        ilha.opcao("islandNotchSides", QStringLiteral("0000"));
        QCOMPARE(ilha.itens(0), QStringList{"volume"});
        ilha.opcao("islandPillNotches", 2);
        QCOMPARE(ilha.itens(0), (QStringList{"media", "line:0", "clock", "volume"}));
        QCOMPARE(ilha.itens(2), QStringList());
    }

    // Arrastar na prévia: o item vai para depois de outro, a ilha muda na hora e a ordem
    // fica gravada no texto do mod.
    void arrastarMudaAOrdemEElaFicaGravada()
    {
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo);
            ilha.modelo.moveItem(QStringLiteral("volume"), -1, QStringLiteral("media"));
            QCOMPARE(ilha.itens(-1), (QStringList{"clock", "media", "volume"}));
            QVERIFY(ilha.guardado("islandOrder").contains(QStringLiteral("73")));
            // No começo: antes do primeiro item.
            ilha.modelo.moveItem(QStringLiteral("media"), -1, QString());
            QCOMPARE(ilha.itens(-1), (QStringList{"media", "clock", "volume"}));
        }
        Ilha depois(arquivo);
        QCOMPARE(depois.itens(-1), (QStringList{"media", "clock", "volume"}));
        QCOMPARE(PillOrder::decode(depois.guardado("islandOrder")).size(), PillOrder::kGroups);
    }

    // Mod, DragNotchChip: levado a outro entalhe, o item muda de lado (islandNotchSides).
    void arrastarParaOutroEntalheMudaOLadoGuardado()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.modelo.moveItem(QStringLiteral("clock"), 0, QString());
        QCOMPARE(ilha.itens(0), QStringList{"clock"});
        QCOMPARE(ilha.itens(1), QStringList{"media"});
        QCOMPARE(ilha.guardado("islandNotchSides").at(IslandModel::Clock), QLatin1Char('0'));
        // Para o entalhe da direita, depois do volume.
        ilha.modelo.moveItem(QStringLiteral("media"), 2, QStringLiteral("volume"));
        QCOMPARE(ilha.itens(2), (QStringList{"volume", "media"}));
        QVERIFY(ilha.entalhe(1)->empty());
        // Uma linha vai pelo lugar na ordem: para a direita, depois do volume.
        ilha.modelo.addLine();
        ilha.modelo.moveItem(QStringLiteral("line:0"), 2, QStringLiteral("volume"));
        QCOMPARE(ilha.itens(2), (QStringList{"volume", "line:0", "media"}));
    }

    // Mod, AddOrderSeparator e RemoveOrderSeparator: "+ Linha" põe uma depois do primeiro
    // item da prévia, até oito; o clique numa linha a tira.
    void maisLinhaAdicionaAteOitoEOCliqueTira()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.addLine();
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "line:0", "clock", "media"}));
        QVERIFY(ilha.guardado("islandOrder").contains(QStringLiteral("3-")));
        for (int i = 1; i < 10; ++i)
            ilha.modelo.addLine();
        QVERIFY(!ilha.modelo.canAddLine());
        QCOMPARE(ilha.guardado("islandOrder").count(QLatin1Char('-')), 8);
        ilha.modelo.removeLine(QStringLiteral("line:0"));
        QVERIFY(ilha.modelo.canAddLine());
        QCOMPARE(ilha.guardado("islandOrder").count(QLatin1Char('-')), 7);
    }

    // A prévia mostra os itens ligados nas opções (mesmo sem som ou sem nada tocando; os pendrives
    // vêm ligados de saída, mod 120780) e
    // todas as linhas, cada um no seu entalhe; sem entalhes, o relógio no meio fica fora.
    void aPreviaTemOsItensLigadosEmCadaEntalhe()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.sound()->setState(SoundState{false, 0});
        ilha.opcao("islandOrder", QStringLiteral("-3-5--7-"));
        QCOMPARE(previa(ilha), (QStringList{"-1: line:0 volume battery line:1 clock line:2 line:3 media drives line:4"}));
        ilha.opcao("islandMedia", 0);
        ilha.opcao("islandClockCenter", 1);
        QCOMPARE(previa(ilha), (QStringList{"-1: line:0 volume battery line:1 line:2 line:3 drives line:4"}));
        ilha.opcao("islandOrder", completa("-3-5--7-"));
        ilha.opcao("islandPillNotches", 2);
        QCOMPARE(previa(ilha), (QStringList{"0: clock line:2 line:3 line:4", "2: line:0 volume line:1 battery drives"}));
    }

    // Os aplicativos com notificações (grupo 0) e o sino (6) entram na prévia ligados nas
    // opções, mesmo sem notificações e sem a observação do Plasma.
    void aPreviaTemOSinoEOsAplicativos()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBell", 1);
        ilha.opcao("islandApps", 1);
        QCOMPARE(previa(ilha), (QStringList{"-1: apps volume battery clock bell media drives"}));
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "clock", "media"}));
    }

    // A Central de controle (grupo 2) vem antes do volume, ligada mesmo sem a fonte; a
    // bateria (grupo 4, ligada de saída) depois dele.
    void aCentralDeControleEntraNaOrdemAntesDoVolume()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandNetwork", 1);
        QCOMPARE(previa(ilha), (QStringList{"-1: controlCenter volume battery clock media drives"}));
        ilha.modelo.moveItem(QStringLiteral("controlCenter"), -1, QStringLiteral("media"));
        QCOMPARE(previa(ilha), (QStringList{"-1: volume battery clock media controlCenter drives"}));
    }

    // Mod, 105313: com o relógio mantido no meio, a linha antes dele sai junto com ele.
    void comORelogioNoMeioALinhaAntesDeleSai()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandOrder", QStringLiteral("3-57"));
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "line:0", "clock", "media"}));
        ilha.opcao("islandClockCenter", 1);
        QCOMPARE(ilha.itens(-1), (QStringList{"volume", "clock", "media"}));
        QVERIFY(ilha.modelo.clockCenter());
    }

private:
    // A ordem guardada como o mod a grava: com todos os grupos, estes primeiro. Num texto
    // incompleto, os grupos que faltam entram logo depois do anterior a eles.
    static QString completa(const QString &inicio)
    {
        QString texto = inicio;
        for (QChar c : PillOrder::encode(PillOrder::decode(QString())))
            if (!inicio.contains(c))
                texto += c;
        return texto;
    }
    static QStringList previa(const Ilha &ilha)
    {
        QStringList partes;
        for (const QVariant &parte : ilha.modelo.orderStrip()) {
            const QVariantMap mapa = parte.toMap();
            partes << QStringLiteral("%1: %2").arg(mapa.value(QStringLiteral("place")).toInt())
                          .arg(mapa.value(QStringLiteral("items")).toStringList().join(QLatin1Char(' ')));
        }
        return partes;
    }
};

ILHA_TEST_MAIN(TesteOrdem)
#include "teste_ordem.moc"
