// O papel de parede pelo plasmashell (mod: SetMonitorWallpaper e o IDesktopWallpaper lido antes,
// 72683-72725) contra um plasmashell simulado no barramento privado: o script recebido roda num
// motor JavaScript com as funções do roteiro do Plasma (desktopsForActivity, screenGeometry,
// readConfig, writeConfig, print) sobre áreas de trabalho de mentira. Nenhum papel de parede de
// verdade muda: o plasmashell da sessão nem é visto.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "aplicativo/wallpaper_change.h"
#include "fontes/plasma_wallpaper.h"

#include <QImage>
#include <QJSEngine>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
// Duas telas lado a lado; a atividade atual tem uma área de trabalho em cada, a outra atividade
// uma na segunda. A primeira já com o modo e a cor do usuário.
const char kRoteiro[] = R"(
var printed = [];
function print(s) { printed.push(String(s)); }
function currentActivity() { return "atual"; }
var screens = [{x: 0, y: 0, width: 1920, height: 1080}, {x: 1920, y: 0, width: 1280, height: 1024}];
function screenGeometry(i) { return screens[i]; }
function desktop(screen, activity) {
    return {screen: screen, activity: activity, wallpaperPlugin: "org.kde.slideshow", currentConfigGroup: [], config: {},
            readConfig: function (k, d) { var v = this.config[this.currentConfigGroup.join("/") + "/" + k]; return v === undefined ? d : v; },
            writeConfig: function (k, v) { this.config[this.currentConfigGroup.join("/") + "/" + k] = v; }};
}
var desktops = [desktop(0, "atual"), desktop(1, "atual"), desktop(1, "outra")];
desktops[0].config["Wallpaper/org.kde.image/General/FillMode"] = 1;
desktops[0].config["Wallpaper/org.kde.image/General/Color"] = "10,20,30";
function desktopsForActivity(a) { return desktops.filter(function (d) { return d.activity == a; }); }
)";

struct FakePlasmashell : FakeDbusService {
    QJSEngine motor;
    bool responde = true;
    // Chamado a cada roteiro recebido, antes de rodá-lo.
    std::function<void()> aoReceber;
    FakePlasmashell()
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("plasmashell")),
                          QStringLiteral("org.kde.plasmashell"))
    {
        motor.evaluate(QString::fromUtf8(kRoteiro));
        methods[QStringLiteral("org.kde.PlasmaShell.evaluateScript")] = [this](const QDBusMessage &m) {
            if (aoReceber)
                aoReceber();
            if (!responde)
                return m.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"), QStringLiteral("Widgets are locked"));
            motor.evaluate(QStringLiteral("printed = [];"));
            const QJSValue resultado = motor.evaluate(m.arguments().value(0).toString());
            if (resultado.isError())
                return m.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"), resultado.toString());
            return m.createReply(motor.evaluate(QStringLiteral("printed.join('\\n')")).toString());
        };
    }
    // O que a área de trabalho `i` tem: "plugin imagem".
    QString area(int i)
    {
        return motor.evaluate(QStringLiteral("desktops[%1].wallpaperPlugin + ' ' + desktops[%1].config['Wallpaper/org.kde.image/General/Image']").arg(i))
            .toString();
    }
};

const QRect kPrimeira(0, 0, 1920, 1080);
const QRect kSegunda(1920, 0, 1280, 1024);
} // namespace

class TestePapelDeParedeDoPlasma : public QObject {
    Q_OBJECT
private slots:
    // Mod 72716-72725: como o sistema põe a imagem e a cor em volta; sem nada guardado, os
    // padrões do org.kde.image.
    void leOModoEACorDaTela()
    {
        FakePlasmashell plasma;
        PlasmaWallpaper papel(QDBusConnection::sessionBus());
        PlasmaWallpaper::Look visto;
        bool veio = false;
        papel.readLook(kPrimeira, [&](const PlasmaWallpaper::Look &look) { visto = look, veio = true; });
        QTRY_VERIFY(veio);
        QCOMPARE(visto.fillMode, 1);
        QCOMPARE(visto.color, QColor(10, 20, 30));
        veio = false;
        papel.readLook(kSegunda, [&](const PlasmaWallpaper::Look &look) { visto = look, veio = true; });
        QTRY_VERIFY(veio);
        QCOMPARE(visto.fillMode, 2);
        QCOMPARE(visto.color, QColor(Qt::white));
    }

    // Mod: SetMonitorWallpaper (72683-72708): só a área de trabalho daquela tela (aqui, na
    // atividade atual), como imagem; numa tela que o Plasma não conhece, todas.
    void trocaSoADaTela()
    {
        FakePlasmashell plasma;
        PlasmaWallpaper papel(QDBusConnection::sessionBus());
        bool feito = false;
        papel.set(kSegunda, QStringLiteral("/fotos/praia 1.jpg"), [&] { feito = true; });
        QTRY_VERIFY(feito);
        QCOMPARE(plasma.area(1), QStringLiteral("org.kde.image file:///fotos/praia 1.jpg"));
        QCOMPARE(plasma.area(0), QStringLiteral("org.kde.slideshow undefined"));
        QCOMPARE(plasma.area(2), QStringLiteral("org.kde.slideshow undefined"));
        feito = false;
        papel.set(QRect(0, 0, 800, 600), QStringLiteral("/fotos/b.png"), [&] { feito = true; });
        QTRY_VERIFY(feito);
        QCOMPARE(plasma.area(0), QStringLiteral("org.kde.image file:///fotos/b.png"));
        QCOMPARE(plasma.area(1), QStringLiteral("org.kde.image file:///fotos/b.png"));
        QCOMPARE(plasma.area(2), QStringLiteral("org.kde.slideshow undefined"));
    }

