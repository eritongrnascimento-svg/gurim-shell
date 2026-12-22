// Os painéis do Plasma que saem enquanto a dock está ligada (decisão 0009): o corte e a devolução
// dos grupos nos arquivos de configuração do Plasma, com arquivos temporários e um plasmashell de
// mentira que só anota. Nada aqui toca o Plasma de verdade.
#include "apoio/teste.h"
#include "fontes/plasma_panels.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

using namespace plasmapanels;

namespace {
// No formato do Plasma 6.8: uma área de trabalho (52), um painel (53) com dois widgets e a bandeja
// (62) com um widget dentro, e um grupo solto no fim.
const QString kApplets = QStringLiteral(R"([ActionPlugins][0]
RightButton;NoModifier=org.kde.contextmenu

[Containments][52]
lastScreen=0
plugin=org.kde.plasma.folder

[Containments][53]
formfactor=2
lastScreen=0
location=4
plugin=org.kde.panel

[Containments][53][Applets][54]
plugin=org.kde.plasma.kickoff

[Containments][53][Applets][62]
plugin=org.kde.plasma.systemtray

[Containments][53][Applets][62][Applets][63]
plugin=org.kde.plasma.volume

[Containments][53][General]
AppletOrder=54;62

[Containments][530]
plugin=org.kde.plasma.folder

[ScreenMapping]
itemsOnDisabledScreens=
)");
const QString kViews = QStringLiteral(R"([PlasmaViews][Panel 2]
floating=1

[PlasmaViews][Panel 53]
floating=1

[PlasmaViews][Panel 53][Defaults]
offset=0

[Updates]
performed=x
)");

QString le(const QString &caminho)
{
    QFile f(caminho);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}
void grava(const QString &caminho, const QString &texto)
{
    QFile f(caminho);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(texto.toUtf8());
}

struct Cena {
    QTemporaryDir pasta;
    Files arquivos;
    QStringList passos; // o que foi pedido ao plasmashell, na ordem
    bool para = true;
    Shell shell;
    Cena()
        : arquivos{pasta.filePath("appletsrc"), pasta.filePath("plasmashellrc"), pasta.filePath("ilha/painel")}
    {
        grava(arquivos.applets, kApplets);
        grava(arquivos.views, kViews);
        shell.stop = [this] {
            passos << QStringLiteral("para");
            return para;
        };
        shell.start = [this] { passos << QStringLiteral("inicia"); };
    }
};
}

class TestePaineisDoPlasma : public QObject {
    Q_OBJECT

private slots:
    void oCorteLevaOPainelComTudoDentroESoEle()
    {
        const Cut corte = cutPanels(kApplets, {53});
        QVERIFY(corte.taken.startsWith(QStringLiteral("[Containments][53]\n")));
        QVERIFY(corte.taken.contains(QStringLiteral("[Containments][53][Applets][62][Applets][63]")));
        QVERIFY(corte.taken.contains(QStringLiteral("AppletOrder=54;62")));
        QVERIFY(!corte.taken.contains(QStringLiteral("[Containments][530]"))); // 530 não é 53
        QVERIFY(!corte.rest.contains(QStringLiteral("[Containments][53]")));
        QVERIFY(corte.rest.contains(QStringLiteral("[Containments][52]")) && corte.rest.contains(QStringLiteral("[Containments][530]")));
        QVERIFY(corte.rest.contains(QStringLiteral("[ScreenMapping]")));
        // Nada se perde: os dois pedaços têm todas as linhas.
        QCOMPARE(corte.rest.size() + corte.taken.size(), kApplets.size());
        QCOMPARE(panelIds(corte.taken), QList<int>{53});

        const Cut molduras = cutViews(kViews, {53});
        QVERIFY(molduras.taken.contains(QStringLiteral("[PlasmaViews][Panel 53][Defaults]")));
        QVERIFY(molduras.rest.contains(QStringLiteral("[PlasmaViews][Panel 2]")) && molduras.rest.contains(QStringLiteral("[Updates]")));
        QVERIFY(!molduras.rest.contains(QStringLiteral("Panel 53")));
    }

