// A pílula como barra de progresso (mod: UpdateFill, 113144-113223): o que enche e com que cor, o
// download parado que aparece pausado, o fim feito ou cancelado e a carga da bateria. Sem rede e
// sem trabalhos de verdade: o progresso entra como o que as fontes dizem.
#include "apoio/teste.h"
#include "modelo/fill_model.h"

class TestePreenchimentoDaPilula : public QObject {
    Q_OBJECT

    static FillOptions ligado(bool carga = false)
    {
        FillOptions options;
        options.download = true;
        options.charge = carga;
        return options;
    }
    static ProgressReading leitura(int estado, int milesimos, bool copia = false, bool navegador = false)
    {
        return {estado, milesimos, copia, navegador};
    }
    // O tempo passa em passos de um décimo, como o relógio do aplicativo.
    static void passa(FillModel &fill, double segundos)
    {
        for (int i = 0; i < qRound(segundos * 10); ++i)
            fill.advanceTime(0.1);
    }

private slots:
    // Mod 113157: sem a opção a pílula não enche, com qualquer progresso.
    void semAOpcaoNaoEnche()
    {
        FillModel fill;
        fill.setProgress(leitura(ProgressState::Normal, 500, true));
        QVERIFY(!fill.wanted());
        fill.setOptions(ligado());
        QVERIFY(fill.wanted());
        QCOMPARE(fill.target(), 0.5);
    }

    // Mod 13147: um progresso novo só vale depois de 5 s (um app que mostra um por um instante não
    // enche a pílula); o das cópias de arquivos vale na hora.
    void umDownloadSoEnchePassadosCincoSegundos()
    {
        FillModel fill;
        fill.setOptions(ligado());
        fill.setProgress(leitura(ProgressState::Normal, 300));
        QVERIFY(!fill.wanted());
        passa(fill, 4.8);
        QVERIFY(!fill.wanted());
        passa(fill, 0.4);
        QVERIFY(fill.wanted());
        QCOMPARE(fill.target(), 0.3);
        FillModel copia;
        copia.setOptions(ligado());
        copia.setProgress(leitura(ProgressState::Normal, 300, true));
        QVERIFY(copia.wanted());
    }

    // Mod 113159-113166: sem valor enche inteira (e a faixa de luz anda); erro é vermelho, pausado
    // amarelo; as cores são as de cada tipo (35323-35343).
    void asCoresEOsEstados()
    {
        FillModel fill;
        FillOptions options = ligado();
        options.color[FillCopies] = 1;
        fill.setOptions(options);
        fill.setProgress(leitura(ProgressState::Normal, 400, true));
        QCOMPARE(fill.color(), QColor(0x0A, 0x84, 0xFF));
        fill.setProgress(leitura(ProgressState::Normal, 400, false));
        passa(fill, 5.1);
        QCOMPARE(fill.color(), QColor(0x30, 0xD1, 0x58));
        fill.setProgress(leitura(ProgressState::Paused, 400));
        QCOMPARE(fill.color(), QColor::fromRgbF(1.0f, 0.8f, 0.0f));
        QCOMPARE(fill.state(), ProgressState::Paused);
        fill.setProgress(leitura(ProgressState::Error, 400));
        QCOMPARE(fill.color(), QColor::fromRgbF(1.0f, 0.27f, 0.23f));
        fill.setProgress(leitura(ProgressState::Indeterminate, 0));
        QVERIFY(fill.unknown());
        QCOMPARE(fill.target(), 1.0);
        // O destaque do Plasma e a cor própria.
        options.color[FillDownloads] = 2;
        fill.setOptions(options);
        fill.setAccent(QColor(0x11, 0x22, 0x33));
        fill.setProgress(leitura(ProgressState::Normal, 400));
        QCOMPARE(fill.color(), QColor(0x11, 0x22, 0x33));
        options.color[FillDownloads] = 3;
        options.own[FillDownloads] = QColor(0xAA, 0xBB, 0xCC);
        fill.setOptions(options);
        QCOMPARE(fill.color(), QColor(0xAA, 0xBB, 0xCC));
    }

