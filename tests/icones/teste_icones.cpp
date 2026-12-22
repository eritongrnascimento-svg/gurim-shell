// O módulo Ícones pela sua interface: de um nome sai uma imagem, conforme o pacote, a
// pasta do usuário e as trocas de cada ícone. Tudo em pastas temporárias; os pacotes
// online vêm de um servidor HTTP local (servidor_de_pacotes.h), nunca da rede.
#include "aplicativo/icons_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "icones/icon_resolver.h"
#include "servidor_de_pacotes.h"

#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QPainter>
#include <QSignalSpy>
#include <QTemporaryDir>

// O pacote Emoji desenha com a "Noto Color Emoji" (emojiFont em icon_resolver.cpp); sem ela
// quase nenhum emoji tem desenho e o pacote cai no embutido.
#define PULA_SEM_FONTE_DE_EMOJI() \
    do { \
        if (!QFontDatabase::hasFamily(QStringLiteral("Noto Color Emoji"))) \
            QSKIP("sem a fonte Noto Color Emoji (Debian/Ubuntu: fonts-noto-color-emoji)"); \
    } while (false)

static const QColor kAzul(0x0A, 0x85, 0xFF);

// Quantos pixels têm tinta, e se todos os que têm são da cor dada.
static int tinta(const QImage &imagem, const QColor &cor = QColor(), bool *soACor = nullptr)
{
    int n = 0;
    if (soACor)
        *soACor = true;
    for (int y = 0; y < imagem.height(); ++y)
        for (int x = 0; x < imagem.width(); ++x) {
            const QColor p = imagem.pixelColor(x, y);
            if (p.alpha() < 200)
                continue;
            ++n;
            if (soACor && (qAbs(p.red() - cor.red()) > 3 || qAbs(p.green() - cor.green()) > 3
                           || qAbs(p.blue() - cor.blue()) > 3))
                *soACor = false;
        }
    return n;
}

// A tinta é um quadrado quase sem falhas: um ladrilho, sem forma nenhuma dentro.
static bool ladrilho(const QImage &imagem)
{
    int n = 0, x0 = imagem.width(), y0 = imagem.height(), x1 = -1, y1 = -1;
    for (int y = 0; y < imagem.height(); ++y)
        for (int x = 0; x < imagem.width(); ++x)
            if (imagem.pixelColor(x, y).alpha() >= 128) {
                ++n;
                x0 = qMin(x0, x), y0 = qMin(y0, y), x1 = qMax(x1, x), y1 = qMax(y1, y);
            }
    const int w = x1 - x0 + 1, h = y1 - y0 + 1;
    return n > 0 && qMin(w, h) >= 0.9 * qMax(w, h) && n >= 0.97 * w * h;
}

// Um quadrado cheio de uma cor, gravado como PNG.
static void gravaQuadrado(const QString &arquivo, const QColor &cor)
{
    QImage imagem(32, 32, QImage::Format_ARGB32);
    imagem.fill(cor);
    QVERIFY(imagem.save(arquivo));
}

static const char kSvgCheio[] =
    "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
    "<rect width=\"24\" height=\"24\"/></svg>";

class TesteIcones : public QObject {
    Q_OBJECT

    static QVariantMap pacote(const IconResolver &icones, int valor)
    {
        for (const QVariant &p : icones.packs())
            if (p.toMap().value(QStringLiteral("value")).toInt() == valor)
                return p.toMap();
        return {};
    }
    static QVariantMap icone(const IconResolver &icones, const QString &grupo, const QString &nome)
    {
        for (const QVariant &i : icones.icons(grupo))
            if (i.toMap().value(QStringLiteral("name")).toString() == nome)
                return i.toMap();
        return {};
    }

private slots:
    void os217IconesDoModTemImagemNoPacoteEmbutido()
    {
        IconResolver icones;
        const QHash<QString, int> esperado{{"Status", 59}, {"Media", 11}, {"Controls", 31},
                                           {"Pill", 24}, {"Buttons", 67}, {"Other", 25}};
        QCOMPARE(icones.groups().size(), 6);
        int total = 0;
        for (const QString &grupo : icones.groups()) {
            const QVariantList lista = icones.icons(grupo);
            QCOMPARE(lista.size(), esperado.value(grupo));
            for (const QVariant &i : lista) {
                const QString nome = i.toMap().value("name").toString();
                bool soAzul = false;
                const QImage imagem = icones.image(nome, 24, kAzul);
                QCOMPARE(imagem.size(), QSize(24, 24));
                QVERIFY2(tinta(imagem, kAzul, &soAzul) > 0, qPrintable(nome));
                QVERIFY2(soAzul, qPrintable(nome));
                ++total;
            }
        }
        QCOMPARE(total, 217);
    }

