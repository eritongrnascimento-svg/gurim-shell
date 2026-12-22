// A pílula enchendo desenhada fora da tela (mod: DrawFill, 113349-113615): a cor do tipo até onde o
// trabalho chegou, a linha forte na borda de baixo, o pausado amarelo, o fim e as cores escolhidas.
// O progresso entra como a fonte diria; nenhum trabalho de verdade é tocado.
#include "aplicativo/notifications_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_notification_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <algorithm>
#include <cmath>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct CenaDoPreenchimento {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;

    // `entalhes`: 0 a pílula solta, 1 no meio, 3 três (`lugar`: qual); `emPe`: de lado, na borda esquerda;
    // `barra`: a Barra, que o atalho esconde na pílula pequena do relógio.
    CenaDoPreenchimento(int estilo = 0, int entalhes = 0, int lugar = 1, bool emPe = false, bool barra = false)
    {
        if (barra) {
            opcoes.setValue(QStringLiteral("islandBar"), 1);
            opcoes.setValue(QStringLiteral("islandHideClock"), 1);
        }
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandDownloadFill"), 1);
        opcoes.setValue(QStringLiteral("islandChargeFill"), 1);
        opcoes.setValue(QStringLiteral("islandFillStyle"), estilo);
        opcoes.setValue(QStringLiteral("islandFillCopyColor"), 0); // o padrão do mod para cópias é o azul (120974)
        bindOptions(opcoes, modelo);
        modelo.setNow(QTime(14, 5));
        if (entalhes)
            modelo.setPillNotches(entalhes);
        if (emPe)
            modelo.setPlace(0, 500);
        loadIslandSurface(ilha, &modelo, QSize(800, 600), entalhes ? modelo.notch(lugar) : nullptr);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        avanca(5);
    }
    void avanca(double segundos)
    {
        // Em passos de um décimo, como o relógio do aplicativo (e as molas, estáveis).
        for (double t = 0; t < segundos; t += 0.1) {
            modelo.advanceTime(0.1);
            QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, 0.1));
        }
    }
    void progresso(int estado, int milesimos, bool copia = true)
    {
        modelo.fill()->setProgress({estado, milesimos, copia, false});
        avanca(4);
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
    QRect corpo() { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect(); }
    // Um ponto da pílula em partes dela nos dois sentidos.
    QColor corEm(double x, double y)
    {
        QQuickItem *pilula = procura(ilha.rootObject(), QStringLiteral("pilula"));
        const QImage imagem = ilha.grabWindow();
        return imagem.pixelColor(pilula->mapToScene(QPointF(pilula->width() * x, pilula->height() * y)).toPoint());
    }
    // Um ponto da cena, em pixels da janela.
    QColor corNa(int x, int y) { return ilha.grabWindow().pixelColor(x, y); }
    // Um ponto da pílula: `x` e `y` em partes dela (a 4 px do topo, onde não há itens).
    QColor cor(double x, double y)
    {
        QQuickItem *pilula = procura(ilha.rootObject(), QStringLiteral("pilula"));
        const QImage imagem = ilha.grabWindow();
        const QPointF ponto = pilula->mapToScene(QPointF(pilula->width() * x, y < 0 ? pilula->height() + y : y));
        return imagem.pixelColor(ponto.toPoint());
    }
};

class TestePreenchimentoDaPilulaImagem : public QObject {
    Q_OBJECT
private slots:
    // Metade do trabalho: a metade da esquerda da pílula tem o verde (35%) e a da direita não; a linha
    // forte (95%) fica na borda de baixo só até a metade.
    void encheAteOndeChegou()
    {
        CenaDoPreenchimento cena;
        const QColor semFundo = cena.cor(0.85, 4);
        cena.progresso(ProgressState::Normal, 500);
        QVERIFY(cena.modelo.fill()->wanted());
        const QColor esquerda = cena.cor(0.15, 4);
        const QColor direita = cena.cor(0.85, 4);
        QVERIFY2(esquerda.green() > direita.green() + 30, qPrintable(esquerda.name() + " " + direita.name()));
        QCOMPARE(direita, semFundo);
        QVERIFY(esquerda.green() > esquerda.red() + 30);
        const QColor linhaEsquerda = cena.cor(0.15, -3);
        const QColor linhaDireita = cena.cor(0.85, -3);
        QVERIFY2(linhaEsquerda.green() > 140 && linhaEsquerda.green() > linhaDireita.green() + 80,
                 qPrintable(linhaEsquerda.name() + " " + linhaDireita.name()));
        // Cheia, a pílula toda; acabou perto do fim, ela se esvazia depois do clarão.
        cena.progresso(ProgressState::Normal, 1000);
        QVERIFY(cena.cor(0.85, 4).green() > semFundo.green() + 30);
        cena.modelo.fill()->setProgress({});
        cena.avanca(4);
        QVERIFY(!cena.modelo.fill()->wanted());
        QCOMPARE(cena.cor(0.85, 4), semFundo);
    }

