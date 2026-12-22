// O item de volume e o painel de som desenhados fora da tela, contra a fonte de som simulada:
// os gestos na pílula (clique, roda, Shift com a roda e a bolha com os nomes, botão do meio) e
// as três vistas do painel (o bloco "Som", as saídas e o mixer).
// Medidas do mod: painel de 340 de largura; bloco "Som" de 92 (kSoundHeight) com o controle de
// 26 de altura a 34 do topo e 12 das bordas, e embaixo a saída e o botão "Mixer" de 64 × 24
// (78528); nas vistas, o cabeçalho, linhas de saída de 40 e linhas do mixer de 46 com ícone de
// 30, a primeira a do dispositivo (78397 e 78404).
#include "aplicativo/sound_binding.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QWheelEvent>

// Uma ilha com som e a superfície dos seus painéis, com as molas avançadas à mão.
struct Cena {
    FakeSoundSource som;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 600, kAltura = 520;
    // O painel de som: 340 de largura; 16 + 92 (bloco) + 16 de altura; 8 abaixo da pílula, no
    // meio dela.
    static constexpr QRect kPainel{(kLargura - 340) / 2, 6 + 30 + 8, 340, 124};
    // O conteúdo começa depois do espaço interno de 16.
    static constexpr QPoint kConteudo{kPainel.x() + 16, kPainel.y() + 16};
    static constexpr QRect kVolume{kConteudo.x() + 12, kConteudo.y() + 34, 308 - 24, 26};
    // Embaixo do controle: o nome da saída em uso (com a seta) e o botão do mixer.
    static constexpr QRect kSaidaEmUso{kConteudo.x() + 12, kConteudo.y() + 64, 120, 24};
    static constexpr QRect kBotaoDoMixer{kConteudo.x() + 308 - 12 - 64, kConteudo.y() + 64, 64, 24};
    // As vistas: o cabeçalho de 36, com a seta de volta no começo, e as linhas logo abaixo.
    static constexpr QPoint kVolta{kConteudo.x() + 18, kConteudo.y() + 18};
    static QRect saida(int i) { return QRect(kConteudo.x(), kConteudo.y() + 36 + i * 40, 308, 40); }
    // As linhas do mixer: a do dispositivo e uma por aplicativo.
    static QRect linhaDoMixer(int i) { return QRect(kConteudo.x(), kConteudo.y() + 36 + i * 46, 308, 46); }
    static QRect aplicativo(int i) { return linhaDoMixer(i + 1); }
    static QPoint iconeDaLinha(int i) { return linhaDoMixer(i).topLeft() + QPoint(4 + 15, 23); }
    static QPoint iconeDoAplicativo(int i) { return iconeDaLinha(i + 1); }
    static QRect volumeDoAplicativo(int i) { return QRect(aplicativo(i).x() + 46, aplicativo(i).y() + 24, 308 - 52, 18); }
    // Onde clicar em um controle deslizante para pedir um nível (mod: DrawSlider, 83494).
    static QPoint nivel(const QRect &controle, double valor)
    {
        return QPoint(qRound(controle.x() + controle.height() / 2.0 + (controle.width() - controle.height()) * valor),
                      controle.center().y());
    }