    void oIconeAtendePorNomeCodigoEConstanteDoMod()
    {
        IconResolver icones;
        const QImage porNome = icones.image("pin", 30, Qt::white);
        QVERIFY(tinta(porNome) > 0);
        QCOMPARE(icones.image("E718", 30, Qt::white), porNome);
        QCOMPARE(icones.image("0xE718", 30, Qt::white), porNome);
        QCOMPARE(icones.image("kGlyphPin", 30, Qt::white), porNome);
        QVERIFY(icones.image("wifi", 30, Qt::white) != porNome);
        // O que as Configurações desenham e não está entre os 217.
        QVERIFY(tinta(icones.image("0xE8A1", 30, Qt::white)) > 0);
        QVERIFY(icones.image("nao-existe", 30, Qt::white).isNull());
    }

    void aListaDePacotesTemOrigemELicenca()
    {
        IconResolver icones;
        const QVariantList pacotes = icones.packs();
        QStringList tipos;
        for (const QVariant &p : pacotes)
            tipos << p.toMap().value("kind").toString();
        QCOMPARE(tipos, QStringList({"embedded", "emoji", "online", "online", "online", "online",
                                     "online", "online", "online", "online", "folder"}));
        QCOMPARE(pacotes.first().toMap().value("name").toString(), QStringLiteral("Fluent (embutido)"));
        QCOMPARE(pacotes.first().toMap().value("detail").toString(), QStringLiteral("Microsoft · MIT · 217/217"));
        QVERIFY(pacotes.first().toMap().value("chosen").toBool());
        QCOMPARE(pacote(icones, 8).value("name").toString(), QStringLiteral("Material (online)"));
        QCOMPARE(pacote(icones, 8).value("detail").toString(), QStringLiteral("Google · Apache 2.0 · 217/217"));
        QCOMPARE(pacote(icones, 5).value("detail").toString(), QStringLiteral("Lucide · ISC · 217/217"));
        QCOMPARE(pacote(icones, 12).value("name").toString(), QStringLiteral("Sua pasta…"));
    }

    void aPastaDoUsuarioDaAImagemEOQueFaltaVemDoEmbutido()
    {
        QTemporaryDir pasta;
        gravaQuadrado(pasta.filePath("WiFi.png"), Qt::red);
        IconResolver icones;
        const QImage embutido = icones.image("wifi", 24, kAzul);
        const QImage sino = icones.image("bell", 24, kAzul);
        icones.setFolder(pasta.path());
        // A pasta só vale como pacote escolhido.
        QCOMPARE(icones.image("wifi", 24, kAzul), embutido);
        icones.setPack(IconResolver::Folder);

        // "Como a ilha": só a forma da imagem, na cor da ilha.
        bool soAzul = false;
        QCOMPARE(tinta(icones.image("wifi", 24, kAzul), kAzul, &soAzul), 24 * 24);
        QVERIFY(soAzul);
        QCOMPARE(icones.image("bell", 24, kAzul), sino);
        QCOMPARE(icone(icones, "Status", "wifi").value("origin").toString(), QStringLiteral("pack"));
        QCOMPARE(icone(icones, "Status", "bell").value("origin").toString(), QStringLiteral("embedded"));

        // "As próprias": a imagem como ela é.
        icones.setOwnColors(true);
        bool soVermelho = false;
        QCOMPARE(tinta(icones.image("wifi", 24, kAzul), Qt::red, &soVermelho), 24 * 24);
        QVERIFY(soVermelho);
    }

