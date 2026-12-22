#include "apoio/teste.h"
#include "fontes/home_file_search.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

namespace {
bool grava(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write("arquivo de teste") > 0;
}

int arquivos(const QVariantList &results)
{
    int count = 0;
    for (const QVariant &result : results)
        if (result.toMap().value(QStringLiteral("source")).toString() == QLatin1String("file"))
            ++count;
    return count;
}
}

class TesteBuscaDeArquivos : public QObject {
    Q_OBJECT
private slots:
    void buscaTodosOsTiposNaHomeIncluiOcultosEIgnoraLinksParaFora()
    {
        QTemporaryDir raiz(QCoreApplication::applicationDirPath() + QStringLiteral("/busca-home-XXXXXX"));
        QVERIFY(raiz.isValid());
        const QString home = raiz.filePath(QStringLiteral("home"));
        const QString ocultos = home + QStringLiteral("/.dados");
        const QString documentos = home + QStringLiteral("/Documentos");
        const QString fora = raiz.filePath(QStringLiteral("fora"));
        QVERIFY(QDir().mkpath(ocultos));
        QVERIFY(QDir().mkpath(documentos));
        QVERIFY(QDir().mkpath(fora));
        const QString primeiro = ocultos + QStringLiteral("/relatório_efeitos.unknown-filetype");
        const QString segundo = documentos + QStringLiteral("/Efeitos-relatorio.sem-extensao");
        const QString externo = fora + QStringLiteral("/relatorio_efeitos_root.bin");
        QVERIFY(grava(primeiro));
        QVERIFY(grava(segundo));
        QVERIFY(grava(externo));
        QVERIFY(QFile::link(externo, home + QStringLiteral("/relatorio_efeitos_link.bin")));

        const auto cancel = std::make_shared<std::atomic_bool>(false);
        // Gurim OS: por padrão, o que está em pasta oculta fica de fora; com os arquivos do sistema, entra.
        QCOMPARE(arquivos(HomeFileSearch::find(QStringLiteral("RELATÓRIO efeitos"), home, cancel)), 1);
        HomeFileSearch::Options sistema;
        sistema.systemFiles = true;
        const QVariantList resultados = HomeFileSearch::find(QStringLiteral("RELATÓRIO efeitos"), home, cancel, sistema);
        QCOMPARE(arquivos(resultados), 2);
        for (const QVariant &result : resultados) {
            const QVariantMap file = result.toMap();
            const QString path = file.value(QStringLiteral("path")).toString();
            QVERIFY(path.startsWith(home + QDir::separator()));
            QVERIFY(file.value(QStringLiteral("url")).toString().startsWith(QStringLiteral("file:///")));
            QVERIFY(!file.value(QStringLiteral("props")).toString().isEmpty());
        }

        QCOMPARE(arquivos(HomeFileSearch::find(QStringLiteral("Documentos"), home, cancel)), 0);
    }

    // Gurim OS: configurações, bancos de dados e pastas internas ficam de fora; o nome exato e o começo
    // de palavra vêm antes; a pasta conta depois do nome.
    void escondeArquivosDoSistemaEOrdenaPeloEncontro()
    {
        QTemporaryDir raiz(QCoreApplication::applicationDirPath() + QStringLiteral("/busca-home-XXXXXX"));
        QVERIFY(raiz.isValid());
        const QString home = raiz.filePath(QStringLiteral("home"));
        QVERIFY(QDir().mkpath(home + QStringLiteral("/Documentos/Notas")));
        QVERIFY(QDir().mkpath(home + QStringLiteral("/projeto/node_modules/notas")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/notas.txt")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/minhas-notas.odt")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/anotas.md")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/Notas/lista.txt")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/notas.sqlite")));
        QVERIFY(grava(home + QStringLiteral("/Documentos/notas.conf")));
        QVERIFY(grava(home + QStringLiteral("/projeto/node_modules/notas/index.js")));

        const auto cancel = std::make_shared<std::atomic_bool>(false);
        QStringList nomes;
        for (const QVariant &r : HomeFileSearch::find(QStringLiteral("notas"), home, cancel))
            nomes << r.toMap().value(QStringLiteral("name")).toString();
        QCOMPARE(nomes, (QStringList{QStringLiteral("notas.txt"), QStringLiteral("minhas-notas.odt"),
                                     QStringLiteral("anotas.md")}));

        // A pasta conta: "notas lista" acha a lista dentro de Notas.
        QStringList naPasta;
        for (const QVariant &r : HomeFileSearch::find(QStringLiteral("notas lista"), home, cancel))
            naPasta << r.toMap().value(QStringLiteral("name")).toString();
        QCOMPARE(naPasta, QStringList{QStringLiteral("lista.txt")});
        HomeFileSearch::Options semPasta;
        semPasta.folderNames = false;
        QCOMPARE(arquivos(HomeFileSearch::find(QStringLiteral("notas lista"), home, cancel, semPasta)), 0);

        QVERIFY(HomeFileSearch::isSystemPath(QStringLiteral(".config/kdeglobals")));
        QVERIFY(HomeFileSearch::isSystemPath(QStringLiteral("Jogos/pfx/drive_c/windows/win.ini")));
        QVERIFY(HomeFileSearch::isSystemPath(QStringLiteral("Documentos/banco.db")));
        QVERIFY(!HomeFileSearch::isSystemPath(QStringLiteral("Documentos/contrato.pdf")));
    }
};

ILHA_TEST_MAIN(TesteBuscaDeArquivos)
#include "teste_busca_de_arquivos.moc"