    // O caminho vira código dentro do plasmashell: aspas, barras e quebras de linha ficam texto.
    void oCaminhoNaoViraCodigo()
    {
        FakePlasmashell plasma;
        PlasmaWallpaper papel(QDBusConnection::sessionBus());
        bool feito = false;
        const QString estranho = QStringLiteral("/fotos/a\"); desktops = []; (\"\\b\n'c.jpg");
        papel.set(kPrimeira, estranho, [&] { feito = true; });
        QTRY_VERIFY(feito);
        QCOMPARE(plasma.area(0), QStringLiteral("org.kde.image ") + QUrl::fromLocalFile(estranho).toString());
        QCOMPARE(plasma.motor.evaluate(QStringLiteral("desktops.length")).toInt(), 3);
    }

    // Mod 72737-72943: lido o modo e a cor, a imagem chega na superfície (só depois de lida), o
    // papel de parede troca embaixo dela já coberto, e ela some; então a próxima troca pode vir.
    void aTransicaoCobreTrocaESome()
    {
        FakePlasmashell plasma;
        PlasmaWallpaper papel(QDBusConnection::sessionBus());
        QTemporaryDir pasta;
        const QString foto = pasta.filePath(QStringLiteral("foto.png"));
        QImage(64, 48, QImage::Format_RGB32).save(foto);
        QQuickView superficie;
        loadWallpaperSurface(superficie);
        QCOMPARE(superficie.status(), QQuickView::Ready);
        superficie.resize(320, 200);
        QStringList visto;
        plasma.aoReceber = [&] { visto << (superficie.isVisible() ? QStringLiteral("coberta") : QStringLiteral("descoberta")); };
        bool feito = false;
        QSignalSpy estados(superficie.rootObject(), SIGNAL(estadoChanged()));
        changeWallpaper(superficie, papel, kPrimeira, foto, 0, QPointF(10, 10), 0.2, [&] { feito = true; }, 100);
        QTRY_VERIFY(superficie.isVisible());
        QObject *raiz = superficie.rootObject();
        QCOMPARE(raiz->property("modo").toInt(), 1);
        QCOMPARE(raiz->property("fundo").value<QColor>(), QColor(10, 20, 30));
        QCOMPARE(plasma.area(0), QStringLiteral("org.kde.slideshow undefined"));
        QTRY_VERIFY(feito);
        QCOMPARE(plasma.area(0), QStringLiteral("org.kde.image ") + QUrl::fromLocalFile(foto).toString());
        QCOMPARE(visto, (QStringList{"descoberta", "coberta"})); // lê sem ela; troca com ela na tela
        QVERIFY(!superficie.isVisible());
        QCOMPARE(raiz->property("t").toDouble(), 1.0);
        // Lida uma vez só, já no tamanho da tela: "pronta" e, no fim, de volta a "lendo" sem ela.
        QCOMPARE(estados.count(), 2);

        // Sem animações (mod: AnimationSeconds 0, 72737), ou sem a imagem (72744): só a troca.
        for (const QString &qual : {foto, pasta.filePath(QStringLiteral("sumiu.png"))}) {
            visto.clear();
            feito = false;
            changeWallpaper(superficie, papel, kSegunda, qual, 1, QPointF(), qual == foto ? 0 : 0.2, [&] { feito = true; }, 100);
            QTRY_VERIFY(feito);
            QCOMPARE(visto, (QStringList{"descoberta", "descoberta"}));
            QCOMPARE(plasma.area(1), QStringLiteral("org.kde.image ") + QUrl::fromLocalFile(qual).toString());
        }
    }

    // Decisão 0002: sem o plasmashell, indisponível (as opções esmaecem); a resposta sempre vem,
    // mesmo com erro, para a ilha não ficar esperando.
    void semOPlasmashell()
    {
        PlasmaWallpaper papel(QDBusConnection::sessionBus());
        QTest::qWait(100);
        QVERIFY(!papel.available());
        bool veio = false, feito = false;
        papel.readLook(kPrimeira, [&](const PlasmaWallpaper::Look &look) { veio = look.fillMode == 2; });
        papel.set(kPrimeira, QStringLiteral("/a.jpg"), [&] { feito = true; });
        QTRY_VERIFY(veio && feito);
        {
            FakePlasmashell plasma;
            QTRY_VERIFY(papel.available());
            plasma.responde = false;
            feito = false;
            papel.set(kPrimeira, QStringLiteral("/a.jpg"), [&] { feito = true; });
            QTRY_VERIFY(feito);
            QCOMPARE(plasma.area(0), QStringLiteral("org.kde.slideshow undefined"));
        }
        QTRY_VERIFY(!papel.available());
    }
};

ILHA_DBUS_TEST_MAIN(TestePapelDeParedeDoPlasma)
#include "teste_papel_de_parede_do_plasma.moc"
