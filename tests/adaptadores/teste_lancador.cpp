// O lançador dos atalhos da Central (CommandLauncher): o PATH do teste só tem programas vazios
// (para o "não instalado"), os pedidos vão a um lançador falso e o KWin e o Klipper são
// simulados no barramento privado. Nada é bloqueado, capturado ou aberto de verdade.
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/command_launcher.h"
#include "fontes/dbus_calls.h"

#include <QFile>
#include <QTemporaryDir>

namespace {
const QString kKWinI = QStringLiteral("org.kde.KWin");

struct FakeKWin : FakeDbusService {
    FakeKWin()
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kwin")), kKWinI)
    {
        objects[QStringLiteral("/KWin")][kKWinI] = {{QStringLiteral("showingDesktop"), false}};
        methods[QStringLiteral("org.kde.kwin.VirtualKeyboard.forceActivate")] = [this](const QDBusMessage &m) {
            ++tecladoVirtual;
            return m.createReply();
        };
        methods[kKWinI + QStringLiteral(".showDesktop")] = [this](const QDBusMessage &m) {
            pedidos << m.arguments().value(0).toBool();
            objects[QStringLiteral("/KWin")][kKWinI][QStringLiteral("showingDesktop")] = m.arguments().value(0).toBool();
            return m.createReply();
        };
    }
    QList<bool> pedidos;
    int tecladoVirtual = 0;
};

struct FakeProtecaoDeTela : FakeDbusService {
    FakeProtecaoDeTela()
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("ksmserver")),
                          QStringLiteral("org.freedesktop.ScreenSaver"))
    {
        methods[QStringLiteral("org.freedesktop.ScreenSaver.Lock")] = [](const QDBusMessage &m) { return m.createReply(); };
    }
};

struct FakeKlipper : FakeDbusService {
    FakeKlipper()
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("klipper")),
                          QStringLiteral("org.kde.klipper"))
    {
        methods[QStringLiteral("org.kde.klipper.klipper.showKlipperPopupMenu")] = [](const QDBusMessage &m) {
            return m.createReply();
        };
    }
};
} // namespace

class TesteLancador : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    // O lançador falso: nenhum programa nem escopo do systemd de verdade (issue 108).
    FakeProcessLauncher m_processos;
    QString pedidos() const { return m_processos.commands.join(QLatin1Char('\n')); }