    void osNumerosEmUsoSaoOsDosPaineisEOsDosWidgets()
    {
        QList<int> ids = idsIn(kApplets);
        std::sort(ids.begin(), ids.end());
        QCOMPARE(ids, (QList<int>{52, 53, 54, 62, 63, 530})); // [ActionPlugins][0] não conta
    }

    void todosOsPaineisQueOPlasmashellRelata()
    {
        QCOMPARE(reportedPanels(QStringLiteral("53\n54\n60\n")), (QList<int>{53, 54, 60}));
        QVERIFY(reportedPanels(QStringLiteral("erro qualquer")).isEmpty());
        QVERIFY(reportedPanels(QString()).isEmpty());
    }

    void doisPaineisSaemJuntosEVoltamIguais()
    {
        Cena c;
        const QString segundo = QStringLiteral("\n[Containments][70]\nlocation=3\nplugin=org.kde.panel\n\n[Containments][70][Applets][71]\nplugin=org.kde.plasma.pager\n");
        grava(c.arquivos.applets, kApplets + segundo);
        QVERIFY(hide(c.arquivos, {53, 70}, c.shell));
        QVERIFY(!le(c.arquivos.applets).contains(QStringLiteral("org.kde.panel")));
        QVERIFY(restore(c.arquivos, c.shell));
        QVERIFY(!hidden(c.arquivos));
        const QString depois = le(c.arquivos.applets);
        QCOMPARE(cutPanels(depois, {53}).taken.trimmed(), cutPanels(kApplets, {53}).taken.trimmed());
        QCOMPARE(cutPanels(depois, {70}).taken.trimmed(), segundo.trimmed());
    }

    void tirarGuardaAntesECortaDepoisComOPlasmashellParado()
    {
        Cena c;
        QVERIFY(!hidden(c.arquivos));
        QVERIFY(hide(c.arquivos, {53}, c.shell));
        QCOMPARE(c.passos, (QStringList{QStringLiteral("para"), QStringLiteral("inicia")}));
        QVERIFY(hidden(c.arquivos));
        QVERIFY(!le(c.arquivos.applets).contains(QStringLiteral("[Containments][53]")));
        QVERIFY(!le(c.arquivos.views).contains(QStringLiteral("Panel 53")));
        QVERIFY(le(c.arquivos.backup + QStringLiteral("/applets")).contains(QStringLiteral("plugin=org.kde.panel")));
        // De novo: o guardado nunca é regravado, e o plasmashell nem é parado.
        const QString guardado = le(c.arquivos.backup + QStringLiteral("/applets"));
        QVERIFY(hide(c.arquivos, {52}, c.shell));
        QCOMPARE(c.passos.size(), 2);
        QCOMPARE(le(c.arquivos.backup + QStringLiteral("/applets")), guardado);
        QVERIFY(le(c.arquivos.applets).contains(QStringLiteral("[Containments][52]")));
    }

    void semOPainelNoArquivoOuSemPararNadaSaiEOPlasmashellVolta()
    {
        Cena c;
        QVERIFY(!hide(c.arquivos, {99}, c.shell));
        QVERIFY(!hidden(c.arquivos));
        QCOMPARE(le(c.arquivos.applets), kApplets);
        QCOMPARE(c.passos.last(), QStringLiteral("inicia"));

        c.para = false;
        QVERIFY(!hide(c.arquivos, {53}, c.shell));
        QVERIFY(!hidden(c.arquivos));
        QCOMPARE(le(c.arquivos.applets), kApplets);
        QCOMPARE(c.passos.last(), QStringLiteral("inicia"));
    }

    void comABandejaEmGrupoAParteNadaSai()
    {
        Cena c;
        grava(c.arquivos.applets, QString(kApplets).replace(QStringLiteral("plugin=org.kde.plasma.systemtray"),
                                                            QStringLiteral("plugin=org.kde.plasma.systemtray\nSystrayContainmentId=530")));
        QVERIFY(!hide(c.arquivos, {53}, c.shell));
        QVERIFY(!hidden(c.arquivos));
        QVERIFY(le(c.arquivos.applets).contains(QStringLiteral("[Containments][53]")));
    }

