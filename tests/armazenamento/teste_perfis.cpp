// Os perfis e o backup vistos de fora: um armazenamento em pasta temporária, as chaves do
// mod (profiles, profileActive, profile<id>, autoProfiles) e o arquivo de backup.
// Nunca lê nem grava a pasta de configuração real.
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"

#include <QFile>
#include <QTemporaryDir>
#include <memory>

class TestePerfis : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<Profiles> m_perfis;

    void abre()
    {
        m_perfis.reset();
        m_opcoes = std::make_unique<SettingsStore>(m_arquivo, padroesDoMod());
        m_perfis = std::make_unique<Profiles>(m_opcoes.get(), profileKeys(), resetKeys());
    }
    QVariant valor(const char *chave) const { return m_opcoes->value(QLatin1String(chave)); }
    void muda(const char *chave, const QVariant &v) { m_opcoes->setValue(QLatin1String(chave), v); }
    QStringList nomes() const
    {
        QStringList lista;
        for (const QVariant &p : m_perfis->list())
            lista << p.toMap().value(QStringLiteral("name")).toString();
        return lista;
    }

private slots:
    void init()
    {
        static int n = 0;
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
        abre();
    }

    // Os ícones fixados da bandeja e a ordem deles são de cada perfil (mod: kProfileTexts),
    // com as quebras de linha entre as chaves.
    void osIconesFixadosDaBandejaVaoComOPerfil()
    {
        muda("trayPinned", QStringLiteral("nextcloud\nsteam"));
        muda("trayOrder", QStringLiteral("steam\nnextcloud\ndiscord"));
        const int trabalho = m_perfis->add();
        m_perfis->add();
        muda("trayPinned", QStringLiteral("discord"));
        muda("trayOrder", QString());
        QVERIFY(m_perfis->apply(trabalho));
        QCOMPARE(valor("trayPinned"), QVariant(QStringLiteral("nextcloud\nsteam")));
        QCOMPARE(valor("trayOrder"), QVariant(QStringLiteral("steam\nnextcloud\ndiscord")));
        abre(); // relidos do arquivo
        QCOMPARE(valor("trayPinned"), QVariant(QStringLiteral("nextcloud\nsteam")));
    }

    void aplicarUmPerfilDevolveAsConfiguracoesDele()
    {
        muda("islandBar", 1);
        muda("islandOrder", QStringLiteral("5-73"));
        const int trabalho = m_perfis->add();
        QCOMPARE(nomes(), QStringList{QStringLiteral("Perfil 1")});
        QCOMPARE(m_perfis->active(), trabalho);

        const int casa = m_perfis->add();
        muda("islandBar", 2);
        muda("islandOrder", QStringLiteral("75"));
        QCOMPARE(nomes(), (QStringList{QStringLiteral("Perfil 1"), QStringLiteral("Perfil 2")}));

        QVERIFY(m_perfis->apply(trabalho));
        QCOMPARE(valor("islandBar"), QVariant(1));
        QCOMPARE(valor("islandOrder"), QVariant(QStringLiteral("5-73")));
        QCOMPARE(m_perfis->active(), trabalho);
        // O perfil em uso guardou cada mudança: Perfil 2 tem o que mudou depois de criado.
        QVERIFY(m_perfis->apply(casa));
        QCOMPARE(valor("islandBar"), QVariant(2));
        QCOMPARE(valor("islandOrder"), QVariant(QStringLiteral("75")));
    }

    void cabemDezPerfisComONomeLivreENomesLimpos()
    {
        for (int i = 0; i < 10; ++i)
            QVERIFY(m_perfis->add() > 0);
        QVERIFY(!m_perfis->canAdd());
        QCOMPARE(m_perfis->add(), -1);
        QCOMPARE(nomes().size(), 10);
        const int segundo = m_perfis->list().at(1).toMap().value(QStringLiteral("id")).toInt();
        m_perfis->remove(segundo);
        QCOMPARE(m_opcoes->storedText(QStringLiteral("profile%1").arg(segundo)), QString());
        // O nome livre de novo, num id nunca usado.
        const int novo = m_perfis->add();
        QVERIFY(novo > 10);
        QCOMPARE(nomes().last(), QStringLiteral("Perfil 2"));
        m_perfis->rename(novo, QStringLiteral("  Jogos\tà\nnoite  "));
        QCOMPARE(nomes().last(), QStringLiteral("Jogos à noite"));
        m_perfis->rename(novo, QString(40, u'x'));
        QCOMPARE(nomes().last().size(), 32);
        // Reaberta, a ilha lê a mesma lista e o mesmo perfil em uso.
        abre();
        QCOMPARE(nomes().size(), 10);
        QCOMPARE(m_perfis->active(), novo);
        QCOMPARE(valor("profiles").toString().count(u'\n'), 10);
    }

    // Quem cuida das notificações e o próprio botão de perfis não mudam com o perfil; como
    // as notificações aparecem (os avisos, o sino), sim, como no mod.
    void quemCuidaDasNotificacoesEOBotaoDePerfisFicamForaDosPerfis()
    {
        const int um = m_perfis->add();
        m_perfis->add();
        muda("islandOwnsNotifications", 1);
        muda("bannerEnabled", 0);
        muda("islandProfiles", 1);
        QVERIFY(m_perfis->apply(um));
        QCOMPARE(valor("islandOwnsNotifications"), QVariant(1));
        QCOMPARE(valor("islandProfiles"), QVariant(1));
        QCOMPARE(valor("bannerEnabled"), QVariant(1));
        QVERIFY(!m_opcoes->storedText(QStringLiteral("profile%1").arg(um)).contains(QStringLiteral("islandOwnsNotifications")));
    }

    void umPerfilVazioNaoEAplicado()
    {
        const int um = m_perfis->add();
        const int dois = m_perfis->add();
        m_opcoes->setStoredText(QStringLiteral("profile%1").arg(um), QString());
        QVERIFY(!m_perfis->apply(um));
        QCOMPARE(m_perfis->active(), dois);
        QVERIFY(!m_perfis->apply(99));
    }

    // --- O lápis: ligar sozinho ---

    void oAppEmPrimeiroPlanoLigaOPerfilDeleEOutroAppVoltaAoDeAntes()
    {
        muda("islandBar", 0);
        const int normal = m_perfis->add();
        const int kate = m_perfis->add();
        muda("islandBar", 1); // fica no perfil em uso, o do Kate
        m_perfis->setAppRule(kate, QStringLiteral("org.kde.kate"), true);
        QVERIFY(m_perfis->apply(normal));
        QCOMPARE(m_perfis->rules(kate).value(QStringLiteral("apps")).toStringList(),
                 QStringList{QStringLiteral("org.kde.kate")});

        m_perfis->noteForegroundApp(QStringLiteral("org.kde.Kate"));
        QTRY_COMPARE(m_perfis->active(), kate);
        QCOMPARE(valor("islandBar"), QVariant(1));
        // A própria Ilha na frente (app vazio) não conta.
        m_perfis->noteForegroundApp(QString());
        QTest::qWait(900);
        QCOMPARE(m_perfis->active(), kate);
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.dolphin"));
        QTRY_COMPARE(m_perfis->active(), normal);
        QCOMPARE(valor("islandBar"), QVariant(0));

        // "Depois do app: fica".
        m_perfis->setStays(kate, true);
        QVERIFY(m_perfis->rules(kate).value(QStringLiteral("stays")).toBool());
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.kate"));
        QTRY_COMPARE(m_perfis->active(), kate);
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.dolphin"));
        QTest::qWait(900);
        QCOMPARE(m_perfis->active(), kate);
    }

    // O roteiro 25.3: o app já está na frente (as Configurações da Ilha não contam como
    // app) e o lápis o liga a um perfil: vale já, sem precisar passar por outra janela.
    void oAppQueJaEstaNaFrenteLigaOPerfilAoGanharARegra()
    {
        const int normal = m_perfis->add();
        const int calc = m_perfis->add();
        QVERIFY(m_perfis->apply(normal));
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.kcalc"));
        QTest::qWait(900);
        QCOMPARE(m_perfis->active(), normal);
        m_perfis->setAppRule(calc, QStringLiteral("org.kde.kcalc"), true);
        QTRY_COMPARE(m_perfis->active(), calc);
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.dolphin"));
        QTRY_COMPARE(m_perfis->active(), normal);
    }

    void semPerfilEmUsoOAppDevolveAsConfiguracoesDeAntes()
    {
        muda("islandBar", 1);
        const int kate = m_perfis->add();
        m_perfis->setAppRule(kate, QStringLiteral("org.kde.kate"), true);
        m_perfis->resetSettings();
        muda("islandSize", 120);
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.kate"));
        QTRY_COMPARE(m_perfis->active(), kate);
        QCOMPARE(valor("islandBar"), QVariant(1));
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.dolphin"));
        QTRY_COMPARE(m_perfis->active(), -1);
        QCOMPARE(valor("islandBar"), QVariant(0));
        QCOMPARE(valor("islandSize"), QVariant(120));
    }

    void escolherUmEstiloComPerfilProprioLigaOPerfilEOEmUsoFicaComOSeu()
    {
        muda("islandBar", 0);
        muda("islandSize", 100);
        const int ilha = m_perfis->add();
        const int barra = m_perfis->add();
        muda("islandSize", 80);
        m_perfis->setStyleRule(barra, 1, true);
        QVERIFY(m_perfis->apply(ilha));
        QCOMPARE(m_perfis->rules(barra).value(QStringLiteral("styles")).toList(), QVariantList{1});

        muda("islandBar", 1);
        QCOMPARE(m_perfis->active(), barra);
        QCOMPARE(valor("islandBar"), QVariant(1));
        QCOMPARE(valor("islandSize"), QVariant(80));
        // O perfil Ilha guardou o estilo que tinha.
        QVERIFY(m_perfis->apply(ilha));
        QCOMPARE(valor("islandBar"), QVariant(0));
        // O mesmo estilo dado a outro perfil sai deste; excluído, as regras dele saem.
        m_perfis->setStyleRule(ilha, 1, true);
        QCOMPARE(m_perfis->rules(barra).value(QStringLiteral("styles")).toList(), QVariantList());
        m_perfis->remove(ilha);
        QVERIFY(!valor("autoProfiles").toString().contains(QStringLiteral("\ts\t")));
    }
    // --- Backup ---

    void oBackupLevaConfiguracoesPerfisEEventosParaOutroComputador()
    {
        muda("islandBar", 2);
        muda("islandOrder", QStringLiteral("5-7\\3"));
        muda("events", QStringLiteral("20261003\t1260\t1\tJantar\n"));
        muda("agendas", QStringLiteral("https://exemplo.com/a.ics\tTrabalho\n"));
        const int um = m_perfis->add();
        m_perfis->rename(um, QStringLiteral("Trabalho"));
        m_perfis->setAppRule(um, QStringLiteral("org.kde.kate"), true);
        const int dois = m_perfis->add();
        muda("islandSize", 130);
        muda("appPlaces", QStringLiteral("0\t1000\ta8\torg.kde.kate\n"));
        const QUrl arquivo = QUrl::fromLocalFile(m_pasta.filePath(QStringLiteral("backup.txt")));
        QVERIFY(m_perfis->exportTo(arquivo));
        QCOMPARE(m_perfis->backupStatus(), QStringLiteral("✓ Exportado"));

        // Outro computador: um arquivo novo, com um perfil que some na importação.
        m_arquivo = m_pasta.filePath(QStringLiteral("outro"));
        abre();
        const int velho = m_perfis->add();
        QVERIFY(m_perfis->importFrom(arquivo));
        QCOMPARE(m_perfis->backupStatus(), QStringLiteral("✓ Importado"));
        QCOMPARE(valor("islandBar"), QVariant(2));
        QCOMPARE(valor("islandSize"), QVariant(130));
        QCOMPARE(valor("islandOrder"), QVariant(QStringLiteral("5-7\\3")));
        QCOMPARE(valor("events"), QVariant(QStringLiteral("20261003\t1260\t1\tJantar\n")));
        QCOMPARE(valor("agendas"), QVariant(QStringLiteral("https://exemplo.com/a.ics\tTrabalho\n")));
        QCOMPARE(nomes(), (QStringList{QStringLiteral("Trabalho"), QStringLiteral("Perfil 1")}));
        QCOMPARE(m_perfis->active(), dois);
        QCOMPARE(m_perfis->rules(um).value(QStringLiteral("apps")).toStringList(),
                 QStringList{QStringLiteral("org.kde.kate")});
        if (velho != um && velho != dois)
            QCOMPARE(m_opcoes->storedText(QStringLiteral("profile%1").arg(velho)), QString());
        // Os perfis importados se aplicam.
        QVERIFY(m_perfis->apply(um));
        QCOMPARE(valor("islandSize"), QVariant(100));
        QCOMPARE(valor("appPlaces"), QVariant(QString()));
        QVERIFY(m_perfis->apply(dois));
        QCOMPARE(valor("islandSize"), QVariant(130));
        // Os textos com tabulações, quebras e barras atravessam o perfil dentro do backup.
        QCOMPARE(valor("appPlaces"), QVariant(QStringLiteral("0\t1000\ta8\torg.kde.kate\n")));
        QCOMPARE(valor("islandOrder"), QVariant(QStringLiteral("5-7\\3")));
    }

    // As escolhas da aba Monitores vão no backup (mod: kBackupValues) e ficam ao redefinir.
    void oBackupLevaAsNotificacoesEOPerfilDeCadaTela()
    {
        muda("notifyMainIsland", 0);
        muda("notifyScreens", QStringLiteral("HDMI-A-1\n"));
        muda("monitorProfiles", QStringLiteral("3\tHDMI-A-1\n"));
        const QString backup = m_perfis->backupText();
        m_perfis->resetSettings();
        QCOMPARE(valor("notifyMainIsland"), QVariant(0));
        m_arquivo = m_pasta.filePath(QStringLiteral("outra-maquina"));
        abre();
        QVERIFY(m_perfis->restoreBackup(backup));
        QCOMPARE(valor("notifyMainIsland"), QVariant(0));
        QCOMPARE(valor("notifyScreens"), QVariant(QStringLiteral("HDMI-A-1\n")));
        QCOMPARE(valor("monitorProfiles"), QVariant(QStringLiteral("3\tHDMI-A-1\n")));
    }

    // As anotações, as tarefas e os atalhos ficam no arquivo das listas, fora das configurações:
    // vão no backup e voltam dele (mod: kBackupValues, 99012), e Redefinir não os apaga.
    void oBackupLevaAsListasERedefinirNaoAsApaga()
    {
        const QString anotacoes = QStringLiteral("1\t2\tcafé\\tforte\\nmoído \\\\ fino\n");
        SettingsStore listas(m_pasta.filePath(QStringLiteral("listas-daqui")), listOptions());
        m_perfis->addBackupStore(&listas);
        listas.setValue(QStringLiteral("notes"), anotacoes);
        listas.setValue(QStringLiteral("tasks"), QStringLiteral("3\t4\t1\tPagar a luz\n"));
        listas.setValue(QStringLiteral("shortcuts"), QStringLiteral("5\tMeta+E\tArquivos\n"));
        const QUrl arquivo = QUrl::fromLocalFile(m_pasta.filePath(QStringLiteral("backup-das-listas.txt")));
        QVERIFY(m_perfis->exportTo(arquivo));
        m_perfis->resetSettings();
        QCOMPARE(listas.value(QStringLiteral("notes")), QVariant(anotacoes));
        QCOMPARE(listas.value(QStringLiteral("shortcuts")), QVariant(QStringLiteral("5\tMeta+E\tArquivos\n")));

        m_arquivo = m_pasta.filePath(QStringLiteral("outra-maquina-das-listas"));
        abre();
        SettingsStore outras(m_pasta.filePath(QStringLiteral("listas-de-la")), listOptions());
        m_perfis->addBackupStore(&outras);
        QVERIFY(m_perfis->importFrom(arquivo));
        QCOMPARE(outras.value(QStringLiteral("notes")), QVariant(anotacoes));
        QCOMPARE(outras.value(QStringLiteral("tasks")), QVariant(QStringLiteral("3\t4\t1\tPagar a luz\n")));
        QCOMPARE(outras.value(QStringLiteral("shortcuts")), QVariant(QStringLiteral("5\tMeta+E\tArquivos\n")));
        QCOMPARE(valor("notes"), QVariant()); // não é uma configuração
    }

    void umBackupDoModOuUmArquivoQualquerNaoMudaNada()
    {
        muda("islandBar", 1);
        const int um = m_perfis->add();
        for (const QString &texto : {QStringLiteral("Mac Island & Dock backup\nislandBar=2\nsprofiles=\n"),
                                     QStringLiteral("qualquer coisa\nislandBar=2\n"), QString()}) {
            QVERIFY(!m_perfis->restoreBackup(texto));
            QCOMPARE(m_perfis->backupStatus(), QStringLiteral("Não é um backup da Ilha"));
            QCOMPARE(valor("islandBar"), QVariant(1));
            QCOMPARE(nomes(), QStringList{QStringLiteral("Perfil 1")});
            QCOMPARE(m_perfis->active(), um);
        }
        QVERIFY(!m_perfis->importFrom(QUrl::fromLocalFile(m_pasta.filePath(QStringLiteral("nao-existe")))));
    }

    // --- Redefinir ---

    void redefinirPedeDoisCliquesEMantemEventosEPerfis()
    {
        muda("islandBar", 1);
        muda("islandOrder", QStringLiteral("75"));
        muda("events", QStringLiteral("20261003\t1260\t1\tJantar\n"));
        muda("agendas", QStringLiteral("u\t0A84FF\t/tmp/a.ics"));
        const int um = m_perfis->add();
        m_perfis->setAppRule(um, QStringLiteral("org.kde.kate"), true);
        const QString guardado = m_opcoes->storedText(QStringLiteral("profile%1").arg(um));

        QVERIFY(!m_perfis->askReset());
        QVERIFY(m_perfis->resetArmed());
        QCOMPARE(valor("islandBar"), QVariant(1));
        QVERIFY(m_perfis->askReset());
        QVERIFY(!m_perfis->resetArmed());
        QCOMPARE(valor("islandBar"), QVariant(0));
        QCOMPARE(valor("islandOrder"), QVariant(QString()));
        QCOMPARE(valor("events"), QVariant(QStringLiteral("20261003\t1260\t1\tJantar\n")));
        QCOMPARE(valor("agendas"), QVariant(QStringLiteral("u\t0A84FF\t/tmp/a.ics")));
        QCOMPARE(m_perfis->rules(um).value(QStringLiteral("apps")).toStringList(),
                 QStringList{QStringLiteral("org.kde.kate")});
        QCOMPARE(m_perfis->active(), -1);
        QCOMPARE(nomes(), QStringList{QStringLiteral("Perfil 1")});
        QCOMPARE(m_opcoes->storedText(QStringLiteral("profile%1").arg(um)), guardado);
        // As chaves saem do arquivo: o padrão volta a valer.
        QFile arquivo(m_arquivo);
        QVERIFY(arquivo.open(QIODevice::ReadOnly));
        QVERIFY(!arquivo.readAll().contains("\nislandBar="));
    }
};

ILHA_TEST_MAIN(TestePerfis)
#include "teste_perfis.moc"