    // Mod 113164-113166: pausado é amarelo (o vermelho passa o verde), erro é vermelho.
    void pausadoAmareloEErroVermelho()
    {
        CenaDoPreenchimento cena;
        cena.progresso(ProgressState::Paused, 600);
        const QColor amarelo = cena.cor(0.15, -3);
        QVERIFY2(amarelo.red() > 140 && amarelo.green() > 100 && amarelo.blue() < 80, qPrintable(amarelo.name()));
        cena.progresso(ProgressState::Error, 600);
        cena.avanca(1);
        const QColor vermelho = cena.cor(0.15, -3);
        QVERIFY2(vermelho.red() > 180 && vermelho.green() < 90, qPrintable(vermelho.name()));
    }

    // Mod 35323-35343: o azul, o destaque do Plasma e a cor própria, de cada tipo; a carga tem a sua.
    void asCoresEscolhidas()
    {
        CenaDoPreenchimento cena;
        cena.opcoes.setValue(QStringLiteral("islandFillCopyColor"), 1);
        cena.progresso(ProgressState::Normal, 500, true);
        const QColor azul = cena.cor(0.15, -3);
        QVERIFY2(azul.blue() > 200 && azul.red() < 60, qPrintable(azul.name()));
        cena.opcoes.setValue(QStringLiteral("islandFillColor"), 3);
        cena.opcoes.setValue(QStringLiteral("islandFillOwnColor"), 0xFF00FF);
        cena.progresso(ProgressState::Normal, 500, false);
        cena.avanca(6); // um download só vale depois de 5 s
        const QColor propria = cena.cor(0.15, -3);
        QVERIFY2(propria.red() > 200 && propria.blue() > 200 && propria.green() < 80, qPrintable(propria.name()));
    }

    // Mod 113167-113176: a carga da bateria enche enquanto carrega, com a cor dela.
    void aCargaEnche()
    {
        CenaDoPreenchimento cena;
        cena.opcoes.setValue(QStringLiteral("islandFillChargeColor"), 1);
        cena.modelo.fill()->setCharge(true, 50, true);
        cena.avanca(4);
        QVERIFY(cena.modelo.fill()->wanted());
        const QColor azul = cena.cor(0.15, -3);
        QVERIFY2(azul.blue() > 200 && azul.red() < 60, qPrintable(azul.name()));
        cena.modelo.fill()->setCharge(true, 50, false);
        cena.avanca(4);
        QVERIFY(!cena.modelo.fill()->wanted());
    }

    // Os três estilos desenham (a onda e o brilho não derrubam a pílula) e o fim "feito" pisca.
    void osEstilosDesenham()
    {
        for (int estilo : {1, 2}) {
            CenaDoPreenchimento cena(estilo);
            cena.progresso(ProgressState::Normal, 500);
            cena.avanca(1.3);
            QVERIFY(cena.cor(0.1, 4).green() > cena.cor(0.9, 4).green() + 20);
        }
        CenaDoPreenchimento cena;
        cena.progresso(ProgressState::Normal, 990);
        cena.modelo.fill()->setProgress({});
        cena.avanca(0.3);
        QCOMPARE(cena.modelo.fill()->end(), 1);
        QVERIFY(cena.cor(0.9, 4).green() > 60); // o clarão e o preenchimento
    }

