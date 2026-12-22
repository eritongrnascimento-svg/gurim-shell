// A lixeira do sistema (mod: SHQueryRecycleBin, SHEmptyRecycleBin e a vigia dela, 60518-60540 e
// 101964-102008) lida pela especificação freedesktop: lixeiras em pastas temporárias, com
// arquivos, pastas, links, ocultos e uma pasta sem permissão de escrita. Nada aqui toca a lixeira
// de verdade: as pastas e o trashrc são da QTemporaryDir, e o teste confere que a pessoal do
// usuário nem é lida.
#include "apoio/teste.h"
#include "fontes/trash_source.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

class TesteLixeiraDoSistema : public QObject {
    Q_OBJECT

    QTemporaryDir m_casa;

    static void escreve(const QString &caminho, int bytes)
    {
        QDir().mkpath(QFileInfo(caminho).absolutePath());
        QFile arquivo(caminho);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write(QByteArray(bytes, 'x'));
    }
    // Uma lixeira nova: a pasta, com `files` e `info`.
    QString lixeira(const QString &nome)
    {
        const QString raiz = m_casa.filePath(nome);
        QDir().mkpath(raiz + QLatin1String("/files"));
        QDir().mkpath(raiz + QLatin1String("/info"));
        return raiz;
    }
    // Apagar um arquivo: o arquivo e o .trashinfo dele.
    static void joga(const QString &raiz, const QString &nome, int bytes)
    {
        escreve(raiz + QLatin1String("/files/") + nome, bytes);
        escreve(raiz + QLatin1String("/info/") + nome + QLatin1String(".trashinfo"), 10);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_casa.isValid());
        // Os testes não podem ver a lixeira real: a pasta de dados é a temporária.
        qputenv("XDG_DATA_HOME", m_casa.filePath(QStringLiteral("dados")).toUtf8());
    }

    void contaOsItensEOTamanhoDeTodasAsLixeiras()
    {
        const QString a = lixeira(QStringLiteral("a"));
        const QString b = lixeira(QStringLiteral("b"));
        TrashSource::Count vazia = TrashSource::count({a, b});
        QCOMPARE(vazia.items, 0);
        QCOMPARE(vazia.kilobytes, 0);

        joga(a, QStringLiteral("um.txt"), 2048);
        joga(a, QStringLiteral(".oculto"), 1024); // ocultos contam
        // Uma pasta conta como um item, com o que tem dentro somado no tamanho.
        escreve(a + QLatin1String("/files/pasta/dentro/fundo.bin"), 3 * 1024);
        escreve(a + QLatin1String("/files/pasta/raso.bin"), 1024);
        joga(b, QStringLiteral("outro.txt"), 4096);
        QVERIFY(QFile::link(QStringLiteral("/nao/existe"), a + QLatin1String("/files/link-quebrado")));

        const TrashSource::Count c = TrashSource::count({a, b});
        QCOMPARE(c.items, 5); // um.txt, .oculto, pasta, link-quebrado, outro.txt
        // 2 + 1 + 3 + 1 + 4 KB, e o link (o do texto do destino, menos de 1 KB, não passa de 1).
        QVERIFY2(c.kilobytes >= 11 && c.kilobytes <= 12, qPrintable(QString::number(c.kilobytes)));
        // Uma pasta que não existe é uma lixeira vazia, não um erro.
        QCOMPARE(TrashSource::count({m_casa.filePath(QStringLiteral("nada"))}).items, 0);
    }

    void esvaziaTudoMenosOutrasPastas()
    {
        const QString raiz = lixeira(QStringLiteral("esvazia"));
        joga(raiz, QStringLiteral("um.txt"), 100);
        escreve(raiz + QLatin1String("/files/pasta/sub/a.txt"), 10);
        escreve(raiz + QLatin1String("/directorysizes"), 10);
        // Uma pasta sem permissão de escrita (comum: vinda de um .git ou de um pacote).
        escreve(raiz + QLatin1String("/files/dura/b.txt"), 10);
        QVERIFY(QFile::setPermissions(raiz + QLatin1String("/files/dura"), QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        QVERIFY(QFile::link(QStringLiteral("/tmp"), raiz + QLatin1String("/files/link")));
        // Algo ao lado da lixeira, que ela não é: não pode sumir.
        const QString vizinho = m_casa.filePath(QStringLiteral("vizinho.txt"));
        escreve(vizinho, 10);

        QVERIFY(TrashSource::empty({raiz}));
        QCOMPARE(TrashSource::count({raiz}).items, 0);
        QVERIFY(QDir(raiz + QLatin1String("/files")).isEmpty());
        QVERIFY(QDir(raiz + QLatin1String("/info")).isEmpty());
        QVERIFY(!QFile::exists(raiz + QLatin1String("/directorysizes")));
        QVERIFY(QFile::exists(vizinho));
        QVERIFY(QFileInfo::exists(QStringLiteral("/tmp"))); // o link não foi seguido
        // Já vazia, não é falha (mod 60538).
        QVERIFY(TrashSource::empty({raiz}));
    }

    void umLinkNoLugarDaLixeiraNaoESeguido()
    {
        // Uma pasta de verdade, que um link finge ser a lixeira (ou a `files` dela).
        const QString alvo = m_casa.filePath(QStringLiteral("alvo"));
        escreve(alvo + QLatin1String("/files/precioso.txt"), 10);
        escreve(alvo + QLatin1String("/info/precioso.txt.trashinfo"), 10);
        const QString raizLink = m_casa.filePath(QStringLiteral("raiz-link"));
        QVERIFY(QFile::link(alvo, raizLink));
        const QString raiz = m_casa.filePath(QStringLiteral("files-link"));
        QDir().mkpath(raiz + QLatin1String("/info"));
        QVERIFY(QFile::link(alvo + QLatin1String("/files"), raiz + QLatin1String("/files")));

        TrashSource::empty({raizLink, raiz});
        QVERIFY(QFile::exists(alvo + QLatin1String("/files/precioso.txt")));
        QVERIFY(QFile::exists(alvo + QLatin1String("/info/precioso.txt.trashinfo")));
    }

    void contaEAvisaNaThread()
    {
        const QString raiz = lixeira(QStringLiteral("assincrona"));
        joga(raiz, QStringLiteral("um.txt"), 5 * 1024);
        TrashSource fonte({raiz});
        QSignalSpy contou(&fonte, &TrashSource::counted);
        fonte.start();
        QTRY_COMPARE(contou.size(), 1);
        QCOMPARE(contou.last().at(0).toLongLong(), 1);
        QCOMPARE(contou.last().at(1).toLongLong(), 5);
        // Pedida de novo enquanto conta: uma contagem depois da que corre (mod 102042).
        fonte.recount();
        fonte.recount();
        QTRY_VERIFY(contou.size() >= 2);
        fonte.stop();
    }

    void vigiaAMudancaEContaDeNovo()
    {
        const QString raiz = lixeira(QStringLiteral("vigiada"));
        TrashSource fonte({raiz});
        QSignalSpy contou(&fonte, &TrashSource::counted);
        fonte.start();
        QTRY_COMPARE(contou.size(), 1);
        QCOMPARE(contou.last().at(0).toLongLong(), 0);
        joga(raiz, QStringLiteral("novo.txt"), 1024); // sem pedir: a vigia vê
        QTRY_VERIFY_WITH_TIMEOUT(contou.last().at(0).toLongLong() == 1, 5000);
        QCOMPARE(contou.last().at(1).toLongLong(), 1);
        // Parada, não vê mais (mod: SHChangeNotifyDeregister, 101981).
        fonte.stop();
        const int ate = int(contou.size());
        joga(raiz, QStringLiteral("outro.txt"), 1024);
        QTest::qWait(TrashSource::kSettleMs + 300);
        QCOMPARE(contou.size(), ate);
    }

    void esvaziaNumaThreadEAtualizaOTrashrc()
    {
        const QString raiz = lixeira(QStringLiteral("para-esvaziar"));
        joga(raiz, QStringLiteral("um.txt"), 100);
        const QString rc = m_casa.filePath(QStringLiteral("trashrc"));
        TrashSource fonte({raiz}, rc);
        QSignalSpy esvaziou(&fonte, &TrashSource::emptied);
        fonte.emptyAll();
        fonte.emptyAll(); // um pedido por vez
        QTRY_COMPARE(esvaziou.size(), 1);
        QVERIFY(esvaziou.last().at(0).toBool());
        QCOMPARE(TrashSource::count({raiz}).items, 0);
        QFile arquivo(rc);
        QVERIFY(arquivo.open(QIODevice::ReadOnly));
        const QByteArray texto = arquivo.readAll();
        QVERIFY2(texto.contains("[Status]") && texto.contains("Empty=true"), texto.constData());
    }

    void aLixeiraDoSistemaFicaNoDiretorioDeDadosDoUsuario()
    {
        // Só se confere onde fica a pessoal (nem a lê, nem as dos volumes montados, que
        // systemRoots() procuraria): a pasta de dados do teste, a temporária.
        QCOMPARE(TrashSource::homeRoot(), m_casa.filePath(QStringLiteral("dados/Trash")));
        QVERIFY(TrashSource::systemStatusFile().endsWith(QLatin1String("/trashrc")));
    }
};

ILHA_TEST_MAIN(TesteLixeiraDoSistema)
#include "teste_lixeira_do_sistema.moc"
