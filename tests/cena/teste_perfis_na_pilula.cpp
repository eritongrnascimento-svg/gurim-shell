// O botão de perfis na pílula (mod: PillGroup::Profiles e StepShiftChoice, 111761): entra com
// a opção, abre o painel dos perfis e, com Shift e a roda, passa pelos perfis e aplica o
// escolhido. Armazenamento em pasta temporária, ligado como no aplicativo.
#include "aplicativo/options_binding.h"
#include "aplicativo/profiles_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TestePerfisNaPilula : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        Profiles perfis;
        explicit Ilha(const QString &arquivo)
            : opcoes(arquivo, padroesDoMod())
            , perfis(&opcoes, profileKeys(), resetKeys())
        {
            bindOptions(opcoes, modelo);
            bindProfiles(perfis, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    void oBotaoEntraComAOpcaoDepoisDoRelogioEAbreOPainelDosPerfis()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("profiles")));
        ilha.opcoes.setValue(QStringLiteral("islandProfiles"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "profiles"}));
        ilha.modelo.clickItem(QStringLiteral("profiles"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("profiles"));
        // No painel: "+" salva o atual; um clique num perfil o aplica e fecha.
        ilha.modelo.addProfile();
        ilha.modelo.addProfile();
        ilha.opcoes.setValue(QStringLiteral("islandBar"), 2); // fica no Perfil 2, o em uso
        QCOMPARE(ilha.modelo.profileNames(), (QStringList{"Perfil 1", "Perfil 2"}));
        QCOMPARE(ilha.modelo.activeProfile(), 1);
        ilha.modelo.chooseProfile(0);
        QCOMPARE(ilha.modelo.activeProfile(), 0);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandBar")), QVariant(0));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Com entalhes, o painel sai do entalhe do botão (o da esquerda).
        ilha.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        ilha.modelo.clickItem(QStringLiteral("profiles"), 10);
        QCOMPARE(ilha.modelo.panelPart(), ilha.modelo.notch(0));
    }

    void shiftERodaPassamPelosPerfisEOEscolhidoValeDepoisDeUmaPausa()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandProfiles"), 1);
        QSignalSpy bolha(&ilha.modelo, &IslandModel::profileBubble);
        const auto texto = [&] { return bolha.isEmpty() ? QString() : bolha.last().at(0).toString(); };
        // Sem perfis, a roda não faz nada.
        ilha.modelo.stepProfile(1);
        QVERIFY(bolha.isEmpty());
        for (int i = 0; i < 3; ++i) {
            ilha.modelo.addProfile();
            ilha.opcoes.setValue(QStringLiteral("islandSize"), 100 + 10 * i); // fica no perfil novo
        }
        ilha.perfis.apply(ilha.perfis.list().at(0).toMap().value(QStringLiteral("id")).toInt());

        ilha.modelo.stepProfile(1);
        QCOMPARE(texto(), QStringLiteral("Perfil 2"));
        ilha.modelo.stepProfile(1);
        ilha.modelo.stepProfile(1);
        QCOMPARE(texto(), QStringLiteral("Perfil 1"));
        ilha.modelo.stepProfile(-1);
        QCOMPARE(texto(), QStringLiteral("Perfil 3"));
        QCOMPARE(bolha.count(), 4);
        ilha.modelo.advanceTime(0.5);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandSize")), QVariant(100));
        ilha.modelo.advanceTime(0.5);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandSize")), QVariant(120));
        QCOMPARE(ilha.modelo.activeProfile(), 2);
        QCOMPARE(texto(), QStringLiteral("✓ Perfil 3"));
        // Escolhido, nada mais é dito: a bolha some sozinha (no relógio da ilha).
        QCOMPARE(bolha.count(), 5);
        ilha.modelo.advanceTime(2);
        QCOMPARE(bolha.count(), 5);

        // Com o Shift seguro no compositor, o escolhido espera o Shift ser solto.
        ilha.modelo.setProperty("heldModifiers", int(Qt::ShiftModifier));
        ilha.modelo.stepProfile(1);
        QCOMPARE(texto(), QStringLiteral("Perfil 1"));
        ilha.modelo.advanceTime(3);
        QCOMPARE(ilha.modelo.activeProfile(), 2);
        ilha.modelo.setProperty("heldModifiers", 0);
        ilha.modelo.advanceTime(0.1);
        QCOMPARE(ilha.modelo.activeProfile(), 0);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandSize")), QVariant(100));
    }
};

ILHA_TEST_MAIN(TestePerfisNaPilula)
#include "teste_perfis_na_pilula.moc"