    void umaMudancaNaPastaApareceSemReiniciar()
    {
        QTemporaryDir pasta;
        IconResolver icones;
        icones.setFolder(pasta.path());
        icones.setPack(IconResolver::Folder);
        const QImage antes = icones.image("bell", 24, kAzul);
        const QString endereco = icones.source("bell", kAzul);
        QSignalSpy mudou(&icones, &IconResolver::changed);

        // Também pelo código do ícone (mod: IconGlyphFromName).
        gravaQuadrado(pasta.filePath("ea8f.png"), Qt::red);
        QTRY_VERIFY(icones.image("bell", 24, kAzul) != antes);
        QVERIFY(mudou.count() > 0);
        QVERIFY(icones.source("bell", kAzul) != endereco);

        QVERIFY(QFile::remove(pasta.filePath("ea8f.png")));
        QTRY_COMPARE(icones.image("bell", 24, kAzul), antes);
    }

    void salvarOsIconesGravaTodosComONomeSemTrocarOsDoUsuario()
    {
        QTemporaryDir pasta;
        gravaQuadrado(pasta.filePath("wifi.png"), Qt::red);
        IconResolver icones;
        QCOMPARE(icones.saveIcons(), -1); // sem pasta escolhida
        icones.setFolder(pasta.path());
        icones.setPack(IconResolver::Folder);
        icones.setOwnColors(true);

        QCOMPARE(icones.saveIcons(), 216);
        QCOMPARE(QDir(pasta.path()).entryList(QDir::Files).size(), 217);
        QVERIFY(QFile::exists(pasta.filePath("battery-5.svg")));
        QVERIFY(!QFile::exists(pasta.filePath("wifi.svg")));
        bool soVermelho = false;
        QVERIFY(tinta(icones.image("wifi", 24, kAzul), Qt::red, &soVermelho) > 0);
        QVERIFY(soVermelho);
        QVERIFY(tinta(icones.image("battery-5", 24, kAzul)) > 0);
        QCOMPARE(icones.saveIcons(), 0);
    }

    void umIconePodeTerImagemECorPropriasEVoltarAoDoPacote()
    {
        QTemporaryDir pasta;
        gravaQuadrado(pasta.filePath("minha.png"), Qt::red);
        IconResolver icones;
        const QImage doPacote = icones.image("bell", 24, kAzul);
        QSignalSpy guardado(&icones, &IconResolver::overridesChanged);

        icones.setColor("bell", Qt::green);
        bool soVerde = false;
        QVERIFY(tinta(icones.image("bell", 24, kAzul), Qt::green, &soVerde) > 0);
        QVERIFY(soVerde);
        QVERIFY(!icones.hasPictures());

        icones.setPicture("bell", QUrl::fromLocalFile(pasta.filePath("minha.png")));
        QVERIFY(icones.hasPictures());
        // A forma da imagem própria, na cor própria.
        QCOMPARE(tinta(icones.image("bell", 24, kAzul), Qt::green, &soVerde), 24 * 24);
        QVERIFY(soVerde);
        QCOMPARE(icone(icones, "Status", "bell").value("origin").toString(), QStringLiteral("picture"));
        QCOMPARE(icone(icones, "Status", "bell").value("color").toString(), QStringLiteral("#00ff00"));

        // Guardado como no mod, e lido de volta por outro.
        QCOMPARE(guardado.last().first().toString(),
                 QStringLiteral("EA8F|%1\nEA8F|#00FF00\n").arg(pasta.filePath("minha.png")));
        IconResolver outro;
        outro.setOverrides(icones.overrides());
        QCOMPARE(outro.image("bell", 24, kAzul), icones.image("bell", 24, kAzul));

        icones.reset("bell");
        QCOMPARE(icones.image("bell", 24, kAzul), doPacote);
        QCOMPARE(guardado.last().first().toString(), QString());
        QVERIFY(!icones.hasPictures());
    }

    void oPacoteDeEmojisUsaOEmbutidoOndeNaoHaEmoji()
    {
        PULA_SEM_FONTE_DE_EMOJI();
        IconResolver icones;
        // O mod não tem emoji para todos (187 de 217).
        QString semEmoji;
        for (const QString &grupo : icones.groups())
            for (const QVariant &i : icones.icons(grupo))
                if (i.toMap().value("emoji").toString().isEmpty())
                    semEmoji = i.toMap().value("name").toString();
        QVERIFY(!semEmoji.isEmpty());
        const QImage embutido = icones.image(semEmoji, 24, kAzul);
        icones.setPack(IconResolver::Emoji);
        QCOMPARE(icones.image(semEmoji, 24, kAzul), embutido);
        QCOMPARE(icone(icones, "Status", "bell").value("origin").toString(), QStringLiteral("pack"));
        QCOMPARE(icones.image("bell", 24, kAzul).size(), QSize(24, 24));
    }

