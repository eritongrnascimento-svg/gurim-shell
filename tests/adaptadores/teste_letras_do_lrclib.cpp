// As letras pelo lrclib.net (mod: LyricsThreadProc, 56444): a música exata com a duração
// (56481), a busca pelo título e o artista (56495) e a busca solta (56521), lidas das respostas
// gravadas em dados/ (escritas à mão no formato do lrclib, com os campos que o mod lê). Nenhum
// pedido sai da máquina: a rede de teste leva tudo ao servidor local.
#include "apoio/fake_http_server.h"
#include "apoio/rede_de_teste.h"
#include "apoio/teste.h"
#include "fontes/lrclib_lyrics.h"

#include <QFile>
#include <QSignalSpy>
#include <QUrlQuery>

namespace {
QByteArray gravada(const char *nome)
{
    QFile arquivo(QStringLiteral(DADOS "/") + QLatin1String(nome));
    if (!arquivo.open(QIODevice::ReadOnly))
        qFatal("falta a resposta gravada %s", nome);
    return arquivo.readAll();
}
const QString kExata = QStringLiteral("/api/get");
const QString kBusca = QStringLiteral("/api/search");

LyricsRequest pedido(double duracao = 200)
{
    return {QStringLiteral("Canção de Teste\nBanda Exemplo"), QStringLiteral("Canção de Teste"),
            QStringLiteral("Banda Exemplo"), duracao};
}
} // namespace

class TesteLetrasDoLrclib : public QObject {
    Q_OBJECT

    struct Cena {
        FakeHttpServer servidor;
        RedeDeTeste rede;
        LrclibLyrics letras{&rede};
        QSignalSpy respostas{&letras, &LyricsSource::answered};
        Cena()
        {
            rede.servidor = QUrl(servidor.url());
            servidor.bodies.insert(kExata, gravada("lrclib-get.json"));
            servidor.bodies.insert(kBusca, gravada("lrclib-busca.json"));
        }
        void naoAchaAExata()
        {
            servidor.statuses.insert(kExata, 404);
            servidor.bodies.insert(kExata, gravada("lrclib-nao-achou.json"));
        }
        SongLyrics resposta()
        {
            if (respostas.isEmpty() && !respostas.wait(5000))
                qFatal("as letras não responderam");
            return respostas.takeFirst().first().value<SongLyrics>();
        }
        QUrlQuery consulta(int i) const { return QUrlQuery(servidor.paths.value(i).section(QLatin1Char('?'), 1)); }
    };
    static QStringList textos(const SongLyrics &l)
    {
        QStringList saida;
        for (const LyricLine &linha : l.lines)
            saida << linha.text;
        return saida;
    }

private slots:
    // 56481-56489: com a duração, a música exata, com o artista, o título e a duração em
    // segundos inteiros; as linhas com tempos, na ordem, uma por tempo, e as vazias ficam.
    void aMusicaExataVemComOsTempos()
    {
        Cena cena;
        cena.letras.fetch(pedido(199.6));
        const SongLyrics l = cena.resposta();
        QCOMPARE(l.key, QStringLiteral("Canção de Teste\nBanda Exemplo"));
        QVERIFY(l.found);
        QVERIFY(l.synced);
        QVERIFY(!l.failed);
        QCOMPARE(textos(l), (QStringList{QStringLiteral("Primeira linha"), QStringLiteral("Segunda linha"), QString(),
                                         QStringLiteral("Terceira linha"), QStringLiteral("Terceira linha")}));
        QCOMPARE(l.lines.at(0).at, 12.3);
        QCOMPARE(l.lines.at(3).at, 24.5);
        QCOMPARE(l.lines.at(4).at, 90.0);

        QCOMPARE(cena.servidor.paths.size(), 1);
        QVERIFY(cena.servidor.paths[0].startsWith(kExata));
        const QUrlQuery q = cena.consulta(0);
        QCOMPARE(q.queryItemValue(QStringLiteral("artist_name"), QUrl::FullyDecoded), QStringLiteral("Banda Exemplo"));
        QCOMPARE(q.queryItemValue(QStringLiteral("track_name"), QUrl::FullyDecoded), QStringLiteral("Canção de Teste"));
        QCOMPARE(q.queryItemValue(QStringLiteral("duration")), QStringLiteral("200"));
    }

    // 56490-56511: sem a exata, a busca; primeiro uma com tempos, e só a mesma música (outro
    // título, outra duração não servem; um dos artistas sim).
    void semAExataABuscaEscolheAMesmaMusicaComTempos()
    {
        Cena cena;
        cena.naoAchaAExata();
        cena.letras.fetch(pedido());
        const SongLyrics l = cena.resposta();
        QVERIFY(l.found);
        QVERIFY(l.synced);
        QCOMPARE(textos(l), QStringList{QStringLiteral("Com tempos")});
        QCOMPARE(cena.servidor.paths.size(), 2);
        QVERIFY(cena.servidor.paths[1].startsWith(kBusca));
        const QUrlQuery q = cena.consulta(1);
        QCOMPARE(q.queryItemValue(QStringLiteral("track_name"), QUrl::FullyDecoded), QStringLiteral("Canção de Teste"));
        QVERIFY(!q.hasQueryItem(QStringLiteral("duration")));
    }