    // Mod 113449-113472: na onda líquida a frente do preenchimento ondula (a borda da direita não é uma
    // reta); no estilo simples ela é reta. Mede, linha a linha, até onde o verde chega.
    void aOndaOndulaAFrenteESimplesNao()
    {
        auto frente = [](int estilo) {
            CenaDoPreenchimento cena(estilo);
            const QColor vazio = cena.cor(0.97, 4);
            cena.progresso(ProgressState::Normal, 500);
            QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
            const QImage imagem = cena.ilha.grabWindow();
            const QPointF o = pilula->mapToScene(QPointF(0, 0));
            int menor = 100000, maior = -1;
            // As linhas de cima e de baixo, onde a hora e a seta não chegam.
            for (int y : {2, 3, 5, 7, 22, 24, 26, 27}) {
                int ate = 0;
                for (int x = int(pilula->width() * 0.2); x < int(pilula->width() * 0.8); ++x)
                    if (imagem.pixelColor(int(o.x()) + x, int(o.y()) + y).green() > vazio.green() + 12)
                        ate = x;
                menor = std::min(menor, ate);
                maior = std::max(maior, ate);
            }
            return maior - menor;
        };
        const int onda = frente(1), simples = frente(0);
        QVERIFY2(onda >= 2, qPrintable(QString::number(onda)));
        QVERIFY2(simples <= 1, qPrintable(QString::number(simples)));
    }

    // Mod 113493-113511: as bolhas da onda líquida são pontos claros (a cor do tipo a 60% do caminho ao
    // branco) no que está cheio, que o estilo simples não tem.
    void asBolhasSaoPontosClaros()
    {
        auto claros = [](int estilo) {
            CenaDoPreenchimento cena(estilo);
            cena.progresso(ProgressState::Normal, 800);
            const QColor chao = cena.cor(0.04, 4);
            QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
            int total = 0;
            // Várias fases: cada bolha sobe em 2 a 4 s.
            for (int quadro = 0; quadro < 8; ++quadro) {
                cena.avanca(0.5);
                const QImage imagem = cena.ilha.grabWindow();
                const QPointF o = pilula->mapToScene(QPointF(0, 0));
                for (int y = 3; y < 24; ++y)
                    for (int x = int(pilula->width() * 0.03); x < int(pilula->width() * 0.12); ++x)
                        total += imagem.pixelColor(int(o.x()) + x, int(o.y()) + y).red() > chao.red() + 25;
            }
            return total;
        };
        const int liquido = claros(1), simples = claros(0);
        QVERIFY2(liquido > simples, qPrintable(QString::number(liquido) + " " + QString::number(simples)));
    }

    // Mod 113512-113545: o brilho é um gradiente radial na frente: mais claro no centro e esmaecendo
    // até a borda, passando da frente para o que ainda não está cheio; o estilo simples não tem luz ali.
    void oBrilhoEUmGradienteRadial()
    {
        CenaDoPreenchimento simples(0), brilho(2);
        for (CenaDoPreenchimento *cena : {&simples, &brilho})
            cena->progresso(ProgressState::Normal, 500);
        // Na frente (a 50%) e adiante; em y = 4 o gradiente ainda vale e não há itens.
        const QColor semLuz = simples.cor(0.54, 4);
        const QColor perto = brilho.cor(0.54, 4);
        const QColor meio = brilho.cor(0.66, 4);
        const QColor longe = brilho.cor(0.90, 4);
        QVERIFY2(perto.red() > semLuz.red() + 6, qPrintable(perto.name() + " " + semLuz.name()));
        QVERIFY2(perto.red() >= meio.red() && meio.red() >= longe.red(), qPrintable(perto.name() + " " + meio.name() + " " + longe.name()));
        QVERIFY2(perto.red() > longe.red() + 4, qPrintable(perto.name() + " " + longe.name()));
    }

    // Mod 113546-113557: as partículas são pontos que ficam para trás da luz, no que está cheio.
    void asParticulasFicamParaTras()
    {
        auto claros = [](int estilo) {
            CenaDoPreenchimento cena(estilo);
            cena.progresso(ProgressState::Normal, 800);
            QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
            const QColor chao = cena.cor(0.04, 4);
            int total = 0;
            for (int quadro = 0; quadro < 6; ++quadro) {
                cena.avanca(0.2);
                const QImage imagem = cena.ilha.grabWindow();
                const QPointF o = pilula->mapToScene(QPointF(0, 0));
                for (int y = 8; y < 22; ++y)
                    for (int x = int(pilula->width() * 0.05); x < int(pilula->width() * 0.2); ++x)
                        total += imagem.pixelColor(int(o.x()) + x, int(o.y()) + y).red() > chao.red() + 25;
            }
            return total;
        };
        const int brilho = claros(2), simples = claros(0);
        QVERIFY2(brilho > simples, qPrintable(QString::number(brilho) + " " + QString::number(simples)));
    }