    // A fonte de emojis do Linux (Noto Color Emoji) só tem desenhos coloridos; vários são
    // um ladrilho cheio (🎛, 📶, ▶️), e "só a forma" deles é um quadrado que não diz nada.
    // No mod, a Segoe UI Emoji tem o contorno; aqui esse ícone falta e vem do embutido.
    void oEmojiQueSoDaUmQuadradoVemDoEmbutido()
    {
        PULA_SEM_FONTE_DE_EMOJI();
        IconResolver embutido;
        IconResolver icones;
        icones.setPack(IconResolver::Emoji);
        int doPacote = 0;
        for (const QString &grupo : icones.groups())
            for (const QVariant &i : icones.icons(grupo)) {
                const QString nome = i.toMap().value("name").toString();
                const QImage imagem = icones.image(nome, 48, Qt::white);
                QVERIFY2(!ladrilho(imagem), qPrintable(nome));
                const bool doEmbutido = imagem == embutido.image(nome, 48, Qt::white);
                QCOMPARE(i.toMap().value("origin").toString(),
                         doEmbutido ? QStringLiteral("embedded") : QStringLiteral("pack"));
                doPacote += !doEmbutido;
            }
        // Com "as próprias", o ladrilho é um emoji como outro.
        icones.setOwnColors(true);
        int comCores = 0;
        for (const QString &grupo : icones.groups())
            for (const QVariant &i : icones.icons(grupo))
                comCores += i.toMap().value("origin").toString() == QLatin1String("pack");
        QVERIFY(comCores >= doPacote);
        if (doPacote > 0 && doPacote < 187)
            QVERIFY(comCores > doPacote);
    }

