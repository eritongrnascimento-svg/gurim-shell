// O script do KWin rodado no motor de JavaScript do Qt (o mesmo do KWin), contra um
// `workspace` de mentira. Confere a sintaxe e a lógica; os nomes da API do KWin de verdade
// só o roteiro manual confere. Nenhum KWin é tocado.
#include "apoio/teste.h"

#include <QFile>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
// O que o script espera do KWin: sinais com connect(), janelas, telas, clientArea e callDBus.
const char kAmbiente[] = R"JS(
function Sinal() {
    var ouvintes = [];
    return {connect: function (f) { ouvintes.push(f); },
            emitir: function (a) { ouvintes.forEach(function (f) { f(a); }); }};
}
var contaJanelas = 0;
function Janela(p) {
    var j = {normalWindow: true, minimized: false, hidden: false, resourceClass: "app",
             desktopFileName: "org.exemplo.app", internalId: "{id" + (++contaJanelas) + "}", caption: "Título", pid: 4242,
             frameGeometry: {x: 10.4, y: 20.6, width: 300, height: 200},
             fullScreen: false, maximizeMode: 0, desktops: [], onAllDesktops: false,
             setMaximize: function (v, h) { j.maximizeMode = v && h ? 3 : 0; j.maximizedChanged.emitir(); }};
    ["frameGeometryChanged", "fullScreenChanged", "maximizedChanged", "minimizedChanged",
     "desktopsChanged", "captionChanged"].forEach(function (s) { j[s] = Sinal(); });
    for (var k in p) j[k] = p[k];
    return j;
}
var chamadas = [];
// A pergunta Pedir fica à parte (com o callback que o KWin chamaria com a resposta).
var perguntas = [];
function callDBus() {
    var a = Array.prototype.slice.call(arguments);
    if (a[3] === "Pedir") perguntas.push(a[4]); else chamadas.push(a);
}
var KWin = {MaximizeArea: 2};
var janelas = [];
var tela = {name: "DP-1", geometry: {x: 0, y: 0, width: 1920, height: 1080}};
var workspace = {
    windowList: function () { return janelas; },
    activeWindow: null,
    currentDesktop: {id: "a"},
    screens: [tela],
    clientArea: function (opcao, alvo) { return {x: 0, y: 44, width: 1920, height: 1036}; },
    windowAdded: Sinal(), windowRemoved: Sinal(), windowActivated: Sinal(),
    currentDesktopChanged: Sinal(), screensChanged: Sinal()
};
// O mosaico do KWin, de mentira: blocos que se dividem e saem como os do KWin (Tile::split e remove).
// Fica fora do `workspace` até um teste o ligar com `comMosaico()`.
function Bloco(pai) {
    var b = {tiles: [], layoutDirection: 0, parent: pai || null, childTilesChanged: Sinal(), layoutDirectionChanged: Sinal()};
    b.split = function (direcao) {
        var p = b.parent;
        if (b.tiles.length === 0 && p && p.layoutDirection === direcao) {
            var irmao = Bloco(p);
            p.tiles.splice(p.tiles.indexOf(b) + 1, 0, irmao);
            avisa(p);
            return irmao;
        }
        b.layoutDirection = direcao;
        b.tiles = [Bloco(b), Bloco(b)];
        avisa(b);
        return b.tiles[1];
    };
    b.remove = function () {
        var p = b.parent;
        if (!p)
            return;
        p.tiles.splice(p.tiles.indexOf(b), 1);
        if (p.tiles.length === 1) {
            var resto = p.tiles[0];
            p.tiles = resto.tiles;
            p.tiles.forEach(function (t) { t.parent = p; });
            p.layoutDirection = resto.tiles.length ? resto.layoutDirection : 0;
        }
        avisa(p);
    };
    return b;
}
var semSinais = false; // um KWin que não avisa dos blocos
function avisa(b) { if (!semSinais) b.childTilesChanged.emitir(); }
var contaRaizes = 0;
function comMosaico(telas) {
    workspace.desktops = [{id: "a", name: "Desktop 1"}, {id: "b", name: "Desktop 2"}, {id: "c", name: "Desktop 3"}];
    // Como o KWin 6.8 (conferido no Plasma real): sem a área de trabalho, "Insufficient arguments".
    workspace.rootTile = function (t, area) { if (area === undefined) throw new Error("Insufficient arguments"); return t.raiz; };
    (telas || [tela]).forEach(function (t) { t.raiz = Bloco(null); });
}
function layoutDe(t) { return JSON.parse(ultimo()).mosaic.filter(function (m) { return m.name === t.name; })[0].layout; }
function ultimo() { return chamadas.length ? chamadas[chamadas.length - 1][4] : ""; }
)JS";
}

class TesteScriptDoKWin : public QObject {
    Q_OBJECT

    std::unique_ptr<QJSEngine> m_js;

