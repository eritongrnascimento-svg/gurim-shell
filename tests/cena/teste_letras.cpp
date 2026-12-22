// As letras no modelo, com a fonte das letras simulada (mod: Island::UpdateLyrics 112641,
// StepLyrics 112742, LyricsSkipFor 56012 e as listas de apps 56207-56340): só pede com a opção
// ligada, só para músicas e dos apps ligados; a linha de agora segue a posição da música, também
// depois de pular, e a pílula e o painel mostram o que o mod mostra.
#include "aplicativo/lyrics_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_lyrics_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QString kChave = QStringLiteral("Canção de Teste\nBanda Exemplo");
const QString kApp = QStringLiteral("org.exemplo.Tocador");

MediaPlayer tocador(double posicao = 0, int aviso = 0)
{
    MediaPlayer p;
    p.id = QStringLiteral("org.mpris.MediaPlayer2.tocador");
    p.identity = QStringLiteral("Tocador");
    p.desktopEntry = kApp;
    p.status = MediaPlayer::Playing;
    p.title = QStringLiteral("Canção de Teste");
    p.artist = QStringLiteral("Banda Exemplo");
    p.trackId = QStringLiteral("/faixa/1");
    p.position = posicao;
    p.positionSerial = aviso;
    p.duration = 200;
    p.canSeek = true;
    p.canPlayPause = true;
    return p;
}

SongLyrics comTempos()
{
    SongLyrics l;
    l.key = kChave;
    l.found = true;
    l.synced = true;
    l.lines = {{12.3, QStringLiteral("Primeira linha")}, {15.8, QStringLiteral("Segunda linha")},
               {20.0, QString()}, {24.5, QStringLiteral("Terceira linha")}};
    return l;
}
} // namespace

