// A cena diante das opções: o que a ilha mostra para cada valor, e a engrenagem.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteOpcoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;

    void escrevePorFora(const QByteArray &conteudo)
    {
        QFile novo(m_arquivo + QStringLiteral(".novo"));
        QVERIFY(novo.open(QIODevice::WriteOnly));
        novo.write(conteudo);
        novo.close();
        QFile::remove(m_arquivo);
        QVERIFY(novo.rename(m_arquivo));
    }

private slots:
    void init()
    {
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(m_arquivo);
    }

    void comSegundosAPilulaMostraHoraMinutoESegundo()
    {
        IslandModel modelo;
        modelo.setClockSeconds(true);
        modelo.setNow(QTime(14, 5, 37));
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05:37"));
    }

    void ligarOsSegundosMudaAHoraNaHora()
    {
        IslandModel modelo;
        modelo.setNow(QTime(14, 5, 37));
        QSignalSpy mudou(&modelo, &IslandModel::clockTextChanged);
        modelo.setClockSeconds(true);
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05:37"));
        QCOMPARE(mudou.count(), 1);
        modelo.setClockSeconds(false);
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05"));
    }

    // Padrão do mod: clockSeconds = -1, "como o relógio do Windows". Aqui vale desligado.
    void semArquivoAIlhaNaoMostraSegundos()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.setNow(QTime(14, 5, 37));
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(-1));
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05"));
    }

    void aIlhaIniciaComOValorGravado()
    {
        escrevePorFora("clockSeconds=1\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.setNow(QTime(14, 5, 37));
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05:37"));
    }

    void mudarAOpcaoAlteraAIlhaNaHora()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.setNow(QTime(14, 5, 37));
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05:37"));
        opcoes.setValue(QStringLiteral("clockSeconds"), 0);
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05"));
    }

    void mudarOArquivoPorForaAlteraAIlha()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.setNow(QTime(14, 5, 37));
        escrevePorFora("clockSeconds=1\n");
        QTRY_COMPARE(modelo.clockText(), QStringLiteral("14:05:37"));
    }

    void oBotaoDireitoMostraAEngrenagem()
    {
        IslandModel modelo;
        QVERIFY(!modelo.gearVisible());
        QSignalSpy mudou(&modelo, &IslandModel::gearVisibleChanged);
        modelo.showGear();
        QVERIFY(modelo.gearVisible());
        QCOMPARE(mudou.count(), 1);
        modelo.hideGear();
        QVERIFY(!modelo.gearVisible());
    }

    void aEngrenagemPedeAsConfiguracoesESome()
    {
        IslandModel modelo;
        modelo.showGear();
        QSignalSpy pediu(&modelo, &IslandModel::settingsRequested);
        modelo.openSettings();
        QCOMPARE(pediu.count(), 1);
        QVERIFY(!modelo.gearVisible());
    }
    // --- Animações (tarefa 08): da aba Animações ao modelo, por valores ---

    void semArquivoAsAnimacoesSaoTodasA125PorCentoNoRitmoDaTela()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(modelo.animationLevel(), 0);
        QCOMPARE(modelo.animationSpeed(), 125);
        QCOMPARE(modelo.frameLimit(), 0);
    }

    void osTresNiveisVaoDaAbaAoModelo()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QSignalSpy mudou(&modelo, &IslandModel::animationsChanged);
        catalogo.setValue(QStringLiteral("choice:AnimationLevel"), 1);
        QCOMPARE(modelo.animationLevel(), 1);
        QCOMPARE(mudou.count(), 1);
        catalogo.setValue(QStringLiteral("choice:AnimationLevel"), 2);
        QCOMPARE(modelo.animationLevel(), 2);
        catalogo.setValue(QStringLiteral("choice:AnimationLevel"), 0);
        QCOMPARE(modelo.animationLevel(), 0);
    }

    void desligarAsAnimacoesEhComoNenhuma()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        catalogo.setValue(QStringLiteral("pref:Animations"), false);
        QCOMPARE(modelo.animationLevel(), 2);
        catalogo.setValue(QStringLiteral("pref:Animations"), true);
        QCOMPARE(modelo.animationLevel(), 0);
    }

    void aVelocidadeEOLimiteDeQuadrosVaoDaAbaAoModelo()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        catalogo.setValue(QStringLiteral("slider:2"), 50);
        QCOMPARE(modelo.animationSpeed(), 50);
        catalogo.setValue(QStringLiteral("slider:2"), 200);
        QCOMPARE(modelo.animationSpeed(), 200);
        const int quadros[] = {0, 90, 60, 30};
        for (int escolha = 0; escolha < 4; ++escolha) {
            catalogo.setValue(QStringLiteral("choice:FrameRate"), escolha);
            QCOMPARE(modelo.frameLimit(), quadros[escolha]);
        }
    }

    // Um valor gravado com velocidade 0 (1 a 31) não para as animações: fica no mínimo, 50%.
    void umaVelocidadeGravadaForaDaFaixaFicaNaFaixa()
    {
        escrevePorFora("animationsIsland=2\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(modelo.animationSpeed(), 50);
        QCOMPARE(modelo.animationLevel(), 0);
    }
};

ILHA_TEST_MAIN(TesteOpcoes)
#include "teste_opcoes.moc"