    void devolverPoeOPainelDeVoltaIgual()
    {
        Cena c;
        QVERIFY(hide(c.arquivos, {53}, c.shell));
        c.passos.clear();
        QVERIFY(restore(c.arquivos, c.shell));
        QCOMPARE(c.passos, (QStringList{QStringLiteral("para"), QStringLiteral("inicia")}));
        QVERIFY(!hidden(c.arquivos));
        // Os mesmos grupos, com o mesmo conteúdo (a ordem dos grupos não importa ao Plasma).
        QCOMPARE(cutPanels(le(c.arquivos.applets), {53}).taken.trimmed(), cutPanels(kApplets, {53}).taken.trimmed());
        QCOMPARE(cutPanels(le(c.arquivos.applets), {53}).rest.trimmed(), cutPanels(kApplets, {53}).rest.trimmed());
        QCOMPARE(cutViews(le(c.arquivos.views), {53}).taken.trimmed(), cutViews(kViews, {53}).taken.trimmed());
        // Sem guardado, devolver não para o plasmashell.
        c.passos.clear();
        QVERIFY(restore(c.arquivos, c.shell));
        QVERIFY(c.passos.isEmpty());
    }

    void seOPainelNaoChegouASairOGuardadoSoEApagado()
    {
        Cena c;
        QVERIFY(hide(c.arquivos, {53}, c.shell));
        grava(c.arquivos.applets, kApplets); // o Plasma regravou o arquivo com o painel
        QVERIFY(restore(c.arquivos, c.shell));
        QVERIFY(!hidden(c.arquivos));
        QCOMPARE(le(c.arquivos.applets), kApplets);
    }

    void seOsNumerosForamDadosAOutroOPainelVoltaComNumerosNovos()
    {
        Cena c;
        QVERIFY(hide(c.arquivos, {53}, c.shell));
        // Na falta do painel o usuário criou outro: o Plasma deu a ele o 53 e ao widget dele o 54.
        const QString novo = QStringLiteral("\n[Containments][53]\nlocation=3\nplugin=org.kde.panel\n\n[Containments][53][Applets][54]\nplugin=org.kde.plasma.digitalclock\n");
        grava(c.arquivos.applets, le(c.arquivos.applets) + novo);
        grava(c.arquivos.views, le(c.arquivos.views) + QStringLiteral("\n[PlasmaViews][Panel 53]\nfloating=0\n"));
        QVERIFY(restore(c.arquivos, c.shell));
        const QString agora = le(c.arquivos.applets);
        // O painel novo fica como está; o antigo volta com números acima de todos (530 é o maior).
        QVERIFY(agora.contains(QStringLiteral("[Containments][53]\nlocation=3")));
        QVERIFY(agora.contains(QStringLiteral("[Containments][531]\nformfactor=2")));
        QVERIFY(agora.contains(QStringLiteral("[Containments][531][Applets][532]\nplugin=org.kde.plasma.kickoff")));
        QVERIFY(agora.contains(QStringLiteral("[Containments][531][Applets][533][Applets][534]\nplugin=org.kde.plasma.volume")));
        QVERIFY(agora.contains(QStringLiteral("AppletOrder=532;533")));
        QVERIFY(le(c.arquivos.views).contains(QStringLiteral("[PlasmaViews][Panel 531][Defaults]\noffset=0")));
        QVERIFY(le(c.arquivos.views).contains(QStringLiteral("[PlasmaViews][Panel 53]\nfloating=0")));
        // Nenhum número repetido entre painéis e widgets diferentes.
        QCOMPARE(agora.count(QStringLiteral("[Applets][54]\n")), 1);
    }

    void seNaoDeuParaPararNadaEDevolvidoEOGuardadoFica()
    {
        Cena c;
        QVERIFY(hide(c.arquivos, {53}, c.shell));
        c.para = false;
        QVERIFY(!restore(c.arquivos, c.shell));
        QVERIFY(hidden(c.arquivos));
        QCOMPARE(c.passos.last(), QStringLiteral("inicia"));
    }
};

ILHA_TEST_MAIN(TestePaineisDoPlasma)
#include "teste_paineis_do_plasma.moc"
