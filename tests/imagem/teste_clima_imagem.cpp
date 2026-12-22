// O clima desenhado fora da tela, com a fonte do clima simulada: a nuvem na pílula até o clima
// vir, depois o céu e "19°" (mod: PillGroup::Weather, 105936); o clique abre o painel (mod:
// WeatherPanel, 56940) com a cidade, os dias e as horas, os detalhes em cartões com a opção, e
// a busca da cidade quando não há uma.
#include "aplicativo/options_binding.h"
#include "aplicativo/weather_binding.h"
#include "apoio/fake_weather_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

namespace {
const QDateTime kAgora(QDate(2026, 10, 6), QTime(14, 50));

WeatherAnswer campinas(const QString &busca = QString())
{
    WeatherAnswer r;
    r.search = busca;
    r.place = {QStringLiteral("Campinas, São Paulo"), -22.9, -47.06};
    WeatherData &d = r.data;
    d.valid = true;
    d.city = r.place.name;
    d.temperature = 19.4;
    d.code = 2;
    d.humidity = 64;
    d.now = QStringLiteral("2026-10-06T14:45");
    d.sunrise = QStringLiteral("2026-10-06T05:48");
    d.sunset = QStringLiteral("2026-10-06T18:21");
    for (int dia = 6; dia <= 12; ++dia) {
        const QString data = QStringLiteral("2026-10-%1").arg(dia, 2, 10, QLatin1Char('0'));
        d.days.append({data, 2, 25, 14});
        for (int h = 0; h < 24; ++h)
            d.hours.append({data + QStringLiteral("T%1:00").arg(h, 2, 10, QLatin1Char('0')), 10.0 + h, 3, true, 8});
    }
    return r;
}
} // namespace

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FakeWeatherSource fonte;
    QQuickView ilha;
    QQuickView painel;

    explicit Cena(bool comCidade = true)
    {
        bindOptions(opcoes, modelo);
        bindWeather(opcoes, fonte, modelo, QStringLiteral("pt"), false);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        if (comCidade)
            opcoes.setValue(QStringLiteral("weatherPlace"), QStringLiteral("Campinas, São Paulo\t-22.9\t-47.06"));
        opcoes.setValue(QStringLiteral("islandWeather"), 1);
        modelo.setNow(kAgora);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(800, 600);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const char *nome) const { return procura(ilha.rootObject(), QLatin1String(nome)); }
    QQuickItem *noPainel(const char *nome) const { return procura(painel.rootObject(), QLatin1String(nome)); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    // O relógio de quadros da ilha, sem esperar o tempo real.
    void avanca(double segundos) { QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    void abre()
    {
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item("climaNaPilula")));
        QCOMPARE(modelo.openPanel(), QStringLiteral("weather"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
    }
};

class TesteClimaImagem : public QObject {
    Q_OBJECT
private slots:
    void aPilulaMostraANuvemEDepoisOCeuEATemperatura()
    {
        Cena cena;
        QQuickItem *clima = cena.item("climaNaPilula");
        QVERIFY(clima && clima->isVisible());
        const qreal nuvem = clima->width();
        QVERIFY(!cena.item("temperaturaNaPilula")->isVisible());
        QCOMPARE(cena.fonte.fetches, (QStringList{"lugar Campinas, São Paulo"}));
        cena.fonte.answer(campinas());
        cena.avanca(5);
        QQuickItem *temperatura = cena.item("temperaturaNaPilula");
        QVERIFY(temperatura->isVisible());
        QCOMPARE(temperatura->property("text").toString(), QStringLiteral("19°"));
        QVERIFY(clima->width() > nuvem);
    }

    // Mod 102359-102363, 109583-109638 e 112386-112408: ao mudar o céu ou a temperatura, o de antes sobe e
    // sai enquanto o novo sobe de baixo (0,5 s), e a largura segue o que ele mostra com a mola de 0,45 s.
    void oClimaNovoSobeEODeAntesSaiEALarguraSegueOMola()
    {
        Cena cena;
        cena.fonte.answer(campinas());
        cena.avanca(5);
        QQuickItem *clima = cena.item("climaNaPilula");
        QQuickItem *antes = cena.item("climaAntesNaPilula");
        QQuickItem *agora = cena.item("climaAgoraNaPilula");
        QVERIFY(!antes->isVisible());
        QCOMPARE(agora->property("y").toDouble(), 0.0);
        QCOMPARE(agora->opacity(), 1.0);
        const qreal larguraAntes = clima->width();
        WeatherAnswer outro = campinas();
        outro.data.temperature = -12.4; // mais larga: "-12°"
        cena.fonte.answer(outro);
        // No começo o de antes está no lugar dele e o novo, embaixo e apagado.
        QVERIFY(antes->isVisible());
        QCOMPARE(antes->property("graus").toString(), QStringLiteral("19°"));
        QCOMPARE(agora->property("graus").toString(), QStringLiteral("-12°"));
        QVERIFY(!agora->isVisible());
        QCOMPARE(antes->opacity(), 1.0);
        QCOMPARE(clima->width(), larguraAntes);
        cena.avanca(0.1);
        QVERIFY(antes->isVisible() && agora->isVisible());
        QVERIFY(antes->property("y").toDouble() < 0 && agora->property("y").toDouble() > 0);
        QVERIFY(antes->opacity() < 1 && agora->opacity() > 0 && agora->opacity() < 1);
        QVERIFY(clima->width() > larguraAntes); // a largura começou a crescer, ainda não chegou
        const qreal meio = clima->width();
        cena.avanca(5);
        QVERIFY(clima->width() > meio);
        QVERIFY(!antes->isVisible());
        QCOMPARE(agora->property("y").toDouble(), 0.0);
        QCOMPARE(agora->opacity(), 1.0);
    }

    // Sem as animações todas (parciais ou nenhuma) o clima novo entra de uma vez: é uma decoração (112402).
    void semAsAnimacoesTodasOClimaEntraDeUmaVez_data()
    {
        QTest::addColumn<int>("nivel");
        QTest::newRow("parciais") << 1;
        QTest::newRow("nenhuma") << 2;
    }

    void semAsAnimacoesTodasOClimaEntraDeUmaVez()
    {
        QFETCH(int, nivel);
        Cena cena;
        cena.modelo.setAnimations(true, nivel, 100, 0);
        cena.fonte.answer(campinas());
        QQuickItem *clima = cena.item("climaNaPilula");
        QQuickItem *antes = cena.item("climaAntesNaPilula");
        QQuickItem *agora = cena.item("climaAgoraNaPilula");
        cena.avanca(0.01);
        QVERIFY(!antes->isVisible());
        QVERIFY(agora->isVisible());
        QCOMPARE(agora->opacity(), 1.0);
        QCOMPARE(agora->property("y").toDouble(), 0.0);
        WeatherAnswer outro = campinas();
        outro.data.temperature = -12.4;
        cena.fonte.answer(outro);
        cena.avanca(0.01);
        QVERIFY(!antes->isVisible());
        QCOMPARE(agora->property("graus").toString(), QStringLiteral("-12°"));
        QCOMPARE(agora->opacity(), 1.0);
        QVERIFY(clima->width() > 0);
    }

    void oPainelMostraACidadeOsDiasEAsHoras()
    {
        Cena cena;
        cena.fonte.answer(campinas());
        cena.abre();
        QQuickItem *titulo = cena.noPainel("tituloDoClima");
        QVERIFY(titulo && titulo->isVisible());
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Campinas, São Paulo  19°C"));
        QCOMPARE(cena.noPainel("diasDoClima")->childItems().size() - 1, 7); // e o Repeater
        QQuickItem *horas = cena.noPainel("horasDoClima");
        QVERIFY(horas && horas->isVisible());
        // Oito horas à mostra; as outras, rolando.
        QVERIFY(horas->property("contentWidth").toReal() > horas->width());
        QVERIFY(!cena.noPainel("cartoesDoClima")->isVisible());
        QVERIFY(!cena.noPainel("cidadeDoClima")->isVisible());
        // O painel tem os 620 de largura do mod.
        QCOMPARE(titulo->parentItem()->width(), 620.0 - 32);

        cena.opcoes.setValue(QStringLiteral("islandWeatherCards"), 1);
        QQuickItem *cartoes = cena.noPainel("cartoesDoClima");
        QVERIFY(cartoes->isVisible());
        QCOMPARE(cartoes->childItems().size() - 1, 8);
    }

    // Mod 57002 e 57144: sem cidade, o painel abre na busca; Enter procura a digitada.
    void semCidadeOPainelAbreNaBusca()
    {
        Cena cena(false);
        QVERIFY(cena.fonte.fetches.isEmpty());
        cena.abre();
        QQuickItem *entrada = cena.noPainel("cidadeDoClima");
        QVERIFY(entrada && entrada->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(entrada));
        QTRY_VERIFY(entrada->hasActiveFocus());
        for (const char c : QByteArray("Campinas"))
            QTest::keyClick(&cena.painel, c);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.fonte.fetches, (QStringList{"busca Campinas"}));
        QCOMPARE(cena.noPainel("estadoDoClima")->property("text").toString(), QStringLiteral("Procurando…"));
        cena.fonte.answer(campinas(QStringLiteral("Campinas")));
        QVERIFY(!entrada->isVisible());
        QVERIFY(cena.noPainel("tituloDoClima")->isVisible());
        QVERIFY(cena.opcoes.value(QStringLiteral("weatherPlace")).toString().startsWith(QStringLiteral("Campinas, São Paulo\t")));
    }
};

ILHA_TEST_MAIN(TesteClimaImagem)
#include "teste_clima_imagem.moc"