    // Mod 113398-113417: num entalhe o preenchimento enche também os ombros (as curvas entre o corpo e
    // a borda de cima): com o trabalho cheio, o ombro dos dois lados tem a cor; sem trabalho, não.
    void oPreenchimentoEncheOsOmbrosDoEntalhe()
    {
        CenaDoPreenchimento cena(0, 1, 1);
        const QRect corpo = cena.corpo();
        const int ombro = cena.modelo.notchShoulder();
        QVERIFY(ombro >= 4);
        // Um ponto dentro do ombro: encostado na quina de cima, onde a curva sai da borda.
        const int esquerda = corpo.left() - 1, direita = corpo.right() + 2;
        const QColor vazioE = cena.corNa(esquerda, 1), vazioD = cena.corNa(direita, 1);
        QVERIFY(vazioE.alpha() > 200 && vazioD.alpha() > 200); // é a forma do entalhe, ainda sem encher
        cena.progresso(ProgressState::Normal, 1000);
        const QColor cheioE = cena.corNa(esquerda, 1), cheioD = cena.corNa(direita, 1);
        QVERIFY2(cheioE.green() > vazioE.green() + 20, qPrintable(cheioE.name() + " " + vazioE.name()));
        QVERIFY2(cheioD.green() > vazioD.green() + 20, qPrintable(cheioD.name() + " " + vazioD.name()));
        // Fora da curva (o canto de baixo do ombro, longe do corpo) continua vazio.
        QCOMPARE(cena.corNa(corpo.left() - ombro, corpo.top() + ombro + 3).alpha(), 0);
        cena.modelo.fill()->setProgress({});
        cena.avanca(4);
        QCOMPARE(cena.corNa(esquerda, 1), vazioE);
    }

    // O trecho que ainda não chegou à ponta da direita não enche o ombro dela: a 30%, só o da esquerda.
    void aTrintaPorCentoSoEncheOOmbroDaEsquerda()
    {
        CenaDoPreenchimento cena(0, 1, 1);
        const QRect corpo = cena.corpo();
        const QColor vazioE = cena.corNa(corpo.left() - 1, 1), vazioD = cena.corNa(corpo.right() + 2, 1);
        cena.progresso(ProgressState::Normal, 300);
        QVERIFY(cena.corNa(corpo.left() - 1, 1).green() > vazioE.green() + 20);
        QCOMPARE(cena.corNa(corpo.right() + 2, 1), vazioD);
    }

    // Na borda da tela o entalhe não tem ombro daquele lado: nada a encher ali (o da esquerda, no
    // canto), e o outro lado enche como os demais.
    void noCantoDaTelaSoEncheOOmbroDeDentro()
    {
        CenaDoPreenchimento cena(0, 3, 0);
        const QRect corpo = cena.corpo();
        QCOMPARE(corpo.left(), 0);
        const QColor vazioD = cena.corNa(corpo.right() + 2, 1);
        cena.progresso(ProgressState::Normal, 1000);
        QVERIFY(cena.corNa(corpo.right() + 2, 1).green() > vazioD.green() + 20);
    }

    // Mod 113437-113445 e 113480-113487: a pílula em pé enche de cima para baixo e a linha forte fica na
    // lateral que olha a tela.
    void aPilulaEmPeEnchePorCima()
    {
        CenaDoPreenchimento cena(0, 0, 1, true);
        QVERIFY(cena.ilha.rootObject()->property("emPe").toBool());
        cena.progresso(ProgressState::Normal, 500);
        const QColor cima = cena.corEm(0.5, 0.2), baixo = cena.corEm(0.5, 0.8);
        QVERIFY2(cima.green() > baixo.green() + 25, qPrintable(cima.name() + " " + baixo.name()));
        // A linha forte, na lateral junto à borda da tela (a da esquerda, aqui): só até a metade.
        QVERIFY2(cena.corEm(0.04, 0.2).green() > cena.corEm(0.04, 0.8).green() + 60,
                 qPrintable(cena.corEm(0.04, 0.2).name() + " " + cena.corEm(0.04, 0.8).name()));
        // Cheia, a pílula toda.
        cena.progresso(ProgressState::Normal, 1000);
        QVERIFY(cena.corEm(0.5, 0.8).green() > baixo.green() + 20);
    }