    void nadaEBaixadoSemEscolherUmPacoteOnline()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        IconResolver icones(dados.path(), servidor.endereco());
        // Um pacote online guardado de outra vez, sem os arquivos: desenha o embutido.
        icones.setPack(5);
        for (const QString &grupo : icones.groups())
            for (const QVariant &i : icones.icons(grupo))
                QVERIFY(!icones.image(i.toMap().value("name").toString(), 24, kAzul).isNull());
        icones.packs();
        icones.setPack(IconResolver::Embedded);
        icones.choosePack(IconResolver::Emoji);
        icones.choosePack(IconResolver::Embedded);
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), 0);
        QVERIFY(QDir(dados.path()).isEmpty());
    }

    void umPacoteOnlineEBaixadoUmaVezAoSerEscolhidoEPodeSerApagado()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        IconResolver icones(dados.path(), servidor.endereco());
        const QImage embutido = icones.image("wifi", 24, kAzul);
        QSignalSpy escolhido(&icones, &IconResolver::packChosen);
        QVERIFY(!pacote(icones, 5).value("downloaded").toBool());

        icones.choosePack(5); // Lucide
        QCOMPARE(escolhido.count(), 1);
        QVERIFY(pacote(icones, 5).value("downloading").toBool());
        // A linha enche durante o download.
        qreal maior = 0;
        bool noMeio = false;
        const auto enchendo = QObject::connect(&icones, &IconResolver::packsChanged, this, [&] {
            const qreal p = pacote(icones, 5).value("progress").toReal();
            QVERIFY(p >= maior);
            maior = p;
            noMeio = noMeio || (p > 0 && p < 1);
        });
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 5).value("downloaded").toBool(), 20000);
        QObject::disconnect(enchendo);
        QVERIFY(noMeio);
        QVERIFY(!pacote(icones, 5).value("downloading").toBool());

        // Cada arquivo com o nome do pacote, uma vez só.
        const int arquivos = servidor.pedidos();
        QVERIFY(arquivos > 100 && arquivos <= 217);
        QVERIFY(servidor.caminhos().contains(QStringLiteral("/npm/lucide-static@1.40.0/icons/wifi.svg")));
        QCOMPARE(tinta(icones.image("wifi", 24, kAzul)), 24 * 24);
        QVERIFY(icones.image("wifi", 24, kAzul) != embutido);

        // Escolhido de novo, ou por outro que comece depois: nada é baixado outra vez.
        icones.choosePack(IconResolver::Embedded);
        QCOMPARE(icones.image("wifi", 24, kAzul), embutido);
        icones.choosePack(5);
        IconResolver outro(dados.path(), servidor.endereco());
        outro.choosePack(5);
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), arquivos);
        QCOMPARE(tinta(outro.image("wifi", 24, kAzul)), 24 * 24);

        icones.removePack(5);
        QVERIFY(!pacote(icones, 5).value("downloaded").toBool());
        QCOMPARE(icones.pack(), int(IconResolver::Embedded));
        QCOMPARE(icones.image("wifi", 24, kAzul), embutido);
        QVERIFY(!QDir(dados.path()).exists(QStringLiteral("pacotes/lucide-1.40.0")));
    }

    void oQueOPacoteOnlineNaoTemUsaOEmbutidoSemSerErro()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        const QString sinoNoServidor = QStringLiteral("/npm/heroicons@2.2.0/24/outline/bell.svg");
        servidor.recusa(sinoNoServidor); // 404: esta versão do pacote não tem o arquivo
        IconResolver icones(dados.path(), servidor.endereco());
        const QImage sino = icones.image("bell", 24, kAzul);
        const QImage semNoPacote = icones.image("microphone-off", 24, kAzul);

        icones.choosePack(11); // Heroicons: 190 dos 217
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 11).value("downloaded").toBool(), 20000);
        QVERIFY(!pacote(icones, 11).value("failed").toBool());
        QCOMPARE(tinta(icones.image("wifi", 24, kAzul)), 24 * 24);
        QCOMPARE(icones.image("bell", 24, kAzul), sino);
        QCOMPARE(icones.image("microphone-off", 24, kAzul), semNoPacote);
        // O que a tabela diz que o pacote não tem não é pedido.
        QVERIFY(servidor.pedidos() <= 190);
        QVERIFY(servidor.caminhos().contains(sinoNoServidor));
        QVERIFY(!servidor.caminhos().contains(QStringLiteral("/npm/heroicons@2.2.0/24/outline/.svg")));
    }

    void umDownloadQueFalhaPodeSerRepetidoOuApagado()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        const QString sinoNoServidor = QStringLiteral("/npm/heroicons@2.2.0/24/outline/bell.svg");
        servidor.recusa(sinoNoServidor, 500);
        IconResolver icones(dados.path(), servidor.endereco());
        const QImage sino = icones.image("bell", 24, kAzul);
        QVERIFY(!pacote(icones, 11).value("removable").toBool());

        icones.choosePack(11);
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 11).value("failed").toBool(), 20000);
        QVERIFY(!pacote(icones, 11).value("downloaded").toBool());
        QVERIFY(pacote(icones, 11).value("removable").toBool());
        QCOMPARE(tinta(icones.image("wifi", 24, kAzul)), 24 * 24);
        QCOMPARE(icones.image("bell", 24, kAzul), sino);

        // Escolher de novo tenta só o que faltou.
        servidor.recusa(QString());
        const int antes = servidor.pedidos();
        icones.choosePack(11);
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 11).value("downloaded").toBool(), 20000);
        QCOMPARE(servidor.pedidos(), antes + 1);
        QVERIFY(icones.image("bell", 24, kAzul) != sino);

        // Pela metade também dá para apagar.
        servidor.recusa(QStringLiteral("/npm/lucide-static@1.40.0/icons/bell.svg"), 500);
        icones.choosePack(5);
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 5).value("failed").toBool(), 20000);
        icones.removePack(5);
        QVERIFY(!pacote(icones, 5).value("removable").toBool());
        QVERIFY(!pacote(icones, 5).value("failed").toBool());
        QVERIFY(!QDir(dados.path()).exists(QStringLiteral("pacotes/lucide-1.40.0")));
    }

    void cadaPacoteEPedidoNoEnderecoQueOModUsa()
    {
        QTemporaryDir dados;
        // Como os arquivos de alguns pacotes vêm: um comentário de licença antes do desenho.
        ServidorDePacotes servidor(QByteArray("<!-- @license exemplo v1.0 - ISC -->\n") + kSvgCheio);
        IconResolver icones(dados.path(), servidor.endereco());
        const QImage embutido = icones.image("wifi", 24, kAzul);
        const QHash<int, QString> wifi{
            {4, "/npm/ionicons@7.4.0/dist/svg/wifi-outline.svg"},
            {5, "/npm/lucide-static@1.40.0/icons/wifi.svg"},
            {6, "/npm/@tabler/icons@3.48.0/icons/outline/wifi.svg"},
            {7, "/npm/@phosphor-icons/core@2.1.1/assets/regular/wifi-high.svg"},
            {8, "/npm/@material-symbols/svg-400@0.47.6/outlined/wifi.svg"},
            {9, "/npm/bootstrap-icons@1.13.1/icons/wifi.svg"},
            {10, "/npm/iconoir@7.12.1/icons/regular/wifi.svg"},
            {11, "/npm/heroicons@2.2.0/24/outline/wifi.svg"}};
        for (auto p = wifi.begin(); p != wifi.end(); ++p) {
            icones.choosePack(p.key());
            QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, p.key()).value("downloaded").toBool(), 20000);
            QVERIFY2(servidor.caminhos().contains(p.value()), qPrintable(p.value()));
            QVERIFY(icones.image("wifi", 24, kAzul) != embutido);
        }
        // O Fluent é o embutido: nunca é pedido.
        icones.choosePack(IconResolver::Embedded);
        for (const QString &caminho : servidor.caminhos())
            QVERIFY2(!caminho.contains(QLatin1String("fluentui")), qPrintable(caminho));
    }

    // Os conjuntos só do clima (mod: kWeatherSetMeteocons e kWeatherSetIcons, 33465, 2 e 3 em
    // islandWeatherIcons): fora da aba Ícones (33462), baixados uma vez quando pedidos, nos
    // endereços do mod (33507-33512); os Meteocons nas cores deles, os Weather Icons na cor
    // dada (DrawWeatherPicture, 35010). Antes do download, nenhuma imagem: o emoji fica.
    void osConjuntosDoClimaSoVemQuandoPedidos()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        IconResolver icones(dados.path(), servidor.endereco());
        for (const QVariant &p : icones.packs())
            QVERIFY(p.toMap().value("value").toInt() < 13);
        icones.setPack(13);
        QCOMPARE(icones.pack(), int(IconResolver::Embedded));
        QVERIFY(!icones.hasWeatherPicture("weather-clear-day", 13));
        QVERIFY(icones.weatherImage("weather-clear-day", 13, 24, kAzul).isNull());
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), 0);

        icones.fetchWeatherSet(13);
        icones.fetchWeatherSet(14);
        QTRY_VERIFY_WITH_TIMEOUT(icones.hasWeatherPicture("weather-clear-day", 14), 20000);
        QTRY_VERIFY_WITH_TIMEOUT(icones.hasWeatherPicture("weather-fog", 13), 20000);
        QTRY_COMPARE_WITH_TIMEOUT(servidor.pedidos(), 22, 20000);
        QVERIFY(servidor.caminhos().contains(QStringLiteral("/npm/@meteocons/svg-static@0.1.0/fill/clear-day.svg")));
        QVERIFY(servidor.caminhos().contains(QStringLiteral("/gh/erikflowers/weather-icons@2.0.12/svg/wi-day-sunny.svg")));
        bool soAzul = false;
        QCOMPARE(tinta(icones.weatherImage("weather-clear-day", 14, 24, kAzul), kAzul, &soAzul), 24 * 24);
        QVERIFY(soAzul);
        QCOMPARE(tinta(icones.weatherImage("weather-clear-day", 13, 24, kAzul), Qt::black, &soAzul), 24 * 24);
        QVERIFY(soAzul); // o desenho como veio, sem a cor dada
        QVERIFY(icones.weatherSource("weather-clear-day", 13, kAzul).contains(QLatin1String("&s=13")));

        // Pedido de novo: nada é baixado outra vez.
        IconResolver outro(dados.path(), servidor.endereco());
        outro.fetchWeatherSet(13);
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), 22);
    }

    // Decisão 0004: o conjunto escolhido em islandWeatherIcons só é baixado com o clima ligado.
    void oConjuntoDoClimaSoEBaixadoComOClimaLigado()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        IconResolver icones(dados.path(), servidor.endereco());
        SettingsStore opcoes(dados.filePath(QStringLiteral("ilharc")), padroesDoMod());
        opcoes.setValue(QStringLiteral("islandWeatherIcons"), 2);
        bindIcons(opcoes, icones);
        opcoes.setValue(QStringLiteral("islandWeatherIcons"), 3);
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), 0);
        opcoes.setValue(QStringLiteral("islandWeather"), 1);
        QTRY_VERIFY_WITH_TIMEOUT(icones.hasWeatherPicture("weather-fog", 14), 20000);
        QVERIFY(!icones.hasWeatherPicture("weather-fog", 13));
    }

    // Issue 130: o pacote online guardado (o padrão, Heroicons, 11) e ainda não baixado é pedido
    // na partida; baixado, os ícones trocam sem reiniciar, e a partida seguinte não pede mais nada.
    void oPacoteOnlineGuardadoEBaixadoNaPartida()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        SettingsStore opcoes(dados.filePath(QStringLiteral("ilharc")), padroesDoMod());
        opcoes.setValue(QStringLiteral("islandIconPack"), 11);
        {
            IconResolver icones(dados.path(), servidor.endereco());
            const QImage embutido = icones.image("wifi", 24, kAzul);
            bindIcons(opcoes, icones);
            QCOMPARE(icones.pack(), 11);
            QVERIFY(pacote(icones, 11).value("downloading").toBool());
            QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 11).value("downloaded").toBool(), 20000);
            QVERIFY(icones.image("wifi", 24, kAzul) != embutido);
        }
        const int pedidos = servidor.pedidos();
        QVERIFY(pedidos > 100);
        IconResolver outro(dados.path(), servidor.endereco());
        bindIcons(opcoes, outro);
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), pedidos);
    }

    void oPacoteEmbutidoOuSemRedeNaPartidaNaoDaErro()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor(kSvgCheio);
        SettingsStore opcoes(dados.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IconResolver embutido(dados.path(), servidor.endereco());
        bindIcons(opcoes, embutido); // o embutido (3): nada é pedido
        QTest::qWait(100);
        QCOMPARE(servidor.pedidos(), 0);

        // Sem rede (porta sem ninguém): fica o embutido e a próxima partida tenta de novo.
        opcoes.setValue(QStringLiteral("islandIconPack"), 11);
        IconResolver semRede(dados.path(), QUrl(QStringLiteral("http://127.0.0.1:1")));
        const QImage antes = semRede.image("wifi", 24, kAzul);
        bindIcons(opcoes, semRede);
        QTRY_VERIFY_WITH_TIMEOUT(!pacote(semRede, 11).value("downloading").toBool(), 20000);
        QVERIFY(!pacote(semRede, 11).value("downloaded").toBool());
        QVERIFY(!semRede.image("wifi", 24, kAzul).isNull());
        QCOMPARE(semRede.image("wifi", 24, kAzul), antes);
        IconResolver denovo(dados.path(), QUrl(QStringLiteral("http://127.0.0.1:1")));
        bindIcons(opcoes, denovo);
        QVERIFY(pacote(denovo, 11).value("downloading").toBool());
    }

    void aPastaOferecidaParaOsIconesDoUsuarioFicaNaPastaDeDados()
    {
        QTemporaryDir dados;
        IconResolver icones(dados.path());
        const QString pasta = icones.ownFolder().toLocalFile();
        QCOMPARE(pasta, dados.filePath("meus-icones"));
        QVERIFY(QDir(pasta).exists());
        QVERIFY(IconResolver().ownFolder().isEmpty());
    }

    void oQueVemDoServidorENaoEDesenhoNaoEGuardado()
    {
        QTemporaryDir dados;
        ServidorDePacotes servidor("<html>não é um ícone</html>");
        IconResolver icones(dados.path(), servidor.endereco());
        const QImage embutido = icones.image("wifi", 24, kAzul);
        icones.choosePack(5);
        QTRY_VERIFY_WITH_TIMEOUT(pacote(icones, 5).value("failed").toBool(), 20000);
        QCOMPARE(icones.image("wifi", 24, kAzul), embutido);
        QVERIFY(QDir(dados.filePath("pacotes/lucide-1.40.0")).entryList(QDir::Files).isEmpty());
    }
};

ILHA_TEST_MAIN(TesteIcones)
#include "teste_icones.moc"
