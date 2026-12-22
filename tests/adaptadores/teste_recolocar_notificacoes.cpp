// O script que recoloca Notificações na bandeja (decisão 0007, emenda), o mesmo arquivo que o
// instalar.sh usa, rodado num motor JavaScript sobre painéis de mentira com a API de scripts do
// plasmashell (panels, widgetIds, widgetById, readConfig, writeConfig, desktopById, print).
// O plasmashell de verdade nunca é visto.
#include "apoio/teste.h"

#include <QFile>
#include <QJSEngine>

namespace {
// `configs` guarda "grupo/chave" -> valor de cada item; `escritas` anota o que foi escrito.
const char kPlasma[] = R"(
var printed = [], escritas = [];
function print(s) { printed.push(String(s)); }
function item(type, config) {
    return {type: type, currentConfigGroup: [], config: config,
            readConfig: function (k) { var v = this.config[this.currentConfigGroup.join("/") + "/" + k]; return v === undefined ? "" : v; },
            writeConfig: function (k, v) { escritas.push(v); this.config[this.currentConfigGroup.join("/") + "/" + k] = v; }};
}
var paineis = [], conteineres = {};
function panels() { return paineis; }
function desktopById(i) { return conteineres[i]; }
function painel(widgets) {
    return {widgetIds: Object.keys(widgets), widgetById: function (i) { var w = widgets[i]; if (w === "erro") throw new Error("x"); return w; }};
}
)";
} // namespace

class TesteRecolocarNotificacoes : public QObject {
    Q_OBJECT

    QString roda(const QString &montagem, QString *escrito = nullptr)
    {
        QFile arquivo(QStringLiteral(":/ilha/plasmashell/recolocar-notificacoes.js"));
        if (!arquivo.open(QIODevice::ReadOnly))
            return QStringLiteral("sem arquivo");
        QJSEngine motor;
        motor.evaluate(QString::fromUtf8(kPlasma) + montagem);
        const QJSValue r = motor.evaluate(QString::fromUtf8(arquivo.readAll()));
        if (r.isError())
            return QStringLiteral("erro: ") + r.toString();
        if (escrito)
            *escrito = motor.evaluate(QStringLiteral("escritas.join('|')")).toString();
        return motor.evaluate(QStringLiteral("printed.join('|')")).toString();
    }

private slots:
    void acrescentaQuandoFalta()
    {
        QString escrito;
        QCOMPARE(roda(QStringLiteral("paineis = [painel({1: item('org.kde.plasma.systemtray', {'General/extraItems': 'a.b,c.d'})})];"), &escrito),
                 QStringLiteral("posto"));
        QCOMPARE(escrito, QStringLiteral("a.b,c.d,org.kde.plasma.notifications"));
    }

    void jaEstandoNaoEscreve()
    {
        QString escrito;
        QCOMPARE(roda(QStringLiteral("paineis = [painel({1: item('org.kde.plasma.systemtray', {'General/extraItems': 'a.b, org.kde.plasma.notifications'})})];"),
                      &escrito),
                 QStringLiteral("ja"));
        QVERIFY(escrito.isEmpty());
    }

    void semBandejaOuSemListaNaoFazNada()
    {
        QString escrito;
        QCOMPARE(roda(QStringLiteral("paineis = [painel({1: item('org.kde.plasma.taskmanager', {})})];"), &escrito), QStringLiteral("sem-bandeja"));
        QCOMPARE(roda(QStringLiteral("paineis = [];"), &escrito), QStringLiteral("sem-bandeja"));
        // Sem lista escrita não dá para saber o padrão: não escreve.
        QCOMPARE(roda(QStringLiteral("paineis = [painel({1: item('org.kde.plasma.systemtray', {})})];"), &escrito), QStringLiteral("sem-bandeja"));
        QVERIFY(escrito.isEmpty());
    }

    void plasmaAntigoUsaOConteinerDaBandeja()
    {
        QString escrito;
        QCOMPARE(roda(QStringLiteral("conteineres = {7: item('x', {'General/extraItems': 'a.b'})};"
                                     "paineis = [painel({1: item('org.kde.plasma.systemtray', {'Configuration/SystrayContainmentId': '7'})})];"),
                      &escrito),
                 QStringLiteral("posto"));
        QCOMPARE(escrito, QStringLiteral("a.b,org.kde.plasma.notifications"));
    }

    void conteinerQueNaoExisteEMiniaplicativoComErroNaoQuebram()
    {
        QCOMPARE(roda(QStringLiteral("paineis = [painel({1: 'erro', 2: item('org.kde.plasma.systemtray', {'Configuration/SystrayContainmentId': '9'})})];")),
                 QStringLiteral("sem-bandeja"));
    }
};

ILHA_TEST_MAIN(TesteRecolocarNotificacoes)
#include "teste_recolocar_notificacoes.moc"