    explicit Cena(IconResolver *icones = nullptr)
    {
        bindSoundSource(som, modelo);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura), nullptr, icones);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject(), icones);
    }

    // O relógio de quadros da superfície (o da bolha entrando); o da ilha é o `advanceTime`.
    void quadros(double segundos)
    {
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    QQuickItem *item(const char *nome) const
    {
        return ilha.rootObject()->findChild<QQuickItem *>(QLatin1String(nome));
    }
    // Pela árvore do desenho: as linhas de um Repeater não são filhas dele como objetos.
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    QPoint meio(const char *nome) const
    {
        QQuickItem *i = item(nome);
        return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint();
    }
    int larguraDaPilula() const { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect().width(); }

    void roda(const QPoint &onde, int delta, Qt::KeyboardModifiers teclas = {})
    {
        QWheelEvent evento(onde, ilha.mapToGlobal(onde), QPoint(), QPoint(0, delta), Qt::NoButton, teclas,
                           Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&ilha, &evento);
    }
    void abre()
    {
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio("volume"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
    }
    void clica(const QPoint &onde) { QTest::mouseClick(&painel, Qt::LeftButton, {}, onde); }
    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    // Uma vista: o clique no controle que a abre, e o painel no novo tamanho.
    void vaiPara(const QPoint &onde)
    {
        clica(onde);
        anda();
    }
    void abreAsSaidas()
    {
        abre();
        vaiPara(kSaidaEmUso.topLeft() + QPoint(20, 12));
    }
    void abreOMixer()
    {
        abre();
        vaiPara(kBotaoDoMixer.center());
    }
    void rodaNoPainel(const QPoint &onde, int delta)
    {
        QWheelEvent evento(onde, painel.mapToGlobal(onde), QPoint(), QPoint(0, delta), Qt::NoButton, {},
                           Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&painel, &evento);
    }
    QQuickItem *naLinha(const QString &linha, const char *nome) const
    {
        return procura(noPainel(linha), QLatin1String(nome));
    }
    QString porcentagem(const QString &linha) const { return naLinha(linha, "porcentagemDaLinha")->property("text").toString(); }

    QImage imagem() { return painel.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    QImage imagemDaIlha() { return ilha.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    static QRect pintado(const QImage &image)
    {
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 128)
                    area |= QRect(x, y, 1, 1);
        return area;
    }
    static int claros(const QImage &image, const QRect &area)
    {
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                n += qRed(image.pixel(x, y)) > 180 && qGreen(image.pixel(x, y)) > 180;
        return n;
    }
    // Pontos de texto (mesmo apagado) sobre o fundo escuro do bloco.
    static int tinta(const QImage &image, const QRect &area)
    {
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                n += qRed(image.pixel(x, y)) > 90;
        return n;
    }
    // Pontos perto de uma cor na área.
    static int daCor(const QImage &image, const QRect &area, const QColor &cor)
    {
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x) {
                const QColor p = image.pixelColor(x, y);
                n += qAbs(p.red() - cor.red()) < 30 && qAbs(p.green() - cor.green()) < 30 && qAbs(p.blue() - cor.blue()) < 30;
            }
        return n;
    }
    QString padrao() const
    {
        for (const SoundOutput &saida : som.state().outputs)
            if (saida.isDefault)
                return saida.id;
        return {};
    }
};

class TesteSomImagem : public QObject {
    Q_OBJECT
private slots:
    void oItemDeVolumeFicaNaPilulaAntesDoRelogio()
    {
        IslandModel semSom;
        QQuickView ilhaSemSom;
        semSom.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        semSom.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        loadIslandSurface(ilhaSemSom, &semSom, QSize(600, 520));
        const int semItem = ilhaSemSom.rootObject()->property("pilulaAberta").toRectF().toRect().width();

        Cena cena;
        QVERIFY(cena.item("volume")->isVisible());
        QVERIFY(cena.meio("volume").x() < cena.meio("hora").x());
        // Uma vaga de ícone (26) e o espaço entre itens (6) a mais.
        QCOMPARE(cena.larguraDaPilula(), semItem + 26 + 6);
        // O desenho: tinta clara dentro da vaga.
        const QImage imagem = cena.imagemDaIlha();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".pilula.png"));
        QVERIFY(Cena::claros(imagem, QRect(cena.meio("volume") - QPoint(10, 10), QSize(20, 20))) > 10);
    }

    void oDesenhoDoItemMudaComONivelEComOMudo()
    {
        Cena cena;
        const QRect vaga(cena.meio("volume") - QPoint(12, 12), QSize(24, 24));
        const auto desenho = [&] { return cena.imagemDaIlha().copy(vaga); };
        const QImage medio = desenho();
        SoundState estado = cena.som.state();
        estado.volume = 0.1;
        cena.som.set(estado);
        const QImage baixo = desenho();
        QVERIFY(baixo != medio);
        // Menos ondas, menos tinta.
        QVERIFY(Cena::claros(baixo, baixo.rect()) < Cena::claros(medio, medio.rect()));
        estado.muted = true;
        cena.som.set(estado);
        QVERIFY(desenho() != baixo);
    }

    void oItemDeVolumeDesenhaOIconeDoPacoteParaCadaNivel()
    {
        // Cada um dos cinco ícones do volume com uma cor própria (mod: VolumeGlyph,
        // kGlyphMute e os quatro kGlyphVolume).
        IconResolver icones;
        const QHash<QString, QColor> cores{{"E74F", Qt::red}, {"E992", Qt::green}, {"E993", Qt::blue},
                                           {"E994", Qt::yellow}, {"E995", Qt::magenta}};
        QString trocas;
        for (auto c = cores.begin(); c != cores.end(); ++c)
            trocas += c.key() + QLatin1Char('|') + c.value().name().toUpper() + QLatin1Char('\n');
        icones.setOverrides(trocas);
        Cena cena(&icones);
        const QRect vaga(cena.meio("volume") - QPoint(12, 12), QSize(24, 24));
        // O código cuja cor domina a vaga.
        const auto desenhado = [&] {
            const QImage imagem = cena.imagemDaIlha().copy(vaga);
            QString melhor;
            int mais = 0;
            for (auto c = cores.begin(); c != cores.end(); ++c) {
                int n = 0;
                for (int y = 0; y < imagem.height(); ++y)
                    for (int x = 0; x < imagem.width(); ++x) {
                        const QColor p = imagem.pixelColor(x, y);
                        n += qAbs(p.red() - c.value().red()) < 40 && qAbs(p.green() - c.value().green()) < 40
                            && qAbs(p.blue() - c.value().blue()) < 40;
                    }
                if (n > mais)
                    mais = n, melhor = c.key();
            }
            return melhor;
        };
        SoundState estado = cena.som.state();
        const QList<std::pair<double, QString>> niveis{{0.5, "E994"}, {0.1, "E993"}, {0.0, "E992"}, {1.0, "E995"}};
        for (const auto &[volume, codigo] : niveis) {
            estado.volume = volume;
            cena.som.set(estado);
            QCOMPARE(desenhado(), codigo);
        }
        estado.muted = true;
        cena.som.set(estado);
        QCOMPARE(desenhado(), QStringLiteral("E74F"));
    }

    void aOpcaoEscreveAPorcentagemAoLadoDoIcone()
    {
        Cena cena;
        QVERIFY(!cena.item("porcentagemDoVolume")->isVisible());
        const int semTexto = cena.larguraDaPilula();
        cena.modelo.sound()->setPercentWanted(true);
        QQuickItem *texto = cena.item("porcentagemDoVolume");
        QVERIFY(texto->isVisible());
        QCOMPARE(texto->property("text").toString(), QStringLiteral("50%"));
        QCOMPARE(cena.larguraDaPilula(), semTexto + 4 + int(texto->width()));
        QVERIFY(Cena::claros(cena.imagemDaIlha(), QRect(cena.meio("porcentagemDoVolume") - QPoint(10, 8), QSize(20, 16))) > 10);
    }

    void comAOpcaoDesligadaOuSemSomOItemSome()
    {
        Cena cena;
        const int comItem = cena.larguraDaPilula();
        cena.modelo.sound()->setItemWanted(false);
        QVERIFY(!cena.item("volume")->isVisible());
        QCOMPARE(cena.larguraDaPilula(), comItem - 32);
        cena.modelo.sound()->setItemWanted(true);
        QCOMPARE(cena.larguraDaPilula(), comItem);
        cena.som.set(SoundState());
        QVERIFY(!cena.item("volume")->isVisible());
    }

    void aRodaSobreOItemMudaOVolume()
    {
        Cena cena;
        cena.roda(cena.meio("volume"), 120);
        QCOMPARE(cena.som.writes, QStringList{QStringLiteral("volume 0.52")});
        // Sem a porcentagem ao lado, o volume na bolha de texto sob o item (mod: 120033), por 1,6 s.
        QQuickItem *bolha = cena.item("bolhaDeTexto");
        cena.quadros(1);
        QVERIFY(bolha->isVisible());
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("52%"));
        cena.modelo.advanceTime(1.7);
        QVERIFY(!cena.modelo.textBubbleShown());
        cena.roda(cena.meio("volume"), -240);
        QCOMPARE(cena.modelo.sound()->percentText(), QStringLiteral("48%"));
        // Sobre o relógio a roda não é do volume (mod: só sobre o item, linha 120012).
        cena.roda(cena.meio("hora"), 120);
        QCOMPARE(cena.som.writes.size(), 2);
    }

    // Com a porcentagem ao lado do ícone, a roda não abre a bolha (120030).
    void aRodaComAPorcentagemAoLadoNaoAbreABolha()
    {
        Cena cena;
        cena.modelo.sound()->setPercentWanted(true);
        cena.roda(cena.meio("volume"), 120);
        cena.quadros(1);
        QVERIFY(!cena.modelo.textBubbleShown());
        QVERIFY(!cena.item("bolhaDeTexto")->isVisible());
    }

    // Mod (StepShiftChoice, 111761, e ApplyShiftChoice, 111803): os nomes passam na bolha de
    // texto (ShowTextBubble, 111797 e 111827) sob o item, no relógio da ilha; a escolha vale ao
    // soltar o Shift (ou depois de uma pausa na roda), e a bolha mostra "✓ nome" por 1,6 s.
    void shiftComARodaMostraOsNomesNaBolhaSobOItem()
    {
        Cena cena;
        QQuickItem *bolha = cena.item("bolhaDeTexto");
        QVERIFY(!bolha->isVisible());
        const qreal largura = cena.ilha.rootObject()->width();
        // O mouse no item: a dica dele aparece, e a bolha de texto toma o lugar dela.
        QTest::mouseMove(&cena.ilha, cena.meio("volume"));
        QTRY_VERIFY(cena.item("dica")->isVisible());
        cena.roda(cena.meio("volume"), -120, Qt::ShiftModifier);
        cena.quadros(1);
        QVERIFY(bolha->isVisible());
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("Fones de ouvido"));
        QCOMPARE(cena.padrao(), QStringLiteral("alto-falantes"));
        // Sob o item, 6 abaixo da pílula, e a superfície não mudou de largura.
        const QRect pilula = cena.ilha.rootObject()->property("pilulaAberta").toRectF().toRect();
        const QRect lugar = bolha->mapRectToScene(QRectF(0, 0, bolha->width(), bolha->height())).toRect();
        QCOMPARE(lugar.top(), pilula.bottom() + 1 + 6);
        // Centrada no item, e não passando da borda da superfície (GearBubbleRect, 111915-111920).
        const qreal esperado = qMax(qreal(cena.meio("volume").x()), bolha->width() / 2);
        QVERIFY2(qAbs(lugar.center().x() - esperado) <= 1,
                 qPrintable(QStringLiteral("bolha %1 esperado %2").arg(lugar.center().x()).arg(esperado)));
        QCOMPARE(cena.ilha.rootObject()->width(), largura);
        const QImage imagem = cena.imagemDaIlha();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".bolha.png"));
        // A superfície cresce para baixo no quadro seguinte, como com a dica.
        QTRY_VERIFY(cena.imagemDaIlha().height() > lugar.bottom());
        QVERIFY(Cena::claros(cena.imagemDaIlha(), lugar.adjusted(12, 5, -12, -5)) > 20);
        // A dica do item não aparece junto.
        QVERIFY(!cena.item("dica")->isVisible());

        cena.roda(cena.meio("volume"), -120, Qt::ShiftModifier);
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("Monitor HDMI"));
        cena.modelo.advanceTime(0.8);
        QCOMPARE(cena.padrao(), QStringLiteral("hdmi"));
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("✓ Monitor HDMI"));
        QCOMPARE(cena.som.state().volume, 0.5);
        // 1,6 s do "✓" (110271), e a saída esmaecendo em 0,25 s (111930-111945).
        cena.modelo.advanceTime(1.5);
        QVERIFY(cena.modelo.textBubbleShown());
        cena.modelo.advanceTime(0.2);
        QVERIFY(!cena.modelo.textBubbleShown());
        cena.modelo.advanceTime(0.3);
        QVERIFY(!bolha->isVisible());
    }

    // Um nome longo cabe na superfície, que já tem a largura dele antes da roda.
    void aBolhaDeUmNomeLongoCabeNaSuperficie()
    {
        Cena cena;
        SoundState estado = cena.som.state();
        estado.outputs[1].name = QStringLiteral("Saída analógica estéreo do controlador de áudio integrado");
        cena.som.set(estado);
        const qreal largura = cena.ilha.rootObject()->width();
        cena.roda(cena.meio("volume"), -120, Qt::ShiftModifier);
        cena.modelo.advanceTime(0.8);
        QQuickItem *bolha = cena.item("bolhaDeTexto");
        cena.quadros(1);
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("✓ ") + estado.outputs[1].name);
        QCOMPARE(cena.ilha.rootObject()->width(), largura);
        const QRectF lugar = bolha->mapRectToScene(QRectF(0, 0, bolha->width(), bolha->height()));
        QVERIFY2(lugar.left() >= 0 && lugar.right() <= largura,
                 qPrintable(QStringLiteral("%1 a %2 de %3").arg(lugar.left()).arg(lugar.right()).arg(largura)));
        // Sob o item, e dentro da janela se não coubesse centrada (GearBubbleRect, 111915-111920).
    }

    // No Wayland a roda chega sem o Shift a uma superfície sem foco de teclado; o estado das
    // teclas vem do compositor para `heldModifiers`, e a escolha vale ao soltá-lo.
    void oShiftSeguroNoCompositorTambemEscolheOutraSaida()
    {
        Cena cena;
        cena.modelo.setProperty("heldModifiers", int(Qt::ShiftModifier));
        cena.roda(cena.meio("volume"), -120);
        cena.modelo.advanceTime(2);
        QCOMPARE(cena.padrao(), QStringLiteral("alto-falantes"));
        cena.modelo.setProperty("heldModifiers", 0);
        cena.modelo.advanceTime(0.1);
        QCOMPARE(cena.padrao(), QStringLiteral("fones"));
        QCOMPARE(cena.som.state().volume, 0.5);
    }

    void oBotaoDoMeioNoItemSilencia()
    {
        Cena cena;
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, cena.meio("volume"));
        QVERIFY(cena.som.state().muted);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, cena.meio("volume"));
        QVERIFY(!cena.som.state().muted);
        // No relógio, o botão do meio não silencia.
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, cena.meio("hora"));
        QCOMPARE(cena.som.writes.size(), 2);
    }

    // Aberto pelo item, o painel mostra só o bloco "Som" (mod: Only::Sound, 78471).
    void oCliqueNoItemAbreOPainelDeSomSobAPilula()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        const QImage imagem = cena.imagem();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".bloco.png"));
        QCOMPARE(Cena::pintado(imagem), Cena::kPainel);
        // O nome da saída em uso e o "Mixer" estão escritos.
        QVERIFY(Cena::tinta(imagem, Cena::kSaidaEmUso.adjusted(0, 6, 0, -6)) > 20);
        QVERIFY(Cena::claros(imagem, Cena::kBotaoDoMixer.adjusted(12, 6, -12, -6)) > 10);
        // Abrir o painel não escreve nada na fonte.
        QCOMPARE(cena.som.writes, QStringList());
    }

    // O nome da saída abre a lista de saídas; a seta do cabeçalho volta ao bloco, e o painel
    // muda de tamanho junto.
    void aSaidaEmUsoAbreAsSaidasEASetaVoltaAoBloco()
    {
        Cena cena;
        cena.abreAsSaidas();
        QVERIFY(cena.noPainel(QStringLiteral("vistaDasSaidas"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("blocoDeSom"))->isVisible());
        const QImage imagem = cena.imagem();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".saidas.png"));
        // 16 + 36 (cabeçalho) + 3 × 40 + 16.
        QCOMPARE(Cena::pintado(imagem), Cena::kPainel.adjusted(0, 0, 0, 36 + 3 * 40 - 92));
        cena.vaiPara(Cena::kVolta);
        QVERIFY(cena.noPainel(QStringLiteral("blocoDeSom"))->isVisible());
        QCOMPARE(Cena::pintado(cena.imagem()), Cena::kPainel);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        QCOMPARE(cena.som.writes, QStringList());
    }

    // O botão "Mixer" abre o mixer; fechado e aberto de novo, o painel volta ao bloco.
    void oBotaoDoMixerAbreOMixerEOPainelReabreNoBloco()
    {
        Cena cena;
        cena.abreOMixer();
        QVERIFY(cena.noPainel(QStringLiteral("vistaDoMixer"))->isVisible());
        // 16 + 36 + a linha do dispositivo + 16.
        QCOMPARE(Cena::pintado(cena.imagem()), Cena::kPainel.adjusted(0, 0, 0, 36 + 46 - 92));
        cena.modelo.closePanel();
        cena.anda();
        cena.abre();
        QVERIFY(cena.noPainel(QStringLiteral("blocoDeSom"))->isVisible());
        QCOMPARE(Cena::pintado(cena.imagem()), Cena::kPainel);
    }

    // O controle do volume: cheio (claro) até o nível, o resto apagado.
    void oControleDeslizanteMostraOVolume()
    {
        Cena cena;
        cena.abre();
        const auto claroEm = [&](double valor) {
            return Cena::claros(cena.imagem(), QRect(Cena::nivel(Cena::kVolume, valor) - QPoint(2, 2), QSize(4, 4))) > 8;
        };
        QVERIFY(claroEm(0.3));
        QVERIFY(!claroEm(0.7));
        QCOMPARE(cena.noPainel(QStringLiteral("porcentagemDoSom"))->property("text").toString(), QStringLiteral("50%"));
        SoundState estado = cena.som.state();
        estado.volume = 0.9;
        cena.som.set(estado);
        QVERIFY(claroEm(0.7));
        // Mudo: vazio, e "Mudo" no lugar da porcentagem.
        estado.muted = true;
        cena.som.set(estado);
        QVERIFY(!claroEm(0.3));
        QCOMPARE(cena.noPainel(QStringLiteral("porcentagemDoSom"))->property("text").toString(), QStringLiteral("Mudo"));
    }

    void oControleDeslizanteMudaOVolume()
    {
        Cena cena;
        cena.abre();
        cena.clica(Cena::nivel(Cena::kVolume, 0.75));
        QVERIFY2(qAbs(cena.som.state().volume - 0.75) < 0.005, qPrintable(QString::number(cena.som.state().volume)));
        // Arrastar leva o volume junto.
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, Cena::nivel(Cena::kVolume, 0.75));
        QTest::mouseMove(&cena.painel, Cena::nivel(Cena::kVolume, 0.4));
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, Cena::nivel(Cena::kVolume, 0.4));
        QVERIFY2(qAbs(cena.som.state().volume - 0.4) < 0.005, qPrintable(QString::number(cena.som.state().volume)));
        // O painel continua aberto e o mudo não foi tocado.
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        QVERIFY(!cena.som.state().muted);
    }

    void oCliqueNoDesenhoDoVolumeSilencia()
    {
        Cena cena;
        cena.abre();
        cena.clica(Cena::kVolume.topLeft() + QPoint(14, 13));
        QVERIFY(cena.som.state().muted);
        QCOMPARE(cena.som.state().volume, 0.5);
        cena.clica(Cena::kVolume.topLeft() + QPoint(14, 13));
        QVERIFY(!cena.som.state().muted);
        QCOMPARE(cena.som.writes.size(), 2);
    }

    void aListaDeSaidasMostraOPadraoEEscolheOutro()
    {
        Cena cena;
        cena.abreAsSaidas();
        // A linha do padrão é realçada (a cor do texto a 8% sobre o preto) e tem a marca azul.
        const auto azuis = [&](int i) {
            const QRect marca(Cena::saida(i).right() - 36, Cena::saida(i).top(), 36, 40);
            return Cena::daCor(cena.imagem(), marca, QColor(0x0A, 0x85, 0xFF));
        };
        QVERIFY(azuis(0) > 0);
        QCOMPARE(azuis(1), 0);
        const QImage antes = cena.imagem();
        QVERIFY(qRed(antes.pixel(Cena::saida(0).topLeft() + QPoint(150, 4))) > 12);
        QVERIFY(qRed(antes.pixel(Cena::saida(1).topLeft() + QPoint(150, 4))) < 8);
        // Os três nomes estão escritos, depois do ícone do alto-falante.
        for (int i = 0; i < 3; ++i) {
            QVERIFY(Cena::claros(antes, Cena::saida(i).adjusted(40, 8, -40, -8)) > 20);
            QVERIFY(Cena::claros(antes, QRect(Cena::saida(i).topLeft() + QPoint(8, 10), QSize(20, 20))) > 10);
        }

        cena.clica(Cena::saida(1).center());
        QCOMPARE(cena.padrao(), QStringLiteral("fones"));
        QTest::mouseMove(&cena.painel, Cena::kPainel.bottomLeft() + QPoint(-20, 20));
        QCOMPARE(azuis(0), 0);
        QVERIFY(azuis(1) > 0);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        // De volta ao bloco, o nome é o da nova saída.
        cena.vaiPara(Cena::kVolta);
        QCOMPARE(cena.noPainel(QStringLiteral("nomeDaSaida"))->property("text").toString(), QStringLiteral("Fones de ouvido"));
    }

    // A marca da saída em uso tem a cor de destaque do Plasma, e muda junto com ela.
    void aMarcaDaSaidaTemACorDeDestaque()
    {
        Cena cena;
        cena.modelo.look()->setSystemColors(QColor(230, 40, 40), true);
        cena.abreAsSaidas();
        const QRect marca(Cena::saida(0).right() - 36, Cena::saida(0).top(), 36, 40);
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            cena.imagem().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".destaque.png"));
        QVERIFY(Cena::daCor(cena.imagem(), marca, QColor(230, 40, 40)) > 0);
        QCOMPARE(Cena::daCor(cena.imagem(), marca, QColor(0x0A, 0x85, 0xFF)), 0);
        cena.modelo.look()->setSystemColors(QColor(40, 200, 60), true);
        QVERIFY(Cena::daCor(cena.imagem(), marca, QColor(40, 200, 60)) > 0);
        QCOMPARE(Cena::daCor(cena.imagem(), marca, QColor(230, 40, 40)), 0);
    }

    // O mixer: o dispositivo primeiro, com o volume dele, depois cada aplicativo.
    void oMixerTemODispositivoECadaAplicativoComAPorcentagem()
    {
        Cena cena;
        cena.som.addStream(7, QStringLiteral("Tocador"), 0.8);
        cena.som.addStream(9, QStringLiteral("Navegador"), 0.25, true);
        cena.abreOMixer();
        const QImage imagem = cena.imagem();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".mixer.png"));
        // 16 + 36 + 3 × 46 + 16.
        QCOMPARE(Cena::pintado(imagem), Cena::kPainel.adjusted(0, 0, 0, 36 + 3 * 46 - 92));
        QCOMPARE(cena.porcentagem(QStringLiteral("dispositivoNoMixer")), QStringLiteral("50%"));
        QCOMPARE(cena.porcentagem(QStringLiteral("aplicativo0")), QStringLiteral("80%"));
        QCOMPARE(cena.porcentagem(QStringLiteral("aplicativo1")), QStringLiteral("Mudo"));
        // O controle de cada um: cheio até o nível; vazio no que está mudo.
        const auto claroEm = [&](int i, double valor) {
            return Cena::claros(imagem, QRect(Cena::nivel(Cena::volumeDoAplicativo(i), valor) - QPoint(2, 2), QSize(4, 4))) > 8;
        };
        QVERIFY(claroEm(0, 0.6));
        QVERIFY(!claroEm(0, 0.95));
        QVERIFY(!claroEm(1, 0.15));
        // O ícone do dispositivo silencia o dispositivo.
        cena.clica(Cena::iconeDaLinha(0));
        QVERIFY(cena.som.state().muted);
        QCOMPARE(cena.porcentagem(QStringLiteral("dispositivoNoMixer")), QStringLiteral("Mudo"));
    }

    void oCliqueNoIconeDeUmAplicativoOSilencia()
    {
        Cena cena;
        cena.som.addStream(7, QStringLiteral("Tocador"), 0.8);
        cena.som.addStream(9, QStringLiteral("Navegador"), 0.25, true);
        cena.abreOMixer();
        cena.clica(Cena::iconeDoAplicativo(0));
        QVERIFY(cena.som.state().streams.at(0).muted);
        QCOMPARE(cena.porcentagem(QStringLiteral("aplicativo0")), QStringLiteral("Mudo"));
        // Outro clique devolve o som; o do segundo aplicativo, que estava mudo, também.
        cena.clica(Cena::iconeDoAplicativo(0));
        cena.clica(Cena::iconeDoAplicativo(1));
        QVERIFY(!cena.som.state().streams.at(0).muted);
        QVERIFY(!cena.som.state().streams.at(1).muted);
        // Nada disso mexe no volume nem no mudo do dispositivo.
        QCOMPARE(cena.som.writes, (QStringList{QStringLiteral("mudo de 7 1"), QStringLiteral("mudo de 7 0"),
                                               QStringLiteral("mudo de 9 0")}));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
    }

    void oControleDeUmAplicativoMudaSoOVolumeDele()
    {
        Cena cena;
        cena.som.addStream(7, QStringLiteral("Tocador"), 0.8);
        cena.som.addStream(9, QStringLiteral("Navegador"), 0.25);
        cena.abreOMixer();
        // Arrastando: as linhas não são refeitas a cada mudança, o arrasto continua.
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, Cena::nivel(Cena::volumeDoAplicativo(1), 0.5));
        QTest::mouseMove(&cena.painel, Cena::nivel(Cena::volumeDoAplicativo(1), 0.7));
        QTest::mouseMove(&cena.painel, Cena::nivel(Cena::volumeDoAplicativo(1), 0.9));
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, Cena::nivel(Cena::volumeDoAplicativo(1), 0.9));
        QVERIFY2(qAbs(cena.som.state().streams.at(1).volume - 0.9) < 0.005,
                 qPrintable(QString::number(cena.som.state().streams.at(1).volume)));
        QCOMPARE(cena.som.state().streams.at(0).volume, 0.8);
        QCOMPARE(cena.som.state().volume, 0.5);
    }

    // O mouse passando sobre os controles, sem apertar, não pede nada.
    void oMouseSobreOsControlesSemCliqueNaoEscreveNada()
    {
        Cena cena;
        cena.som.addStream(7, QStringLiteral("Tocador"), 0.8);
        cena.abre();
        for (double valor : {0.1, 0.5, 0.9})
            QTest::mouseMove(&cena.painel, Cena::nivel(Cena::kVolume, valor));
        QTest::mouseMove(&cena.painel, Cena::kSaidaEmUso.center());
        QTest::mouseMove(&cena.painel, Cena::kBotaoDoMixer.center());
        cena.vaiPara(Cena::kBotaoDoMixer.center());
        for (double valor : {0.1, 0.5, 0.9})
            QTest::mouseMove(&cena.painel, Cena::nivel(Cena::volumeDoAplicativo(0), valor));
        QTest::mouseMove(&cena.painel, Cena::iconeDoAplicativo(0));
        QTest::mouseMove(&cena.painel, Cena::iconeDaLinha(0));
        QCOMPARE(cena.som.writes, QStringList());
    }

    // Mod: o painel aberto pelo mouse parado no item fica aberto depois de um clique nele,
    // também quando o clique cai em um controle.
    void oPainelAbertoPeloMouseParadoFicaDepoisDeUmCliqueEmUmControle()
    {
        Cena cena;
        cena.modelo.setHoverOpens(true);
        QTest::mouseMove(&cena.ilha, cena.meio("volume"));
        cena.modelo.advanceTime(0.45);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        QVERIFY(cena.modelo.panelQuiet());
        cena.anda();
        cena.vaiPara(Cena::kSaidaEmUso.topLeft() + QPoint(20, 12));
        QVERIFY(!cena.modelo.panelQuiet());
        cena.clica(Cena::saida(1).center());
        QCOMPARE(cena.padrao(), QStringLiteral("fones"));
    }

    // Com mais de oito aplicativos, o mixer mostra o dispositivo e oito e rola com a roda (no
    // mod, kMaxMixerApps, 44621, era quantos ele lia). A fonte continua com todos.
    void oMixerRolaComMaisDeOitoAplicativos()
    {
        Cena cena;
        for (int i = 0; i < 11; ++i)
            cena.som.addStream(20 + i, QStringLiteral("Aplicativo %1").arg(i), 0.5);
        cena.painel.resize(Cena::kLargura, 800);
        cena.abreOMixer();
        QCOMPARE(cena.modelo.sound()->streams().size(), 11);
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            cena.imagem().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral(".rolagem.png"));
        QCOMPARE(Cena::pintado(cena.imagem()), Cena::kPainel.adjusted(0, 0, 0, 36 + 9 * 46 - 92));
        // A última linha à vista é a do oitavo aplicativo.
        cena.clica(Cena::iconeDoAplicativo(7));
        QCOMPARE(cena.som.writes, QStringList{QStringLiteral("mudo de 27 1")});
        // Três dentes para baixo: a lista vai até o fim, o décimo primeiro na última linha.
        cena.rodaNoPainel(Cena::aplicativo(3).center(), -120);
        cena.rodaNoPainel(Cena::aplicativo(3).center(), -240);
        cena.clica(Cena::iconeDoAplicativo(7));
        QCOMPARE(cena.som.writes.last(), QStringLiteral("mudo de 30 1"));
        // Não passa do fim; para cima, volta ao começo, com o dispositivo.
        cena.rodaNoPainel(Cena::aplicativo(3).center(), -120);
        cena.clica(Cena::iconeDoAplicativo(7));
        QCOMPARE(cena.som.writes.last(), QStringLiteral("mudo de 30 0"));
        cena.rodaNoPainel(Cena::aplicativo(3).center(), 600);
        cena.clica(Cena::iconeDaLinha(0));
        QCOMPARE(cena.som.writes.last(), QStringLiteral("mudo 1"));
        // A rolagem não mexe no volume de ninguém, nem no tamanho do painel.
        QCOMPARE(cena.som.state().volume, 0.5);
        QCOMPARE(cena.som.writes.size(), 4);
        QCOMPARE(Cena::pintado(cena.imagem()), Cena::kPainel.adjusted(0, 0, 0, 36 + 9 * 46 - 92));
    }

    // Gurim OS: com microfones, o bloco mostra a saída e o microfone em uso, um em cada linha, e os
    // dois abrem a lista "Saída e microfone", onde o clique escolhe outro microfone.
    void oBlocoMostraOMicrofoneEALinhaAbreAListaComAsEntradas()
    {
        Cena cena;
        SoundState estado = cena.som.state();
        estado.inputs = {{QStringLiteral("mic"), QStringLiteral("Microfone interno"), true, QStringLiteral("microphone")},
                         {QStringLiteral("gurim.effects.mic"), QStringLiteral("Gurim Effects (microfone)"), false, QStringLiteral("microphone")}};
        cena.som.set(estado);
        cena.abre();
        cena.anda();
        QQuickItem *linha = cena.noPainel(QStringLiteral("linhaDaEntrada"));
        QVERIFY(linha && linha->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("nomeDaEntrada"))->property("text").toString(), QStringLiteral("Microfone interno"));
        QCOMPARE(cena.noPainel(QStringLiteral("blocoDeSom"))->height(), 92.0 + 28);
        const QString previa = qEnvironmentVariable("ILHA_PREVIA");
        if (!previa.isEmpty())
            cena.painel.grabWindow().save(previa + QStringLiteral("/som-bloco.png"));
        cena.clica(linha->mapToScene(QPointF(30, 12)).toPoint());
        cena.anda();
        QQuickItem *outra = cena.noPainel(QStringLiteral("entrada1"));
        QVERIFY(outra && outra->isVisible());
        if (!previa.isEmpty())
            cena.painel.grabWindow().save(previa + QStringLiteral("/som-lista.png"));
        cena.clica(outra->mapToScene(QPointF(outra->width() / 2, outra->height() / 2)).toPoint());
        QCOMPARE(cena.som.state().inputs.at(1).isDefault, true);
    }
};

ILHA_TEST_MAIN(TesteSomImagem)
#include "teste_som_imagem.moc"