    // Mod 113130-113136 e 5809-5815: o navegador nunca diz que pausou; parado há 30 s aparece
    // pausado (amarelo), e volta a andar quando o valor muda. Só navegadores, e só com a opção.
    void oDownloadParadoApareceComoPausado()
    {
        FillModel fill;
        fill.setOptions(ligado());
        fill.setProgress(leitura(ProgressState::Normal, 120, false, true));
        passa(fill, 29);
        QCOMPARE(fill.state(), ProgressState::Normal);
        passa(fill, 1.5);
        QCOMPARE(fill.state(), ProgressState::Paused);
        QCOMPARE(fill.color(), QColor::fromRgbF(1.0f, 0.8f, 0.0f));
        QCOMPARE(fill.target(), 0.12);
        fill.setProgress(leitura(ProgressState::Normal, 130, false, true));
        QCOMPARE(fill.state(), ProgressState::Normal);
        // Sem a opção, ou de um app que não é navegador, nada pausa.
        FillOptions options = ligado();
        options.stalled = false;
        fill.setOptions(options);
        passa(fill, 40);
        QCOMPARE(fill.state(), ProgressState::Normal);
        FillModel outro;
        outro.setOptions(ligado());
        outro.setProgress(leitura(ProgressState::Normal, 120, false, false));
        passa(outro, 40);
        QCOMPARE(outro.state(), ProgressState::Normal);
    }

    // Mod 113183-113203: o que acabou perto do fim brilha (feito) por 1,3 s; o que sumiu antes
    // escorre de volta (cancelado) por 0,9 s; sem animações, nada se vê (AnimationSeconds, 2956).
    void ofimFeitoOuCancelado()
    {
        FillModel feito;
        feito.setOptions(ligado());
        feito.setProgress(leitura(ProgressState::Normal, 990, true));
        feito.setProgress({});
        QCOMPARE(feito.end(), 1);
        QVERIFY(feito.wanted());
        QCOMPARE(feito.target(), 1.0);
        passa(feito, 1.4);
        QCOMPARE(feito.end(), 0);
        QVERIFY(!feito.wanted());

        FillModel cancelado;
        cancelado.setOptions(ligado());
        cancelado.setProgress(leitura(ProgressState::Normal, 400, true));
        cancelado.setProgress({});
        QCOMPARE(cancelado.end(), 2);
        QCOMPARE(cancelado.target(), 0.0);
        passa(cancelado, 0.5);
        QVERIFY(cancelado.wanted());
        passa(cancelado, 0.6);
        QVERIFY(!cancelado.wanted());

        FillModel semAnimacoes;
        semAnimacoes.setOptions(ligado());
        semAnimacoes.setAnimations(2, 100);
        semAnimacoes.setProgress(leitura(ProgressState::Normal, 990, true));
        semAnimacoes.setProgress({});
        QVERIFY(!semAnimacoes.wanted());
        QCOMPARE(semAnimacoes.end(), 0);
    }

    // Mod 113167-113176: a carga enche só carregando de fato e abaixo de 100%; um download ganha dela.
    void aCargaDaBateria()
    {
        FillModel fill;
        FillOptions options = ligado(true);
        options.download = false;
        fill.setOptions(options);
        fill.setCharge(true, 62, true);
        QVERIFY(fill.wanted());
        QCOMPARE(fill.target(), 0.62);
        QVERIFY(!fill.download());
        QCOMPARE(fill.color(), QColor(0x30, 0xD1, 0x58));
        fill.setCharge(true, 62, false); // na tomada, segurada por um limite de carga
        QVERIFY(!fill.wanted());
        fill.setCharge(true, 100, true);
        QVERIFY(!fill.wanted());
        fill.setCharge(false, 0, true); // sem bateria
        QVERIFY(!fill.wanted());
        fill.setCharge(true, 40, true);
        options.color[FillCharge] = 1;
        fill.setOptions(options);
        QCOMPARE(fill.color(), QColor(0x0A, 0x84, 0xFF));
        // Com a de downloads ligada também, um download passa na frente.
        options.download = true;
        fill.setOptions(options);
        fill.setProgress(leitura(ProgressState::Normal, 700, true));
        QCOMPARE(fill.target(), 0.7);
        QVERIFY(fill.download());
        // A carga não termina "feita" nem "cancelada".
        // O download que some escorre de volta (cancelado, mod 113187) e só depois volta a carga.
        fill.setProgress({});
        QCOMPARE(fill.end(), 2);
        passa(fill, 1.5);
        QCOMPARE(fill.end(), 0);
        QCOMPARE(fill.target(), 0.4);
        QVERIFY(!fill.download());
    }

