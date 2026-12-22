// Gurim OS: o logo do Gurim no canto do estilo Painel é um widget independente do menu global. Ele
// aparece e responde mesmo sem o menu global (serviço do menu com outro dono, app sem menu, menu
// global que não carregou), tem área de clique própria desde o canto da tela e diz em que tela o
// menu deve abrir: com dois monitores, o menu abre no do logo clicado, não no da ilha principal.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QTemporaryDir>

class TesteBotaoDoSistemaImagem : public QObject {
    Q_OBJECT

    QQmlEngine m_motor;
    QObject *m_sistema = nullptr;

    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        QQmlComponent fonte(&m_motor);
        fonte.setData(R"(
import QtQuick
QtObject {
    property string openKey: ""
    property real openX: 0
    property var titles: []
    property real barHeight: 0
    property string screen: ""
    function open(k, x) { openKey = k; openX = x }
    function close() { openKey = "" }
}
)", QUrl());
        m_sistema = fonte.create();
        QVERIFY2(m_sistema, qPrintable(fonte.errorString()));
        systemMenuForIslands() = m_sistema;
        globalMenuForIslands() = nullptr; // sem o menu global
    }
    void cleanupTestCase()
    {
        systemMenuForIslands() = nullptr;
        delete m_sistema;
    }

    void oLogoApareceERespondeSemOMenuGlobal()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandBar"), 3); // Painel
        QVERIFY(modelo.panelMode());
        QQuickView ilha;
        loadIslandSurface(ilha, &modelo, QSize(1000, 300));
        ilha.show();
        QVERIFY(QTest::qWaitForWindowExposed(&ilha));
        QCoreApplication::processEvents();

        QQuickItem *botao = procura(ilha.rootObject(), QStringLiteral("botaoDoSistema"));
        QVERIFY2(botao, "o logo não apareceu sem o menu global");
        QVERIFY(!procura(ilha.rootObject(), QStringLiteral("faixaDoMenu")));

        // A área de clique é só dele, desde o canto da tela, e entra na região de entrada da superfície.
        const QRect area = ilha.rootObject()->property("areaDoBotaoDoSistema").toRectF().toRect();
        QCOMPARE(area.topLeft(), QPoint(0, 0));
        QVERIFY(area.width() >= 20 && area.height() >= 20);
        QCOMPARE(ilha.rootObject()->property("areaDoMenuGlobal").toRectF().toRect(), QRect());
        const QRegion entrada = islandInputRegion(ilha);
        QVERIFY(entrada.contains(QPoint(0, 0)));
        QVERIFY(entrada.contains(QPoint(0, 27)));
        QVERIFY(entrada.contains(QPoint(10, 14)));

        // O clique no canto abre o menu do sistema e diz a tela do logo.
        // (QPoint(0, 0) no QtTest é o meio da janela: o canto é (0, 1).)
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, QPoint(0, 1));
        QCOMPARE(m_sistema->property("openKey").toString(), QStringLiteral("gurim"));
        QCOMPARE(m_sistema->property("screen").toString(), ilha.screen()->name());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, QPoint(10, 14));
        QCOMPARE(m_sistema->property("openKey").toString(), QString());

        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            ilha.grabWindow().copy(0, 0, 400, 40).save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM")
                                                     + QStringLiteral("/logo-sem-menu-global.png"));
    }

    // Fora do Painel (Ilha, Barra, Fixo) o logo não aparece nem pega cliques.
    void foraDoPainelNaoHaLogo()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandBar"), 1); // Barra
        QQuickView ilha;
        loadIslandSurface(ilha, &modelo, QSize(1000, 300));
        ilha.show();
        QVERIFY(QTest::qWaitForWindowExposed(&ilha));
        QCoreApplication::processEvents();
        QVERIFY(!procura(ilha.rootObject(), QStringLiteral("botaoDoSistema")));
        QCOMPARE(ilha.rootObject()->property("areaDoBotaoDoSistema").toRectF().toRect(), QRect());
    }
};

QTEST_MAIN(TesteBotaoDoSistemaImagem)
#include "teste_botao_do_sistema_imagem.moc"