private slots:
    void initTestCase()
    {
        // Só os substitutos no PATH: nenhum programa de verdade pode ser encontrado.
        for (const char *programa : {"gurim-captura", "spectacle", "plasma-emojier", "gurim-monitor", "plasma-systemmonitor", "xdg-open",
                                     "systemsettings", "plasma-apply-colorscheme"}) {
            QFile f(m_pasta.filePath(QLatin1String(programa)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("#!/bin/sh\n");
            f.close();
            f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        }
        qputenv("PATH", QFile::encodeName(m_pasta.path()));
    }
    void init() { m_processos = FakeProcessLauncher(); }

    // Sem o programa, o atalho fica de fora (o quadrado esmaece com "Não instalado").
    void soOsProgramasQueHaPodemSerLancados()
    {
        CommandLauncher lancador(QDBusConnection::sessionBus(), m_processos);
        QVERIFY(lancador.canLaunch(QStringLiteral("emoji")));
        QVERIFY(lancador.canLaunch(QStringLiteral("darkMode")));
        QVERIFY(!lancador.canLaunch(QStringLiteral("calculator"))); // sem kcalc
        QVERIFY(!lancador.canLaunch(QStringLiteral("naoExiste")));
    }

    void cadaAtalhoChamaOSeuPrograma()
    {
        CommandLauncher lancador(QDBusConnection::sessionBus(), m_processos);
        const QStringList atalhos{QStringLiteral("screenshot"), QStringLiteral("emoji"),
                                  QStringLiteral("taskManager"), QStringLiteral("windowsSettings"), QStringLiteral("project"),
                                  QStringLiteral("accessibility"), QStringLiteral("darkMode"), QStringLiteral("lightMode"),
                                  QStringLiteral("explorer")};
        for (const QString &atalho : atalhos) {
            // Um de cada vez, para a ordem do registro ser a dos pedidos.
            lancador.launch(atalho);
            QTRY_COMPARE_WITH_TIMEOUT(pedidos().isEmpty() ? 0 : pedidos().split(QLatin1Char('\n')).size(),
                                      int(atalhos.indexOf(atalho)) + 1, 3000);
        }
        QStringList esperado{QStringLiteral("gurim-captura -r"), QStringLiteral("plasma-emojier"),
                             QStringLiteral("gurim-monitor"), QStringLiteral("systemsettings"),
                             QStringLiteral("systemsettings kcm_kscreen"), QStringLiteral("systemsettings kcm_access"),
                             QStringLiteral("plasma-apply-colorscheme BreezeDark"),
                             QStringLiteral("plasma-apply-colorscheme BreezeLight"),
                             QStringLiteral("xdg-open ") + QDir::homePath()};
        QCOMPARE(pedidos().split(QLatin1Char('\n')), esperado);
    }

    // Mostrar a área de trabalho alterna pelo KWin; a área de transferência abre o menu do
    // Klipper; bloquear pede à proteção de tela da sessão (a ilha roda fora da sessão do
    // logind, como serviço do systemd).
    void osAtalhosDoPlasmaVaoPeloDBus()
    {
        FakeKWin kwin;
        FakeKlipper klipper;
        FakeProtecaoDeTela protecao;
        CommandLauncher lancador(QDBusConnection::sessionBus(), m_processos);
        lancador.launch(QStringLiteral("showDesktop"));
        QTRY_COMPARE_WITH_TIMEOUT(kwin.pedidos, QList<bool>{true}, 3000);
        lancador.launch(QStringLiteral("showDesktop"));
        QTRY_COMPARE_WITH_TIMEOUT(kwin.pedidos, (QList<bool>{true, false}), 3000);
        lancador.launch(QStringLiteral("clipboard"));
        QTRY_VERIFY_WITH_TIMEOUT(klipper.calls.join(QLatin1Char('\n')).contains(QStringLiteral("showKlipperPopupMenu")), 3000);
        lancador.launch(QStringLiteral("lock"));
        QTRY_VERIFY_WITH_TIMEOUT(protecao.calls.join(QLatin1Char('\n')).contains(QStringLiteral("org.freedesktop.ScreenSaver.Lock")), 3000);
        QCOMPARE(kwin.unhandled + klipper.unhandled + protecao.unhandled, QStringList());
    }

    // O teclado virtual: o do KWin (org.kde.kwin.VirtualKeyboard), mostrado pela chamada; nenhum
    // programa é aberto.
    void oTecladoVirtualVaiPeloKWin()
    {
        FakeKWin kwin;
        CommandLauncher lancador(QDBusConnection::sessionBus(), m_processos);
        QVERIFY(lancador.canLaunch(QStringLiteral("onScreenKeyboard")));
        lancador.launch(QStringLiteral("onScreenKeyboard"));
        QTRY_COMPARE_WITH_TIMEOUT(kwin.tecladoVirtual, 1, 3000);
        QCOMPARE(m_processos.commands, QStringList());
        QCOMPARE(kwin.unhandled, QStringList());
    }

    // islandScreenshotFolder: a captura selecionada no gerenciador de arquivos.
    void aCapturaVaiAoGerenciadorDeArquivos()
    {
        FakeDbusService gerenciador(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("dolphin")),
                                    QStringLiteral("org.freedesktop.FileManager1"));
        QStringList pedidos;
        gerenciador.methods[QStringLiteral("org.freedesktop.FileManager1.ShowItems")] = [&pedidos](const QDBusMessage &m) {
            pedidos = m.arguments().value(0).toStringList();
            return m.createReply();
        };
        DBusCalls::showInFileManager(QDBusConnection::sessionBus(), QStringLiteral("file:///tmp/Captura.png"));
        QTRY_COMPARE_WITH_TIMEOUT(pedidos, QStringList{QStringLiteral("file:///tmp/Captura.png")}, 3000);
        QCOMPARE(gerenciador.unhandled, QStringList());
    }
};

ILHA_DBUS_TEST_MAIN(TesteLancador)
#include "teste_lancador.moc"
