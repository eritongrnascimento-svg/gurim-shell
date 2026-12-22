// A aba Logs: o resumo do computador, as configurações e as últimas 300 linhas de log, que só
// vão para a área de transferência ou para um arquivo com o gesto de quem usa (mod: LogsText,
// 99043).
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/logs.h"
#include "armazenamento/monitors.h"
#include "armazenamento/settings_store.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <memory>

class TesteLogs : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<Monitors> m_monitores;
    std::unique_ptr<Logs> m_logs;

private slots:
    void init()
    {
        QFile::remove(m_pasta.filePath(QStringLiteral("ilharc")));
        m_opcoes = std::make_unique<SettingsStore>(m_pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        m_monitores = std::make_unique<Monitors>(m_opcoes.get());
        m_logs = std::make_unique<Logs>(m_opcoes.get(), m_monitores.get(), profileKeys());
    }

    void guardaSoAsUltimas300LinhasDeLog()
    {
        Logs::keep();
        for (int i = 0; i < 310; ++i)
            qInfo("linha %d", i);
        const QStringList guardadas = Logs::kept();
        QCOMPARE(guardadas.size(), 300);
        QVERIFY2(guardadas.first().endsWith(QStringLiteral("linha 10")), qPrintable(guardadas.first()));
        QVERIFY(guardadas.last().endsWith(QStringLiteral("linha 309")));
    }

    void oTextoResumeOComputadorAsConfiguracoesEOLog()
    {
        Logs::keep();
        m_opcoes->setValue(QStringLiteral("islandBar"), 2);
        qWarning("algo deu errado");
        const QString texto = m_logs->text();
        QVERIFY2(texto.startsWith(QStringLiteral("Ilha %1\n").arg(QStringLiteral(ILHA_VERSION))), qPrintable(texto));
        QVERIFY(texto.contains(QStringLiteral("Qt ") + QString::fromLatin1(qVersion())));
        QVERIFY(texto.contains(QStringLiteral("Monitors 0, islands ")));
        QVERIFY(texto.contains(QStringLiteral("\nSettings\n")));
        QVERIFY(texto.contains(QStringLiteral("\nislandBar=2\n")));
        const qsizetype log = texto.indexOf(QStringLiteral("\nLast lines logged\n"));
        QVERIFY(log > 0);
        QVERIFY(texto.indexOf(QStringLiteral("algo deu errado"), log) > log);
        // Só as opções dos perfis: nada guardado fora delas (como os perfis) entra.
        QVERIFY(!texto.contains(QStringLiteral("profiles=")));
    }

    void nadaVaiParaODiscoAntesDoGesto()
    {
        auto retrato = [this] {
            QStringList arquivos;
            for (const QString &pasta : {m_pasta.path(), QDir::currentPath()})
                for (const QFileInfo &f : QDir(pasta).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot))
                    arquivos << f.filePath() + QLatin1Char(' ') + QString::number(f.size())
                            + QLatin1Char(' ') + f.lastModified().toString(Qt::ISODateWithMs);
            return arquivos;
        };
        const QStringList antes = retrato();
        Logs::keep();
        qInfo("uma linha");
        m_logs->text();
        m_logs->copy();
        QCOMPARE(retrato(), antes);
    }

    void caminhosDaPastaPessoalNaoAparecem()
    {
        m_opcoes->setValue(QStringLiteral("islandIconFolder"), QDir::homePath() + QStringLiteral("/Ícones"));
        const QString texto = m_logs->text();
        QVERIFY(!texto.contains(QDir::homePath()));
        QVERIFY(texto.contains(QStringLiteral("islandIconFolder=~/Ícones")));
    }

    void salvarGravaOTextoNoArquivoEscolhido()
    {
        QTemporaryDir destino;
        const QString arquivo = destino.filePath(QStringLiteral("ilha-logs.txt"));
        QVERIFY(m_logs->save(QUrl::fromLocalFile(arquivo)));
        QFile salvo(arquivo);
        QVERIFY(salvo.open(QIODevice::ReadOnly));
        QVERIFY(QString::fromUtf8(salvo.readAll()).startsWith(QStringLiteral("Ilha ")));
        QCOMPARE(m_logs->status(), QStringLiteral("salvo"));
        // Sem lugar para gravar, nada muda e o motivo aparece.
        QVERIFY(!m_logs->save(QUrl::fromLocalFile(destino.filePath(QStringLiteral("nao/existe.txt")))));
        QCOMPARE(m_logs->status(), QStringLiteral("não foi possível salvar"));
    }

    void copiarPoeOTextoNaAreaDeTransferencia()
    {
        m_logs->copy();
        QVERIFY(QGuiApplication::clipboard()->text().startsWith(QStringLiteral("Ilha ")));
        QCOMPARE(m_logs->status(), QStringLiteral("copiado"));
    }
};

ILHA_TEST_MAIN(TesteLogs)
#include "teste_logs.moc"