    // 56484 e 56457-56477: sem a duração, nada da exata; sem tempos, as palavras, uma linha cada.
    void semDuracaoVaiDiretoABuscaESoAsPalavrasServem()
    {
        Cena cena;
        cena.servidor.bodies.insert(kBusca, gravada("lrclib-busca-so-palavras.json"));
        cena.letras.fetch(pedido(0));
        const SongLyrics l = cena.resposta();
        QVERIFY(l.found);
        QVERIFY(!l.synced);
        QCOMPARE(textos(l), (QStringList{QStringLiteral("Só as palavras"), QStringLiteral("Sem tempos")}));
        QCOMPARE(l.lines.at(0).at, -1.0);
        QCOMPARE(cena.servidor.paths.size(), 1);
        QVERIFY(cena.servidor.paths[0].startsWith(kBusca));
    }

    // 56517-56538: nada pela busca: a busca solta, com o título sem os extras e o primeiro artista.
    void nadaAchadoTentaABuscaSolta()
    {
        Cena cena;
        cena.naoAchaAExata();
        cena.servidor.bodiesFor.append({QStringLiteral("q="), gravada("lrclib-busca-so-palavras.json")});
        cena.servidor.bodies.insert(kBusca, gravada("lrclib-busca-vazia.json"));
        LyricsRequest r = pedido();
        r.title = QStringLiteral("Canção de Teste (Remasterizada)");
        r.artist = QStringLiteral("Banda Exemplo feat. Convidado");
        cena.letras.fetch(r);
        const SongLyrics l = cena.resposta();
        QCOMPARE(cena.servidor.paths.size(), 3);
        QCOMPARE(cena.consulta(2).queryItemValue(QStringLiteral("q"), QUrl::FullyDecoded),
                 QStringLiteral("Canção de Teste Banda Exemplo"));
        QVERIFY(l.found);
        QCOMPARE(textos(l).first(), QStringLiteral("Só as palavras"));
    }

    // 56503: nunca a letra de outra música: nada achado é "sem letra", não uma falha.
    void nadaQueCasaENenhumaLetra()
    {
        Cena cena;
        cena.naoAchaAExata();
        cena.servidor.bodies.insert(kBusca, gravada("lrclib-busca-vazia.json"));
        cena.letras.fetch(pedido());
        const SongLyrics l = cena.resposta();
        QVERIFY(!l.found);
        QVERIFY(!l.failed);
        QVERIFY(l.lines.isEmpty());
        QCOMPARE(cena.servidor.paths.size(), 3);
    }

    // 56512-56515: a busca sem resposta (um erro, sem rede) é uma falha, procurada de novo depois.
    void semRespostaEUmaFalha()
    {
        Cena cena;
        cena.servidor.status = 500;
        cena.letras.fetch(pedido());
        const SongLyrics l = cena.resposta();
        QVERIFY(!l.found);
        QVERIFY(l.failed);
        QCOMPARE(cena.servidor.paths.size(), 2); // a exata e a busca; a solta não
    }

    // Um título com "&" e "+" vai inteiro, codificado.
    void oTituloVaiCodificado()
    {
        Cena cena;
        LyricsRequest r = pedido();
        r.title = QStringLiteral("Rock & Roll + Blues");
        cena.letras.fetch(r);
        cena.resposta();
        QVERIFY2(cena.servidor.paths[0].contains(QLatin1String("Rock%20%26%20Roll%20%2B%20Blues")),
                 qPrintable(cena.servidor.paths[0]));
    }

    // Um de cada vez: os pedidos enquanto um está em curso ficam de lado (quem pediu pede de novo
    // com a resposta, conferindo a opção; ver teste_letras).
    void umPedidoDeCadaVez()
    {
        Cena cena;
        cena.letras.fetch(pedido());
        LyricsRequest b = pedido();
        b.key = QStringLiteral("b");
        cena.letras.fetch(b);
        QCOMPARE(cena.resposta().key, pedido().key);
        QVERIFY(!cena.respostas.wait(300));
        QCOMPARE(cena.servidor.paths.size(), 1);
    }

    void lrcComTemposInvalidosELinhasDemais()
    {
        const QList<LyricLine> l = LrclibLyrics::parseLrc(QStringLiteral("[ar: Banda]\n[00:03.00]b\n[00:01.50]  a  \r\n[xx:yy]c"));
        QCOMPARE(l.size(), 2);
        QCOMPARE(l.at(0).text, QStringLiteral("a"));
        QCOMPARE(l.at(0).at, 1.5);
        QCOMPARE(l.at(1).text, QStringLiteral("b"));
    }
};

QTEST_GUILESS_MAIN(TesteLetrasDoLrclib)
#include "teste_letras_do_lrclib.moc"