    // Mod 108527, 108784 e 108790: com o aviso saindo da pílula, o preenchimento (e o anel da bateria)
    // some com `1 - aviso * 3`: a um terço do caminho do aviso já não se vê.
    void oPreenchimentoCedeAoAviso()
    {
        CenaDoPreenchimento cena;
        cena.progresso(ProgressState::Normal, 500);
        const QColor cheio = cena.cor(0.15, 4);
        const QColor vazio = cena.cor(0.85, 4);
        QVERIFY(cheio.green() > vazio.green() + 30);
        cena.modelo.fill()->setBanner(0, 0.1); // sobra 70%
        cena.avanca(0.1);
        const QColor cedendo = cena.cor(0.15, 4);
        QVERIFY2(cedendo.green() < cheio.green() && cedendo.green() > vazio.green() + 8, qPrintable(cedendo.name()));
        cena.modelo.fill()->setBanner(0, 0.34);
        cena.avanca(0.1);
        QCOMPARE(cena.cor(0.15, 4), vazio);
        cena.modelo.fill()->setBanner(0, 0);
        cena.avanca(0.1);
        QVERIFY(cena.cor(0.15, 4).green() > vazio.green() + 30); // a faixa de luz passa: não é igual a `cheio`
        Q_UNUSED(cheio);
    }

    // O aviso de verdade: ao sair da pílula, a superfície dos painéis leva o quanto saiu ao modelo e o
    // preenchimento some.
    void oAvisoDeVerdadeEsvaziaAPilula()
    {
        CenaDoPreenchimento cena;
        FakeNotificationSource fonte;
        bindNotificationSource(fonte, cena.modelo);
        fonte.setAvailable(true);
        QQuickView painel;
        painel.resize(800, 600);
        loadPanelSurface(painel, &cena.modelo, cena.ilha.rootObject());
        painel.show();
        (void)QTest::qWaitForWindowExposed(&painel);
        cena.progresso(ProgressState::Normal, 500);
        const QColor cheio = cena.cor(0.15, 4);
        QCOMPARE(cena.modelo.fill()->bannerLeft(), 1.0);
        fonte.send(FakeNotificationSource::notification(7, QStringLiteral("firefox")));
        QCoreApplication::processEvents();
        (void)painel.grabWindow();
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QCoreApplication::processEvents();
        QVERIFY(cena.modelo.fill()->banner() > 0.9);
        QCOMPARE(cena.modelo.fill()->bannerLeft(), 0.0);
        QVERIFY2(cena.cor(0.15, 4).green() < cheio.green() - 15, qPrintable(cena.cor(0.15, 4).name() + " " + cheio.name()));
    }

    // Mod 113457-113472: a frente da onda líquida é o polígono de treze pontos do mod, com lados
    // oblíquos entre eles, e não doze degraus: a frente de cada linha de pixels fica onde o polígono
    // está (a média na linha: a alfa de cada pixel é a parte coberta dele).
    void aOndaSegueOPoligonoDoMod()
    {
        CenaDoPreenchimento cena(1);
        cena.progresso(ProgressState::Normal, 500);
        for (double t : {0.0, 0.13, 0.31, 0.5}) {
            cena.avanca(t);
            QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
            QObject *preen = pilula->property("preenchimento").value<QObject *>();
            QVERIFY(preen);
            const double fase = preen->property("fase").toDouble(), ate = preen->property("ate").toDouble();
            const double escala = preen->property("escala").toDouble();
            const double alta = pilula->height();
            const double amplitude = std::min(std::round(3 * escala), ate / 2);
            auto ponta = [&](int k) { return ate - amplitude + amplitude * std::sin(k * 6.2832 / 12 * 0.9 + fase * 3.5); };
            const QImage imagem = cena.ilha.grabWindow();
            const QPointF o = pilula->mapToScene(QPointF(0, 0));
            double soma = 0, soma2 = 0;
            int linhas = 0;
            // As linhas de cima, sem itens nem bolhas (a primeira é cortada ao meio pela borda).
            for (int y : {2, 3, 4}) {
                const int py = int(std::round(o.y())) + y, px = int(std::round(o.x()));
                const double vazio = imagem.pixelColor(px + int(pilula->width() * 0.97), py).green();
                const double cheio = imagem.pixelColor(px + int(pilula->width() * 0.3), py).green();
                double comprimento = 0;
                for (int x = int(pilula->width() * 0.3); x < int(pilula->width() * 0.9); ++x)
                    comprimento += std::clamp((imagem.pixelColor(px + x, py).green() - vazio) / (cheio - vazio), 0.0, 1.0);
                const double k = (y + 0.5) / alta * 12;
                const int k0 = std::min(int(k), 11);
                const double esperado = ponta(k0) + (ponta(k0 + 1) - ponta(k0)) * (k - k0) - int(pilula->width() * 0.3);
                soma += comprimento - esperado;
                soma2 += (comprimento - esperado) * (comprimento - esperado);
                ++linhas;
            }
            // Tirado o desvio de sempre (a posição da pílula em pixels), o erro é de uma fração de pixel.
            const double media = soma / linhas, erro = std::sqrt(soma2 / linhas - media * media);
            QVERIFY2(erro < 0.1, qPrintable(QString::number(erro)));
        }
    }