class TesteLetras : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeLyricsSource fonte;
        LyricsModel *letras = modelo.lyrics();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindLyrics(opcoes, fonte, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
        }
        void liga() { opcoes.setValue(QStringLiteral("islandLyrics"), 1); }
        void toca(const MediaPlayer &p = tocador()) { modelo.media()->setState({{p}}); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Decisão 0004: sem a opção, nada vai à rede, nem o app entra na lista.
    void semAOpcaoNadaEPedido()
    {
        Ilha ilha(arquivoNovo());
        ilha.toca();
        ilha.modelo.advanceTime(30);
        QVERIFY(ilha.fonte.fetches.isEmpty());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("lyrics")));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("lyricsApps")).toString(), QString());
    }

    // Mod 112684-112696 e 112728: com a opção, a música é pedida uma vez, com o título, o artista
    // e a duração; o app entra na lista, ligado (NoteLyricsApp, 56322).
    void comAOpcaoAMusicaEPedidaUmaVez()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca();
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        const LyricsRequest r = ilha.fonte.fetches.first();
        QCOMPARE(r.key, kChave);
        QCOMPARE(r.title, QStringLiteral("Canção de Teste"));
        QCOMPARE(r.artist, QStringLiteral("Banda Exemplo"));
        QCOMPARE(r.duration, 200.0);
        QCOMPARE(ilha.letras->status(), QStringLiteral("Procurando a letra…"));
        ilha.toca(tocador(5, 1));
        ilha.modelo.advanceTime(10);
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("lyricsApps")).toString(), QStringLiteral("0|") + kApp + QLatin1Char('\n'));
    }

    // Mod 112754-112766 e LyricLineAt (56400), com kLyricsLead (56397): a linha vem um quarto de
    // segundo antes do tempo dela, segue a música e também depois de pular para a frente e para trás.
    void aLinhaSegueAPosicaoTambemDepoisDePular()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca();
        ilha.fonte.answer(comTempos());
        QCOMPARE(ilha.letras->line(), QString());
        QCOMPARE(ilha.letras->current(), -1);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("lyrics")));
        ilha.modelo.advanceTime(12.1);
        QCOMPARE(ilha.letras->line(), QStringLiteral("Primeira linha"));
        QCOMPARE(ilha.letras->current(), 0);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("lyrics")));
        ilha.modelo.advanceTime(4);
        QCOMPARE(ilha.letras->line(), QStringLiteral("Segunda linha"));
        // A linha vazia: uma pausa na música, sem linha na pílula.
        ilha.modelo.advanceTime(4);
        QCOMPARE(ilha.letras->line(), QString());
        QCOMPARE(ilha.letras->current(), 2);
        // Pulou para a frente (o reprodutor avisa a posição nova).
        ilha.toca(tocador(100, 1));
        QCOMPARE(ilha.letras->line(), QStringLiteral("Terceira linha"));
        QCOMPARE(ilha.letras->current(), 3);
        // E para trás, antes da primeira.
        ilha.toca(tocador(3, 2));
        QCOMPARE(ilha.letras->line(), QString());
        QCOMPARE(ilha.letras->current(), -1);
        // Pela linha do painel (LyricsPanel::OnMouseUp, 56741): a música vai até ela.
        QSignalSpy pulos(ilha.modelo.media(), &MediaModel::positionRequested);
        ilha.letras->seekTo(1);
        QCOMPARE(pulos.size(), 1);
        QVERIFY(qAbs(pulos.first().at(1).toDouble() - 15.85) < 0.01);
        QCOMPARE(ilha.letras->line(), QStringLiteral("Segunda linha"));
    }

    // Mod 112758: em pausa, nada na pílula; o painel continua na linha.
    void emPausaALinhaSai()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca(tocador(13));
        ilha.fonte.answer(comTempos());
        QCOMPARE(ilha.letras->line(), QStringLiteral("Primeira linha"));
        MediaPlayer p = tocador(13);
        p.status = MediaPlayer::Paused;
        ilha.toca(p);
        QCOMPARE(ilha.letras->line(), QString());
        QCOMPARE(ilha.letras->current(), 0);
    }

    // Mod 56012-56030: só músicas (com artista, de 45 s a 20 min, não o nome do app): nada pedido,
    // e o painel diz por quê.
    void soMusicasSaoProcuradas()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        MediaPlayer curta = tocador();
        curta.duration = 30;
        ilha.toca(curta);
        MediaPlayer semArtista = tocador();
        semArtista.title = QStringLiteral("Áudio de voz");
        semArtista.artist.clear();
        ilha.toca(semArtista);
        MediaPlayer doApp = tocador();
        doApp.artist = QStringLiteral("Tocador");
        ilha.toca(doApp);
        QVERIFY(ilha.fonte.fetches.isEmpty());
        QCOMPARE(ilha.letras->status(),
                 QStringLiteral("As letras só são buscadas para músicas (com artista, de 45 s a 20 min, sem vídeos)"));
        // Sem duração conhecida, vale (56021).
        MediaPlayer semDuracao = tocador();
        semDuracao.duration = 0;
        ilha.toca(semDuracao);
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        QCOMPARE(ilha.fonte.fetches.first().duration, 0.0);
    }

    // Mod 55998-56010: o artista sem o álbum e sem " - Topic".
    void oArtistaVaiSemOAlbum()
    {
        QCOMPARE(LyricsModel::artistOf(QStringLiteral("Banda — Disco")), QStringLiteral("Banda"));
        QCOMPARE(LyricsModel::artistOf(QStringLiteral("Banda • Disco")), QStringLiteral("Banda"));
        QCOMPARE(LyricsModel::artistOf(QStringLiteral("Banda - Topic")), QStringLiteral("Banda"));
    }

    // Mod 56015 e 56659: um app desligado na lista: nada dele vai ao lrclib.net.
    void umAppDesligadoNaoProcura()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("lyricsApps"), QStringLiteral("1|") + kApp + QLatin1Char('\n'));
        ilha.liga();
        ilha.toca();
        QVERIFY(ilha.fonte.fetches.isEmpty());
        QCOMPARE(ilha.letras->status(),
                 QStringLiteral("As letras estão desligadas para este app (nas configurações, O que está tocando)"));
        // Ligado de novo: procura.
        ilha.opcoes.setValue(QStringLiteral("lyricsApps"), QStringLiteral("0|") + kApp + QLatin1Char('\n'));
        QCOMPARE(ilha.fonte.fetches.size(), 1);
    }

    // Mod 56329-56337: a lista guarda 12; um novo tira o mais antigo ligado, os desligados ficam.
    void aListaGuardaDozeEOsDesligadosFicam()
    {
        Ilha ilha(arquivoNovo());
        QString lista = QStringLiteral("1|desligado\n");
        for (int i = 0; i < 11; ++i)
            lista += QStringLiteral("0|app%1\n").arg(i);
        ilha.opcoes.setValue(QStringLiteral("lyricsApps"), lista);
        ilha.liga();
        ilha.toca();
        const QStringList agora = ilha.opcoes.value(QStringLiteral("lyricsApps")).toString().split(QLatin1Char('\n'),
                                                                                                    Qt::SkipEmptyParts);
        QCOMPARE(agora.size(), 12);
        QCOMPARE(agora.first(), QStringLiteral("1|desligado"));
        QVERIFY(!agora.contains(QStringLiteral("0|app0")));
        QCOMPARE(agora.last(), QStringLiteral("0|") + kApp);
    }

    // Mod 112680: o lrclib.net sem resposta: procurada de novo depois de um minuto.
    void depoisDeUmaFalhaProcuraDeNovo()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca();
        SongLyrics falhou;
        falhou.key = kChave;
        falhou.failed = true;
        ilha.fonte.answer(falhou);
        QCOMPARE(ilha.letras->status(), QStringLiteral("Não deu para acessar o lrclib.net"));
        ilha.modelo.advanceTime(30);
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        ilha.modelo.advanceTime(31);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
    }

    // Mod 56414 e kLyricsKept: uma música que volta não é procurada de novo.
    void umaMusicaQueVoltaNaoEProcuradaDeNovo()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca();
        ilha.fonte.answer(comTempos());
        MediaPlayer outra = tocador();
        outra.title = QStringLiteral("Outra Canção");
        ilha.toca(outra);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
        ilha.toca(tocador(13, 3));
        QCOMPARE(ilha.fonte.fetches.size(), 2);
        QCOMPARE(ilha.letras->lines().size(), 4);
        QCOMPARE(ilha.letras->line(), QStringLiteral("Primeira linha"));
    }

    // Uma música que já tocava quando a ilha liga as letras à fonte é pedida.
    void umaMusicaJaTocandoAoLigarEPedida()
    {
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        IslandModel modelo;
        FakeLyricsSource fonte;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandLyrics"), 1);
        modelo.media()->setState({{tocador()}});
        bindLyrics(opcoes, fonte, modelo);
        QCOMPARE(fonte.fetches.size(), 1);
        QCOMPARE(fonte.fetches.first().key, kChave);
    }

    // A lista dos apps é a das configurações da ilha principal, também para a ilha de outra tela
    // com um perfil próprio (mod: um valor da conta, 56118): um app desligado ali não é procurado.
    void aListaDosAppsEADaIlhaPrincipal()
    {
        SettingsStore principal(arquivoNovo(), padroesDoMod());
        SettingsStore outraTela(arquivoNovo(), padroesDoMod());
        principal.setValue(QStringLiteral("lyricsApps"), QStringLiteral("1|") + kApp + QLatin1Char('\n'));
        IslandModel modelo;
        FakeLyricsSource fonte;
        bindOptions(outraTela, modelo);
        bindLyrics(principal, fonte, modelo);
        outraTela.setValue(QStringLiteral("islandLyrics"), 1);
        modelo.media()->setState({{tocador()}});
        QVERIFY(fonte.fetches.isEmpty());
        QCOMPARE(principal.value(QStringLiteral("lyricsApps")).toString(), QStringLiteral("1|") + kApp + QLatin1Char('\n'));
        QCOMPARE(outraTela.value(QStringLiteral("lyricsApps")).toString(), QString());
    }

    // A fonte procura uma de cada vez: a resposta de outra música faz a de agora ser pedida de
    // novo, mas não depois que a opção foi desligada (decisão 0004).
    void aRespostaDeOutraMusicaPedeADeAgora()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca();
        MediaPlayer outra = tocador();
        outra.title = QStringLiteral("Outra Canção");
        ilha.toca(outra);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
        ilha.fonte.answer(comTempos()); // a de antes
        QCOMPARE(ilha.fonte.fetches.size(), 3);
        QCOMPARE(ilha.fonte.fetches.last().title, QStringLiteral("Outra Canção"));
        ilha.opcoes.setValue(QStringLiteral("islandLyrics"), 0);
        ilha.fonte.answer(comTempos());
        QCOMPARE(ilha.fonte.fetches.size(), 3);
    }

    // As opções: o ícone no lugar da linha (StepLyrics, 112745), a linha no lugar do título
    // (LyricsInTitle, 100629), o tamanho (112782), a largura (35357) e a cor (56558).
    void asOpcoesMudamAPilula()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.toca(tocador(13));
        ilha.fonte.answer(comTempos());
        QVERIFY(ilha.letras->itemShown());
        QCOMPARE(ilha.letras->textSize(), 13.0);
        QCOMPARE(ilha.letras->maxWidth(), 360);
        QVERIFY(ilha.letras->widthFollows());
        ilha.opcoes.setValue(QStringLiteral("islandLyricsSize"), 2);
        ilha.opcoes.setValue(QStringLiteral("islandLyricsWidth"), 1);
        ilha.opcoes.setValue(QStringLiteral("islandLyricsColor"), 2);
        ilha.opcoes.setValue(QStringLiteral("islandLyricsOwnColor"), 0x112233);
        QCOMPARE(ilha.letras->textSize(), 15.0);
        QCOMPARE(ilha.letras->maxWidth(), 180);
        QVERIFY(!ilha.letras->widthFollows());
        QCOMPARE(ilha.letras->colorChoice(), 2);
        QCOMPARE(ilha.letras->ownColor(), QColor(0x11, 0x22, 0x33));
        // No lugar do título, só com o título na pílula; o item sai.
        ilha.opcoes.setValue(QStringLiteral("islandLyricsInTitle"), 1);
        QVERIFY(!ilha.letras->inTitle());
        ilha.opcoes.setValue(QStringLiteral("mediaTitle"), 1);
        QVERIFY(ilha.letras->inTitle());
        QVERIFY(!ilha.letras->itemShown());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("lyrics")));
        // Como um ícone: a linha não vai à pílula, e o ícone fica enquanto a música tem letra.
        ilha.opcoes.setValue(QStringLiteral("islandLyricsIcon"), 1);
        QCOMPARE(ilha.letras->line(), QString());
        QVERIFY(ilha.letras->iconShown());
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("lyrics")));
        // O clique abre o painel delas (mod: 118441).
        ilha.modelo.clickItem(QStringLiteral("lyrics"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("lyrics"));
        // Desligadas: o item e o painel saem.
        ilha.opcoes.setValue(QStringLiteral("islandLyrics"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("lyrics")));
    }
};

QTEST_GUILESS_MAIN(TesteLetras)
#include "teste_letras.moc"
