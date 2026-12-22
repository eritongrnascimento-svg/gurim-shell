// O armazenamento visto de fora: valores, arquivo e avisos de mudança.
// O arquivo fica sempre em uma pasta temporária, nunca na pasta de configuração real.
#include "apoio/teste.h"
#include "armazenamento/settings_store.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteArmazenamento : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;

    static QList<OptionSpec> opcoes()
    {
        return {{QStringLiteral("clockSeconds"), -1},
                {QStringLiteral("islandOrder"), QStringLiteral("clock")}};
    }

    // Escreve o arquivo por fora, trocando-o inteiro como fazem os editores e o KConfig.
    void escrevePorFora(const QByteArray &conteudo)
    {
        QFile novo(m_arquivo + QStringLiteral(".novo"));
        QVERIFY(novo.open(QIODevice::WriteOnly));
        novo.write(conteudo);
        novo.close();
        QFile::remove(m_arquivo);
        QVERIFY(novo.rename(m_arquivo));
    }

    QByteArray conteudo() const
    {
        QFile arquivo(m_arquivo);
        return arquivo.open(QIODevice::ReadOnly) ? arquivo.readAll() : QByteArray();
    }

private slots:
    void init()
    {
        QVERIFY(m_pasta.isValid());
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(m_arquivo);
    }

    void semArquivoValeOPadrao()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(-1));
        QCOMPARE(opcoes.value(QStringLiteral("islandOrder")), QVariant(QStringLiteral("clock")));
    }

    void leOArquivoAoIniciarComOTipoDoPadrao()
    {
        escrevePorFora("clockSeconds=1\nislandOrder=clock,bell\n");
        SettingsStore opcoes(m_arquivo, this->opcoes());
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(1));
        QCOMPARE(opcoes.value(QStringLiteral("islandOrder")),
                 QVariant(QStringLiteral("clock,bell")));
    }

    // Sem arquivo (a ilha de outra tela com perfil próprio): os valores só na memória.
    void semNomeDeArquivoGuardaSoNaMemoria()
    {
        const QStringList antes = QDir::current().entryList(QDir::AllEntries | QDir::Hidden);
        SettingsStore opcoes(QString(), this->opcoes());
        QSignalSpy mudou(&opcoes, &SettingsStore::valueChanged);
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(1));
        QCOMPARE(mudou.size(), 1);
        QCOMPARE(QDir::current().entryList(QDir::AllEntries | QDir::Hidden), antes);
    }

    void gravaNaHoraComONomeDeChaveDoMod()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(1));
        QVERIFY2(conteudo().split('\n').contains("clockSeconds=1"), conteudo().constData());
    }

    void oValorGravadoValeDepoisDeReiniciar()
    {
        {
            SettingsStore opcoes(m_arquivo, this->opcoes());
            opcoes.setValue(QStringLiteral("clockSeconds"), 0);
        }
        SettingsStore depois(m_arquivo, this->opcoes());
        QCOMPARE(depois.value(QStringLiteral("clockSeconds")), QVariant(0));
    }

    void avisaUmaVezQuandoUmValorMuda()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        QSignalSpy mudou(&opcoes, &SettingsStore::valueChanged);
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(mudou.at(0).at(0).toString(), QStringLiteral("clockSeconds"));
        QCOMPARE(mudou.at(0).at(1), QVariant(1));
        // A gravação da própria Ilha não volta como mudança por fora.
        QTest::qWait(200);
        QCOMPARE(mudou.count(), 1);
    }

    void mudarOArquivoPorForaAvisaACadaVez()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        QSignalSpy mudou(&opcoes, &SettingsStore::valueChanged);

        // O arquivo ainda não existia.
        escrevePorFora("clockSeconds=1\n");
        QTRY_COMPARE(mudou.count(), 1);
        QCOMPARE(mudou.at(0).at(0).toString(), QStringLiteral("clockSeconds"));
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(1));

        // A segunda troca do arquivo também é vista.
        escrevePorFora("clockSeconds=0\nislandOrder=bell\n");
        QTRY_COMPARE(mudou.count(), 3);
        QCOMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(0));
        QCOMPARE(opcoes.value(QStringLiteral("islandOrder")), QVariant(QStringLiteral("bell")));

        // Apagar a chave devolve o padrão.
        escrevePorFora("islandOrder=bell\n");
        QTRY_COMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(-1));
    }

    void mudancaPorForaDepoisDeGravarTambemEVista()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        opcoes.setValue(QStringLiteral("clockSeconds"), 1);
        escrevePorFora("clockSeconds=0\n");
        QTRY_COMPARE(opcoes.value(QStringLiteral("clockSeconds")), QVariant(0));
        // E a gravação seguinte parte do arquivo novo, sem desfazê-lo.
        opcoes.setValue(QStringLiteral("islandOrder"), QStringLiteral("bell"));
        SettingsStore depois(m_arquivo, this->opcoes());
        QCOMPARE(depois.value(QStringLiteral("clockSeconds")), QVariant(0));
        QCOMPARE(depois.value(QStringLiteral("islandOrder")), QVariant(QStringLiteral("bell")));
    }

    void opcaoDesconhecidaNaoELidaNemGravada()
    {
        SettingsStore opcoes(m_arquivo, this->opcoes());
        opcoes.setValue(QStringLiteral("naoExiste"), 1);
        QVERIFY(!opcoes.value(QStringLiteral("naoExiste")).isValid());
        QVERIFY(!conteudo().contains("naoExiste"));
    }
};

ILHA_TEST_MAIN(TesteArmazenamento)
#include "teste_armazenamento.moc"