    // Mod 113398-113417: o corpo do entalhe é recortado pela forma dele, de cima reta; sem isso o canto
    // de cima ficaria redondo como o da pílula solta.
    void oCantoDeCimaDoEntalheEncheReto()
    {
        CenaDoPreenchimento cena(0, 1, 1);
        const QRect corpo = cena.corpo();
        const QColor vazio = cena.corNa(corpo.left() + 1, 0);
        cena.progresso(ProgressState::Normal, 1000);
        QVERIFY2(cena.corNa(corpo.left() + 1, 0).green() > vazio.green() + 20, qPrintable(cena.corNa(corpo.left() + 1, 0).name()));
    }

    // Mod 113493-113511 e 113546-113557: as bolhas e as partículas vão de uma ponta à outra da forma
    // inteira, os ombros também (as pintas do Preenchimento têm x de -ombro até o corpo mais o ombro).
    void asPintasChegamAosOmbros()
    {
        CenaDoPreenchimento cena(1, 1, 1);
        cena.progresso(ProgressState::Normal, 1000);
        QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
        QObject *preen = pilula->property("preenchimento").value<QObject *>();
        const double ombro = cena.modelo.notchShoulder();
        QVERIFY(ombro >= 4);
        QCOMPARE(preen->property("esq").toDouble(), -ombro);
        QCOMPARE(preen->property("dir").toDouble(), pilula->width() + ombro);
        double menor = 1e9, maior = -1e9;
        for (int i = 0; i < 40; ++i) {
            cena.avanca(0.3);
            for (const QVariant &p : preen->property("pintas").toList()) {
                menor = std::min(menor, p.toMap()["x"].toDouble());
                maior = std::max(maior, p.toMap()["x"].toDouble());
            }
        }
        QVERIFY2(menor >= -ombro && maior <= pilula->width() + ombro, qPrintable(QString::number(menor) + " " + QString::number(maior)));
    }

    // A forma do entalhe sozinha, com as camadas pedidas.
    static QImage ombrosCom(const QVariantMap &camadas, QRectF corpo, double raio, double ombro)
    {
        QQuickView view;
        view.setColor(Qt::transparent);
        view.resize(220, 60);
        QVariantMap iniciais = camadas;
        iniciais.insert(QStringLiteral("corpo"), corpo);
        iniciais.insert(QStringLiteral("raio"), raio);
        iniciais.insert(QStringLiteral("ombro"), ombro);
        iniciais.insert(QStringLiteral("color"), QColor(Qt::black));
        view.setInitialProperties(iniciais);
        view.setSource(QUrl(QStringLiteral("qrc:/ilha/Entalhe.qml")));
        if (view.status() != QQuickView::Ready)
            return {};
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        return view.grabWindow();
    }