    QJSValue js(const QString &codigo)
    {
        const QJSValue valor = m_js->evaluate(codigo);
        if (valor.isError())
            qWarning("JavaScript: %s (linha %d)", qPrintable(valor.toString()),
                     valor.property(QStringLiteral("lineNumber")).toInt());
        return valor;
    }
    // Prepara o ambiente com `antes` e roda o script instalado.
    void carregar(const QString &antes = QString())
    {
        m_js = std::make_unique<QJSEngine>();
        QVERIFY(!js(QString::fromUtf8(kAmbiente)).isError());
        QVERIFY(!js(antes).isError());
        QFile arquivo(QStringLiteral(ILHA_SCRIPT_DO_KWIN));
        QVERIFY(arquivo.open(QIODevice::ReadOnly));
        const QJSValue valor = m_js->evaluate(QString::fromUtf8(arquivo.readAll()), arquivo.fileName());
        QVERIFY2(!valor.isError(), qPrintable(valor.toString()));
    }
    int chamadas() { return js(QStringLiteral("chamadas.length")).toInt(); }
    QJsonObject relato() { return QJsonDocument::fromJson(js(QStringLiteral("ultimo()")).toString().toUtf8()).object(); }
    QJsonArray janelas() { return relato().value(QLatin1String("windows")).toArray(); }

private slots:
    // Os pedidos da Ilha (decisão 0005): o script pergunta Pedir e pergunta de novo a cada resposta.
    void aoCarregarPerguntaPorPedidosEACadaRespostaPerguntaDeNovo()
    {
        carregar();
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 1);
        js(QStringLiteral("perguntas[0]('[]')"));
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 2);
        // Resposta que não se entende: ignorada, e o script segue perguntando.
        js(QStringLiteral("perguntas[1]('isto não é JSON')"));
        js(QStringLiteral("perguntas[2]('{\"op\": 1}')"));
        js(QStringLiteral("perguntas[3]('[{\"op\": \"desconhecido\"}, null, {\"op\": \"toString\"}]')"));
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 5);
    }

    void activateTrazAJanelaParaAFrenteERestauraAMinimizada()
    {
        carregar(QStringLiteral("janelas = [Janela({}), Janela({minimized: true, caption: 'B'}),"
                                "           Janela({normalWindow: false})];"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"activate\",\"id\":\"{id2}\"}]')"));
        QCOMPARE(js(QStringLiteral("workspace.activeWindow.caption")).toString(), QStringLiteral("B"));
        QCOMPARE(js(QStringLiteral("janelas[1].minimized")).toBool(), false);
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 2);

        // Uma janela que não é de aplicativo, ou que não existe, não é ativada.
        js(QStringLiteral("workspace.activeWindow = null; "
                          "perguntas[1]('[{\"op\":\"activate\",\"id\":\"{id3}\"},"
                          "{\"op\":\"activate\",\"id\":\"{nenhuma}\"}]')"));
        QVERIFY(js(QStringLiteral("workspace.activeWindow === null")).toBool());
    }

    void cadaJanelaVemComIdETitulo()
    {
        carregar(QStringLiteral("janelas = [Janela({caption: 'Página'})];"));
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("id")).toString(), QStringLiteral("{id1}"));
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("title")).toString(), QStringLiteral("Página"));
    }

    void aoCarregarInformaAIlhaPeloObjetoCombinado()
    {
        carregar();
        QCOMPARE(chamadas(), 1);
        QCOMPARE(js(QStringLiteral("chamadas[0].slice(0, 4).join(' ')")).toString(),
                 QStringLiteral("io.github.ilha /Janelas io.github.ilha.Janelas Informar"));
        QCOMPARE(relato().value(QLatin1String("v")).toInt(), 1);
        QVERIFY(janelas().isEmpty());
        QVERIFY(relato().value(QLatin1String("active")).isNull());
    }

    void informaAGeometriaArredondadaDeCadaJanela()
    {
        carregar(QStringLiteral("janelas = [Janela({})];"));
        QCOMPARE(janelas().size(), 1);
        const QJsonObject j = janelas().at(0).toObject();
        QCOMPARE(j.value(QLatin1String("x")).toInt(), 10);
        QCOMPARE(j.value(QLatin1String("y")).toInt(), 21);
        QCOMPARE(j.value(QLatin1String("w")).toInt(), 300);
        QCOMPARE(j.value(QLatin1String("h")).toInt(), 200);
        QCOMPARE(j.value(QLatin1String("max")).toBool(true), false);
        QCOMPARE(j.value(QLatin1String("full")).toBool(true), false);
    }

    void soContamJanelasComunsAMostraNaAreaDeTrabalhoAtual_data()
    {
        QTest::addColumn<QString>("janela");
        QTest::addColumn<int>("contadas");
        QTest::newRow("comum") << "{}" << 1;
        QTest::newRow("painel ou área de trabalho") << "{normalWindow: false}" << 0;
        QTest::newRow("minimizada") << "{minimized: true}" << 0;
        QTest::newRow("escondida") << "{hidden: true}" << 0;
        QTest::newRow("em outra área de trabalho") << "{desktops: [{id: 'b'}]}" << 0;
        QTest::newRow("nesta área de trabalho") << "{desktops: [{id: 'b'}, {id: 'a'}]}" << 1;
        QTest::newRow("em todas as áreas") << "{desktops: [{id: 'b'}], onAllDesktops: true}" << 1;
    }
    void soContamJanelasComunsAMostraNaAreaDeTrabalhoAtual()
    {
        QFETCH(QString, janela);
        QFETCH(int, contadas);
        carregar(QStringLiteral("janelas = [Janela(%1)];").arg(janela));
        QCOMPARE(janelas().size(), contadas);
    }

    void dizQualJanelaEstaMaximizadaEQualEmTelaCheia()
    {
        carregar(QStringLiteral("janelas = [Janela({maximizeMode: 3}), Janela({maximizeMode: 1}),"
                                "           Janela({fullScreen: true})];"));
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("max")).toBool(), true);
        QCOMPARE(janelas().at(1).toObject().value(QLatin1String("max")).toBool(true), false); // só na vertical
        QCOMPARE(janelas().at(2).toObject().value(QLatin1String("full")).toBool(), true);
    }

    void semAPropriedadeDoKWinAMaximizadaEAQueOcupaAAreaDeMaximizar()
    {
        carregar(QStringLiteral(
            "janelas = [Janela({maximizeMode: undefined, frameGeometry: {x: 0, y: 44, width: 1920, height: 1036}}),"
            "           Janela({maximizeMode: undefined})];"));
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("max")).toBool(), true);
        QCOMPARE(janelas().at(1).toObject().value(QLatin1String("max")).toBool(true), false);
    }

    void informaOsMonitoresComAAreaQueOsPaineisDeixamLivre()
    {
        carregar();
        const QJsonObject t = relato().value(QLatin1String("screens")).toArray().at(0).toObject();
        QCOMPARE(t.value(QLatin1String("w")).toInt(), 1920);
        QCOMPARE(t.value(QLatin1String("h")).toInt(), 1080);
        QCOMPARE(t.value(QLatin1String("ay")).toInt(), 44);
        QCOMPARE(t.value(QLatin1String("ah")).toInt(), 1036);
    }

    void dizONomeDeCadaMonitorEQualTemOMouse()
    {
        carregar(QStringLiteral(
            "tela.name = 'DP-1';"
            "workspace.screens = [tela, {name: 'HDMI-A-1', geometry: {x: 1920, y: 0, width: 1280, height: 1024}}];"
            "workspace.cursorPos = {x: 2000, y: 10}; workspace.cursorPosChanged = Sinal();"));
        const QJsonArray telas = relato().value(QLatin1String("screens")).toArray();
        QCOMPARE(telas.at(0).toObject().value(QLatin1String("name")).toString(), QStringLiteral("DP-1"));
        QCOMPARE(telas.at(1).toObject().value(QLatin1String("name")).toString(), QStringLiteral("HDMI-A-1"));
        QCOMPARE(relato().value(QLatin1String("mouse")).toString(), QStringLiteral("HDMI-A-1"));

        // Andar na mesma tela não chama a Ilha; passar para a outra, sim.
        const int antes = chamadas();
        js(QStringLiteral("workspace.cursorPos = {x: 2500, y: 500}; workspace.cursorPosChanged.emitir();"));
        QCOMPARE(chamadas(), antes);
        js(QStringLiteral("workspace.cursorPos = {x: 100, y: 500}; workspace.cursorPosChanged.emitir();"));
        QCOMPARE(chamadas(), antes + 1);
        QCOMPARE(relato().value(QLatin1String("mouse")).toString(), QStringLiteral("DP-1"));
    }

    void semOMouseNoKWinOMonitorDoMouseFicaVazio()
    {
        carregar();
        QCOMPARE(relato().value(QLatin1String("mouse")).toString(QStringLiteral("x")), QString());
    }

    void informaOAplicativoEmPrimeiroPlano()
    {
        carregar(QStringLiteral("janelas = [Janela({fullScreen: true})]; workspace.activeWindow = janelas[0];"));
        const QJsonObject a = relato().value(QLatin1String("active")).toObject();
        QCOMPARE(a.value(QLatin1String("app")).toString(), QStringLiteral("org.exemplo.app"));
        QCOMPARE(a.value(QLatin1String("title")).toString(), QStringLiteral("Título"));
        QCOMPARE(a.value(QLatin1String("w")).toInt(), 300);
        QCOMPARE(a.value(QLatin1String("full")).toBool(), true);
        QCOMPARE(a.value(QLatin1String("normal")).toBool(), true);
        QCOMPARE(a.value(QLatin1String("desk")).toBool(), false);
    }

    // O app em foco na pílula (issue 57): a área de trabalho, e um menu ou painel do Plasma que
    // não troca o app em foco.
    void marcaAAreaDeTrabalhoEOQueNaoEJanelaComum()
    {
        carregar(QStringLiteral("janelas = [Janela({normalWindow: false, desktopWindow: true})];"
                                "workspace.activeWindow = janelas[0];"));
        const QJsonObject a = relato().value(QLatin1String("active")).toObject();
        QCOMPARE(a.value(QLatin1String("normal")).toBool(), false);
        QCOMPARE(a.value(QLatin1String("desk")).toBool(), true);
    }

    void semArquivoDesktopOAplicativoEAClasseDaJanela()
    {
        carregar(QStringLiteral("janelas = [Janela({desktopFileName: '', resourceClass: 'xterm'})];"
                                "workspace.activeWindow = janelas[0];"));
        QCOMPARE(relato().value(QLatin1String("active")).toObject().value(QLatin1String("app")).toString(),
                 QStringLiteral("xterm"));
    }

    // Quem separa as janelas da própria Ilha é ela, pelo processo (kwin_window_state.cpp): o
    // script não sabe o pid dela, e o nome muda numa cópia renomeada.
    void informaOProcessoDaJanelaAtivaEDeCadaJanela()
    {
        carregar(QStringLiteral("janelas = [Janela({resourceClass: 'ilha-239e2c1', desktopFileName: ''})];"
                                "workspace.activeWindow = janelas[0];"));
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("pid")).toInt(), 4242);
        const QJsonObject a = relato().value(QLatin1String("active")).toObject();
        QCOMPARE(a.value(QLatin1String("app")).toString(), QStringLiteral("ilha-239e2c1"));
        QCOMPARE(a.value(QLatin1String("pid")).toInt(), 4242);
    }

    void informaDeNovoACadaMudancaDeUmaJanela_data()
    {
        QTest::addColumn<QString>("mudanca");
        QTest::newRow("moveu") << "janelas[0].frameGeometry = {x: 1, y: 2, width: 3, height: 4};"
                                  "janelas[0].frameGeometryChanged.emitir();";
        QTest::newRow("tela cheia") << "janelas[0].fullScreen = true; janelas[0].fullScreenChanged.emitir();";
        QTest::newRow("maximizou") << "janelas[0].maximizeMode = 3; janelas[0].maximizedChanged.emitir();";
        QTest::newRow("minimizou") << "janelas[0].minimized = true; janelas[0].minimizedChanged.emitir();";
        QTest::newRow("mudou de área") << "janelas[0].desktops = [{id: 'b'}]; janelas[0].desktopsChanged.emitir();";
        QTest::newRow("fechou") << "var f = janelas.pop(); workspace.windowRemoved.emitir(f);";
        QTest::newRow("outra ativa") << "workspace.activeWindow = janelas[0]; workspace.windowActivated.emitir(janelas[0]);";
        QTest::newRow("título da ativa") << "workspace.activeWindow = janelas[0]; workspace.windowActivated.emitir();"
                                            "chamadas = [chamadas[0]];"
                                            "janelas[0].caption = 'Outro'; janelas[0].captionChanged.emitir();";
        QTest::newRow("trocou de área de trabalho") << "workspace.currentDesktop = {id: 'b'};"
                                                       "janelas[0].desktops = [{id: 'a'}];"
                                                       "workspace.currentDesktopChanged.emitir();";
        QTest::newRow("monitores mudaram") << "workspace.screens = [tela, tela]; workspace.screensChanged.emitir();";
    }
    void informaDeNovoACadaMudancaDeUmaJanela()
    {
        QFETCH(QString, mudanca);
        carregar(QStringLiteral("janelas = [Janela({})];"));
        QCOMPARE(chamadas(), 1);
        const QJsonObject antes = relato();
        QVERIFY(!js(mudanca).isError());
        QCOMPARE(chamadas(), 2);
        QVERIFY(relato() != antes);
    }

    void acompanhaAJanelaQueAbreDepois()
    {
        carregar();
        QVERIFY(!js(QStringLiteral("janelas.push(Janela({})); workspace.windowAdded.emitir(janelas[0]);")).isError());
        QCOMPARE(chamadas(), 2);
        QCOMPARE(janelas().size(), 1);
        QVERIFY(!js(QStringLiteral("janelas[0].fullScreen = true; janelas[0].fullScreenChanged.emitir();")).isError());
        QCOMPARE(chamadas(), 3);
        QCOMPARE(janelas().at(0).toObject().value(QLatin1String("full")).toBool(), true);
    }

    // O mosaico do KWin (issue 86), no lugar do estado do komorebi: o relato do script e os pedidos
    // dele (mod: KomorebiState, 64612, e KomorebiMenuCommand, 64932).
    void semAApiDoMosaicoORelatoNaoTemMosaic()
    {
        carregar();
        QVERIFY(!relato().contains(QLatin1String("mosaic")));
        QCOMPARE(janelas().size(), 0);
    }

    void relataOMonitorComAsAreasDeTrabalhoEOQueTemJanelas()
    {
        carregar(QStringLiteral("comMosaico(); janelas = [Janela({desktops: [{id: 'a'}]}),"
                                "  Janela({desktops: [{id: 'b'}]}), Janela({desktops: [{id: 'b'}], minimized: true}),"
                                "  Janela({onAllDesktops: true, frameGeometry: {x: 2000, y: 0, width: 100, height: 100}})];"));
        const QJsonArray monitores = relato().value(QLatin1String("mosaic")).toArray();
        QCOMPARE(monitores.size(), 1);
        const QJsonObject m = monitores.at(0).toObject();
        QCOMPARE(m.value(QLatin1String("name")).toString(), QStringLiteral("DP-1"));
        QCOMPARE(m.value(QLatin1String("w")).toInt(), 1920);
        QCOMPARE(m.value(QLatin1String("desktop")).toString(), QStringLiteral("a"));
        QCOMPARE(m.value(QLatin1String("layout")).toString(), QString());
        QCOMPARE(m.value(QLatin1String("monocle")).toBool(true), false);
        const QJsonArray areas = m.value(QLatin1String("desktops")).toArray();
        QCOMPARE(areas.size(), 3);
        QCOMPARE(areas.at(0).toObject().value(QLatin1String("name")).toString(), QStringLiteral("Desktop 1"));
        // A primeira e a segunda têm janela neste monitor; a terceira não (a minimizada e a de
        // fora do monitor não contam).
        QCOMPARE(areas.at(0).toObject().value(QLatin1String("windows")).toBool(), true);
        QCOMPARE(areas.at(1).toObject().value(QLatin1String("windows")).toBool(), true);
        QCOMPARE(areas.at(2).toObject().value(QLatin1String("windows")).toBool(), false);
    }

    void aAreaSemJanelaNoMonitorFicaSemJanelas()
    {
        carregar(QStringLiteral("comMosaico(); janelas = [Janela({desktops: [{id: 'a'}]})];"));
        const QJsonArray areas = relato().value(QLatin1String("mosaic")).toArray().at(0).toObject().value(QLatin1String("desktops")).toArray();
        QCOMPARE(areas.at(0).toObject().value(QLatin1String("windows")).toBool(), true);
        QCOMPARE(areas.at(1).toObject().value(QLatin1String("windows")).toBool(), false);
        QCOMPARE(areas.at(2).toObject().value(QLatin1String("windows")).toBool(), false);
    }

    // Cada layout que a Ilha monta volta com o nome dele (mod: kKomorebiLayouts, 64743): o molde
    // de cada um é o desenho do ícone (DrawKomorebiIcon, 64868).
    void cadaLayoutMontadoSeLeComoEleMesmo_data()
    {
        QTest::addColumn<QString>("layout");
        for (const char *nome : {"Columns", "Rows", "Grid", "BSP", "VerticalStack", "HorizontalStack", "UltrawideVerticalStack",
                                 "RightMainVerticalStack"})
            QTest::newRow(nome) << nome;
    }
    void cadaLayoutMontadoSeLeComoEleMesmo()
    {
        QFETCH(QString, layout);
        carregar(QStringLiteral("comMosaico();"));
        js(QStringLiteral("perguntas[0](JSON.stringify([{op: 'mosaicLayout', screen: 'DP-1', layout: '%1'}]))").arg(layout));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), layout);
        // Trocar por outro limpa os blocos de antes.
        js(QStringLiteral("perguntas[1](JSON.stringify([{op: 'mosaicLayout', screen: 'DP-1', layout: 'Columns'}]))"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Columns"));
        QCOMPARE(js(QStringLiteral("tela.raiz.tiles.length")).toInt(), 3);
    }

    void osBlocosDeUmLayoutTemOFormatoDoMod()
    {
        carregar(QStringLiteral("comMosaico();"));
        // Grade: duas fileiras de duas (o ícone, 64877); BSP: cada metade dividida de novo (64881).
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Grid\"}]')"));
        QCOMPARE(js(QStringLiteral("JSON.stringify(forma(tela.raiz))")).toString(), QStringLiteral("[\"V\",[\"H\",1,1],[\"H\",1,1]]"));
        js(QStringLiteral("perguntas[1]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"BSP\"}]')"));
        QCOMPARE(js(QStringLiteral("JSON.stringify(forma(tela.raiz))")).toString(), QStringLiteral("[\"H\",1,[\"V\",1,[\"H\",1,1]]]"));
    }

    void blocosQueNaoSaoDeNenhumLayoutSaoPersonalizados()
    {
        // Três colunas, a primeira e a última cada uma dividida em duas: nenhum layout do mod.
        carregar(QStringLiteral("comMosaico(); tela.raiz.split(1); tela.raiz.tiles[1].split(1);"
                                "tela.raiz.tiles[0].split(2); tela.raiz.tiles[2].split(2);"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Custom"));
    }

    void desligarOMosaicoTiraOsBlocosELigarPoeOUltimoLayout()
    {
        carregar(QStringLiteral("comMosaico();"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Grid\"}]')"));
        js(QStringLiteral("perguntas[1]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":false}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QString());
        QCOMPARE(js(QStringLiteral("tela.raiz.tiles.length")).toInt(), 0);
        js(QStringLiteral("perguntas[2]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Grid"));
        // Ligar o que já está ligado, ou desligar o que já está, não muda nada.
        js(QStringLiteral("perguntas[3]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Grid"));
    }

    void ligarSemNadaGuardadoPoeColunas()
    {
        carregar(QStringLiteral("comMosaico();"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Columns"));
    }

    void iniciarEPararValemParaTodosOsMonitores()
    {
        carregar(QStringLiteral("var tela2 = {name: 'HDMI-1', geometry: {x: 1920, y: 0, width: 1280, height: 720}};"
                                "workspace.screens.push(tela2); comMosaico([tela, tela2]);"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicAll\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic.map(function (m) { return m.layout; }).join()")).toString(),
                 QStringLiteral("Columns,Columns"));
        js(QStringLiteral("perguntas[1]('[{\"op\":\"mosaicLayout\",\"screen\":\"HDMI-1\",\"layout\":\"Rows\"},{\"op\":\"mosaicAll\",\"on\":false}]')"));
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic.map(function (m) { return m.layout; }).join()")).toString(), QStringLiteral(","));
        // O que voltar é o que cada um tinha (recarregar: parar e iniciar).
        js(QStringLiteral("perguntas[2]('[{\"op\":\"mosaicAll\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic.map(function (m) { return m.layout; }).join()")).toString(),
                 QStringLiteral("Columns,Rows"));
    }

    void umLayoutPedidoParaUmMonitorQueNaoExisteNaoFazNada()
    {
        carregar(QStringLiteral("comMosaico();"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"nenhum\",\"layout\":\"Grid\"},"
                          "{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Desconhecido\"}]')"));
        QCOMPARE(js(QStringLiteral("tela.raiz.tiles.length")).toInt(), 0);
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 2);
    }

    // Mod: toggle-monocle (64947): a janela em foco do monitor toma-o, e outro pedido a devolve.
    void oMonocleMaximizaAJanelaEmFocoEDevolve()
    {
        carregar(QStringLiteral("comMosaico(); janelas = [Janela({caption: 'A'}), Janela({caption: 'B'})];"
                                "workspace.activeWindow = janelas[1];"));
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic[0].monocle")).toBool(), false);
        js(QStringLiteral("perguntas[0]('[{\"op\":\"monocle\",\"screen\":\"DP-1\"}]')"));
        QCOMPARE(js(QStringLiteral("janelas[1].maximizeMode")).toInt(), 3);
        QCOMPARE(js(QStringLiteral("janelas[0].maximizeMode")).toInt(), 0);
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic[0].monocle")).toBool(), true);
        js(QStringLiteral("perguntas[1]('[{\"op\":\"monocle\",\"screen\":\"DP-1\"}]')"));
        QCOMPARE(js(QStringLiteral("janelas[1].maximizeMode")).toInt(), 0);
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic[0].monocle")).toBool(), false);
    }

    void oMonocleSemFocoNoMonitorTomaAPrimeiraJanelaDele()
    {
        carregar(QStringLiteral("comMosaico(); janelas = [Janela({frameGeometry: {x: 3000, y: 0, width: 10, height: 10}}),"
                                "Janela({caption: 'B'})]; workspace.activeWindow = janelas[0];"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"monocle\",\"screen\":\"DP-1\"}]')"));
        QCOMPARE(js(QStringLiteral("janelas[1].maximizeMode")).toInt(), 3);
        QCOMPARE(js(QStringLiteral("janelas[0].maximizeMode")).toInt(), 0);
    }

    // Um nome que o KWin de verdade não tenha não derruba o relato das janelas (as de sempre), nem
    // um pedido que falha para o laço que o activate usa.
    void umNomeDoMosaicoQueFalhaNaoDerrubaORelatoDasJanelas()
    {
        carregar(QStringLiteral("workspace.desktops = []; workspace.rootTile = function () { throw new Error('não existe'); };"
                                "janelas = [Janela({})];"));
        QCOMPARE(janelas().size(), 1);
        QVERIFY(!relato().contains(QLatin1String("mosaic")));
    }

    void umPedidoQueFalhaNaoParaOLaco()
    {
        carregar(QStringLiteral("comMosaico(); workspace.rootTile = function () { throw new Error('não existe'); };"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Grid\"},{\"op\":\"mosaicAll\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("perguntas.length")).toInt(), 2);
    }

    // Antes do Plasma 6.8 o mosaico vem por tilingForScreen(tela).rootTile.
    void umKWinMaisAntigoDaOMosaicoPorTilingForScreen()
    {
        carregar(QStringLiteral("comMosaico(); workspace.rootTile = undefined;"
                                "workspace.tilingForScreen = function (t) { return {rootTile: t.raiz}; };"
                                "janelas = [Janela({})];"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Rows\"}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Rows"));
    }

    // O que o script guarda em memória (a forma de antes de desligar, o monocle) vai no relato e volta por
    // restore quando o script recarrega (a Ilha o guarda no meio).
    void aFormaGuardadaEOMonocleSobrevivemAUmScriptRecarregado()
    {
        const QString antes = QStringLiteral("comMosaico(); janelas = [Janela({caption: 'A'})]; workspace.activeWindow = janelas[0];");
        carregar(antes);
        QVERIFY(relato().value(QLatin1String("boot")).toBool());
        js(QStringLiteral("perguntas[0](JSON.stringify([{op: 'mosaicLayout', screen: 'DP-1', layout: 'Grid'},"
                          "{op: 'mosaicTiling', screen: 'DP-1', on: false}, {op: 'monocle', screen: 'DP-1'}]))"));
        QVERIFY(!relato().value(QLatin1String("boot")).toBool());
        const QJsonObject monitor = relato().value(QLatin1String("mosaic")).toArray().at(0).toObject();
        QVERIFY(monitor.value(QLatin1String("saved")).isArray());
        const QString id = monitor.value(QLatin1String("monoId")).toString();
        QVERIFY(!id.isEmpty());
        const QString saved = QString::fromUtf8(QJsonDocument(monitor.value(QLatin1String("saved")).toArray()).toJson(QJsonDocument::Compact));

        // O script novo começa sem nada; com restore, ligar põe o Grid e o monocle volta a valer.
        carregar(antes + QStringLiteral(" janelas[0].internalId = '%1'; janelas[0].setMaximize(true, true);").arg(id));
        QVERIFY(relato().value(QLatin1String("boot")).toBool());
        QVERIFY(!relato().value(QLatin1String("mosaic")).toArray().at(0).toObject().value(QLatin1String("saved")).isArray());
        js(QStringLiteral("perguntas[0](JSON.stringify([{op: 'restore', saved: {'DP-1': %1}, mono: {'DP-1': '%2'}},"
                          "{op: 'mosaicTiling', screen: 'DP-1', on: true}]))").arg(saved, id));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Grid"));
        QVERIFY(relato().value(QLatin1String("mosaic")).toArray().at(0).toObject().value(QLatin1String("monocle")).toBool());
    }

    // Um layout que o usuário desenhou no editor volta, na forma dele, depois de desligar e ligar (o
    // komorebi guarda o layout do mosaico desligado, 64944); sem os tamanhos.
    void umLayoutFeitoAMaoVoltaDepoisDeDesligarELigar()
    {
        carregar(QStringLiteral("comMosaico(); tela.raiz.split(1); tela.raiz.tiles[1].split(1);"
                                "tela.raiz.tiles[0].split(2); tela.raiz.tiles[2].split(2);"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Custom"));
        const QString antes = js(QStringLiteral("JSON.stringify(forma(tela.raiz))")).toString();
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":false}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QString());
        js(QStringLiteral("perguntas[1]('[{\"op\":\"mosaicTiling\",\"screen\":\"DP-1\",\"on\":true}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Custom"));
        QCOMPARE(js(QStringLiteral("JSON.stringify(forma(tela.raiz))")).toString(), antes);
    }

    // O relato do que a Ilha mesma pediu não espera um sinal do KWin: um KWin que não avise dos blocos
    // não deixa a pílula parada nem o botão "executando".
    void oRelatoDosPedidosNaoDependeDosSinaisDosBlocos()
    {
        carregar(QStringLiteral("semSinais = true; comMosaico();"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"mosaicLayout\",\"screen\":\"DP-1\",\"layout\":\"Grid\"}]')"));
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Grid"));
    }

    // Cada monitor com a área que o KWin mostra nele, se o KWin a dá por monitor.
    void aAreaMostradaEDoMonitorSeOKWinADaPorMonitor()
    {
        carregar(QStringLiteral("comMosaico(); workspace.currentDesktopForScreen = function (t) { return {id: 'c'}; };"
                                "workspace.currentDesktopChanged.emitir();"));
        QCOMPARE(js(QStringLiteral("JSON.parse(ultimo()).mosaic[0].desktop")).toString(), QStringLiteral("c"));
    }

    void umBlocoNovoNoEditorDoKWinPedeUmRelato()
    {
        carregar(QStringLiteral("comMosaico();"));
        const int antes = chamadas();
        js(QStringLiteral("tela.raiz.split(1);"));
        QVERIFY(chamadas() > antes);
        QCOMPARE(js(QStringLiteral("layoutDe(tela)")).toString(), QStringLiteral("Columns"));
        // Os blocos criados agora também são ouvidos: dividir um filho refaz o relato.
        const int depois = chamadas();
        js(QStringLiteral("tela.raiz.tiles[0].split(2);"));
        QVERIFY(chamadas() > depois);
    }

    // Os apps abertos, para a dock (decisão 0008): também os minimizados e os de outra área de trabalho;
    // fora o que a barra de tarefas não mostraria. A lista da ilha (`windows`) não muda com isso.
    void informaOsAppsAbertosTambemMinimizadosEDeOutraArea()
    {
        carregar(QStringLiteral(
            "janelas = [Janela({desktopFileName: 'org.kde.dolphin', resourceClass: 'dolphin', caption: 'Pasta'}),"
            "  Janela({minimized: true, demandsAttention: true}),"
            "  Janela({desktops: [{id: 'b'}]}),"
            "  Janela({skipTaskbar: true}),"
            "  Janela({normalWindow: false})];"));
        const QJsonArray apps = relato().value(QLatin1String("apps")).toArray();
        QCOMPARE(apps.size(), 3);
        const QJsonObject primeiro = apps.at(0).toObject();
        QCOMPARE(primeiro.value(QLatin1String("id")).toString(), QStringLiteral("{id1}"));
        QCOMPARE(primeiro.value(QLatin1String("app")).toString(), QStringLiteral("org.kde.dolphin"));
        QCOMPARE(primeiro.value(QLatin1String("cls")).toString(), QStringLiteral("dolphin"));
        QCOMPARE(primeiro.value(QLatin1String("title")).toString(), QStringLiteral("Pasta"));
        QCOMPARE(primeiro.value(QLatin1String("min")).toBool(true), false);
        QCOMPARE(primeiro.value(QLatin1String("att")).toBool(true), false);
        QCOMPARE(primeiro.value(QLatin1String("here")).toBool(), true);
        QCOMPARE(primeiro.value(QLatin1String("pid")).toInt(), 4242);
        QCOMPARE(apps.at(1).toObject().value(QLatin1String("min")).toBool(), true);
        QCOMPARE(apps.at(1).toObject().value(QLatin1String("att")).toBool(), true);
        QCOMPARE(apps.at(2).toObject().value(QLatin1String("here")).toBool(true), false);
        QCOMPARE(janelas().size(), 2); // a ilha continua vendo só as que estão à mostra aqui
    }

    void pedirAtencaoMandaUmRelatoNovo()
    {
        carregar(QStringLiteral("janelas = [Janela({demandsAttention: false, demandsAttentionChanged: Sinal()})];"));
        const int antes = chamadas();
        QVERIFY(!js(QStringLiteral("janelas[0].demandsAttention = true; janelas[0].demandsAttentionChanged.emitir();")).isError());
        QCOMPARE(chamadas(), antes + 1);
        QCOMPARE(relato().value(QLatin1String("apps")).toArray().at(0).toObject().value(QLatin1String("att")).toBool(), true);
    }

    void minimizeEClosePedemAoKWinSoParaJanelasDeAplicativo()
    {
        carregar(QStringLiteral("var fechadas = [];"
                                "janelas = [Janela({}), Janela({}), Janela({normalWindow: false})];"
                                "janelas.forEach(function (j) { j.closeWindow = function () { fechadas.push(j.internalId); }; });"));
        js(QStringLiteral("perguntas[0]('[{\"op\":\"minimize\",\"id\":\"{id1}\"},{\"op\":\"close\",\"id\":\"{id2}\"},"
                          "{\"op\":\"minimize\",\"id\":\"{id3}\"},{\"op\":\"close\",\"id\":\"{id3}\"}]')"));
        QCOMPARE(js(QStringLiteral("janelas[0].minimized")).toBool(), true);
        QCOMPARE(js(QStringLiteral("janelas[1].minimized")).toBool(), false);
        QCOMPARE(js(QStringLiteral("janelas[2].minimized")).toBool(), false);
        QCOMPARE(js(QStringLiteral("fechadas.join()")).toString(), QStringLiteral("{id2}"));
    }

    // O aviso da aba Dock (decisão 0008): só os painéis do Plasma, não os de outros programas nem a Ilha.
    void informaOsPaineisDoPlasma()
    {
        carregar(QStringLiteral("janelas = [Janela({})];"));
        QVERIFY(!relato().contains(QLatin1String("panels")));
        carregar(QStringLiteral(
            "janelas = [Janela({}),"
            "  Janela({normalWindow: false, dock: true, resourceClass: 'plasmashell', frameGeometry: {x: 0, y: 1036, width: 1920, height: 44}}),"
            "  Janela({normalWindow: false, dock: true, resourceClass: 'ilha', frameGeometry: {x: 800, y: 1000, width: 300, height: 60}}),"
            "  Janela({normalWindow: false, dock: false, resourceClass: 'plasmashell'})];"));
        const QJsonArray paineis = relato().value(QLatin1String("panels")).toArray();
        QCOMPARE(paineis.size(), 1);
        QCOMPARE(paineis.at(0).toObject().value(QLatin1String("y")).toInt(), 1036);
        QCOMPARE(paineis.at(0).toObject().value(QLatin1String("h")).toInt(), 44);
        QCOMPARE(janelas().size(), 1);
    }

    void naoRepeteUmRelatoIgualAoAnterior()
    {
        carregar(QStringLiteral("janelas = [Janela({})];"));
        QVERIFY(!js(QStringLiteral("janelas[0].frameGeometryChanged.emitir();")).isError());
        QCOMPARE(chamadas(), 1);
    }
};

ILHA_TEST_MAIN(TesteScriptDoKWin)
#include "teste_script_do_kwin.moc"
