// As atualizações desenhadas fora da tela (mod: o ícone com o ponto vermelho e a conta, 105741 e 110072, e o
// painel, UpdatesPanel, 58171-58698): o ícone com a conta nas que esperam ("9+" de dez em diante) e o
// ponto que some quando não há nenhuma, o painel com cada pacote, "Atualizar", o olho de ignorar, "Verificar
// a cada", o botão de olhar de novo e a lista que só desenha o que se vê. A lista é de mentira no modelo:
// nada é lido do PackageKit, e o Discover é só um registro.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    explicit Cena(int ligada = 1)
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandUpdates"), ligada);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.resize(800, 120);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (!em)
            return nullptr;
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    static int conta(QQuickItem *em, const QString &prefixo)
    {
        if (!em)
            return 0;
        int n = em->objectName().startsWith(prefixo) ? 1 : 0;
        for (QQuickItem *filho : em->childItems())
            n += conta(filho, prefixo);
        return n;
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *item = naIlha(QStringLiteral("atualizacoesNaPilula"));
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        QCOMPARE(modelo.openPanel(), QStringLiteral("updates"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    // Pacotes de mentira: p0, p1... com a versão que sai e a que entra.
    void lista(int n, UpdatesOutcome como = UpdatesOutcome::Ok)
    {
        QList<PackageUpdate> l;
        for (int i = 0; i < n; ++i)
            l.append({QStringLiteral("p%1").arg(i), QStringLiteral("1.%1").arg(i), QStringLiteral("2.%1").arg(i),
                      QStringLiteral("p%1;2.%1;x86_64;repo").arg(i)});
        modelo.updates()->setChecked(como, l);
    }
    // Clica no meio do que está na cena do painel.
    void clicaNoPainel(QQuickItem *i)
    {
        QVERIFY(i && i->isVisible());
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(i));
    }
};

class TesteAtualizacoesImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 42245: o ícone vem com a opção, e nada de ponto sem nenhuma à espera.
    void oIconeVemComAOpcaoESemPontoSemAtualizacoes()
    {
        Cena desligada(0);
        QVERIFY(!desligada.naIlha(QStringLiteral("atualizacoesNaPilula")) || !desligada.naIlha(QStringLiteral("atualizacoesNaPilula"))->isVisible());
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("atualizacoesNaPilula"));
        QVERIFY(item && item->isVisible());
        cena.avanca(3);
        QQuickItem *ponto = cena.naIlha(QStringLiteral("pontoDasAtualizacoes"));
        QVERIFY(ponto);
        QVERIFY(!ponto->isVisible());
    }

    // Mod 110072-110102: o ponto vermelho com quantas esperam, "9+" de dez em diante; some ao acabarem.
    void oPontoMostraAContaEoNoveMais()
    {
        Cena cena;
        cena.lista(3);
        cena.avanca(3);
        QQuickItem *ponto = cena.naIlha(QStringLiteral("pontoDasAtualizacoes"));
        QVERIFY(ponto->isVisible());
        QVERIFY(ponto->opacity() > 0.99);
        QCOMPARE(ponto->childItems().first()->property("text").toString(), QStringLiteral("3"));
        cena.lista(12);
        cena.avanca(3);
        QCOMPARE(ponto->childItems().first()->property("text").toString(), QStringLiteral("9+"));
        cena.lista(0);
        cena.avanca(3);
        QVERIFY(!ponto->isVisible());
    }

    // Mod 58179-58305: cada pacote com o nome e a versão; a caixa marca (58579), "Atualizar" pede só aquele
    // pacote ao PackageKit (o sinal; nada é chamado), o olho ignora, a ficha escolhe a frequência e o botão
    // do topo olha de novo.
    void oPainelEOsBotoes()
    {
        Cena cena;
        cena.lista(3);
        cena.abre();
        QQuickItem *painel = cena.noPainel(QStringLiteral("painelDasAtualizacoes"));
        QVERIFY(painel && painel->isVisible());
        QQuickItem *linha = cena.noPainel(QStringLiteral("pacote:p1"));
        QVERIFY(linha);
        QCOMPARE(cena.modelo.updates()->rows().at(2).toMap().value(QStringLiteral("versions")).toString(), QStringLiteral("1.1  →  2.1"));
        // A caixa de p2 marca; o botão do título vira "Atualizar marcados (1)".
        QQuickItem *caixa = Cena::procura(cena.noPainel(QStringLiteral("pacote:p2")), QStringLiteral("caixa"));
        QVERIFY(caixa && caixa->isVisible());
        cena.clicaNoPainel(caixa);
        QCOMPARE(cena.modelo.updates()->rows().at(3).toMap().value(QStringLiteral("ticked")).toBool(), true);
        QCOMPARE(cena.modelo.updates()->rows().at(0).toMap().value(QStringLiteral("allText")).toString(), QStringLiteral("Atualizar marcados (1)"));
        cena.avanca(1);
        QSignalSpy pedido(cena.modelo.updates(), &UpdatesModel::updateRequested);
        cena.clicaNoPainel(Cena::procura(linha, QStringLiteral("botaoPrincipal")));
        QCOMPARE(pedido.size(), 1);
        QCOMPARE(pedido.first().at(0).toStringList(), (QStringList{QStringLiteral("p1;2.1;x86_64;repo")}));
        cena.avanca(1);
        QSignalSpy olhar(cena.modelo.updates(), &UpdatesModel::checkRequested);
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("olharDeNovo")));
        QCOMPARE(olhar.size(), 1);
        cena.clicaNoPainel(Cena::procura(cena.noPainel(QStringLiteral("pacote:p0")), QStringLiteral("olho")));
        QCOMPARE(cena.modelo.updates()->count(), 2);
        cena.avanca(1);
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("cadaHoras:6")));
        QCOMPARE(cena.modelo.updates()->every(), 2);
        // O p0 foi para o fim (ignorado); o p1, que foi pedido, diz que está atualizando.
        QCOMPARE(cena.modelo.updates()->rows().at(1).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("p1"));
        QCOMPARE(cena.modelo.updates()->rows().at(1).toMap().value(QStringLiteral("stateText")).toString(), QStringLiteral("Atualizando…"));
    }

    // Mod 58509-58564: sem nenhuma, diz o porquê.
    void semNenhumaDizOPorque()
    {
        Cena cena;
        cena.abre();
        QVERIFY(cena.noPainel(QStringLiteral("status")));
        QCOMPARE(cena.modelo.updates()->statusText(), QStringLiteral("Ainda não verificado"));
        cena.lista(0);
        cena.avanca(1);
        QVERIFY(cena.noPainel(QStringLiteral("status")));
        QCOMPARE(cena.modelo.updates()->statusText(), QStringLiteral("Tudo atualizado"));
    }

    // Centenas de pacotes não viram centenas de linhas: só as que se veem (a lista rola, mod 58519).
    void aListaSoDesenhaOQueSeVe()
    {
        Cena cena;
        cena.lista(400);
        cena.abre();
        const int desenhadas = Cena::conta(cena.noPainel(QStringLiteral("painelDasAtualizacoes")), QStringLiteral("pacote:"));
        QVERIFY2(desenhadas > 0 && desenhadas < 30, qPrintable(QString::number(desenhadas)));
        QQuickItem *painel = cena.noPainel(QStringLiteral("painelDasAtualizacoes"));
        QVERIFY(painel->property("fim").toReal() > 1000);
        QVERIFY(cena.noPainel(QStringLiteral("barraDasAtualizacoes"))->isVisible());
        // A roda desce a lista.
        QCOMPARE(painel->property("deslocado").toReal(), 0.0);
        QWheelEvent roda(QPointF(meioDe(cena.noPainel(QStringLiteral("listaDasAtualizacoes")))), QPointF(), QPoint(), QPoint(0, -120),
                         Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.painel, &roda);
        cena.avanca(1);
        QVERIFY(painel->property("deslocado").toReal() > 10);
    }

private:
    static QPoint meioDe(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
};

ILHA_TEST_MAIN(TesteAtualizacoesImagem)
#include "teste_atualizacoes_imagem.moc"