    // Mod 113398-113417, 113476-113492: a linha forte da borda de baixo chega ao ombro quando ele passa
    // da altura da pílula menos a espessura (uma pílula baixa e um ombro grande): só a faixa de baixo.
    void aLinhaForteEntraNosOmbros()
    {
        QVariantMap linha{{QStringLiteral("cor"), QColor(255, 0, 0)}, {QStringLiteral("espessura"), 3.0},
                          {QStringLiteral("esquerda"), true}, {QStringLiteral("direita"), true}};
        const QImage imagem = ombrosCom({{QStringLiteral("camadaDaLinha"), linha}}, QRectF(60, 0, 100, 6), 0, 12);
        QVERIFY(!imagem.isNull());
        // A faixa de 3 px de baixo (y de 3 a 6): dentro da curva e junto ao corpo é vermelho...
        QVERIFY2(imagem.pixelColor(59, 3).red() > 200 && imagem.pixelColor(59, 3).green() < 40, qPrintable(imagem.pixelColor(59, 3).name()));
        QVERIFY2(imagem.pixelColor(160, 3).red() > 200 && imagem.pixelColor(160, 3).green() < 40, qPrintable(imagem.pixelColor(160, 3).name()));
        // ...acima dela o ombro é só a forma do entalhe, e fora da curva não há nada.
        QVERIFY2(imagem.pixelColor(59, 1).red() < 40, qPrintable(imagem.pixelColor(59, 1).name()));
        QCOMPARE(imagem.pixelColor(52, 4).alpha(), 0);
    }

    // Mod 113493-113511 (as bolhas recortadas pela forma, 113371): um círculo que passa da curva do
    // ombro só aparece dentro dela.
    void umaBolhaNoOmbroSoApareceDentroDaCurva()
    {
        QVariantMap pintas{{QStringLiteral("cor"), QColor(255, 255, 255)}, {QStringLiteral("opacidade"), 1.0},
                           {QStringLiteral("esquerda"), true}, {QStringLiteral("direita"), true},
                           {QStringLiteral("pintas"), QVariantList{QVariantMap{{QStringLiteral("x"), -4.0}, {QStringLiteral("y"), 3.0},
                                                                               {QStringLiteral("r"), 2.0}, {QStringLiteral("a"), 1.0}}}}};
        // O corpo em x = 50: a curva do ombro, a 3 px do alto, está em x = 45,9.
        const QImage imagem = ombrosCom({{QStringLiteral("camadaDasPintas"), pintas}}, QRectF(50, 0, 100, 30), 8, 12);
        QVERIFY(!imagem.isNull());
        QVERIFY2(imagem.pixelColor(47, 3).red() > 200, qPrintable(imagem.pixelColor(47, 3).name()));
        QCOMPARE(imagem.pixelColor(44, 3).alpha(), 0); // o círculo passa da curva: aí não há forma
        QVERIFY2(imagem.pixelColor(49, 15).red() < 40, qPrintable(imagem.pixelColor(49, 15).name())); // longe do círculo, só o entalhe
    }

    // Mod 108528: a Barra fechando na pílula pequena do relógio esvazia o preenchimento (`1 - clock * 3`),
    // antes de a pílula virar linha: com a barra a 40% do caminho ele já não aparece.
    void aBarraFechandoNoRelogioEsvaziaOPreenchimento()
    {
        auto cor = [](bool comProgresso, double *aparece) {
            CenaDoPreenchimento cena(0, 0, 1, false, true);
            QQuickItem *pilula = CenaDoPreenchimento::procura(cena.ilha.rootObject(), QStringLiteral("pilula"));
            if (comProgresso)
                cena.progresso(ProgressState::Normal, 1000);
            else
                cena.avanca(4);
            const QColor aberta = cena.cor(0.5, 3);
            cena.modelo.toggleMinimized();
            for (int i = 0; i < 200 && pilula->property("e").toDouble() > 0.6; ++i)
                cena.avanca(0.1);
            *aparece = comProgresso ? pilula->property("preenchimento").value<QObject *>()->property("aparece").toDouble() : 0.0;
            return std::make_pair(aberta, cena.cor(0.5, 3));
        };
        double aparece = 1, ignorado = 0;
        const auto [aberta, fechando] = cor(true, &aparece);
        const auto [semAberta, semFechando] = cor(false, &ignorado);
        QVERIFY2(aberta.green() > semAberta.green() + 20, qPrintable(aberta.name() + " " + semAberta.name()));
        QCOMPARE(aparece, 0.0);
        QVERIFY2(qAbs(fechando.green() - semFechando.green()) <= 2, qPrintable(fechando.name() + " " + semFechando.name()));
    }
};

ILHA_TEST_MAIN(TestePreenchimentoDaPilulaImagem)
#include "teste_preenchimento_da_pilula_imagem.moc"
