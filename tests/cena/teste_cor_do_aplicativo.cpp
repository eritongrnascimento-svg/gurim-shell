// "Cores seguindo o app da frente": a cor vem do ícone do aplicativo em primeiro plano.
// Os aplicativos e os ícones são de uma pasta temporária, nunca os do usuário.
#include "aplicativo/look_sources_binding.h"
#include "apoio/fake_look_sources.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "fontes/app_icon_color.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteCorDoAplicativo : public QObject {
    Q_OBJECT

    QTemporaryDir m_dados;

    // Um aplicativo instalado, com um ícone de duas metades.
    void aplicativo(const QString &id, const QColor &esquerda, const QColor &direita)
    {
        const QString icone = m_dados.filePath(id + QLatin1String(".png"));
        QImage imagem(32, 32, QImage::Format_ARGB32);
        imagem.fill(Qt::transparent);
        QPainter pintor(&imagem);
        pintor.fillRect(4, 4, 12, 24, esquerda);
        pintor.fillRect(16, 4, 12, 24, direita);
        pintor.end();
        QVERIFY(imagem.save(icone));
        QFile arquivo(m_dados.filePath(QStringLiteral("applications/%1.desktop").arg(id)));
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nIcon=%2\n")
                          .arg(id, icone).toUtf8());
    }
    static ForegroundApp naFrente(const QString &id) { return {id, QStringLiteral("Janela"), QRect(0, 0, 10, 10)}; }

private slots:
    void initTestCase()
    {
        qputenv("XDG_DATA_HOME", m_dados.path().toUtf8());
        qputenv("XDG_DATA_DIRS", m_dados.path().toUtf8());
        QVERIFY(QDir(m_dados.path()).mkpath(QStringLiteral("applications")));
        aplicativo(QStringLiteral("org.exemplo.vermelho"), QColor(255, 0, 0), QColor(255, 0, 0));
        aplicativo(QStringLiteral("org.exemplo.azul"), QColor(128, 128, 128), QColor(0, 0, 255));
        aplicativo(QStringLiteral("org.exemplo.cinza"), Qt::white, QColor(90, 90, 90));
    }

    void ficaIndisponivelEnquantoOEstadoDasJanelasNaoChega()
    {
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        QVERIFY(!cor.available());
        QVERIFY(!cor.color().isValid());
        QSignalSpy mudou(&cor, &WindowColorSource::changed);
        janelas.set({});
        QVERIFY(cor.available());
        QCOMPARE(mudou.count(), 1);
    }

    void aCorEADoIconeDoAplicativoEmPrimeiroPlano()
    {
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        janelas.setForeground(naFrente(QStringLiteral("org.exemplo.vermelho")));
        QCOMPARE(cor.color().rgb(), qRgb(255, 0, 0));
    }

    void brancoPretoECinzaDoIconeNaoContam()
    {
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        janelas.setForeground(naFrente(QStringLiteral("org.exemplo.azul")));
        QCOMPARE(cor.color().rgb(), qRgb(0, 0, 255));
    }

    void iconeSemCorOuAplicativoDesconhecidoNaoDaCorASeguir_data()
    {
        QTest::addColumn<QString>("id");
        QTest::newRow("ícone cinza") << "org.exemplo.cinza";
        QTest::newRow("sem arquivo .desktop nem ícone") << "org.exemplo.nao-existe";
        QTest::newRow("nenhuma janela ativa") << "";
    }
    void iconeSemCorOuAplicativoDesconhecidoNaoDaCorASeguir()
    {
        QFETCH(QString, id);
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        janelas.setForeground(naFrente(id));
        QVERIFY(!cor.color().isValid());
    }

    void avisaQuandoOAplicativoEmPrimeiroPlanoMudaENaoACadaJanelaQueSeMexe()
    {
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        janelas.setForeground(naFrente(QStringLiteral("org.exemplo.vermelho")));
        QSignalSpy mudou(&cor, &WindowColorSource::changed);
        janelas.set({{QRect(0, 0, 5, 5), false, false}});
        QCOMPARE(mudou.count(), 0);
        janelas.setForeground(naFrente(QStringLiteral("org.exemplo.azul")));
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(cor.color().rgb(), qRgb(0, 0, 255));
    }

    void aAparenciaSegueACorEADisponibilidade()
    {
        FakeWindowState janelas;
        AppIconColor cor(janelas);
        FakeSystemColors sistema(QColor(0, 120, 215), true);
        IslandModel modelo;
        bindLookSources(sistema, cor, modelo);
        QVERIFY(!modelo.look()->windowColorAvailable());

        janelas.setForeground(naFrente(QStringLiteral("org.exemplo.vermelho")));
        QVERIFY(modelo.look()->windowColorAvailable());

        LookOptions opcoes;
        opcoes.followWindow = true;
        modelo.look()->setOptions(opcoes);
        const QColor fundo = modelo.look()->property("background").value<QColor>();
        QVERIFY2(fundo.red() > fundo.blue() && fundo.red() > fundo.green(), qPrintable(fundo.name()));

        janelas.lose();
        QVERIFY(!modelo.look()->windowColorAvailable());
    }
};

ILHA_TEST_MAIN(TesteCorDoAplicativo)
#include "teste_cor_do_aplicativo.moc"