    // Mod 120201-120203: logo depois de ligar o computador, os apps que se restauram não enchem a
    // pílula.
    void aguardaDepoisDeLigarOComputador()
    {
        FillModel fill;
        fill.setOptions(ligado());
        fill.suppressProgressFor(30);
        fill.setProgress(leitura(ProgressState::Normal, 500, true));
        QVERIFY(!fill.wanted());
        passa(fill, 30.2);
        QVERIFY(fill.wanted());
    }

    // Mod 112288: com um fim, o preenchimento é atualizado a cada quadro, não só a cada décimo de
    // segundo: o fim acaba no tempo dos quadros (1,3 s e 0,9 s), sem esperar o próximo décimo.
    void oFimAndaPeloRelogioDosQuadros()
    {
        FillModel fill;
        fill.setOptions(ligado());
        fill.setProgress(leitura(ProgressState::Normal, 990, true));
        fill.setProgress({});
        QCOMPARE(fill.end(), 1);
        fill.advanceTime(0.05); // o relógio de um décimo ainda não andou o bastante
        fill.endElapsed(1.29);
        QCOMPARE(fill.end(), 1);
        fill.endElapsed(1.31);
        QCOMPARE(fill.end(), 0);
        QVERIFY(!fill.wanted());
        // Cancelado: 0,9 s, e a velocidade das animações vale (200%: o tempo do desenho já anda ao dobro,
        // o modelo converte para segundos de verdade).
        FillModel cancelado;
        cancelado.setOptions(ligado());
        cancelado.setAnimations(0, 200);
        cancelado.setProgress(leitura(ProgressState::Normal, 400, true));
        cancelado.setProgress({});
        QCOMPARE(cancelado.end(), 2);
        cancelado.endElapsed(0.8); // 0,4 s de verdade
        QCOMPARE(cancelado.end(), 2);
        cancelado.endElapsed(1.9); // 0,95 s de verdade; a 200% o fim dura 0,45 s
        QCOMPARE(cancelado.end(), 0);
        // Sem relógio de quadros (a ilha escondida), o de um décimo de segundo termina o fim.
        FillModel sem;
        sem.setOptions(ligado());
        sem.setProgress(leitura(ProgressState::Normal, 990, true));
        sem.setProgress({});
        passa(sem, 1.4);
        QCOMPARE(sem.end(), 0);
        // Um fim que não existe não é contado.
        sem.endElapsed(5);
        QCOMPARE(sem.end(), 0);
    }

    // Mod 108527, 108784 e 108790: com o aviso saindo da pílula, o preenchimento e o anel somem
    // com `1 - aviso * 3` (já sumidos com o aviso a um terço); com vários entalhes vale o maior aviso.
    void comOAvisoOPreenchimentoCede()
    {
        FillModel fill;
        QCOMPARE(fill.bannerLeft(), 1.0);
        fill.setBanner(0, 0.1);
        QVERIFY(qFuzzyCompare(fill.bannerLeft(), 0.7));
        fill.setBanner(2, 0.2);
        QVERIFY(qFuzzyCompare(fill.bannerLeft(), 0.4));
        fill.setBanner(2, 0.5);
        QCOMPARE(fill.bannerLeft(), 0.0);
        fill.setBanner(2, 0);
        fill.setBanner(0, -0.05); // a mola passa um pouco do zero ao voltar
        QCOMPARE(fill.bannerLeft(), 1.0);
    }
};

ILHA_TEST_MAIN(TestePreenchimentoDaPilula)
#include "teste_preenchimento_da_pilula.moc"
